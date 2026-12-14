#pragma once
#include <Arduino.h>

// Module "sensors": DHT22 (temperature and humidity), flame sensor and water sensor.

struct Readings {
  float temp;  // °C, NAN when the DHT doesn't answer
  float hum;   // %, NAN when the DHT doesn't answer
  bool fault;  // DHT error
  bool flame;
  bool leak;
  int water;   // raw water sensor value 0-4095, printed to find the right WET_LEVEL
};

void sensorsBegin();
Readings readSensors();  // call at most every 2 s: the DHT22 can't measure faster
