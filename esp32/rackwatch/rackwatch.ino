// RackWatch board: reads the sensors every 2 s, applies the safety rules, switches the relays,
// shows everything on the screen and the LEDs, answers the desktop app over Wi-Fi
// and sends the data to the RackWatch server for the phone app.
#include "net.h"
#include "cloud.h"
#include "sensors.h"
#include "safety.h"
#include "actuators.h"
#include "ui.h"

const char* WIFI_NAME = "your-wifi";      // 2.4 GHz network
const char* WIFI_PASSWORD = "your-password";
const char* BOARD_PASSWORD = "rackpass";  // the desktop app signs in with this password
const char* SERVER_URL = "";              // the server on Render for the phone app
const char* BOARD_KEY = "board-key";      // the same as BOARD_KEY on the server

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
