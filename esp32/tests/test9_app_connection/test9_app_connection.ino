#include <WiFi.h>
#include <WebServer.h>

const char* WIFI_NAME = "your-wifi";
const char* WIFI_PASSWORD = "your-password";
const bool OWN_WIFI = false;
const char* BOARD_PASSWORD = "rackpass";
const int LED_PIN = 2;

WebServer server(80);
int requests = 0;               
bool ventTest = false;
unsigned long ventStart = 0;
unsigned long lastRequest = 0;
unsigned long lastHint = 0;

String address() {
  if (OWN_WIFI) return WiFi.softAPIP().toString();
  if (WiFi.status() != WL_CONNECTED) return "none, no Wi-Fi";
  return WiFi.localIP().toString();
}

bool ventOn() {
  return ventTest && millis() - ventStart < 3000;
}

bool allowed() {
  lastRequest = millis();
  if (server.authenticate("rackwatch", BOARD_PASSWORD)) return true;
  Serial.println("Request refused: wrong or missing board password");
  server.requestAuthentication();
  return false;
}

void sendStatus() {
  if (!allowed()) return;
  String json = "{\"temp\":24.0,\"hum\":45,\"flame\":false,\"leak\":false,\"vent\":";
  json += ventOn() ? "true" : "false";
  json += ",\"power\":true,\"state\":\"normal\",\"alerts\":[]}";
  server.send(200, "application/json", json);
  requests++;
  Serial.println("Desktop app asked for the status (" + String(requests) + ")");
}

void command(const char* name) {
  if (!allowed()) return;
  if (strcmp(name, "test_vent") == 0) {
    ventTest = true;
    ventStart = millis();
  }
  server.send(200, "text/plain", "ok");
  Serial.println("Command from the desktop app: " + String(name));
}

void resetCommand() {
  command("reset");
}

void testVentCommand() {
  command("test_vent");
}

void receiveAccounts() {
  if (!allowed()) return;
  server.send(200, "text/plain", "ok");
  Serial.println("Desktop app copied its accounts to the board");
}

void homePage() {
  lastRequest = millis();
  server.send(200, "text/plain", "RackWatch test board: the connection works.");
}

void listNetworks() {
  Serial.println("Wi-Fi networks the ESP32 can see (only 2.4 GHz ones):");
  int count = WiFi.scanNetworks();
  for (int i = 0; i < count; i++) {
    Serial.println("  " + WiFi.SSID(i) + "  (signal " + String(WiFi.RSSI(i)) + " dBm)");
  }
  if (count <= 0) Serial.println("  none");
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  delay(1000);
  Serial.println("\nRackWatch test 9: connection with the desktop app");

  if (OWN_WIFI) {
    WiFi.softAP("RackWatch-test", "12345678");
    Serial.println("The board made its own Wi-Fi \"RackWatch-test\" (password 12345678). Connect the laptop to it.");
  } else {
    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.disconnect();
    delay(100);
    listNetworks();

    WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
    Serial.print("Connecting to \"" + String(WIFI_NAME) + "\"");
    int seconds = 0;
    while (WiFi.status() != WL_CONNECTED) {
      delay(1000);
      Serial.print(".");
      seconds++;
      if (seconds % 15 == 0) {
        Serial.println("\nStill not connected. Is the name in the list above? Check WIFI_NAME and WIFI_PASSWORD (capital letters count).");
      }
    }
    Serial.println("\nWi-Fi connected.");
  }

  server.on("/", homePage);
  server.on("/status", HTTP_GET, sendStatus);
  server.on("/reset", HTTP_POST, resetCommand);
  server.on("/test_vent", HTTP_POST, testVentCommand);
  server.on("/users", HTTP_POST, receiveAccounts);
  server.begin();
  Serial.println("Board address for the desktop app: " + address());
  lastHint = millis();
}

void loop() {
  server.handleClient();

  bool flash = millis() - lastRequest < 100;
  digitalWrite(LED_PIN, ventOn() || flash);

  if (millis() - lastRequest > 10000 && millis() - lastHint > 10000) {
    lastHint = millis();
    String line = "Waiting for the desktop app. Board address: " + address();
    if (OWN_WIFI) line += ", devices on RackWatch-test: " + String(WiFi.softAPgetStationNum());
    Serial.println(line);
  }
}
