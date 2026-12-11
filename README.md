# ESP32 IR Remote for Fujitsu AC

A DIY infrared remote controller built using an ESP32, SSD1306 OLED display, and five physical push buttons.

It sends Fujitsu AC commands using the `ARRAH2E` protocol through the [IRremoteESP8266](https://github.com/crankyoldgit/IRremoteESP8266) library.

![Circuit diagram](circuit-pictorial.svg)

> **Interactive circuit:** Open [index.html](index.html) to explore the clickable schematic. The schematic is embedded directly in that HTML file; it does not depend on a separate `circuit.svg` file.

## Reference design

![Original reference diagram](Remote.jpg)

## Features

- AC power ON/OFF
- Temperature control (18°C–30°C)
- Five fan speeds: Auto, Quiet, Low, Medium, High
- Four swing modes: Off, Vertical, Horizontal, Both
- OLED status display
- Five-button physical interface
- Button press debouncing
- Temperature transmission delayed by 600ms after the final adjustment

## Hardware

| Component | Quantity |
|---|---:|
| ESP32 DevKit V1 | 1 |
| 0.96-inch SSD1306 OLED | 1 |
| 940nm 2-pin IR LED | 1 |
| NPN transistor (2N2222) | 1 |
| Push buttons | 5 |
| 1kΩ base resistor | 1 |
| IR LED current-limiting resistor | 1 |
| Jumper wires | As required |

## Pin configuration

### Control buttons

Each button connects between its assigned GPIO and GND. The firmware uses `INPUT_PULLUP`.

| Function | ESP32 GPIO |
|---|---:|
| Power | GPIO18 |
| Fan | GPIO19 |
| Swing | GPIO14 |
| Temperature up | GPIO26 |
| Temperature down | GPIO27 |

### OLED display

| OLED pin | ESP32 connection |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

I²C address: `0x3C`.

### IR transmitter (NPN transistor driver)

The transistor switches the IR LED so the ESP32 GPIO does not have to supply the LED current directly.

| Connection | Wiring |
|---|---|
| ESP32 GPIO23 | 1kΩ resistor → transistor base |
| Transistor emitter | GND |
| Transistor collector | IR LED cathode |
| IR LED anode | Current-limiting resistor → 5V (VIN) |

Connect all grounds together. Choose the LED resistor using the supply voltage, the IR LED's forward voltage, and the desired LED current. Check the pinout of your specific 2N2222 package before wiring; pin order can vary between manufacturers and package styles.

## Software setup

This project uses the Arduino framework with PlatformIO.

1. Open the repository folder in VS Code with the PlatformIO extension installed.
2. Allow PlatformIO to install the ESP32 platform and libraries listed in `platformio.ini`.
3. Connect the ESP32 and select the correct upload port.
4. Build and upload the project.

The serial monitor runs at **115200 baud**.

### Libraries

PlatformIO installs these dependencies from `platformio.ini`:

- IRremoteESP8266
- Adafruit SSD1306
- Adafruit GFX Library

## Working principle

The ESP32 monitors the five buttons. Power toggles the AC state; Fan and Swing cycle through their modes; Temperature Up/Down adjusts the setpoint between 18°C and 30°C.

Temperature changes are sent 600ms after the last adjustment, reducing repeated IR transmissions. The OLED displays the AC state, set temperature, fan speed, and swing mode.

The IR transmitter uses the `IRFujitsuAC` implementation with the `ARRAH2E` model.

## Project structure

```text
ESP32-Fujitsu-AC-Remote/
├── src/
│   └── main.cpp
├── circuit-pictorial.svg
├── index.html
├── platformio.ini
├── README.md
└── Remote.jpg
```

## Future improvements

- Improved IR transmission range
- Rechargeable battery operation
- Custom 3D-printed enclosure
- Improved OLED interface and animations
- Wireless control through Wi-Fi or Bluetooth

## Acknowledgements

- [IRremoteESP8266](https://github.com/crankyoldgit/IRremoteESP8266)
- [Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)
- [Adafruit SSD1306](https://github.com/adafruit/Adafruit_SSD1306)

---

**Built with ESP32 | Arduino | DIY Electronics**
