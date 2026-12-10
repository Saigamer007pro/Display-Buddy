# Display Buddy

A tiny desk screen (about 7 × 5 cm) with a pet called **Blob** living on it.

![Desk Buddy front render](docs/images/render-front.png)

![Exploded assembly](docs/images/render-exploded.png)

![Display Buddy clock screen](docs/images/screen-clock.png)

| Weather | Focus timer | Calendar |
|---|---|---|
| ![weather](docs/images/screen-weather.png) | ![focus timer](docs/images/screen-focus.png) | ![calendar](docs/images/screen-calendar.png) |
| **Blob stats** | **Quote + to-do** | **Grabbing Blob** |
| ![stats](docs/images/screen-stats.png) | ![to-do](docs/images/screen-todo.png) | ![grabbed](docs/images/blob-grabbed.png) |

*Screenshots are from the browser simulator, which runs the same code as the firmware. Photos of the real build will go here once the parts arrive.*

Swipe the screen or turn the knob to flip through:

1. **Clock:** big time (12h or 24h) and the date
2. **Weather:** now, plus the next 3 days, for any city you pick (°C or °F)
3. **Focus timer:** Pomodoro 25 / 5 (you can change the times). Blob celebrates when you finish
4. **Calendar:** this month, with today highlighted
5. **Blob stats:** happiness, hunger and energy, plus **Feed** and **Play** buttons
6. **Quote + to-do:** a daily note from Blob and your to-do list

Blob lives at the bottom of every screen. It's a **jelly slime** with real squishy physics and a **grainy paper texture**: flat colour, little paper-fibre specks, a darker rim and a slightly torn edge, all made of LED pixels.

- It **wanders** around slowly in little hops, looks around and blinks.
- **Grab it** and drag it around. It stretches and wobbles.
- **Fling it** and it bounces off the walls. Hit a wall hard enough and it gets dizzy.
- **Quick tap** pets it: it jumps happily and you get hearts.
- **Feed it:** a snack drops and Blob hops over to eat it.
- At night (22:00 – 07:00) the screen dims and Blob **falls asleep**. Touch it to wake it up.
- It has eyes and a single-line mouth that bends with its mood (smile, flat, frown, wobbly).
- You choose its **colour** and **name**.

| Happy | Sleeping | Dizzy |
|---|---|---|
| ![happy](docs/images/blob-happy.png) | ![sleeping](docs/images/blob-sleep.png) | ![dizzy](docs/images/blob-dizzy.png) |

## Try it without hardware

Open `simulator/index.html` in a browser (double-click it). It runs the same physics and screens as the firmware, so you can drag and fling Blob with the mouse. Typing a city there loads real weather.

## Hardware

### Bill of materials

Also in [BOM.csv](BOM.csv). The screen comes from Amazon and everything else from AliExpress. AliExpress prices are from the actual cart (in AED, converted at 1 USD = 3.6725 AED). Pick the option shown in brackets on each AliExpress page.

