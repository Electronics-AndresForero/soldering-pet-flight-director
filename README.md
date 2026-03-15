# Soldering Station "Flight Director" Digital Pet

[![PlatformIO](https://img.shields.io/badge/PlatformIO-IDE-blue)](https://platformio.org)
[![ESP32](https://img.shields.io/badge/ESP32-Arduino-00979D)](https://www.espressif.com)

An interactive safety companion for classroom soldering stations. Each station gets its own personality that guides students through a pre‑flight checklist before they can begin soldering.

## Features

- **Pre‑Flight Checklist** – 5 Hall effect sensors detect magnets placed by students to confirm safety steps (goggles, fan, sponge, bench clear, iron docked).
- **Gatekeeper Mode** – An IR sensor detects when the iron is lifted. If the checklist isn’t complete, the display shows a panicked face and a "CHECKLIST!" message until the iron is returned and the checklist is finished.
- **Expressive Animations** – The character blinks, smiles, and shows status dots for each checklist item.
- **Sponge Moisture Monitoring (Optional)** – Add a capacitive soil sensor to remind students to wet the sponge.
- **Independent Stations** – Each soldering station has its own ESP32 and display, fostering ownership and routine.

## Hardware Required (per station)

- ESP32 development board (30‑pin) + expansion shield (recommended)
- AOICRIE 1.8" ST7735 TFT display (128x160, SPI)
- 5× Hall effect magnetic sensor modules (e.g., KY‑003)
- 5× small neodymium magnets
- 1× IR break beam sensor (or tactile button)
- 1× capacitive soil moisture sensor (optional)
- Jumper wires

## Wiring Guide

| Display Pin | ESP32 Pin |
|-------------|-----------|
| GND         | GND       |
| VCC         | 5V        |
| BL          | 5V        |
| CLK         | GPIO 18   |
| DIN (MOSI)  | GPIO 23   |
| D/C         | GPIO 27   |
| CS          | GPIO 15   |
| RST         | GPIO 4    |

**Hall Sensors** (5×) – VCC→3.3V, GND→GND, OUT→GPIOs 32,33,25,26,27 (one per sensor).

**Iron Sensor** – VCC→3.3V, GND→GND, OUT→GPIO14.

**Moisture Sensor** (optional) – VCC→3.3V, GND→GND, AOUT→GPIO34.

> **💡 Tip:** Use an expansion board for robust, permanent connections.

## Getting Started with PlatformIO

1. **Install VS Code** and the **PlatformIO** extension.
2. **Clone this repository** or download the source.
3. Open the project folder in VS Code.
4. PlatformIO will automatically install the required library (`TFT_eSPI`).
5. Connect your ESP32 via USB.
6. Click the **→ (Upload)** button in the bottom blue bar.

### Configuration Notes

- The display driver is configured via `build_flags` in `platformio.ini` (see the file for details). No need to edit `User_Setup.h` manually.
- If the display orientation is wrong, change `tft.setRotation(1);` in `setup()` (try 0,1,2,3).
- Adjust sensor pin assignments and logic in `main.cpp` to match your wiring and sensor types.

## Project Structure
soldering-pet-flight-director/
├── include/ (empty, for user headers)
├── lib/ (empty, for private libraries)
├── src/
│ └── main.cpp # Main program code
├── platformio.ini # Project configuration
├── .gitignore # Ignores build folders
└── README.md # This file


## Customizing the Character

You can modify the face expressions in the `drawFace()` function. Use the `TFT_eSPI` graphics commands to draw circles, lines, or even load bitmap sprites. The display is 128×160 pixels.

## Contributing

Feel free to fork this project and adapt it to your classroom needs. Pull requests for improvements or new features are welcome!

## License

This project is open source under the MIT License.