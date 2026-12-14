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
  float temp;  // °C, NAN when the DHT doesn't answer
  float hum;   // %, NAN when the DHT doesn't answer
  bool fault;  // DHT error
  bool flame;
  bool leak;
  int water;   // raw water sensor value 0-4095, printed to find the right WET_LEVEL
};

enum ButtonEvent { NO_PRESS, PRESSED, HELD };
enum Level { NONE, WARNING, CRITICAL };  // safety levels
enum AlertType { FIRE, LEAK, HEAT, HUMIDITY, SENSOR_FAULT, ALERT_TYPES };

// Used before they are defined below
bool netCommand(const char* command);
String netAddress();

// ===== net: Wi-Fi and the web server for the desktop app (GET /status, POST /reset, /test_vent, /users) =====
static const char* USER = "rackwatch";  // the user name that goes with the board password
static const int MAX_ALERTS = 10;       // the apps ask every 2 s, so 10 is plenty

// The values that GET /status answers
struct Status {
  float temp;         // NAN = sensor error
  float hum;          // NAN = sensor error
  bool flame;
  bool leak;
  bool vent;
  bool power;
  const char* state;  // "normal", "warning" or "critical"
};

// One alert in the list
struct Alert {
  int id;          // 1, 2, 3, ... since the board started
  char type[16];   // e.g. "fire"
  char level[10];  // "warning" or "critical"
};

static WebServer server(80);
static const char* password = "";
static Status status = {NAN, NAN, false, false, false, true, "normal"};
static Alert alerts[MAX_ALERTS];
static int alertCount = 0;      // how many alerts are in the list
static int lastId = 0;          // the number of the newest alert
static bool wifiUp = false;     // Wi-Fi was connected at the last netLoop()
static bool resetCmd = false;   // an app sent "reset" and loop() has not taken it yet
static bool ventCmd = false;    // an app sent "test_vent" and loop() has not taken it yet
static String accounts = "[]";  // [{"name":"achi","password":"..."}], from the desktop app
static Preferences flash;       // keeps the accounts after a restart
static std::mutex lock;         // loop() and the cloud task both use the data above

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

  // A sensor error (NAN) is sent as null. The temperature is rounded to 0.1, the humidity to 1.
  if (isnan(status.temp)) {
    doc["temp"] = nullptr;
  } else {
    doc["temp"] = round(status.temp * 10) / 10.0;
  }
  if (isnan(status.hum)) {
    doc["hum"] = nullptr;
  } else {
    doc["hum"] = lround(status.hum);
  }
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

  // Only for the server: the accounts, so the phone app can sign in
  if (withAccounts) doc["users"] = serialized(accounts);

  String json;
  serializeJson(doc, json);
  return json;
}

// GET /status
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

static void resetCommand() {
  command("reset");
}

static void testVentCommand() {
  command("test_vent");
}

