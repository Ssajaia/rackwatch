#pragma once

// Module "actuators": the 2-channel relay module. Relay 1 = ventilation, relay 2 = server power.

void actuatorsBegin();  // first thing in setup(): both relays off
void setRelays(bool vent, bool power);
