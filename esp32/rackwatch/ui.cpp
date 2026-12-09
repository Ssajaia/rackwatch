#include "ui.h"
#include <Wire.h>
#include <Adafruit_SSD1306.h>

static const int GREEN_PIN = 16, YELLOW_PIN = 17, RED_PIN = 18, BUTTON_PIN = 13;
static const uint8_t OLED_ADDRESS = 0x3C;  // I2C on SDA 21 and SCL 22

static Adafruit_SSD1306 screen(128, 64, &Wire, -1);
static bool screenFound = false;

void uiBegin() {
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(YELLOW_PIN, OUTPUT);
  pinMode(RED_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);  // pressed = LOW
  screenFound = screen.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (!screenFound) Serial.println("OLED not found: check SDA 21, SCL 22, 3V3, GND");
}

void showScreen(float temp, float hum, const char* message, const String& address) {
  if (!screenFound) return;
  screen.clearDisplay();
  screen.setTextColor(SSD1306_WHITE);
  screen.setTextSize(1);
  screen.setCursor(0, 0);
  screen.print("RackWatch");

  screen.setTextSize(2);
  screen.setCursor(0, 12);
  if (isnan(temp)) screen.print("--.-C --%");
  else screen.printf("%.1fC %.0f%%", temp, hum);

  screen.setTextSize(strlen(message) <= 10 ? 2 : 1);  // long messages in small letters
  screen.setCursor(0, 34);
  screen.print(message);

  screen.setTextSize(1);
  screen.setCursor(0, 56);
  screen.print(address);
  screen.display();
}

void showLeds(const char* state) {
  bool critical = !strcmp(state, "critical"), warning = !strcmp(state, "warning");
  digitalWrite(GREEN_PIN, !critical && !warning);
  digitalWrite(YELLOW_PIN, warning);
  digitalWrite(RED_PIN, critical && (millis() / 500) % 2);  // blinks every 0.5 s
}

ButtonEvent readButton() {
  static bool stable = false, last = false, heldSent = false;
  static unsigned long changedAt = 0, pressedAt = 0;

  bool now = digitalRead(BUTTON_PIN) == LOW;
  if (now != last) {  // the contact bounces for a few ms: wait until it is steady
    last = now;
    changedAt = millis();
  }
  if (now != stable && millis() - changedAt >= 50) {
    stable = now;
    if (stable) {
      pressedAt = millis();
      heldSent = false;
    } else if (!heldSent) {
      return PRESSED;
    }
  }
  if (stable && !heldSent && millis() - pressedAt >= 2000) {
    heldSent = true;
    return HELD;
  }
  return NO_PRESS;
}
