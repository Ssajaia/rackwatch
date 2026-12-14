const int LED_PIN = 2;

void setup() {
  Serial.begin(115200);  // the Serial Monitor must use 115200 too
  pinMode(LED_PIN, OUTPUT);
  Serial.println("ESP32 works!");
  Serial.println("Chip: " + String(ESP.getChipModel()));
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  delay(500);
  digitalWrite(LED_PIN, LOW);
  delay(500);
  Serial.println("Running for " + String(millis() / 1000) + " s");
}