| # | Part | Qty | Unit price | Total | Link |
|---|------|-----|-----------|-------|------|
| 1 | ESP32-S3 DevKitC-1 **N16R8** USB-C board (option: **N16R8 Onboard**) | 1 | $6.52 | $6.52 | [AliExpress](https://ar.aliexpress.com/item/1005007319706057.html) |
| 2 | Haldzemo 3.5" IPS 320×480 capacitive touch screen (ST7796S + FT6336U) | 1 | $18.88 | $18.88 | [Amazon](https://www.amazon.com/dp/B0G8Z7T9TM) |
| 3 | EC11 rotary encoder module KY-040 with knob (4 pcs, uses 1) | 1 | $6.64 | $6.64 | [AliExpress](https://ar.aliexpress.com/item/1005012374134834.html) |
| 4 | Passive buzzer module (option: **passive Buzzer**) | 1 | $1.00 | $1.00 | [AliExpress](https://ar.aliexpress.com/item/1005005528181661.html) |
| 5 | Female-to-female jumper wires, 20 cm (40 pcs) | 1 | $2.68 | $2.68 | [AliExpress](https://ar.aliexpress.com/item/1005009533903770.html) |
| 6 | M3 × 8 mm self-tapping Torx screws (options: **50pcs M3**, **8mm**) | 1 | $1.13 | $1.13 | [AliExpress](https://ar.aliexpress.com/item/1005006918769111.html) |
| 7 | 3D-printed case (front + back + stand) | 1 | $2.00 | $2.00 | printed from `hardware/stl/` |
| 8 | Shipping | 1 | $0.00 | $0.00 | free on both stores |
| | **Total including shipping** | | | **$38.85** | |

### Wiring

![Wiring diagram](docs/images/wiring.svg)

The full pin table is in **[docs/HARDWARE.md](docs/HARDWARE.md)**, and the pins are set in `src/config.h`.

### Case (3D printed)

![Case preview](docs/images/case-preview.png)

The editable CAD source is [`hardware/case.scad`](hardware/case.scad). Open it in [OpenSCAD](https://openscad.org), change the measurements at the top, press F6, then use File → Export → STL. The same design is also in [`hardware/case.py`](hardware/case.py), which generates the three ready-to-print STL files in [`hardware/stl/`](hardware/stl):

| File | What it is |
|------|------------|
| `case_front.stl` | Front shell with the screen window, knob hole, USB-C slot (left side) and screw posts |
| `case_back.stl` | Back lid that press-fits in, with 2 screws, vents and buzzer holes |
| `stand.stl` | Desk stand that holds it tilted back |

The outside is 128.6 × 67.6 × 30 mm. Screen modules vary slightly between sellers, so **measure yours and edit the numbers at the top of `case.py` before printing**. Then regenerate the STLs:

```
pip install manifold3d numpy
python hardware/case.py
```

The case hasn't been test-printed yet.

### Full 3D assembly (STEP)

![Full STEP assembly with the back lid hidden](docs/images/assembly-step.png)

[`hardware/step/desk_buddy_assembly.step`](hardware/step) is the whole device in place: case, screen, ESP32-S3 board, encoder with knob, and buzzer. It opens in Fusion 360, FreeCAD, Onshape or any CAD program. Each part also has its own STEP file in `hardware/step/`. Everything is built by [`hardware/assembly.py`](hardware/assembly.py) (CadQuery):

```
pip install cadquery
python hardware/assembly.py
```

The ESP32-S3 module and the buzzer are official models from Espressif and KiCad (see [hardware/parts/CREDITS.md](hardware/parts/CREDITS.md)). The dev board, screen module and encoder are simplified models made from typical datasheet dimensions. A collision check of the assembly found no parts overlapping the case.

## Flashing the firmware

1. Install [VS Code](https://code.visualstudio.com/) and the **PlatformIO** extension.
2. Open this folder in VS Code.
3. Plug the ESP32-S3 in by USB. Use the port labelled **USB** or **COM**; either usually works.
4. Click the **→ (Upload)** arrow in the PlatformIO bar at the bottom.

Or from a terminal:

```
pio run -t upload
pio device monitor
```

## First-time setup

1. When it powers on, Display Buddy creates a WiFi hotspot called **`DisplayBuddy-Setup`**.
2. Join it from your phone. A page pops up (if it doesn't, open `192.168.4.1`). Pick your home WiFi and type the password.
3. It connects, gets the time, guesses your city from your internet connection and loads the weather.

## Settings page

On a phone or laptop on the **same WiFi**, open **http://blob.local**. If that doesn't work, hold your finger on the clock screen and it shows the device's IP address.

From there you can:
- Set the **city** for weather and time zone (leave it empty to auto-detect)
- Switch the clock between **24h and 12h**
- Switch the temperature between **°C and °F**
- Choose the **Blob colour** (colour picker or preset swatches) and its **name**
- Set the brightness and night dimming
- Change the focus and break lengths
- Add, tick and delete **to-dos**

Settings are saved on the device and kept when it's unplugged.

## Controls

| Action | Touch | Knob |
|--------|-------|------|
| Next / previous screen | swipe left / right | turn |
| Screen action (start timer, feed, ...) | tap the button | press |
| Go back to the clock | - | hold |
| Reset focus timer | hold on the timer | - |
| Show the device's IP | hold on the clock | - |
| Move Blob | drag it | - |
| Pet Blob | quick tap on it | - |

## Project layout

```
src/
  main.cpp       app loop: touch gestures, screen sliding, pet life (hunger/energy)
  Led.cpp/.h     LED-matrix look: 120x80 pixel canvas -> glowing dots, pixel text
  PixelFont.h    5x7 and 3x5 pixel fonts (generated by tools/gen_font.py)
  Blob.cpp/.h    the blob: soft-body physics, behaviour, face, paper-texture drawing
  Screens.cpp/.h the 6 screens + weather icons
  Net.cpp        WiFi setup, internet time, location, weather (runs on core 0)
  WebUI.cpp      settings page at http://blob.local
  Storage.cpp    saves settings / stats / to-dos to flash
  Display.h      screen + touch driver setup (LovyanGFX)
  Knob.h         rotary encoder
  config.h       pins and tuning
  Quotes.h       Blob's daily notes
simulator/
  index.html     browser version for testing without hardware
docs/
  HARDWARE.md    parts list and wiring
  images/        screenshots, wiring diagram, case preview
hardware/
  case.scad      editable case design (OpenSCAD)
  case.py        same design in Python, makes the STLs
  stl/           ready-to-print case files
  render_preview.py  makes docs/images/case-preview.png
  render_assembly.py makes the front and exploded renders
  assembly.py    full STEP assembly with all electronics (CadQuery)
  render_step.py makes docs/images/assembly-step.png
  step/          STEP files: full assembly + every part
  parts/         official 3D models (Espressif, KiCad) + credits
tools/
  gen_font.py    draw/edit the pixel font glyphs here, then run it
  gen_wiring.py  makes docs/images/wiring.svg
BOM.csv          bill of materials
```

## How the blob physics works

Blob is a ring of 18 points, moved with **Verlet integration**: each point remembers where it was last frame, and the difference is its speed. Every physics step (3 per frame), four things act on the points:

1. **Gravity** pulls every point down.
2. **Shape matching** pulls each point back toward where it would be in Blob's resting gumdrop shape. Because this ignores rotation, Blob's face always stays upright.
3. **Springs** between neighbouring points keep the outline even.
4. **Pressure** pushes points outward when Blob gets squashed, so it keeps its volume, the way a water balloon does.

When you drag it, the points near your finger are pulled harder than the far ones, which is what makes it stretch. Letting go keeps the velocity, so it flies. Walls and the floor bounce it with some friction. To walk, Blob does little hops toward a random target.

All the tuning numbers are at the top of `src/Blob.cpp`.

### How the pixel look works

Every screen draws onto a tiny 120 × 80 canvas (`Led.cpp`), where each pixel is one "LED". Each frame, `ledPresent()` turns every LED into a 4 × 4 block on the real screen: a round dot with dimmer corners and a faint glow in the gap. Unlit LEDs are drawn as dark grey dots, so you can see the matrix grid.

The physics still runs at full screen resolution so the movement stays smooth. Only the drawing is pixelated.

To get the paper texture, the blob is filled one LED at a time. Each cell picks its shade from a fixed noise pattern tied to the blob's centre, so the grain moves with the blob.

## Troubleshooting

| Problem | Fix |
|---------|-----|
| Screen is white or black | Check the wiring, especially CS, DC, RST and LED |
| Colours look inverted | In `src/Display.h`, set `cfg.invert = true` |
| Red and blue are swapped | In `src/Display.h`, set `cfg.rgb_order = true` |
| Picture glitches or has noise | Lower `TFT_SPI_FREQ` in `config.h` to `40000000` and use shorter wires |
| Touches land in the wrong place | Change `TOUCH_ROTATION_OFFSET` in `config.h` (try 1 – 7) |
| One knob click skips two screens | Set `ENC_STEPS_PER_DETENT` to `2` |
| "No PSRAM?" on screen | You need an N16R8 (or N8R8) board, the kind with PSRAM |
| Wrong time | Set your city on the settings page; the time zone comes from the city |

## Credits

- Weather: [Open-Meteo](https://open-meteo.com/) (free, no API key)
- Graphics: [LovyanGFX](https://github.com/lovyan03/LovyanGFX)
- WiFi setup: [WiFiManager](https://github.com/tzapu/WiFiManager)
- JSON: [ArduinoJson](https://arduinojson.org/)
