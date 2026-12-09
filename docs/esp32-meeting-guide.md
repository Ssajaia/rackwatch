# RackWatch — ESP32 meeting: connection check and sensor tests

Nov 29, 2026 · Archil Nikoleishvili

## Parts we need

We need **3 sensors**: the DHT22 (temperature and humidity), a flame sensor and a water sensor. The other parts show things (screen, LEDs), switch things (relays) or take input (button).

| Part | Edison code | What it is for |
| --- | --- | --- |
| ESP32 board, 38 pins | 3471 | The brain: reads sensors, runs the rules, Wi-Fi |
| DHT22 | 2850 | Temperature and humidity |
| Flame sensor module | 7362 | Fire |
| Water sensor (Funduino) | 4510 | Water leak |
| 2-channel 5 V relay module | 83347 | Switch 1: ventilation. Switch 2: server power |
| OLED screen 128×64, I2C | 551 | Shows the values and the board address |
| LEDs: green, yellow, red | 470, 495, 493 | Normal, warning, critical |
| Resistor kit | 143666 | 220 Ω for each LED; 10 kΩ for a bare DHT22 |
| Button 12×12 mm | 16051 | Restore power; hold 2 s for emergency stop |
| Breadboard BB830 | 440 | Holds the parts |
| Jumper wires, male–male and male–female | 3588, 1852 | Connections |
| USB cable that carries data | — | Laptop to ESP32 (many cables only charge) |

All together it was about 87 ₾ when we checked the shop.

Test the parts in order, one at a time: first the ESP32 alone (step 1), then one part per test. Each test is a small program in `esp32/tests/` in our repo.

## Step 1 — check the ESP32 is connected

The ESP32 is connected when you can upload a program and see its text in the Serial Monitor.

**Once per laptop: set up Arduino IDE**

1. Install Arduino IDE 2 from arduino.cc.
2. **File → Preferences → Additional boards manager URLs:** `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. **Tools → Board → Boards Manager:** search `esp32` and install **esp32 by Espressif Systems**.
4. **Sketch → Include Library → Manage Libraries:** install **DHT sensor library** (Adafruit) and **Adafruit SSD1306**. When it asks about extra libraries, click **Install all**. These two are for tests 2 and 5.

**The check**

1. Plug the ESP32 into the laptop with the USB cable.
2. **Tools → Board → esp32 → ESP32 Dev Module.**
3. **Tools → Port →** the new COM port.
4. Open `test1_esp32.ino`, or paste this code into a new sketch, and press **Upload** (→).
5. **Tools → Serial Monitor**, and set it to **115200 baud**.

```cpp
// Test 1: is the ESP32 connected? Prints a line every second and blinks the blue LED.
const int LED_PIN = 2;  // blue LED on most ESP32 boards

void setup() {
  Serial.begin(115200);  // the Serial Monitor must use 115200 too
  pinMode(LED_PIN, OUTPUT);
  Serial.println("ESP32 works!");
  Serial.println("Chip: " + String(ESP.getChipModel()));
}

void loop() {
  digitalWrite(LED_PIN, HIGH);  // LED on
  delay(500);
  digitalWrite(LED_PIN, LOW);   // LED off
  delay(500);
  Serial.println("Running for " + String(millis() / 1000) + " s");
}
```

**You should see** this, and the blue LED blinks. Your chip name can be a bit different.

```text
ESP32 works!
Chip: ESP32-D0WD-V3
Running for 1 s
Running for 2 s
```

Missed the first two lines? Press the **EN** button on the board to restart it.

| Problem | Fix |
| --- | --- |
| No new COM port | Try another USB cable. Then install the driver for the small chip next to the USB connector: CP210x or CH340. |
| Upload stays at `Connecting.....` | Hold the **BOOT** button until the upload starts. |
| Strange symbols in the Serial Monitor | Set the speed to 115200. |
| No blue LED | Some boards have no LED on GPIO 2. The text in the Serial Monitor is enough. |

## Wiring — all pins in one table

These are the same pins the full RackWatch program uses, so nothing changes after the tests.

- Unplug the USB before you change wires.
- Sensors and the screen use **3V3**. Only the relay module uses **VIN** (5 V).
- Connect all GND wires together.
- The 38-pin ESP32 is wide. If it covers the breadboard holes, use male–female wires straight from its pins.

| Part | Part pin → ESP32 pin |
| --- | --- |
| DHT22 | VCC → 3V3, DATA → **GPIO 4**, GND → GND. Bare 4-pin sensor: add 10 kΩ between DATA and 3V3 |
| Flame sensor | VCC → 3V3, DO → **GPIO 35**, GND → GND |
| Water sensor | + → 3V3, S → **GPIO 32**, − → GND |
| OLED screen | VCC → 3V3, SDA → **GPIO 21**, SCL → **GPIO 22**, GND → GND |
| Relay module | VCC → VIN, IN1 → **GPIO 26** (ventilation), IN2 → **GPIO 25** (server power), GND → GND |
| LEDs | **GPIO 16** (green), **17** (yellow), **18** (red) → 220 Ω → long leg; short leg → GND |
| Button | One leg → **GPIO 13**, the leg at the opposite corner → GND |

Never connect 220 V to the relays. In the demo they only switch their own small light.

## Test 2 — DHT22 (temperature and humidity)

**Wiring:** VCC → 3V3, DATA → GPIO 4, GND → GND. A bare 4-pin sensor also needs 10 kΩ between DATA and 3V3.

```cpp
// Test 2: DHT22 temperature and humidity. DATA pin -> GPIO 4
#include <DHT.h>  // library "DHT sensor library" by Adafruit

DHT dht(4, DHT22);  // pin 4, sensor type DHT22 (write DHT11 if you have a DHT11)

