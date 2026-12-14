#include <DHT.h>

DHT dht(4, DHT22);

void setup() {
  Serial.begin(115200);
  dht.begin();
}

void loop() {
  delay(2000); 
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  if (isnan(temp) || isnan(hum)) {
    Serial.println("DHT22 not answering: check the wires");
    return;
  }
  Serial.println("Temperature: " + String(temp, 1) + " C   Humidity: " + String(hum, 0) + " %");
}
