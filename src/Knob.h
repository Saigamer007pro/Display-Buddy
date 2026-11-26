// Rotary encoder (EC11) with push button.
#pragma once
#include <Arduino.h>
#include "config.h"

namespace Knob {

static volatile int32_t count = 0;
static volatile uint8_t lastAB = 0;
static int32_t used = 0;

static void IRAM_ATTR isr() {
  static const int8_t table[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  uint8_t ab = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  lastAB = ((lastAB << 2) | ab) & 0x0F;
  count += table[lastAB];
}

inline void begin() {
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  pinMode(PIN_ENC_BTN, INPUT_PULLUP);
  lastAB = (digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), isr, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), isr, CHANGE);
}

// Clicks turned since last call (+ clockwise, - counter-clockwise).
inline int takeTurns() {
  int32_t c = count;
  int detents = (c - used) / ENC_STEPS_PER_DETENT;
  used += detents * ENC_STEPS_PER_DETENT;
  return detents;
}

// Button: returns 1 for a short press, 2 for a long press (fires while held), 0 otherwise.
inline int takePress() {
  static bool down = false, longSent = false;
  static uint32_t since = 0;
  bool now = digitalRead(PIN_ENC_BTN) == LOW;
  uint32_t ms = millis();
  if (now && !down) { down = true; longSent = false; since = ms; }
  if (now && down && !longSent && ms - since > 800) { longSent = true; return 2; }
  if (!now && down) {
    down = false;
    if (!longSent && ms - since > 30) return 1;
  }
  return 0;
}

}  // namespace Knob
