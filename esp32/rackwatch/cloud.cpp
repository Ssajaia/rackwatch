#include "cloud.h"
#include "net.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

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
