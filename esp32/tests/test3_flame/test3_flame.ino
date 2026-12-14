const int FLAME_PIN = 35;

void setup() {
  Serial.begin(115200);
  pinMode(FLAME_PIN, INPUT);
}

void loop() {
  if (digitalRead(FLAME_PIN) == LOW) Serial.println("FLAME!");
  else Serial.println("no flame");
  delay(500);
}
