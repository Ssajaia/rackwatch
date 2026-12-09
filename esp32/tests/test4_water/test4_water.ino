// Test 4: water sensor. S pin -> GPIO 32
const int WATER_PIN = 32;
const int WET_LEVEL = 1500;  // above this = water. Change it after the test

void setup() {
  Serial.begin(115200);
}

void loop() {
  int value = analogRead(WATER_PIN);  // 0 = dry ... 4095 = very wet
  if (value > WET_LEVEL) Serial.println("water value " + String(value) + " -> WET");
  else Serial.println("water value " + String(value) + " -> dry");
  delay(500);
}
