#include "actuators.h"
#include <Arduino.h>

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