// POST /users: the desktop app's accounts. New names are added, known names are updated.
static void receiveAccounts() {
  if (!allowed()) return;

  JsonDocument incoming;
  DeserializationError error = deserializeJson(incoming, server.arg("plain"));
  if (error || !incoming.is<JsonArray>()) {
    server.send(400, "text/plain", "expected a JSON list of accounts");
    return;
  }

  // The accounts the board has now
  JsonDocument list;
  {
    std::lock_guard<std::mutex> guard(lock);
    deserializeJson(list, accounts);
  }
  if (!list.is<JsonArray>()) list.to<JsonArray>();

  for (JsonObject user : incoming.as<JsonArray>()) {
    const char* name = user["name"];  // nullptr when it is missing or not a text
    if (name == nullptr || name[0] == '\0') continue;

    // The same name is already on the board: update it. Otherwise add a new entry.
    JsonObject entry;
    for (JsonObject known : list.as<JsonArray>()) {
      const char* knownName = known["name"];
      if (knownName != nullptr && strcmp(knownName, name) == 0) entry = known;
    }
    if (entry.isNull()) entry = list.add<JsonObject>();

    const char* newPassword = user["password"];
    if (newPassword == nullptr) newPassword = "";
    entry["name"] = name;
    entry["password"] = newPassword;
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
  server.on("/reset", HTTP_POST, resetCommand);
  server.on("/test_vent", HTTP_POST, testVentCommand);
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

bool netConnected() {
  return WiFi.status() == WL_CONNECTED;
}

String netAddress() {
  return WiFi.localIP().toString();
}

void setStatus(float temp, float hum, bool flame, bool leak, bool vent, bool power, const char* state) {
  std::lock_guard<std::mutex> guard(lock);
  status = {temp, hum, flame, leak, vent, power, state};
}

void addAlert(const char* type, const char* level) {
  std::lock_guard<std::mutex> guard(lock);

  // The list is full: the oldest alert drops out
  if (alertCount == MAX_ALERTS) {
    for (int i = 1; i < MAX_ALERTS; i++) {
      alerts[i - 1] = alerts[i];
    }
    alertCount--;
  }

  lastId++;
  Alert& alert = alerts[alertCount];
  alertCount++;
  alert.id = lastId;
  strlcpy(alert.type, type, sizeof alert.type);  // copies the text, cut if it is too long
  strlcpy(alert.level, level, sizeof alert.level);
}

bool netCommand(const char* command) {
  if (command == nullptr) return false;
  std::lock_guard<std::mutex> guard(lock);
  if (strcmp(command, "reset") == 0) {
    resetCmd = true;
    return true;
  }
  if (strcmp(command, "test_vent") == 0) {
    ventCmd = true;
    return true;
  }
  return false;  // unknown command
}

// Returns the flag and clears it, under the lock
static bool take(bool& flag) {
  std::lock_guard<std::mutex> guard(lock);
  bool was = flag;
  flag = false;
  return was;
}

bool takeCmd(const char* command) {
  if (strcmp(command, "reset") == 0) return take(resetCmd);
  if (strcmp(command, "test_vent") == 0) return take(ventCmd);
  return false;
}

// ===== cloud: sends the status to the RackWatch server every 2 s, in its own task =====
static String url;                       // the server's address + "/board"
static String auth;                      // "Bearer " + BOARD_KEY
static volatile bool connected = false;  // the last upload worked

// POST /board with the status and the accounts. The answer has the phone app's commands, e.g. {"commands":["reset"]}.
// Returns the HTTP code (200 = OK), or a number below 0 when the server can't be reached.
static int upload(HTTPClient& http, WiFiClient& client) {
  if (!http.begin(client, url)) return HTTPC_ERROR_CONNECTION_REFUSED;
  http.addHeader("Authorization", auth);
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(statusJson(true));

  if (code == 200) {
    JsonDocument answer;
    DeserializationError error = deserializeJson(answer, http.getString());
    if (!error) {
      for (JsonVariant command : answer["commands"].as<JsonArray>()) {
        const char* name = command.as<const char*>();
        if (netCommand(name)) Serial.printf("Command from the phone app: %s\n", name);
      }
    }
  }
  http.end();  // keeps the connection open for the next upload
  return code;
}

// The cloud task: uploads every 2 s, forever, on CPU core 0 (loop() runs on core 1)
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

  int lastCode = 0;  // the result of the last upload
  while (true) {
    delay(2000);  // in a task, delay() lets the other tasks run
    if (WiFi.status() != WL_CONNECTED) {
      connected = false;
      continue;
    }
    int code = upload(http, *client);
    connected = (code == 200);

    // A line in the Serial Monitor only when the result changes, not every 2 s
    if (code != lastCode) {
      lastCode = code;
      if (code == 200) {
        Serial.println("Server: connected, the phone app gets the data");
      } else if (code == 401) {
        Serial.println("Server: wrong BOARD_KEY");
      } else if (code > 0) {
        Serial.printf("Server: error %d\n", code);
      } else {
        String problem = HTTPClient::errorToString(code);
        Serial.printf("Server: can't reach %s (%s)\n", url.c_str(), problem.c_str());
      }
    }
  }
}

void cloudBegin(const char* serverUrl, const char* boardKey) {
  if (serverUrl[0] == '\0') return;  // no server: only the desktop app (local web server) gets the data
  url = serverUrl;
  if (url.endsWith("/")) url.remove(url.length() - 1);
  url += "/board";
  auth = String("Bearer ") + boardKey;

  // The task: 12 KB of memory (HTTPS needs it), priority 1, on core 0
  xTaskCreatePinnedToCore(cloudTask, "cloud", 12288, nullptr, 1, nullptr, 0);
}

bool cloudConnected() {
  return connected;
}

// ===== sensors: DHT22, flame sensor (a slide switch in Wokwi), water sensor (a knob in Wokwi) =====
static const int DHT_PIN = 4;           // DHT22 DATA
static const int FLAME_PIN = 35;        // flame sensor DO
static const int WATER_PIN = 32;        // water sensor AO (analog)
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
  if (r.fault) {  // one value missing: both count as missing
    r.temp = NAN;
    r.hum = NAN;
  }
  r.flame = digitalRead(FLAME_PIN) == LOW;  // the module pulls DO low when it sees a flame
  r.water = analogRead(WATER_PIN);          // ADC1 pin: works while Wi-Fi is on
  r.leak = r.water > WET_LEVEL;
  return r;
}

