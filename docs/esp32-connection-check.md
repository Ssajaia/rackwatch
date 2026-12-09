# RackWatch — ESP32 connection check

Arduino IDE (USB) and the desktop app (Wi-Fi) · for the meeting on Dec 1, 2026 · Archil Nikoleishvili

Tomorrow we only check that the connection goes through. We wire nothing: we need only the ESP32 board, a USB cable and the laptop. There are two connections to check:

| Connection | Over | Program on the ESP32 | On the laptop |
| --- | --- | --- | --- |
| Laptop ↔ ESP32 | USB cable | `esp32/tests/test1_esp32` | Arduino IDE |
| Desktop app ↔ ESP32 | Wi-Fi (phone hotspot) | `esp32/tests/test9_app_connection` | Visual Studio: the desktop app |

Not tomorrow: sensors and wiring, the Android app, the server, and the full program `esp32/rackwatch` (without the sensors, its unconnected sensor pins can show a false FIRE or LEAK).

## 1. What you need

- The ESP32 board from the kit
- A USB cable that carries data. Many cables only charge.
- The laptop with Arduino IDE 2 and Visual Studio
- A phone for the Wi-Fi hotspot

No other parts.

## 2. Tonight, at home (needs internet)

The network in class may be slow, so download everything tonight.

1. **Arduino IDE 2** from arduino.cc. Then **File → Preferences → Additional boards manager URLs:** `https://espressif.github.io/arduino-esp32/package_esp32_index.json`, and **Tools → Board → Boards Manager:** install **esp32 by Espressif Systems**. It is a big download. Test 9 needs no extra libraries.
2. **USB drivers:** we don't know yet which USB chip the class board has, so install both: **CP210x** (Silicon Labs) and **CH340** (WCH). They don't disturb each other. Download them only from silabs.com and wch-ic.com.
3. **Compile both test programs** (no board needed): open `esp32/tests/test1_esp32/test1_esp32.ino`, choose **Tools → Board → esp32 → ESP32 Dev Module** and press **Verify** (✓). Do the same with `esp32/tests/test9_app_connection/test9_app_connection.ino`. "Done compiling" means Arduino IDE is ready.
4. **Desktop app:** open `desktop/RackWatch.csproj` in Visual Studio, choose **Windows Machine** and press ▶ once. The first build downloads its packages. Make an account with **Create account**: type any board address, e.g. `192.168.4.1` ("Board offline" is normal tonight). The account stays on the laptop, so tomorrow you only sign in.
5. **Phone hotspot:** set it to **2.4 GHz**. The ESP32 can't see 5 GHz networks.
   - Android: hotspot settings → Band → 2.4 GHz.
   - iPhone: Personal Hotspot → turn on **Maximize Compatibility**.

   Use a simple name and password without spaces or apostrophes, e.g. `rackwatch` and `rack12345`. An iPhone hotspot has the phone's name, like "Achi’s iPhone", and its curly ’ is hard to type: rename the phone in **Settings → General → About → Name**.
6. Write the hotspot name and password at the top of `test9_app_connection.ino` and save:

```cpp
const char* WIFI_NAME = "rackwatch";      // 2.4 GHz network, e.g. the phone hotspot
const char* WIFI_PASSWORD = "rack12345";
```

## 3. Check 1 — USB: the laptop sees the ESP32 (Arduino IDE)

1. Plug the ESP32 into the laptop with the USB cable. A small light on the board turns on.
2. Open **Device Manager** (Win + X). Under **Ports (COM & LPT)** a new port appears, e.g. "Silicon Labs CP210x USB to UART Bridge (COM3)" or "USB-SERIAL CH340 (COM5)". No new port? See section 7.
3. Arduino IDE: **Tools → Board → esp32 → ESP32 Dev Module**, then **Tools → Port →** that COM port.
4. Open `test1_esp32.ino` and press **Upload** (→). If it stays at `Connecting.....`, hold the **BOOT** button on the board until the upload starts. At the end it says `Hard resetting via RTS pin...`.
5. **Tools → Serial Monitor**, set it to **115200 baud**. You should see this, and the blue LED blinks:

```text
ESP32 works!
Chip: ESP32-D0WD-V3
Running for 1 s
Running for 2 s
```

Missed the first two lines? Press **EN** on the board: it restarts.

✔ Check 1 is done: the laptop and the ESP32 talk over USB.

## 4. Check 2 — Wi-Fi: the ESP32 joins the hotspot

1. Turn on the phone hotspot. Connect the **laptop to the same hotspot**, not to the class Wi-Fi.
2. Open `test9_app_connection.ino`, check `WIFI_NAME` and `WIFI_PASSWORD`, and press **Upload**.
3. In the Serial Monitor (115200) you should see:

```text
RackWatch test 9: connection with the desktop app
Wi-Fi networks the ESP32 can see (only 2.4 GHz ones):
  rackwatch  (signal -45 dBm)
Connecting to "rackwatch"...
Wi-Fi connected.
Board address for the desktop app: 192.168.43.20
```

