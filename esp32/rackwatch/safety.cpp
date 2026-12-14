#include "safety.h"
#include "net.h"

enum Level { NONE, WARNING, CRITICAL };
static const char* LEVEL_NAMES[] = {"none", "warning", "critical"};  // the alert levels in the apps
static const char* STATES[] = {"normal", "warning", "critical"};     // state() for each Level
static const char* MESSAGES[] = {"NORMAL", "WARNING", "CRITICAL"};   // message() for each Level

// Alert types and their names in the apps
enum AlertType { FIRE, LEAK, HEAT, HUMIDITY, SENSOR_FAULT, ALERT_TYPES };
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