// ===== safety: the rules from section 5 of the document =====
static const char* LEVEL_NAMES[] = {"none", "warning", "critical"};  // the alert levels in the apps
static const char* STATES[] = {"normal", "warning", "critical"};     // state() for each Level
static const char* MESSAGES[] = {"NORMAL", "WARNING", "CRITICAL"};   // message() for each Level

// Alert names in the apps, in the order of AlertType
static const char* ALERT_NAMES[] = {"fire", "leak", "heat", "humidity", "sensor_fault"};

static bool cut = false;                 // power relay off; stays off until reset
static const char* reason = "";          // why the power was cut, for the screen
static bool vent = false;                // ventilation on because of the temperature
static bool ventTest = false;            // the 3 s ventilation test is running
static unsigned long ventTestStart = 0;
static bool flame = false;
static bool leak = false;
static bool fault = false;               // sensor error
static Level current = NONE;             // NONE = normal state
static Level lastLevel[ALERT_TYPES] = {};  // the last level of each alert type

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

bool powerOn() {
  return !cut;
}

bool ventOn() {
  if (ventTest && millis() - ventTestStart >= 3000) ventTest = false;  // the 3 s test is over
  return vent || ventTest;
}

const char* state() {
  return STATES[current];
}

const char* message() {
  if (cut) return reason;
  if (fault) return "SENSOR ERROR";
  return MESSAGES[current];
}

// ===== actuators: the 2 relays =====
static const int VENT_PIN = 26;   // relay 1: ventilation
static const int POWER_PIN = 25;  // relay 2: server power
static const int RELAY_ON = LOW;  // most relay modules switch on with LOW; use HIGH if yours switches on with HIGH
static const int RELAY_OFF = (RELAY_ON == LOW) ? HIGH : LOW;  // always the opposite of RELAY_ON

// Switches one relay on or off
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
static const int GREEN_PIN = 16;
static const int YELLOW_PIN = 17;
static const int RED_PIN = 18;
static const int BUTTON_PIN = 13;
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

  // Line 1: the title, small
  screen.setTextSize(1);
  screen.setCursor(0, 0);
  screen.print("RackWatch");

  // Line 2: temperature and humidity, big
  screen.setTextSize(2);
  screen.setCursor(0, 12);
  if (isnan(temp)) {
    screen.print("--.-C --%");
  } else {
    screen.printf("%.1fC %.0f%%", temp, hum);
  }

  // Line 3: the message, big; small when it is longer than 10 letters
  int size = 2;
  if (strlen(message) > 10) size = 1;
  screen.setTextSize(size);
  screen.setCursor(0, 34);
  screen.print(message);

  // Line 4: the board's address for the apps, small
  screen.setTextSize(1);
  screen.setCursor(0, 56);
  screen.print(address);
  screen.display();
}

