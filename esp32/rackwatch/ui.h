#pragma once
#include <Arduino.h>

// Module "ui": the OLED screen, the 3 LEDs and the emergency button.

enum ButtonEvent { NO_PRESS, PRESSED, HELD };

void uiBegin();

// Temperature, humidity, the message (e.g. "NORMAL", "FIRE!") and the board address the apps need
void showScreen(float temp, float hum, const char* message, const String& address);

// Green = normal, yellow = warning, red = critical (blinks). Call it every loop().
void showLeds(const char* state);

// PRESSED: short press (released before 2 s). HELD: held for 2 s, reported once while still held.
ButtonEvent readButton();
