#pragma once
#include <Arduino.h>

// Module "cloud": sends the status to the RackWatch server every 2 s, so the phone app works from anywhere.
// The server answers with the buttons pressed in the phone app. It runs in its own task on the other CPU core,
// so a slow internet connection never delays the safety rules in loop().

void cloudBegin(const char* serverUrl, const char* boardKey);  // once, in setup(), after netBegin(); "" = off
bool cloudConnected();                                         // the last upload worked
