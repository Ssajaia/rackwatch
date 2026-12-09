// Test 5: OLED screen 128x64 (I2C). SDA -> GPIO 21, SCL -> GPIO 22
#include <Adafruit_SSD1306.h>  // library "Adafruit SSD1306" (it also installs Adafruit GFX)

Adafruit_SSD1306 screen(128, 64, &Wire, -1);  // width, height, I2C bus, no reset pin

void setup() {
  Serial.begin(115200);
  if (!screen.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {  // 0x3C = the screen's address
    Serial.println("OLED not found: check the 4 wires, or try address 0x3D");
    while (true) delay(1000);  // stop here
  }
  Serial.println("OLED OK");
}

void loop() {
  screen.clearDisplay();
  screen.setTextColor(SSD1306_WHITE);
  screen.setTextSize(2);  // big letters
  screen.setCursor(0, 0);
  screen.println("RackWatch");
  screen.setTextSize(1);  // small letters
  screen.println();
  screen.println("Screen works!");
  screen.println("Time: " + String(millis() / 1000) + " s");
  screen.display();  // nothing appears until display()
  delay(1000);
}
