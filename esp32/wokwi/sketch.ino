// RackWatch board, Wokwi version: the same program as esp32/rackwatch (rackwatch.ino + modules), in one file.
// Differences from the real board: Wokwi's Wi-Fi, and a test account for the phone app (see the settings).
// Wiring: diagram.json. Libraries: libraries.txt.
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_SSD1306.h>
#include <mutex>

// ===== Settings =====
const char* WIFI_NAME = "Wokwi-GUEST";    // Wokwi's simulated Wi-Fi, with internet
const char* WIFI_PASSWORD = "";
const char* BOARD_PASSWORD = "rackpass";  // the desktop app signs in with this password
const char* SERVER_URL = "";              // your Render address, e.g. "https://rackwatch-ab12.onrender.com"; "" = off
const char* BOARD_KEY = "board-key";      // the same as BOARD_KEY on the server
// Wokwi only: the desktop app can't reach a board inside Wokwi, so here is one account for the phone app
const char* TEST_ACCOUNTS = "[{\"name\":\"test\",\"password\":\"test1234\"}]";

// ===== Types used by several parts =====
struct Readings {
  float temp, hum;  // NAN when the DHT doesn't answer
  bool fault;       // DHT error
  bool flame, leak;
  int water;        // raw water sensor value 0-4095
};

enum ButtonEvent { NO_PRESS, PRESSED, HELD };
enum Level { NONE, WARNING, CRITICAL };  // safety levels
enum AlertType { FIRE, LEAK, HEAT, HUMIDITY, SENSOR_FAULT, ALERT_TYPES };

// Used before they are defined below
bool netCommand(const char* command);
String netAddress();

// ===== net: Wi-Fi and the web server for the desktop app (GET /status, POST /reset, /test_vent, /users) =====
static const char* USER = "rackwatch";
static const int MAX_ALERTS = 10;  // the apps ask every 2 s, so 10 is plenty

struct Status { float temp, hum; bool flame, leak, vent, power; const char* state; };
struct Alert { int id; char type[16]; char level[10]; };

static WebServer server(80);
static const char* password = "";
static Status status = {NAN, NAN, false, false, false, true, "normal"};
static Alert alerts[MAX_ALERTS];
static int alertCount = 0, lastId = 0;
static bool wifiUp = false, resetCmd = false, ventCmd = false;
static String accounts = "[]";  // [{"name":"achi","password":"..."}], from the desktop app
static Preferences flash;       // keeps the accounts after a restart
static std::mutex lock;  // loop() and the cloud task both use the data above

// Every request must carry the board password (HTTP Basic authentication)
static bool allowed() {
  if (server.authenticate(USER, password)) return true;
  server.requestAuthentication();
  return false;
}

// e.g. {"temp":24.6,"hum":45,...,"state":"normal","alerts":[{"id":1,"type":"fire","level":"critical"}]}
String statusJson(bool withAccounts) {
  std::lock_guard<std::mutex> guard(lock);
  JsonDocument doc;
  if (isnan(status.temp)) doc["temp"] = nullptr; else doc["temp"] = round(status.temp * 10) / 10.0;
  if (isnan(status.hum)) doc["hum"] = nullptr; else doc["hum"] = lround(status.hum);
  doc["flame"] = status.flame;
  doc["leak"] = status.leak;
  doc["vent"] = status.vent;
  doc["power"] = status.power;
  doc["state"] = status.state;
  JsonArray list = doc["alerts"].to<JsonArray>();
  for (int i = 0; i < alertCount; i++) {
    JsonObject alert = list.add<JsonObject>();
    alert["id"] = alerts[i].id;
    alert["type"] = alerts[i].type;
    alert["level"] = alerts[i].level;
  }
  if (withAccounts) doc["users"] = serialized(accounts);
  String json;
  serializeJson(doc, json);
  return json;
}

static void sendStatus() {
  if (allowed()) server.send(200, "application/json", statusJson(false));
}

