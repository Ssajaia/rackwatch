#include "ui.h"
#include <Wire.h>
#include <Adafruit_SSD1306.h>

static const int GREEN_PIN = 16;
static const int YELLOW_PIN = 17;
static const int RED_PIN = 18;
static const int BUTTON_PIN = 13;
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

  // Line 1: the title, small
  screen.setTextSize(1);
  screen.setCursor(0, 0);
  screen.print("RackWatch");

  // Line 2: temperature and humidity, big
  screen.setTextSize(2);
  screen.setCursor(0, 12);
  if (isnan(temp)) {
    screen.print("--.-C --%");
  } else {
    screen.printf("%.1fC %.0f%%", temp, hum);
  }

  // Line 3: the message, big; small when it is longer than 10 letters
  int size = 2;
  if (strlen(message) > 10) size = 1;
  screen.setTextSize(size);
  screen.setCursor(0, 34);
  screen.print(message);

  // Line 4: the board's address for the apps, small
  screen.setTextSize(1);
  screen.setCursor(0, 56);
  screen.print(address);
  screen.display();
}

void showLeds(const char* state) {
  bool critical = strcmp(state, "critical") == 0;
  bool warning = strcmp(state, "warning") == 0;
  bool blink = (millis() / 500) % 2 == 1;  // on for 0.5 s, off for 0.5 s
  digitalWrite(GREEN_PIN, !critical && !warning);
  digitalWrite(YELLOW_PIN, warning);
  digitalWrite(RED_PIN, critical && blink);
}

ButtonEvent readButton() {
  // "static": these keep their values between the calls
  static bool stable = false;          // the button after the bouncing (true = pressed)
  static bool lastRaw = false;         // the button at the last call, maybe still bouncing
  static bool heldSent = false;        // HELD was already reported for this press
  static unsigned long changedAt = 0;  // when lastRaw changed
  static unsigned long pressedAt = 0;  // when the steady press started

  bool now = digitalRead(BUTTON_PIN) == LOW;
  if (now != lastRaw) {  // the contact bounces for a few ms: wait until it is steady
    lastRaw = now;
    changedAt = millis();
  }
  if (now != stable && millis() - changedAt >= 50) {
    stable = now;
    if (stable) {
      pressedAt = millis();
      heldSent = false;
    } else if (!heldSent) {
      return PRESSED;  // released before 2 s
    }
  }
  if (stable && !heldSent && millis() - pressedAt >= 2000) {
    heldSent = true;
    return HELD;
  }
  return NO_PRESS;
}
