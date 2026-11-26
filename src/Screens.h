// The pages you swipe / turn the knob through.
// All coordinates are in LEDs (the 120 x 80 pixel grid), not screen pixels.
#pragma once
#include "Led.h"
#include "Blob.h"
#include "App.h"

class Screen {
 public:
  virtual ~Screen() {}
  // ox = horizontal offset (in LEDs) while sliding between screens.
  virtual void draw(Canvas& g, int ox) = 0;
  virtual void update(float dt) {}     // runs every frame, even when hidden
  virtual void onTap(int x, int y) {}
  virtual void onLongPress(int x, int y) {}
  virtual void onKnobPress() {}        // pressing the knob on this screen
};

class ClockScreen : public Screen {
 public:
  void draw(Canvas& g, int ox) override;
  void onLongPress(int x, int y) override { showInfo = !showInfo; }
  void onTap(int x, int y) override { showInfo = false; }
 private:
  bool showInfo = false;
};

class WeatherScreen : public Screen {
 public:
  void draw(Canvas& g, int ox) override;
};

class PomodoroScreen : public Screen {
 public:
  explicit PomodoroScreen(Blob& b) : blob(b) {}
  void draw(Canvas& g, int ox) override;
  void update(float dt) override;
  void onTap(int x, int y) override { toggle(); }
  void onLongPress(int x, int y) override { reset(); }
  void onKnobPress() override { toggle(); }
 private:
  Blob& blob;
  bool running = false, onBreak = false;
  float left = -1;  // seconds left; -1 = not started
  int done = 0;
  void toggle();
  void reset();
  float total() const;
};

class CalendarScreen : public Screen {
 public:
  void draw(Canvas& g, int ox) override;
  void onTap(int x, int y) override;
  void onKnobPress() override { monthShift = 0; }
 private:
  int monthShift = 0;
};

class StatsScreen : public Screen {
 public:
  explicit StatsScreen(Blob& b) : blob(b) {}
  void draw(Canvas& g, int ox) override;
  void onTap(int x, int y) override;
  void onKnobPress() override { feed(); }
 private:
  Blob& blob;
  void feed();
};

class TodoScreen : public Screen {
 public:
  void draw(Canvas& g, int ox) override;
  void onTap(int x, int y) override;
 private:
  static constexpr int ROWS = 4;
  int rowIndex[ROWS] = {-1, -1, -1, -1};
  int scroll = 0;
};

void drawWeatherIcon(Canvas& g, int x, int y, int size, int code, bool isDay);
