#include "sensors.h"
#include <DHT.h>

static const int DHT_PIN = 4;           // DHT22 DATA
static const int FLAME_PIN = 35;        // flame sensor DO
static const int WATER_PIN = 32;        // water sensor AO (analog)
static const uint8_t DHT_TYPE = DHT22;  // DHT11 if the kit has a DHT11
static const int WET_LEVEL = 1500;      // water value above this counts as a leak; check it with a wet cloth

static DHT dht(DHT_PIN, DHT_TYPE);

void sensorsBegin() {
  dht.begin();
  pinMode(FLAME_PIN, INPUT);  // GPIO 35 is input-only; the module drives the line itself
}

Readings readSensors() {
  Readings r;
  r.temp = dht.readTemperature();
  r.hum = dht.readHumidity();
  r.fault = isnan(r.temp) || isnan(r.hum);
  if (r.fault) {  // one value missing: both count as missing
    r.temp = NAN;
    r.hum = NAN;
  }
  r.flame = digitalRead(FLAME_PIN) == LOW;  // the module pulls DO low when it sees a flame
  r.water = analogRead(WATER_PIN);          // ADC1 pin: works while Wi-Fi is on
  r.leak = r.water > WET_LEVEL;
  return r;
}