// POST /reset and POST /test_vent
static void command(const char* name) {
  if (!allowed()) return;
  netCommand(name);
  server.send(200, "text/plain", "ok");
  Serial.printf("Command from the desktop app: %s\n", name);
}

// POST /users: the desktop app's accounts. New names are added, known names are updated.
static void receiveAccounts() {
  if (!allowed()) return;
  JsonDocument incoming, list;
  if (deserializeJson(incoming, server.arg("plain")) || !incoming.is<JsonArray>()) {
    server.send(400, "text/plain", "expected a JSON list of accounts");
    return;
  }
  {
    std::lock_guard<std::mutex> guard(lock);
    deserializeJson(list, accounts);
  }
  if (!list.is<JsonArray>()) list.to<JsonArray>();
  for (JsonObject user : incoming.as<JsonArray>()) {
    const char* name = user["name"] | "";
    if (!*name) continue;
    JsonObject entry;
    for (JsonObject known : list.as<JsonArray>()) {
      if (!strcmp(known["name"] | "", name)) entry = known;
    }
    if (entry.isNull()) entry = list.add<JsonObject>();
    entry["name"] = name;
    entry["password"] = user["password"] | "";
  }
  String json;
  serializeJson(list, json);
  if (json.length() > 3900) {  // the most that fits in one flash entry: about 30 accounts
    server.send(413, "text/plain", "too many accounts");
    return;
  }
  {
    std::lock_guard<std::mutex> guard(lock);
    accounts = json;
  }
  flash.putString("accounts", json);
  server.send(200, "text/plain", "ok");
}

void netBegin(const char* wifiName, const char* wifiPassword, const char* boardPassword) {
  password = boardPassword;
  flash.begin("rackwatch");
  accounts = flash.getString("accounts", TEST_ACCOUNTS);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(wifiName, wifiPassword, 6);  // channel 6: Wokwi connects faster
  server.on("/status", HTTP_GET, sendStatus);
  server.on("/reset", HTTP_POST, [] { command("reset"); });
  server.on("/test_vent", HTTP_POST, [] { command("test_vent"); });
  server.on("/users", HTTP_POST, receiveAccounts);
  Serial.printf("Connecting to Wi-Fi \"%s\"...\n", wifiName);
}

void netLoop() {
  bool up = WiFi.status() == WL_CONNECTED;
  if (up != wifiUp) {
    wifiUp = up;
    if (up) {
      server.begin();  // starts again after every reconnect
      Serial.printf("Wi-Fi connected. Board address for the apps: %s\n", netAddress().c_str());
    } else {
      Serial.println("Wi-Fi lost, reconnecting...");
    }
  }
  if (up) server.handleClient();  // answers a waiting app, if any
}

bool netConnected() { return WiFi.status() == WL_CONNECTED; }

String netAddress() { return WiFi.localIP().toString(); }

void setStatus(float temp, float hum, bool flame, bool leak, bool vent, bool power, const char* state) {
  std::lock_guard<std::mutex> guard(lock);
  status = {temp, hum, flame, leak, vent, power, state};
}

void addAlert(const char* type, const char* level) {
  std::lock_guard<std::mutex> guard(lock);
  if (alertCount == MAX_ALERTS) {  // full: drop the oldest
    for (int i = 1; i < MAX_ALERTS; i++) alerts[i - 1] = alerts[i];
    alertCount--;
  }
  Alert& alert = alerts[alertCount++];
  alert.id = ++lastId;
  strlcpy(alert.type, type, sizeof alert.type);
  strlcpy(alert.level, level, sizeof alert.level);
}

bool netCommand(const char* command) {
  std::lock_guard<std::mutex> guard(lock);
  if (command && !strcmp(command, "reset")) resetCmd = true;
  else if (command && !strcmp(command, "test_vent")) ventCmd = true;
  else return false;
  return true;
}

static bool take(bool& flag) {
  std::lock_guard<std::mutex> guard(lock);
  bool was = flag;
  flag = false;
  return was;
}

