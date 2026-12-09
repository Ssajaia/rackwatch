#include "cloud.h"
#include "net.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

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
