#include <iostream>
#include <string>

struct SensorInput
{
    double temp;
    double hum;
    bool flame;
    bool leak;
};

SensorInput readings[] = {
    {24.6, 45, false, false},
    {28.2, 45, false, false},
    {31.4, 45, false, false},
    {24.6, 45, true, false}
};

int readingIndex = 0;
bool powerCut = false;
bool ventilation = false;

void setup()
{
    readingIndex = 0;
    powerCut = false;
    ventilation = false;
}

void loop()
{
    if (readingIndex >= 4)
        return;

    SensorInput input = readings[readingIndex++];
    if (input.flame || input.leak)
        powerCut = true;

    if (input.temp > 27)
        ventilation = true;
    else if (input.temp < 26)
        ventilation = false;

    bool critical = powerCut || input.temp > 30;
    bool warning = !critical && (input.temp > 27 || input.hum < 30 || input.hum > 60);
    std::string state = critical ? "critical" : warning ? "warning" : "normal";

    std::cout << "{\"temp\":" << input.temp
              << ",\"hum\":" << input.hum
              << ",\"flame\":" << (input.flame ? "true" : "false")
              << ",\"leak\":" << (input.leak ? "true" : "false")
              << ",\"vent\":" << (ventilation ? "true" : "false")
              << ",\"power\":" << (powerCut ? "false" : "true")
              << ",\"state\":\"" << state << "\"}"
              << std::endl;
}

int main()
{
    setup();
    while (readingIndex < 4)
        loop();
    return 0;
}
