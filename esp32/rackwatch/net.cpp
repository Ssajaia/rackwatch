#include "net.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <mutex>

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
  if (allowed()) server.send(200, "application/json", statusJson());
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
  accounts = flash.getString("accounts", "[]");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(wifiName, wifiPassword);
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
