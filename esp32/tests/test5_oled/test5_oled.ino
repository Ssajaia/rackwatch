#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 screen(128, 64, &Wire, -1); 

void setup() {
  Serial.begin(115200);
  if (!screen.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found: check the 4 wires, or try address 0x3D");
    while (true) delay(1000);
  }
  Serial.println("OLED OK");
}

void loop() {
  screen.clearDisplay();
  screen.setTextColor(SSD1306_WHITE);
  screen.setTextSize(2);
  screen.setCursor(0, 0);
  screen.println("RackWatch");
  screen.setTextSize(1);
  screen.println();
  screen.println("Screen works!");
  screen.println("Time: " + String(millis() / 1000) + " s");
  screen.display();
  delay(1000);
}
