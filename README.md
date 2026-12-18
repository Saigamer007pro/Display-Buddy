# Display Buddy

A small desk screen with a pixel-art look and a little pet called Blob that lives on it.

![Desk Buddy front render](docs/images/render-front.png)

![Exploded assembly](docs/images/render-exploded.png)

![Display Buddy clock screen](docs/images/screen-clock.png)

| Weather | Focus timer | Calendar |
|---|---|---|
| ![weather](docs/images/screen-weather.png) | ![focus timer](docs/images/screen-focus.png) | ![calendar](docs/images/screen-calendar.png) |
| **Blob stats** | **Quote + to-do** | **Grabbing Blob** |
| ![stats](docs/images/screen-stats.png) | ![to-do](docs/images/screen-todo.png) | ![grabbed](docs/images/blob-grabbed.png) |

*These screenshots are from the simulator. Real photos coming once the parts arrive.*

## What it does

You swipe the screen or turn the knob to switch between:
- Clock and date
- Weather for your city
- Pomodoro focus timer
- Calendar
- Blob's stats (you can feed it and play with it)
- A daily quote and a to-do list

Blob is a jelly slime that walks around the bottom of the screen. You can grab it, throw it around, pet it and feed it. It falls asleep at night.

| Happy | Sleeping | Dizzy |
|---|---|---|
| ![happy](docs/images/blob-happy.png) | ![sleeping](docs/images/blob-sleep.png) | ![dizzy](docs/images/blob-dizzy.png) |

You can change the city, 12h/24h, °C/°F, and Blob's colour and name from a settings page on your phone.

## Try it without hardware

Open `simulator/index.html` in a browser to play with it.

## Bill of materials

Also in [BOM.csv](BOM.csv). The screen is from Amazon and the rest from AliExpress.

| # | Part | Qty | Unit price | Total | Link |
|---|------|-----|-----------|-------|------|
| 1 | ESP32-S3 DevKitC-1 N16R8 board | 1 | $6.52 | $6.52 | [AliExpress](https://ar.aliexpress.com/item/1005007319706057.html) |
| 2 | 3.5" IPS capacitive touch screen (ST7796S) | 1 | $18.88 | $18.88 | [Amazon](https://www.amazon.com/dp/B0G8Z7T9TM) |
| 3 | EC11 rotary encoder with knob | 1 | $2.33 | $2.33 | [AliExpress](https://ar.aliexpress.com/item/1005012374134834.html) |
| 4 | Passive buzzer module | 1 | $1.00 | $1.00 | [AliExpress](https://ar.aliexpress.com/item/1005005528181661.html) |
| 5 | Female-to-female jumper wires | 1 | $2.68 | $2.68 | [AliExpress](https://ar.aliexpress.com/item/1005009533903770.html) |
| 6 | M3 × 8 mm screws | 1 | $1.13 | $1.13 | [AliExpress](https://ar.aliexpress.com/item/1005006918769111.html) |
| 7 | 3D-printed case | 1 | $2.00 | $2.00 | printed from `hardware/stl/` |
| 8 | Shipping (estimate) | 1 | $10.00 | $10.00 | |
| | **Total including shipping** | | | **$44.54** | |

## Wiring

![Wiring diagram](docs/images/wiring.svg)

Pin details are in [docs/HARDWARE.md](docs/HARDWARE.md).

## Case

![Case preview](docs/images/case-preview.png)

The case is 3D printed in three parts: a front, a back and a stand. The STL files are in `hardware/stl/`, and the editable design is [`hardware/case.scad`](hardware/case.scad) (OpenSCAD). I haven't test-printed it yet.

## 3D model

![Full assembly](docs/images/assembly-step.png)

The full assembly with all the parts is in `hardware/step/desk_buddy_assembly.step`. The ESP32 module and buzzer models are from Espressif and KiCad (credits in [hardware/parts/CREDITS.md](hardware/parts/CREDITS.md)).

## How to set it up

1. Install VS Code with the PlatformIO extension, open this folder and upload to the ESP32.
2. On first boot it makes a WiFi hotspot called `DisplayBuddy-Setup`. Join it on your phone and pick your WiFi.
3. Go to http://blob.local to change settings.

## Credits

- Weather: [Open-Meteo](https://open-meteo.com/)
- Graphics: [LovyanGFX](https://github.com/lovyan03/LovyanGFX)
- WiFi setup: [WiFiManager](https://github.com/tzapu/WiFiManager)
- JSON: [ArduinoJson](https://arduinojson.org/)