void showLeds(const char* state) {
  bool critical = strcmp(state, "critical") == 0;
  bool warning = strcmp(state, "warning") == 0;
  bool blink = (millis() / 500) % 2 == 1;  // on for 0.5 s, off for 0.5 s
  digitalWrite(GREEN_PIN, !critical && !warning);
  digitalWrite(YELLOW_PIN, warning);
  digitalWrite(RED_PIN, critical && blink);
}

ButtonEvent readButton() {
  // "static": these keep their values between the calls
  static bool stable = false;          // the button after the bouncing (true = pressed)
  static bool lastRaw = false;         // the button at the last call, maybe still bouncing
  static bool heldSent = false;        // HELD was already reported for this press
  static unsigned long changedAt = 0;  // when lastRaw changed
  static unsigned long pressedAt = 0;  // when the steady press started

  bool now = digitalRead(BUTTON_PIN) == LOW;
  if (now != lastRaw) {  // the contact bounces for a few ms: wait until it is steady
    lastRaw = now;
    changedAt = millis();
  }
  if (now != stable && millis() - changedAt >= 50) {
    stable = now;
    if (stable) {
      pressedAt = millis();
      heldSent = false;
    } else if (!heldSent) {
      return PRESSED;  // released before 2 s
    }
  }
  if (stable && !heldSent && millis() - pressedAt >= 2000) {
    heldSent = true;
    return HELD;
  }
  return NO_PRESS;
}

// ===== main: every 2 s sensors and rules; relays, LEDs, screen and the apps all the time =====
Readings last;                 // the last sensor readings
unsigned long lastRead = 0;    // when the sensors were read last (ms since start)
unsigned long lastScreen = 0;  // when the screen was drawn last

// Every 2 s: the sensors, then the safety rules, then one line in the Serial Monitor, e.g.
// 24.6 C  45 %  flame 0  water 310  ->  normal, vent off, power on, server ok
void readAndDecide() {
  lastRead = millis();
  last = readSensors();
  safetyUpdate(last);

  const char* vent = ventOn() ? "on" : "off";
  const char* power = powerOn() ? "on" : "off";
  const char* server = cloudConnected() ? "ok" : "--";
  Serial.printf("%.1f C  %.0f %%  flame %d  water %d  ->  %s, vent %s, power %s, server %s\n",
                last.temp, last.hum, last.flame, last.water, state(), vent, power, server);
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
  netLoop();  // answers the apps' requests; never waits

  // The button: held 2 s = emergency stop, a short press = restore the power
  ButtonEvent button = readButton();
  if (button == HELD) emergencyStop();
  if (button == PRESSED || takeCmd("reset")) restorePower();
  if (takeCmd("test_vent")) testVentilation();  // the ventilation runs for 3 s

  // Every 2 s: the sensors, the safety rules and a line in the Serial Monitor
  if (millis() - lastRead >= 2000) readAndDecide();

  // The relays, the LEDs and what GET /status answers
  bool vent = ventOn(), power = powerOn();
  setRelays(vent, power);
  showLeds(state());
  setStatus(last.temp, last.hum, last.flame, last.leak, vent, power, state());

  // The screen every 0.5 s: the values, the state and the board's address
  if (millis() - lastScreen >= 500) {
    lastScreen = millis();
    showScreen(last.temp, last.hum, message(), netConnected() ? netAddress() : String("No Wi-Fi"));
  }
}
