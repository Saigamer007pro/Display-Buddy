// Display Buddy - hardware pins and tuning constants.
// Change pins here if you wire things differently (see docs/HARDWARE.md).
#pragma once

// ---------- Screen: 3.5" ST7796S 480x320 SPI ----------
#define PIN_TFT_SCLK 12
#define PIN_TFT_MOSI 11
#define PIN_TFT_MISO 13
#define PIN_TFT_CS   10
#define PIN_TFT_DC    9
#define PIN_TFT_RST  14
#define PIN_TFT_BL   21

// SPI clock. 80 MHz gives ~30 fps. If the picture glitches (long wires),
// drop this to 40000000.
#define TFT_SPI_FREQ 80000000

// ---------- Capacitive touch: FT6336U (I2C) ----------
#define PIN_TOUCH_SDA 8
#define PIN_TOUCH_SCL 18
#define PIN_TOUCH_INT 17
#define PIN_TOUCH_RST 16

// If touches land in the wrong place, change this (0-7).
// 0-3 rotate, 4-7 rotate + mirror.
#define TOUCH_ROTATION_OFFSET 0

// ---------- Rotary encoder (EC11) ----------
#define PIN_ENC_A   4
#define PIN_ENC_B   5
#define PIN_ENC_BTN 6
// Most EC11 knobs give 4 pulses per click. Use 2 if one click skips two screens.
#define ENC_STEPS_PER_DETENT 4

// ---------- Piezo buzzer (optional) ----------
#define PIN_BUZZER 7

// ---------- Screen geometry ----------
#define SCREEN_W 480
#define SCREEN_H 320
#define FLOOR_Y  312   // where the blob stands

// ---------- Misc ----------
#define WIFI_SETUP_AP_NAME "DisplayBuddy-Setup"
#define MDNS_NAME          "blob"     // http://blob.local
#define WEATHER_REFRESH_MS (15UL * 60UL * 1000UL)
#define TARGET_FPS 30
