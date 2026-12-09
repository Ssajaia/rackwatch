// Test 7: three LEDs. Green -> GPIO 16, yellow -> GPIO 17, red -> GPIO 18 (each through a 220 ohm resistor)
const int GREEN = 16, YELLOW = 17, RED = 18;

void light(int pin, String name) {  // one LED on for 1 s
  Serial.println(name);
  digitalWrite(pin, HIGH);
  delay(1000);
  digitalWrite(pin, LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(GREEN, OUTPUT);
  pinMode(YELLOW, OUTPUT);
  pinMode(RED, OUTPUT);
}

void loop() {
  light(GREEN, "green");
  light(YELLOW, "yellow");
  light(RED, "red");
}
