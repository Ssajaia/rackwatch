// Test 1: is the ESP32 connected? Prints a line every second and blinks the blue LED.
const int LED_PIN = 2;  // blue LED on most ESP32 boards

void setup() {
  Serial.begin(115200);  // the Serial Monitor must use 115200 too
  pinMode(LED_PIN, OUTPUT);
  Serial.println("ESP32 works!");
  Serial.println("Chip: " + String(ESP.getChipModel()));
}

void loop() {
  digitalWrite(LED_PIN, HIGH);  // LED on
  delay(500);
  digitalWrite(LED_PIN, LOW);   // LED off
  delay(500);
  Serial.println("Running for " + String(millis() / 1000) + " s");
}
