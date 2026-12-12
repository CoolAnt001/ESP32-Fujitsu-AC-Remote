# ESP32 IR Remote for Fujitsu(OGeneral) AC

A DIY infrared remote controller built using an ESP32, SSD1306 OLED display, and five physical push buttons.
(https://coolant001.github.io/ESP32-Fujitsu-AC-Remote/)

The controller sends Fujitsu AC commands using the `ARRAH2E` protocol through the [IRremoteESP8266](https://github.com/crankyoldgit/IRremoteESP8266) library.

![Circuit Diagram](circuit-pictorial.svg)

> **Interactive Circuit:** [Open the live diagram](https://coolant001.github.io/ESP32-Fujitsu-AC-Remote/) and hover or tap any wire to highlight its net. (Requires GitHub Pages to be enabled; the source is `index.html`.)

## Reference Design

![Original reference diagram](Remote.jpg)

## Features

- AC Power ON/OFF
- Temperature control (18°C–30°C)
- Five fan speed modes (Auto, Quiet, Low, Medium, High)
- Four swing modes (Off, Vertical, Horizontal, Both)
- OLED status display
- Five-button physical interface
- Debounced button inputs
- Delayed temperature transmission to prevent unnecessary IR signals

## Hardware Components

| Component | Quantity |
|---|---:|
| ESP32 DevKit V1 | 1 |
| 0.96-inch SSD1306 OLED | 1 |
| 940nm IR LED (2-pin) | 1 |
| NPN Transistor (2N2222) | 1 |
| Push Buttons | 5 |
| 1kΩ Base Resistor | 1 |
| LED Current-Limiting Resistor | 1 |
| Jumper Wires | As required |

## Pin Configuration

### Control Buttons

Each button connects between its assigned GPIO and GND.

| Function | ESP32 GPIO | Connection |
|---|---:|---|
| Power Button | GPIO18 | Other leg → GND |
| Fan Button | GPIO19 | Other leg → GND |
| Swing Button | GPIO14 | Other leg → GND |
| Temperature Up | GPIO26 | Other leg → GND |
| Temperature Down | GPIO27 | Other leg → GND |

### OLED Display

| OLED Pin | ESP32 Connection |
|---|---|
| VCC | 3.3V |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

I²C Address: `0x3C`

### IR Transmitter (Transistor Driver)

The 2-pin IR LED is driven using an NPN transistor to provide higher LED current.

| Component Pin | Connection |
|---|---|
| GPIO23 | 1kΩ resistor → Transistor Base |
| Transistor Emitter | GND |
| Transistor Collector | IR LED Cathode |
| IR LED Anode | 5V through current-limiting resistor |

**Note:** All grounds must be connected together. Select the LED resistor based on the LED's forward voltage and desired current. Check the transistor pinout before wiring.

## Limitations

- The remote cannot read the AC's real state. It starts at 24°C, Cool mode, OFF on every boot and only sends commands.
- Swing options (Off, Vertical, Horizontal, Both) follow the Fujitsu protocol. Verify them on your AC model; if it only has up-down swing, set `SWING_STATES` to 2 in `src/main.cpp`.
- If the OLED is not detected, the remote still works and prints `OLED not found` on the serial monitor.

## Software Requirements

- Arduino framework
- ESP32 board package
- VS Code with PlatformIO or Arduino extension

### Required Libraries

Install the following libraries:

1. IRremoteESP8266
2. Adafruit SSD1306
3. Adafruit GFX Library

## Working Principle

The ESP32 monitors five physical push buttons using `INPUT_PULLUP`.

When a button is pressed:

- **Power:** Toggles the AC ON/OFF state.
- **Fan:** Cycles through five fan-speed settings.
- **Swing:** Cycles through four swing modes.
- **Temperature Up/Down:** Adjusts the temperature between 18°C and 30°C.

Temperature changes are transmitted 600 milliseconds after the last button press to avoid unnecessary IR transmissions.

The SSD1306 OLED displays the current AC state, temperature, fan speed, and swing mode.

The IR LED transmits Fujitsu AC commands using the `IRFujitsuAC` implementation with the `ARRAH2E` model.

## Project Structure

```text
ESP32-Fujitsu-AC-Remote/
│
├── src/
│   └── main.cpp
│
├── circuit-pictorial.svg
├── index.html
├── Remote.jpg
├── platformio.ini
└── README.md
```

## Future Improvements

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
