#pragma once
#include <Arduino.h>

// Module "net": Wi-Fi and the board's web server (port 80) for the desktop app.
// The app asks GET /status every 2 s, sends POST /reset or POST /test_vent, and copies its accounts with POST /users.
// The cloud task calls these functions too, so the data inside is protected with a lock.

void netBegin(const char* wifiName, const char* wifiPassword, const char* boardPassword);  // once, in setup()
void netLoop();                                                                            // every loop()
bool netConnected();                                                                       // Wi-Fi is up
String netAddress();                                                                       // board IP for the apps

// What GET /status answers. NAN temp or hum (DHT read error) is sent as null. state: "normal", "warning" or "critical".
void setStatus(float temp, float hum, bool flame, bool leak, bool vent, bool power, const char* state);

// Adds an alert to the list in GET /status, e.g. addAlert("fire", "critical")
void addAlert(const char* type, const char* level);

// The JSON that GET /status answers. withAccounts adds "users" (the accounts list) for the server.
String statusJson(bool withAccounts = false);

// A command from an app, "reset" or "test_vent". Returns false for an unknown command.
bool netCommand(const char* command);

// True once after an app sends this command
bool takeCmd(const char* command);