void setup() {
  Serial.begin(115200);
  dht.begin();
}

void loop() {
  delay(2000);  // the DHT22 can measure only every 2 s
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();
  if (isnan(temp) || isnan(hum)) {  // nan = no answer from the sensor
    Serial.println("DHT22 not answering: check the wires");
    return;
  }
  Serial.println("Temperature: " + String(temp, 1) + " C   Humidity: " + String(hum, 0) + " %");
}
```

**You should see** a line every 2 s, like `Temperature: 24.6 C   Humidity: 45 %`. Breathe on the sensor: the humidity goes up.

**If it says "DHT22 not answering":** check the three wires and the 10 kΩ resistor. A blue sensor is a DHT11, not a DHT22: write `DHT11` in the code.

## Test 3 — flame sensor

**Wiring:** VCC → 3V3, DO → GPIO 35, GND → GND.

```cpp
// Test 3: flame sensor. DO pin -> GPIO 35
const int FLAME_PIN = 35;

void setup() {
  Serial.begin(115200);
  pinMode(FLAME_PIN, INPUT);  // GPIO 35 can only be an input
}

void loop() {
  if (digitalRead(FLAME_PIN) == LOW) Serial.println("FLAME!");  // the module sends LOW when it sees fire
  else Serial.println("no flame");
  delay(500);
}
```

**You should see** `no flame` every half second. Point a TV remote at the sensor and press a button: it shows `FLAME!` and the light on the module turns on. A lighter 30–50 cm away works too, but only with the teacher present.

**If it always says FLAME! (or never):** turn the small screw on the module until its light is off normally and on with the remote.

## Test 4 — water sensor

**Wiring:** + → 3V3, S → GPIO 32, − → GND.

```cpp
// Test 4: water sensor. S pin -> GPIO 32
const int WATER_PIN = 32;
const int WET_LEVEL = 1500;  // above this = water. Change it after the test

void setup() {
  Serial.begin(115200);
}

void loop() {
  int value = analogRead(WATER_PIN);  // 0 = dry ... 4095 = very wet
  if (value > WET_LEVEL) Serial.println("water value " + String(value) + " -> WET");
  else Serial.println("water value " + String(value) + " -> dry");
  delay(500);
}
```

**You should see** a small number when the sensor is dry. Touch its lines with a wet cloth: the number goes up and it says `WET`.

**Write down two numbers:** dry and wet. Put `WET_LEVEL` between them, here and in `sensors.cpp` of the full program. Only the striped part of the sensor may get wet.

## Test 5 — OLED screen

**Wiring:** VCC → 3V3, SDA → GPIO 21, SCL → GPIO 22, GND → GND. Screens put their pins in different orders, so read the labels.

```cpp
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
```

**You should see** "RackWatch" in big letters, "Screen works!" and the seconds counting up. The Serial Monitor says `OLED OK`.

**If it says "OLED not found":** check the 4 wires. Some screens use the address 0x3D: change `0x3C` to `0x3D`.

## Test 6 — relays

**Wiring:** VCC → VIN, IN1 → GPIO 26, IN2 → GPIO 25, GND → GND.

```cpp
// Test 6: 2-channel relay module. IN1 -> GPIO 26 (ventilation), IN2 -> GPIO 25 (server power)
const int VENT_PIN = 26, POWER_PIN = 25;
const int ON = LOW, OFF = HIGH;  // most relay modules switch on with LOW

void setup() {
  Serial.begin(115200);
  pinMode(VENT_PIN, OUTPUT);
  pinMode(POWER_PIN, OUTPUT);
  digitalWrite(VENT_PIN, OFF);
  digitalWrite(POWER_PIN, OFF);
}

void loop() {
  Serial.println("Relay 1 (ventilation) ON");
  digitalWrite(VENT_PIN, ON);
  delay(1000);
  digitalWrite(VENT_PIN, OFF);

  Serial.println("Relay 2 (server power) ON");
  digitalWrite(POWER_PIN, ON);
  delay(1000);
  digitalWrite(POWER_PIN, OFF);

  Serial.println("Both OFF");
  delay(2000);
}
```

**You should hear** a click and see the relay's small light: relay 1 for 1 s, then relay 2 for 1 s, then 2 s with both off.

**If a relay is on while the text says OFF:** your module switches on with HIGH. Swap them in the code: `ON = HIGH, OFF = LOW`. In the full program, set `RELAY_ON` to `HIGH` in `actuators.cpp`.

## Test 7 — LEDs

**Wiring:** GPIO 16 → 220 Ω → long leg of the green LED. The same for GPIO 17 (yellow) and GPIO 18 (red). All short legs → GND.

```cpp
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
```

**You should see** green, yellow and red light up one after another, 1 s each. The Serial Monitor shows the color names.

**If one LED stays dark:** it is the wrong way round (the long leg goes to the resistor), or the resistor is in the wrong breadboard row.

## Test 8 — button

**Wiring:** one leg → GPIO 13, the leg at the opposite corner → GND. Opposite corners always work.

```cpp
// Test 8: button. One leg -> GPIO 13, the other leg -> GND
const int BUTTON_PIN = 13;

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);  // built-in resistor: not pressed = HIGH, pressed = LOW
}

void loop() {
  if (digitalRead(BUTTON_PIN) == LOW) Serial.println("pressed");
  else Serial.println("not pressed");
  delay(300);
}
```

**You should see** `not pressed`, and `pressed` while you hold the button down.

**If it always says pressed:** those two legs are always joined inside the button. Turn the button 90°.

All 8 tests work? Then everything is wired the way the full program expects. Upload `esp32/rackwatch/rackwatch.ino` next.
