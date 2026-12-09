// Test 6: 2-channel relay module. IN1 -> GPIO 26 (ventilation), IN2 -> GPIO 25 (server power)
const int VENT_PIN = 26, POWER_PIN = 25;
const int ON = LOW, OFF = HIGH;  // most relay modules switch on with LOW

void setup() {
  Serial.begin(115200);
  pinMode(VENT_PIN, OUTPUT);
  pinMode(POWER_PIN, OUTPUT);
  digitalWrite(VENT_PIN, OFF);
  digitalWrite(POWER_PIN, OFF);
}

void loop() {
  Serial.println("Relay 1 (ventilation) ON");
  digitalWrite(VENT_PIN, ON);
  delay(1000);
  digitalWrite(VENT_PIN, OFF);

  Serial.println("Relay 2 (server power) ON");
  digitalWrite(POWER_PIN, ON);
  delay(1000);
  digitalWrite(POWER_PIN, OFF);

  Serial.println("Both OFF");
  delay(2000);
}