bool takeCmd(const char* command) {
  if (!strcmp(command, "reset")) return take(resetCmd);
  if (!strcmp(command, "test_vent")) return take(ventCmd);
  return false;
}

// ===== cloud: sends the status to the RackWatch server every 2 s, in its own task =====
static String url, auth;
static volatile bool connected = false;

// POST /board with the status and the accounts; the answer has the phone app's commands, e.g. {"commands":["reset"]}
static int upload(HTTPClient& http, WiFiClient& client) {
  if (!http.begin(client, url)) return HTTPC_ERROR_CONNECTION_REFUSED;
  http.addHeader("Authorization", auth);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(statusJson(true));
  if (code == 200) {
    JsonDocument answer;
    if (!deserializeJson(answer, http.getString())) {
      for (JsonVariant command : answer["commands"].as<JsonArray>()) {
        if (netCommand(command.as<const char*>())) Serial.printf("Command from the phone app: %s\n", command.as<const char*>());
      }
    }
  }
  http.end();  // keeps the connection open for the next upload
  return code;
}

static void cloudTask(void*) {
  WiFiClientSecure tls;  // https:// (the server on Render)
  WiFiClient plain;      // http:// (a test server on the laptop)
  WiFiClient* client = &plain;
  if (url.startsWith("https://")) {
    tls.setInsecure();  // no certificate check: simpler, but someone on the network path could read the data
    tls.setHandshakeTimeout(15);
    client = &tls;
  }
  HTTPClient http;
  http.setReuse(true);
  http.setConnectTimeout(8000);  // a sleeping free server needs up to a minute to wake up: we just try again
  http.setTimeout(8000);
  int last = 0;
  while (true) {
    delay(2000);  // in a task, delay() lets the other tasks run
    if (WiFi.status() != WL_CONNECTED) {
      connected = false;
      continue;
    }
    int code = upload(http, *client);
    connected = code == 200;
    if (code != last) {  // print only changes, not every 2 s
      last = code;
      if (code == 200) Serial.println("Server: connected, the phone app gets the data");
      else if (code == 401) Serial.println("Server: wrong BOARD_KEY");
      else if (code > 0) Serial.printf("Server: error %d\n", code);
      else Serial.printf("Server: can't reach %s (%s)\n", url.c_str(), HTTPClient::errorToString(code).c_str());
    }
  }
}

void cloudBegin(const char* serverUrl, const char* boardKey) {
  if (!*serverUrl) return;  // no server: only the desktop app (local web server) gets the data
  url = serverUrl;
  if (url.endsWith("/")) url.remove(url.length() - 1);
  url += "/board";
  auth = String("Bearer ") + boardKey;
  xTaskCreatePinnedToCore(cloudTask, "cloud", 12288, nullptr, 1, nullptr, 0);  // core 0; loop() runs on core 1
}

bool cloudConnected() { return connected; }

// ===== sensors: DHT22, flame sensor (a slide switch in Wokwi), water sensor (a knob in Wokwi) =====
static const int DHT_PIN = 4, FLAME_PIN = 35, WATER_PIN = 32;
static const uint8_t DHT_TYPE = DHT22;  // DHT11 if the kit has a DHT11
static const int WET_LEVEL = 1500;      // water value above this counts as a leak; check it with a wet cloth

static DHT dht(DHT_PIN, DHT_TYPE);

void sensorsBegin() {
  dht.begin();
  pinMode(FLAME_PIN, INPUT);  // GPIO 35 is input-only; the module drives the line itself
}

Readings readSensors() {
  Readings r;
  r.temp = dht.readTemperature();
  r.hum = dht.readHumidity();
  r.fault = isnan(r.temp) || isnan(r.hum);
  if (r.fault) r.temp = r.hum = NAN;
  r.flame = digitalRead(FLAME_PIN) == LOW;  // the module pulls DO low when it sees a flame
  r.water = analogRead(WATER_PIN);          // ADC1 pin: works while Wi-Fi is on
  r.leak = r.water > WET_LEVEL;
  return r;
}

