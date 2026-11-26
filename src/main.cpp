// Display Buddy - a tiny desk screen with a pet blob.
//
// Swipe (or turn the knob) through: clock, weather, focus timer, calendar,
// blob stats, quote + to-do. The blob lives at the bottom of every screen:
// it wanders around, sleeps at night, and you can grab it, fling it and pet
// it (quick tap).
#include <Arduino.h>
#include "App.h"
#include "Blob.h"
#include "Display.h"
#include "Knob.h"
#include "Led.h"
#include "Screens.h"

LGFX tft;
static LGFX_Sprite canvas(&tft);  // full 480x320 frame (PSRAM)
static Canvas lo(&tft);             // 120x80 LED grid everything draws on
Blob gBlob;

static ClockScreen sClock;
static WeatherScreen sWeather;
static PomodoroScreen sPomo(gBlob);
static CalendarScreen sCal;
static StatsScreen sStats(gBlob);
static TodoScreen sTodo;
static Screen* screens[] = {&sClock, &sWeather, &sPomo, &sCal, &sStats, &sTodo};
static constexpr int SCREEN_COUNT = sizeof(screens) / sizeof(screens[0]);

static int cur = 0, prevScreen = 0, transDir = 1;
static float trans = 1.0f;  // 0..1 while sliding

static char toastMsg[48] = "";
static uint32_t toastUntil = 0;

void showToast(const char* msg, uint32_t ms) {
  snprintf(toastMsg, sizeof(toastMsg), "%s", msg);
  toastUntil = millis() + ms;
}

void beep(int freq, int ms) {
#if PIN_BUZZER >= 0
  tone(PIN_BUZZER, freq, ms);
#endif
}

void applyBlobColor() { gBlob.setColor(gSettings.blobColor); }

static void goTo(int idx, int dir) {
  idx = ((idx % SCREEN_COUNT) + SCREEN_COUNT) % SCREEN_COUNT;
  if (idx == cur) return;
  prevScreen = cur;
  cur = idx;
  transDir = dir;
  trans = 0;
}

// ---------------- Touch: grab blob / swipe / tap / long-press ----------------
static void handleTouch(uint32_t now) {
  enum Mode { None, Pending, Grab, Swipe };
  static Mode mode = None;
  static int sx, sy, lx, ly;
  static uint32_t t0;
  static bool longFired;

  int32_t tx, ty;
  bool down = tft.getTouch(&tx, &ty) > 0;
  if (down) {
    if (mode == None) {
      sx = lx = tx;
      sy = ly = ty;
      t0 = now;
      longFired = false;
      if (gBlob.hitTest(tx, ty)) {
        mode = Grab;
        gBlob.grab(tx, ty);
      } else {
        mode = Pending;
      }
    }
    lx = tx;
    ly = ty;
    int dx = lx - sx, dy = ly - sy;
    if (mode == Grab) {
      gBlob.dragTo(tx, ty);
    } else if (mode == Pending) {
      gBlob.setLookTarget(tx, ty, 0.6f);
      if (abs(dx) > 30 && abs(dx) > abs(dy) * 1.2f) mode = Swipe;
      else if (!longFired && now - t0 > 700 && abs(dx) + abs(dy) < 20) {
        longFired = true;
        screens[cur]->onLongPress(tx / CELL, ty / CELL);
        beep(1500, 25);
      }
    }
  } else if (mode != None) {
    int dx = lx - sx, dy = ly - sy;
    int dist = abs(dx) + abs(dy);
    if (mode == Grab) {
      bool quickTap = now - t0 < 260 && dist < 14;
      gBlob.release();
      if (quickTap) gBlob.pet();
    } else if (mode == Swipe) {
      if (dx < 0) goTo(cur + 1, 1);
      else goTo(cur - 1, -1);
    } else if (mode == Pending && !longFired && dist < 20) {
      screens[cur]->onTap(lx / CELL, ly / CELL);
      gBlob.setLookTarget(lx, ly, 1.2f);
    }
    mode = None;
  }
}

static void handleKnob() {
  int turns = Knob::takeTurns();
  if (turns) {
    goTo(cur + (turns > 0 ? 1 : -1), turns > 0 ? 1 : -1);
    gBlob.poke();
  }
  int press = Knob::takePress();
  if (press == 1) screens[cur]->onKnobPress();
  if (press == 2) goTo(0, -1);
}