4. Write down the board address; yours will be different. Missed it? Every 10 s the board prints `Waiting for the desktop app. Board address: ...`.

Your hotspot is not in the list? Then it is still 5 GHz, off, or too far away.

**Quick check without the app:** in the laptop's browser, open `http://192.168.43.20` (your address). The page says "RackWatch test board: the connection works." and the blue LED flashes once.

✔ Check 2 is done: the ESP32 and the laptop are on the same Wi-Fi.

## 5. Check 3 — the desktop app talks to the ESP32 (Visual Studio)

1. Visual Studio: open `desktop/RackWatch.csproj`, choose **Windows Machine** and press ▶.
2. Type your username, password and the board address (e.g. `192.168.43.20`), then **Sign in**.
3. Within a few seconds the label at the top turns green: **Normal**. The tiles show **24.0 °C** and **45 %**. These are fixed test values: there are no sensors yet.
4. The Serial Monitor shows `Desktop app asked for the status (1)`, `(2)`, … every 2 s, and the blue LED flashes each time. The Serial Monitor can stay open: the app uses Wi-Fi, not the USB port.
5. Press **Test ventilation (3 s)**: the blue LED stays on for 3 s, the **Ventilation** tile shows **On**, and the Serial Monitor shows `Command from the desktop app: test_vent`.
6. Press **Restore power**: the Serial Monitor shows `Command from the desktop app: reset`.
7. Right after the first status, and then every minute: `Desktop app copied its accounts to the board`. Later, this is how the accounts reach the phone app.
8. Unplug the ESP32: after about 10 s the label turns gray, **Board offline**. Plug it back in: within about 15 s it is green again.

✔ Check 3 is done: the connection goes through in both directions. Data goes from the board to the app, and commands go from the app to the board.

| The desktop app shows | Meaning |
| --- | --- |
| Gray **Board offline** | No answer from the board for 10 s |
| Green **Normal** | Connected: the board answers every 2 s |

## 6. Plan B: the board makes its own Wi-Fi

Use this if the ESP32 can't join the hotspot (check 2 never says `Wi-Fi connected`).

1. In `test9_app_connection.ino` set `const bool OWN_WIFI = true;` and upload.
2. Connect the laptop to the Wi-Fi **RackWatch-test**, password **12345678**. It has no internet; that's fine.
3. In the desktop app, the board address is **192.168.4.1**. Then do check 3.

This still proves that the board and the app work. The hotspot can be fixed later: the full program needs a normal Wi-Fi. Set `OWN_WIFI` back to `false` afterwards.

## 7. If something doesn't work

| Problem | What to do |
| --- | --- |
| No new COM port in Device Manager | Another USB cable (many only charge), another USB port directly on the laptop (not a hub), the CP210x or CH340 driver |
| "Unknown device" with a yellow mark under **Other devices** | The driver is missing: install CP210x or CH340 |
| Upload stays at `Connecting.....` | Hold **BOOT** until the upload starts; check **Tools → Port** |
| Upload stops halfway with an error | **Tools → Upload Speed → 115200**, then upload again |
| Strange symbols in the Serial Monitor | Set the speed to 115200 baud |
| No blue LED | Some boards have no LED on GPIO 2. The Serial Monitor lines are enough |
| `Still not connected` | Hotspot not in the list: make it 2.4 GHz. In the list: check `WIFI_NAME` and `WIFI_PASSWORD` letter by letter, capitals too. iPhone: keep the Personal Hotspot screen open while the board connects. Or use plan B |
| The browser page doesn't open | The laptop is on another network (class Wi-Fi or cable): connect it to the hotspot. Check the address |
| The page opens, but the app shows **Board offline** | Sign out and type the address again. The LED flashes on every request, so no flashing means the app isn't reaching the board |
| `Request refused: wrong or missing board password` | `BOARD_PASSWORD` in test 9 must be `rackpass`, the same as in `desktop/Board.cs` |
| The hotspot was off for a moment | Press **EN** on the board |

## 8. What goes over the connection

Test 9 answers the same requests as the full program, with the same password (user `rackwatch`, password `rackpass`). That's why the desktop app needs no changes.

| Request | Sent by | What test 9 does |
| --- | --- | --- |
| `GET /status` | The app, every 2 s | Answers fixed values: `{"temp":24.0,"hum":45,"flame":false,"leak":false,"vent":false,"power":true,"state":"normal","alerts":[]}` |
| `POST /test_vent` | Button **Test ventilation (3 s)** | Blue LED on and `"vent":true` for 3 s |
| `POST /reset` | Button **Restore power** | Prints the command |
| `POST /users` | The app, every minute and after a new account | Answers ok (the full program keeps the accounts) |
| `GET /` | Your browser | A page that says the connection works; no password needed |

Next time: the part tests 2–8 in `docs/esp32-meeting-guide.md`, then the full program `esp32/rackwatch`.
