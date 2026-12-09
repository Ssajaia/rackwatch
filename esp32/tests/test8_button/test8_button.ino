// Test 8: button. One leg -> GPIO 13, the other leg -> GND
const int BUTTON_PIN = 13;

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);  // built-in resistor: not pressed = HIGH, pressed = LOW
}

void loop() {
  if (digitalRead(BUTTON_PIN) == LOW) Serial.println("pressed");
  else Serial.println("not pressed");
  delay(300);
}
