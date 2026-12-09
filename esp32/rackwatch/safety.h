#pragma once
#include "sensors.h"

// Module "safety": the rules from section 5 of the document. It decides the state, the relays and the alerts.
// The simulator's Board class has exactly the same rules.

void safetyUpdate(const Readings& r);  // every 2 s, after reading the sensors
void emergencyStop();                  // button held for 2 s: power off until reset
void restorePower();                   // short press or the apps' "reset"; refused while there is fire or a leak
void testVentilation();                // the apps' "test_vent": ventilation on for 3 s

bool powerOn();
bool ventOn();
const char* state();    // "normal", "warning" or "critical"
const char* message();  // for the screen, e.g. "NORMAL", "FIRE!", "SENSOR ERROR"
