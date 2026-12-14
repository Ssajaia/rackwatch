const int GREEN = 16, YELLOW = 17, RED = 18;

void light(int pin, String name) { 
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
