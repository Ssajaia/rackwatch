// Test 2: DHT22 temperature and humidity. DATA pin -> GPIO 4
#include <DHT.h>  // library "DHT sensor library" by Adafruit

DHT dht(4, DHT22);  // pin 4, sensor type DHT22 (write DHT11 if you have a DHT11)

void setup() {
  Serial.begin(115200);
  dht.begin();
}

void loop() {
  delay(2000);  // the DHT22 can measure only every 2 s
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  if (isnan(temp) || isnan(hum)) {  // nan = no answer from the sensor
    Serial.println("DHT22 not answering: check the wires");
    return;
  }
  Serial.println("Temperature: " + String(temp, 1) + " C   Humidity: " + String(hum, 0) + " %");
}
