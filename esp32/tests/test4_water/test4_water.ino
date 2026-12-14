const int WATER_PIN = 32;
const int WET_LEVEL = 1500;

void setup() {
  Serial.begin(115200);
}

void loop() {
  int value = analogRead(WATER_PIN);
  if (value > WET_LEVEL) Serial.println("water value " + String(value) + " -> WET");
  else Serial.println("water value " + String(value) + " -> dry");
  delay(500);
}
