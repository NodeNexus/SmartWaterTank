# Smart water tank

Check the tank and start the pump from your phone. The pump always stops by itself.

**[Try it in your browser](https://nodenexus.github.io/SmartWaterTank/)**

[![Smart water tank, shown in its browser demo](https://nodenexus.github.io/SmartWaterTank/preview.png)](https://nodenexus.github.io/SmartWaterTank/)

## What it does

- Shows the water level, measured five times and taking the middle value.
- Starts and stops the pump from the page.
- Stops the pump at 95% full, when the sensor stops answering, or after ten minutes.
- Tells you which of those reasons stopped it.

## Parts

- ESP32 dev board
- HC-SR04 ultrasonic sensor
- 1 kΩ and 2 kΩ resistor
- Relay board and pump

## Wiring

| Part | Pin | Board | Note |
|---|---|---|---|
| HC-SR04 | TRIG | GPIO5 |  |
| HC-SR04 | ECHO | GPIO18 | through a 1 kΩ / 2 kΩ divider, the sensor answers at 5 V |
| Pump relay | IN | GPIO19 |  |

HC-SR04 and relay to 5 V, all grounds together.

## Build it

1. Measure from the sensor down to the water when the tank is empty and when it is full, and put both numbers in `EMPTY_CM` and `FULL_CM`.
2. Open `SmartWaterTank.ino` in the Arduino IDE and change `AP_PASSWORD` near the top (8 characters or more).
3. Choose the board **ESP32 Dev Module** and upload.
4. Join the Wi-Fi network `WaterTank-ESP32` with your phone and open <http://192.168.4.1>.

Libraries, from the Arduino Library Manager: ESP Async WebServer 3.12.1, Async TCP 3.6.1, ArduinoJson 7.4.3.

## Settings

At the top of `SmartWaterTank.ino`:

| Setting | Default | What it does |
|---|---|---|
| `EMPTY_CM`, `FULL_CM` | 50, 5 | Sensor to water, empty and full. |
| `STOP_PCT` | 95 | The pump stops at this level. |
| `MAX_RUN_MS` | 10 min | Guards against a dry well or a burst pipe. |

## Tested

The sketch compiles for the **ESP32 Dev Module** (esp32:esp32 4.0.0), and GitHub compiles it again on every push. The code was rewritten in December 2026 and has not run on a real board since. Check the wiring and try it without a load first.

## Good to know

- The pump is started by hand. For automatic filling see [Water-Tank-Level-Indicator](https://github.com/NodeNexus/Water-Tank-Level-Indicator).
- The relay output is active high.

## Licence

[MIT](LICENSE)