// ---------------- Pet life: hunger, energy, happiness ----------------
static void petLife(float dt, uint32_t now) {
  static uint32_t lastSave = 0;
  static bool dirty = false;
  bool asleep = gBlob.mood() == Blob::Mood::Sleep;

  gStats.hunger = fminf(100, gStats.hunger + dt * 100.0f / (8 * 3600));  // hungry after ~8 h
  if (asleep) gStats.energy = fminf(100, gStats.energy + dt * 100.0f / (4 * 3600));
  else gStats.energy = fmaxf(0, gStats.energy - dt * 100.0f / (16 * 3600));
  float sad = gStats.hunger > 70 ? 3.0f : 1.0f;
  gStats.happy = fmaxf(0, gStats.happy - dt * sad * 100.0f / (24 * 3600));

  if (gBlob.evPets) { gStats.pets += gBlob.evPets; gStats.happy = fminf(100, gStats.happy + 8 * gBlob.evPets); gBlob.evPets = 0; dirty = true; }
  if (gBlob.evSnacks) {
    gStats.snacks += gBlob.evSnacks;
    gStats.hunger = fmaxf(0, gStats.hunger - 30 * gBlob.evSnacks);
    gStats.happy = fminf(100, gStats.happy + 4);
    gBlob.evSnacks = 0;
    dirty = true;
  }
  if (gBlob.evFlings) { gStats.flings += gBlob.evFlings; gStats.happy = fminf(100, gStats.happy + 2); gStats.energy = fmaxf(0, gStats.energy - 1); gBlob.evFlings = 0; dirty = true; }
  if (gBlob.evSteps) { gStats.steps += gBlob.evSteps; gBlob.evSteps = 0; }
  if (!gStats.born && timeValid()) { gStats.born = (uint32_t)unixNow(); dirty = true; }
  gBlob.setHungry(gStats.hunger / 100.0f);

  if ((dirty && now - lastSave > 10000) || now - lastSave > 5UL * 60 * 1000) {
    saveStats();
    lastSave = now;
    dirty = false;
  }
}

static void nightAndBrightness() {
  struct tm tm;
  bool night = false;
  if (gSettings.nightDim && localTime(tm)) night = tm.tm_hour >= 22 || tm.tm_hour < 7;
  gBlob.setNight(night || gStats.energy < 15);
  static int shown = -1;
  int want = night ? min<int>(25, gSettings.brightness) : gSettings.brightness;
  if (want != shown) {
    tft.setBrightness(want);
    shown = want;
  }
}

static float easeOut(float t) { return 1 - (1 - t) * (1 - t) * (1 - t); }

static void render(uint32_t now) {
  lo.fillScreen(0);  // all LEDs off
  if (trans < 1.0f) {
    float e = easeOut(trans);
    screens[prevScreen]->draw(lo, (int)(-transDir * LW * e));
    screens[cur]->draw(lo, (int)(transDir * LW * (1 - e)));
  } else {
    screens[cur]->draw(lo, 0);
  }
  // page dots (row 0)
  for (int i = 0; i < SCREEN_COUNT; i++) {
    int x = 60 - (SCREEN_COUNT - 1) * 2 + i * 4;
    lo.drawPixel(x, 0, C565(i == cur ? gSettings.blobColor : Pal::FAINT));
    if (i == cur) lo.drawPixel(x + 1, 0, C565(gSettings.blobColor));
  }

  gBlob.draw(lo);

  if ((int32_t)(toastUntil - now) > 0) {
    int w = textWidth(toastMsg) + 6;
    lo.fillRect(60 - w / 2, 53, w, 11, 0);
    lo.drawRect(60 - w / 2, 53, w, 11, C565(gSettings.blobColor));
    drawText(lo, toastMsg, 60, 55, Pal::WHITE, FONT_BIG, 1, Align::Center);
  }
  ledPresent(lo, canvas);
  canvas.pushSprite(0, 0);
}

void setup() {
  Serial.begin(115200);
  storageBegin();

  tft.init();
  tft.setRotation(1);  // landscape
  tft.setBrightness(gSettings.brightness);
  tft.fillScreen(TFT_BLACK);

  canvas.setPsram(true);
  canvas.setColorDepth(16);
  if (!canvas.createSprite(SCREEN_W, SCREEN_H)) {
    tft.setTextColor(TFT_RED);
    tft.drawString("No PSRAM? Need ESP32-S3 N16R8", 10, 10);
    while (true) delay(1000);
  }
  canvas.fillScreen(0);
  lo.setColorDepth(16);
  lo.createSprite(LW, LH);

  pinMode(PIN_BUZZER, OUTPUT);
  Knob::begin();
  gBlob.begin(SCREEN_W / 2, FLOOR_Y, SCREEN_W);
  applyBlobColor();
  netBegin();
  showToast("HI! I'M BLOB", 3000);
}

void loop() {
  static uint32_t last = millis();
  uint32_t now = millis();
  float dt = (now - last) / 1000.0f;
  last = now;

  netLoop();
  handleTouch(now);
  handleKnob();
  for (auto* s : screens) s->update(dt);
  petLife(dt, now);
  nightAndBrightness();
  gBlob.update(dt);
  if (trans < 1.0f) trans = fminf(1.0f, trans + dt / 0.28f);
  render(now);

  // cap the frame rate (the panel push takes most of the frame anyway)
  uint32_t spent = millis() - now;
  const uint32_t frame = 1000 / TARGET_FPS;
  if (spent < frame) delay(frame - spent);
}
