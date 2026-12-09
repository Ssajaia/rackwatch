// Test 3: flame sensor. DO pin -> GPIO 35
const int FLAME_PIN = 35;

void setup() {
  Serial.begin(115200);
  pinMode(FLAME_PIN, INPUT);  // GPIO 35 can only be an input
}

void loop() {
  if (digitalRead(FLAME_PIN) == LOW) Serial.println("FLAME!");  // the module sends LOW when it sees fire
  else Serial.println("no flame");
  delay(500);
}