// ===== safety: the rules from section 5 of the document =====
static const char* LEVEL_NAMES[] = {"none", "warning", "critical"};
static const char* STATES[] = {"normal", "warning", "critical"};
static const char* MESSAGES[] = {"NORMAL", "WARNING", "CRITICAL"};

// Alert names in the apps, in the order of AlertType
static const char* ALERT_NAMES[] = {"fire", "leak", "heat", "humidity", "sensor_fault"};

static bool cut = false;        // power relay off; stays off until reset
static const char* reason = "";
static bool vent = false;
static bool ventTest = false;
static unsigned long ventTestStart = 0;
static bool flame = false, leak = false, fault = false;
static Level current = NONE;    // NONE = normal state
static Level lastLevel[ALERT_TYPES] = {};  // last level of each alert type

// An alert goes to the apps only when it appears or gets more severe
static void checkAlert(AlertType type, Level level) {
  if (level > lastLevel[type]) addAlert(ALERT_NAMES[type], LEVEL_NAMES[level]);
  lastLevel[type] = level;
}

void emergencyStop() {
  cut = true;
  reason = "EMERGENCY STOP";
  current = CRITICAL;
  addAlert("emergency_stop", "critical");
}

void restorePower() {
  if (!flame && !leak) cut = false;
}

void testVentilation() {
  ventTest = true;
  ventTestStart = millis();
}

void safetyUpdate(const Readings& r) {
  flame = r.flame;
  leak = r.leak;
  fault = r.fault;
  if (flame || leak) {
    cut = true;
    reason = flame ? "FIRE!" : "LEAK!";
  }

  // Ventilation with hysteresis: on above 27 °C, off below 26 °C, unchanged on a sensor error
  if (!fault && r.temp > 27) vent = true;
  else if (!fault && r.temp < 26) vent = false;

  bool hot = !fault && r.temp > 27;
  bool overheat = !fault && r.temp > 30;
  bool badHum = !fault && (r.hum < 30 || r.hum > 60);
  if (cut || overheat) current = CRITICAL;
  else if (hot || badHum || fault) current = WARNING;
  else current = NONE;

  checkAlert(FIRE, flame ? CRITICAL : NONE);
  checkAlert(LEAK, leak ? CRITICAL : NONE);
  if (overheat) checkAlert(HEAT, CRITICAL);
  else if (hot) checkAlert(HEAT, WARNING);
  else checkAlert(HEAT, NONE);
  checkAlert(HUMIDITY, badHum ? WARNING : NONE);
  checkAlert(SENSOR_FAULT, fault ? WARNING : NONE);
}

bool powerOn() { return !cut; }

bool ventOn() {
  if (ventTest && millis() - ventTestStart >= 3000) ventTest = false;
  return vent || ventTest;
}

const char* state() { return STATES[current]; }

const char* message() {
  if (cut) return reason;
  if (fault) return "SENSOR ERROR";
  return MESSAGES[current];
}

// ===== actuators: the 2 relays =====
static const int VENT_PIN = 26, POWER_PIN = 25;
static const int RELAY_ON = LOW;  // most relay modules switch on with LOW; use HIGH if yours switches on with HIGH
static const int RELAY_OFF = (RELAY_ON == LOW) ? HIGH : LOW;

static void set(int pin, bool on) {
  digitalWrite(pin, on ? RELAY_ON : RELAY_OFF);
}

void actuatorsBegin() {
  // Both relays off at start. Power stays off until the first safety check in setup().
  pinMode(VENT_PIN, OUTPUT);
  pinMode(POWER_PIN, OUTPUT);
  set(VENT_PIN, false);
  set(POWER_PIN, false);
}

void setRelays(bool vent, bool power) {
  set(VENT_PIN, vent);
  set(POWER_PIN, power);
}

// ===== ui: OLED screen, LEDs, emergency button =====
static const int GREEN_PIN = 16, YELLOW_PIN = 17, RED_PIN = 18, BUTTON_PIN = 13;
static const uint8_t OLED_ADDRESS = 0x3C;  // I2C on SDA 21 and SCL 22

