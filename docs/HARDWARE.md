# Hardware: parts list + wiring

## Parts to buy

| # | Part | What to search for | Qty | Approx. price (USD) |
|---|------|--------------------|-----|------------------|
| 1 | **ESP32-S3 dev board, N16R8** | "ESP32-S3-DevKitC-1 N16R8" (16 MB flash, **8 MB PSRAM**: the PSRAM is required) | 1 | $8 – 15 |
| 2 | **3.5" touch screen** | "3.5 inch ST7796S SPI capacitive touch 480x320" (touch chip **FT6336U**). Make sure it says *capacitive*, not *resistive* | 1 | $14 – 22 |
| 3 | **Rotary encoder with push button** | "EC11 rotary encoder with switch" + a knob cap (or the "KY-040" module) | 1 | $1 – 3 |
| 4 | **Passive piezo buzzer** | "passive buzzer 3.3V" (passive, so it can play different notes) | 1 | $0.50 |
| 5 | **Wires** | female-female jumper wires (dupont), 10 cm. Or a small perfboard + hookup wire if you want to solder it neatly | 1 pack | $3 |
| 6 | **USB-C cable** | data cable, for flashing + power | 1 | $3 |
| 7 | *(optional)* **Case** | 3D-printed enclosure + 4× M3 screws | 1 | ~$2 filament |

**Total: $48.85 (including about $10 shipping).** The screen comes from Amazon and the rest from AliExpress. The exact parts with links are in [BOM.csv](../BOM.csv).

**Size:** the screen's picture area is about **7.4 × 4.9 cm**, which is close to the 8 × 5 cm you wanted. The whole board is about 9.8 × 6 cm.

### Why these parts

- **ESP32-S3 + PSRAM:** the whole 480×320 frame is drawn in memory first and then sent to the screen in one go, so nothing flickers. That buffer is 300 KB, which only fits in PSRAM. The board also has WiFi for the time and weather.
- **ST7796S:** it takes 16-bit colour over SPI at 80 MHz, which gives about 30 fps. The similar-looking ILI9488 has to be sent 24-bit colour over SPI, so it runs at about half the speed.
- **Capacitive touch:** dragging and flinging the blob needs smooth tracking. Resistive touch feels mushy.

## Wiring

Pin numbers below match `src/config.h`. If you change a wire, change it there too.

### Screen (ST7796S + FT6336U module)

The screen's pins are usually labelled like this:

| Screen pin | → ESP32-S3 pin | Notes |
|-----------|----------------|-------|
| VCC | 3V3 | Some modules want 5V; check the listing. If it has a regulator, 5V is fine |
| GND | GND | |
| CS | GPIO 10 | |
| RESET / RST | GPIO 14 | |
| DC / RS | GPIO 9 | |
| SDI (MOSI) | GPIO 11 | |
| SCK | GPIO 12 | |
| LED / BL | GPIO 21 | backlight (brightness is controlled by PWM) |
| SDO (MISO) | GPIO 13 | |
| CTP_SCL | GPIO 18 | touch I2C clock |
| CTP_RST | GPIO 16 | touch reset |
| CTP_SDA | GPIO 8 | touch I2C data |
| CTP_INT | GPIO 17 | touch interrupt |
| SD_* pins | *(leave unconnected)* | microSD slot, not used |

### Rotary encoder (EC11)

| Encoder pin | → ESP32-S3 |
|-------------|-----------|
| A (CLK) | GPIO 4 |
| B (DT) | GPIO 5 |
| C (middle pin of the 3) | GND |
| Switch pin 1 (SW) | GPIO 6 |
| Switch pin 2 | GND |

On a KY-040 module: CLK → 4, DT → 5, SW → 6, + → 3V3, GND → GND.

### Buzzer

| Buzzer | → ESP32-S3 |
|--------|-----------|
| + (long leg) | GPIO 7 |
| − | GND |

If you have the 3-pin buzzer **module** (pins I/O or S, VCC or +, GND or −), wire **I/O → GPIO 7, VCC → 3V3, GND → GND**.

### Pins to avoid on the S3

On N16R8 boards, GPIO 35, 36 and 37 are used by the PSRAM, and GPIO 19 and 20 by USB. Don't connect anything to them.

```
                 ┌──────────────── ESP32-S3-DevKitC-1 ────────────────┐
  Screen SCK  ── │ GPIO12                                    GPIO4 ── │ ── Encoder A
  Screen MOSI ── │ GPIO11                                    GPIO5 ── │ ── Encoder B
  Screen MISO ── │ GPIO13                                    GPIO6 ── │ ── Encoder SW
  Screen CS   ── │ GPIO10                                    GPIO7 ── │ ── Buzzer +
  Screen DC   ── │ GPIO9                                             │
  Screen RST  ── │ GPIO14                                            │
  Screen LED  ── │ GPIO21                                            │
  Touch SDA   ── │ GPIO8                                             │
  Touch SCL   ── │ GPIO18                                            │
  Touch INT   ── │ GPIO17                                            │
  Touch RST   ── │ GPIO16                                     GND ── │ ── all GNDs
  Screen VCC  ── │ 3V3                                               │
                 └──────────────────────[ USB-C ]─────────────────────┘
```
