// RackWatch board: reads the sensors every 2 s, applies the safety rules, switches the relays,
// shows everything on the screen and the LEDs, answers the desktop app over Wi-Fi
// and sends the data to the RackWatch server for the phone app.
#include "net.h"
#include "cloud.h"
#include "sensors.h"
#include "safety.h"
#include "actuators.h"
#include "ui.h"

const char* WIFI_NAME = "your-wifi";      // 2.4 GHz network, e.g. the phone hotspot
const char* WIFI_PASSWORD = "your-password";
const char* BOARD_PASSWORD = "rackpass";  // the desktop app signs in with this password
const char* SERVER_URL = "";              // the server on Render for the phone app, e.g. "https://rackwatch-ab12.onrender.com"; "" = off
const char* BOARD_KEY = "board-key";      // the same as BOARD_KEY on the server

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