static Adafruit_SSD1306 screen(128, 64, &Wire, -1);
static bool screenFound = false;

void uiBegin() {
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);  // pressed = LOW
  screenFound = screen.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!screenFound) Serial.println("OLED not found: check SDA 21, SCL 22, 3V3, GND");
}

void showScreen(float temp, float hum, const char* message, const String& address) {
  if (!screenFound) return;
  screen.clearDisplay();
  screen.setTextColor(SSD1306_WHITE);
  screen.setTextSize(1);
  screen.setCursor(0, 0);
  screen.print("RackWatch");

  screen.setTextSize(2);
  screen.setCursor(0, 12);
  if (isnan(temp)) screen.print("--.-C --%");
  else screen.printf("%.1fC %.0f%%", temp, hum);

  screen.setTextSize(strlen(message) <= 10 ? 2 : 1);  // long messages in small letters
  screen.setCursor(0, 34);
  screen.print(message);

  screen.setTextSize(1);
  screen.setCursor(0, 56);
  screen.print(address);
  screen.display();
}

void showLeds(const char* state) {
  bool critical = !strcmp(state, "critical"), warning = !strcmp(state, "warning");
  digitalWrite(GREEN_PIN, !critical && !warning);
  digitalWrite(YELLOW_PIN, warning);
  digitalWrite(RED_PIN, critical && (millis() / 500) % 2);  // blinks every 0.5 s
}

ButtonEvent readButton() {
  static bool stable = false, last = false, heldSent = false;
  static unsigned long changedAt = 0, pressedAt = 0;

  bool now = digitalRead(BUTTON_PIN) == LOW;
  if (now != last) {  // the contact bounces for a few ms: wait until it is steady
    last = now;
    changedAt = millis();
  }
  if (now != stable && millis() - changedAt >= 50) {
    stable = now;
    if (stable) {
      pressedAt = millis();
      heldSent = false;
    } else if (!heldSent) {
      return PRESSED;
    }
  }
  if (stable && !heldSent && millis() - pressedAt >= 2000) {
    heldSent = true;
    return HELD;
  }
  return NO_PRESS;
}

// ===== main: every 2 s sensors and rules; relays, LEDs, screen and the apps all the time =====
Readings last;
unsigned long lastRead = 0, lastScreen = 0;

// Every 2 s: sensors, then the safety rules, then a line in the Serial Monitor
void readAndDecide() {
  lastRead = millis();
  last = readSensors();
  safetyUpdate(last);
  Serial.printf("%.1f C  %.0f %%  flame %d  water %d  ->  %s, vent %s, power %s, server %s\n", last.temp, last.hum,
                last.flame, last.water, state(), ventOn() ? "on" : "off", powerOn() ? "on" : "off",
                cloudConnected() ? "ok" : "--");
}

void setup() {
  actuatorsBegin();  // first: both relays off
  Serial.begin(115200);
  uiBegin();
  sensorsBegin();
  netBegin(WIFI_NAME, WIFI_PASSWORD, BOARD_PASSWORD);
  cloudBegin(SERVER_URL, BOARD_KEY);
  delay(2000);       // the DHT22 needs about 2 s after power-on, or the first reading is an error
  readAndDecide();   // then the power comes on if there is no danger
}

void loop() {
  netLoop();

  ButtonEvent button = readButton();
  if (button == HELD) emergencyStop();
  if (button == PRESSED || takeCmd("reset")) restorePower();
  if (takeCmd("test_vent")) testVentilation();

  if (millis() - lastRead >= 2000) readAndDecide();

  bool vent = ventOn(), power = powerOn();
  setRelays(vent, power);
  showLeds(state());
  setStatus(last.temp, last.hum, last.flame, last.leak, vent, power, state());  // what the apps get

  if (millis() - lastScreen >= 500) {
    lastScreen = millis();
    showScreen(last.temp, last.hum, message(), netConnected() ? netAddress() : String("No Wi-Fi"));
  }
}
