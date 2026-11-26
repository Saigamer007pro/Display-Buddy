#include "Screens.h"
#include <math.h>
#include "Quotes.h"

extern Blob gBlob;

static const char* const WEEKDAYS[] = {"SUNDAY", "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY", "SATURDAY"};
static const char* const WD3[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
static const char* const MONTHS[] = {"JANUARY", "FEBRUARY", "MARCH",     "APRIL",   "MAY",      "JUNE",
                                     "JULY",    "AUGUST",   "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};

static uint32_t accent() { return gSettings.blobColor; }
static void dot(Canvas& g, int x, int y, uint32_t c) { g.drawPixel(x, y, C565(c)); }

// Row of LEDs, lit up to `frac`.
static void ledBar(Canvas& g, int x, int y, int w, int h, float frac, uint32_t on) {
  int lit = (int)lroundf(w * fminf(fmaxf(frac, 0), 1));
  g.fillRect(x, y, w, h, C565(Pal::FAINT));
  if (lit > 0) g.fillRect(x, y, lit, h, C565(on));
}

static void box(Canvas& g, int x, int y, int w, int h, uint32_t border) {
  g.fillRect(x, y, w, h, 0);
  g.drawRect(x, y, w, h, C565(border));
}

// Copy s into out, cut so it fits in maxW LEDs.
static void fit(char* out, size_t n, const char* s, int maxW, const PixelFont& f) {
  snprintf(out, n, "%s", s);
  size_t len = strlen(out);
  while (len > 0 && textWidth(out, f) > maxW) out[--len] = 0;
}

// Word-wrap with the big font. Returns the y after the last line.
static int wrap(Canvas& g, const char* s, int x, int y, int maxW, int maxLines, uint32_t col) {
  char line[64] = "", trial[64], word[32];
  int lines = 0;
  const char* p = s;
  while (*p && lines < maxLines) {
    while (*p == ' ') p++;
    int n = 0;
    while (*p && *p != ' ' && n < 31) word[n++] = *p++;
    word[n] = 0;
    if (!n) break;
    snprintf(trial, sizeof(trial), "%s%s%s", line, line[0] ? " " : "", word);
    if (textWidth(trial) > maxW && line[0]) {
      drawText(g, line, x, y, col);
      y += 8;
      lines++;
      snprintf(line, sizeof(line), "%s", word);
    } else {
      snprintf(line, sizeof(line), "%s", trial);
    }
  }
  if (line[0] && lines < maxLines) {
    drawText(g, line, x, y, col);
    y += 8;
  }
  return y;
}

static int temp(float c) { return (int)lroundf(toUserTemp(c)); }

// ------------------------------------------------------------------
// Pixel weather icons
// ------------------------------------------------------------------
static void cloud(Canvas& g, int x, int y, int s, uint32_t c) {
  uint16_t k = C565(c);
  g.fillCircle(x - s * 0.22f, y + s * 0.06f, s * 0.2f, k);
  g.fillCircle(x + s * 0.05f, y - s * 0.08f, s * 0.27f, k);
  g.fillCircle(x + s * 0.28f, y + s * 0.08f, s * 0.17f, k);
  g.fillRect(x - s * 0.4f, y + s * 0.08f, s * 0.8f, s * 0.2f, k);
}

static void sun(Canvas& g, int x, int y, int s) {
  uint16_t k = C565(Pal::YELLOW);
  int r = (int)fmaxf(1, s * 0.22f);
  g.fillCircle(x, y, r, k);
  for (int i = 0; i < 8; i++) {
    float a = i * (float)M_PI / 4;
    g.drawLine(x + cosf(a) * (r + 2), y + sinf(a) * (r + 2), x + cosf(a) * (r + 1 + s * 0.12f),
               y + sinf(a) * (r + 1 + s * 0.12f), k);
  }
}

static void moon(Canvas& g, int x, int y, int s) {
  g.fillCircle(x, y, s * 0.26f, C565(0xF2E6B0));
  g.fillCircle(x + s * 0.13f, y - s * 0.09f, s * 0.22f, 0);
}

void drawWeatherIcon(Canvas& g, int x, int y, int s, int code, bool isDay) {
  auto sky = [&](int ox, int oy) { isDay ? sun(g, x + ox, y + oy, s) : moon(g, x + ox, y + oy, s); };
  if (code == 0) { sky(0, 0); return; }
  if (code <= 2) { sky(-s * 0.2f, -s * 0.2f); cloud(g, x + s * 0.08f, y + s * 0.1f, s * 0.8f, Pal::WHITE); return; }
  if (code == 3) { cloud(g, x - s * 0.12f, y - s * 0.14f, s * 0.7f, Pal::DIM); cloud(g, x + s * 0.06f, y + s * 0.05f, s, Pal::WHITE); return; }
  if (code == 45 || code == 48) {
    for (int i = 0; i < 4; i++) g.drawFastHLine(x - s * 0.4f + (i & 1), y - s * 0.25f + i * s * 0.17f, s * 0.8f, C565(Pal::DIM));
    return;
  }
  bool snow = (code >= 71 && code <= 77) || code == 85 || code == 86;
  bool storm = code >= 95;
  cloud(g, x, y - s * 0.15f, s, storm ? Pal::DIM : Pal::WHITE);
  for (int i = 0; i < 3; i++) {
    int dx = x - s * 0.25f + i * s * 0.25f, dy = y + s * 0.22f;
    if (snow) dot(g, dx, dy + (i & 1), Pal::WHITE);
    else { dot(g, dx, dy, Pal::CYAN); dot(g, dx - 1, dy + 1 + (s > 12), Pal::CYAN); }
  }
  if (storm) { dot(g, x + 1, y + s * 0.12f, Pal::YELLOW); dot(g, x, y + s * 0.12f + 1, Pal::YELLOW); dot(g, x + 1, y + s * 0.12f + 2, Pal::YELLOW); }
}

// ------------------------------------------------------------------
// 1. Clock
// ------------------------------------------------------------------
void ClockScreen::draw(Canvas& g, int ox) {
  struct tm tm;
  bool ok = localTime(tm);
  int cx = 60 + ox;
  char buf[32];
  if (ok) {
    int hr = tm.tm_hour;
    if (!gSettings.use24h) hr = (hr % 12 == 0) ? 12 : hr % 12;
    snprintf(buf, sizeof(buf), gSettings.use24h ? "%02d:%02d" : "%d:%02d", hr, tm.tm_min);
  } else {
    snprintf(buf, sizeof(buf), "--:--");
  }
  bool colonOn = !ok || (tm.tm_sec & 1) == 0;  // blinking colon
  int w = textWidth(buf, FONT_BIG, 3);
  int tx = cx - w / 2;
  for (const char* p = buf; *p; p++) {
    char ch[2] = {*p, 0};
    if (*p != ':' || colonOn) drawText(g, ch, tx, 6, Pal::BLUE, FONT_BIG, 3);
    tx += textWidth(ch, FONT_BIG, 3) + 3;
  }

  if (ok) {
    if (!gSettings.use24h) drawText(g, tm.tm_hour < 12 ? "AM" : "PM", cx + w / 2 + 2, 6, Pal::DIM, FONT_TINY);
    // one LED per second
    for (int s = 0; s < 60; s++) dot(g, 30 + s, 30, s <= tm.tm_sec ? accent() : Pal::FAINT);
    drawText(g, WEEKDAYS[tm.tm_wday], cx, 35, Pal::PINK, FONT_BIG, 1, Align::Center);
    snprintf(buf, sizeof(buf), "%d %.3s %d", tm.tm_mday, MONTHS[tm.tm_mon], tm.tm_year + 1900);
    drawText(g, buf, cx, 45, Pal::DIM, FONT_BIG, 1, Align::Center);
  } else {
    char s[40];
    fit(s, sizeof(s), netStatusText(), 116, FONT_TINY);
    drawText(g, s, cx, 38, Pal::DIM, FONT_TINY, 1, Align::Center);
  }

  if (xSemaphoreTake(gDataMutex, 0) == pdTRUE) {
    if (gWeather.valid) {
      snprintf(buf, sizeof(buf), "%d`", temp(gWeather.tempC));
      drawText(g, buf, 117 + ox, 2, Pal::YELLOW, FONT_TINY, 1, Align::Right);
    }
    xSemaphoreGive(gDataMutex);
  }

  if (showInfo) {
    box(g, 6 + ox, 8, 108, 46, accent());
    drawText(g, "SETTINGS", cx, 12, Pal::WHITE, FONT_BIG, 1, Align::Center);
    char s[40];
    fit(s, sizeof(s), netStatusText(), 100, FONT_TINY);
    drawText(g, s, cx, 23, Pal::DIM, FONT_TINY, 1, Align::Center);
    drawText(g, netIp().c_str(), cx, 32, accent(), FONT_BIG, 1, Align::Center);
    drawText(g, "OR " MDNS_NAME ".LOCAL", cx, 44, Pal::DIM, FONT_TINY, 1, Align::Center);
  }
}

// ------------------------------------------------------------------
// 2. Weather
// ------------------------------------------------------------------
void WeatherScreen::draw(Canvas& g, int ox) {
  if (xSemaphoreTake(gDataMutex, pdMS_TO_TICKS(5)) != pdTRUE) return;
  Weather w = gWeather;
  char place[48];
  snprintf(place, sizeof(place), "%s", gSettings.place[0] ? gSettings.place : "FINDING YOU...");
  xSemaphoreGive(gDataMutex);

  char buf[48];
  fit(buf, sizeof(buf), place, 100, FONT_TINY);
  drawText(g, buf, 2 + ox, 2, Pal::DIM, FONT_TINY);
  if (!w.valid) {
    drawText(g, "LOADING...", 60 + ox, 24, Pal::WHITE, FONT_BIG, 1, Align::Center);
    fit(buf, sizeof(buf), netStatusText(), 116, FONT_TINY);
    drawText(g, buf, 60 + ox, 36, Pal::DIM, FONT_TINY, 1, Align::Center);
    return;
  }
  drawWeatherIcon(g, 15 + ox, 22, 22, w.code, w.isDay);
  snprintf(buf, sizeof(buf), "%d`%s", temp(w.tempC), tempUnit());
  drawText(g, buf, 32 + ox, 9, Pal::YELLOW, FONT_BIG, 2);
  fit(buf, sizeof(buf), weatherText(w.code), 86, FONT_BIG);
  drawText(g, buf, 32 + ox, 26, Pal::WHITE);
  float wind = gSettings.fahrenheit ? w.windKmh * 0.621371f : w.windKmh;
  snprintf(buf, sizeof(buf), "HUM %d%%  WIND %d%s", w.humidity, (int)lroundf(wind), gSettings.fahrenheit ? "MPH" : "KMH");
  drawText(g, buf, 32 + ox, 35, Pal::DIM, FONT_TINY);
  snprintf(buf, sizeof(buf), "FEELS LIKE %d`", temp(w.feelsC));
  drawText(g, buf, 32 + ox, 41, Pal::DIM, FONT_TINY);

  struct tm tm;
  bool ok = localTime(tm);
  for (int i = 1; i <= 3; i++) {
    int x = ox + 2 + (i - 1) * 39;
    g.drawRect(x, 48, 37, 15, C565(Pal::FAINT));
    drawText(g, ok ? WD3[(tm.tm_wday + i) % 7] : "", x + 2, 50, Pal::PINK, FONT_TINY);
    snprintf(buf, sizeof(buf), "%d/%d", temp(w.days[i].hiC), temp(w.days[i].loC));
    drawText(g, buf, x + 2, 56, Pal::WHITE, FONT_TINY);
    drawWeatherIcon(g, x + 29, 55, 10, w.days[i].code, true);
  }
}

// ------------------------------------------------------------------
// 3. Pomodoro focus timer
// ------------------------------------------------------------------
float PomodoroScreen::total() const { return (onBreak ? gSettings.breakMin : gSettings.focusMin) * 60.0f; }

void PomodoroScreen::toggle() {
  if (left < 0) left = total();
  running = !running;
  beep(1800, 40);
}

void PomodoroScreen::reset() {
  running = false;
  onBreak = false;
  left = -1;
  showToast("TIMER RESET");
}

void PomodoroScreen::update(float dt) {
  if (!running) return;
  left -= dt;
  if (left > 0) return;
  if (!onBreak) {
    done++;
    onBreak = true;
    left = total();
    showToast("BREAK TIME!");
    blob.celebrate();
    beep(1400, 120);
    beep(1900, 160);
  } else {
    onBreak = false;
    left = -1;
    running = false;
    showToast("BREAK OVER");
    beep(1200, 200);
  }
}

void PomodoroScreen::draw(Canvas& g, int ox) {
  int cx = 60 + ox;
  float tot = total();
  float remain = left < 0 ? tot : left;
  uint32_t col = onBreak ? Pal::CYAN : Pal::PINK;
  char buf[16];
  drawText(g, onBreak ? "BREAK" : "FOCUS", cx, 5, col, FONT_BIG, 1, Align::Center);
  int s = (int)ceilf(remain);
  snprintf(buf, sizeof(buf), "%02d:%02d", s / 60, s % 60);
  drawText(g, buf, cx, 15, Pal::WHITE, FONT_BIG, 3, Align::Center);
  ledBar(g, 10 + ox, 40, 100, 2, 1.0f - remain / tot, col);
  const char* hint = running ? "TAP TO PAUSE" : (left < 0 ? "TAP TO START" : "PAUSED");
  drawText(g, hint, cx, 46, Pal::DIM, FONT_TINY, 1, Align::Center);
  snprintf(buf, sizeof(buf), "%d DONE", done);
  drawText(g, buf, 117 + ox, 2, Pal::YELLOW, FONT_TINY, 1, Align::Right);
  drawText(g, "HOLD=RESET", 2 + ox, 2, Pal::FAINT, FONT_TINY);
}

// ------------------------------------------------------------------
// 4. Calendar
// ------------------------------------------------------------------
static int dayOfWeek(int y, int m, int d) {  // 0 = Sunday, m = 1..12
  static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) y -= 1;
  return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}
static int daysIn(int y, int m) {
  static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  return (m == 2 && leap) ? 29 : d[m - 1];
}

void CalendarScreen::onTap(int x, int y) {
  if (y > 12) return;
  if (x < 30) monthShift--;
  else if (x > 90) monthShift++;
  else monthShift = 0;
}

void CalendarScreen::draw(Canvas& g, int ox) {
  struct tm tm;
  if (!localTime(tm)) {
    drawText(g, "WAITING FOR TIME", 60 + ox, 30, Pal::DIM, FONT_BIG, 1, Align::Center);
    return;
  }
  int m0 = tm.tm_mon + monthShift;
  int year = tm.tm_year + 1900 + (int)floorf(m0 / 12.0f);
  int month = ((m0 % 12) + 12) % 12 + 1;
  char buf[32];
  snprintf(buf, sizeof(buf), "%s %d", MONTHS[month - 1], year);
  drawText(g, buf, 60 + ox, 3, Pal::WHITE, FONT_BIG, 1, Align::Center);
  drawText(g, "<", 2 + ox, 3, Pal::DIM);
  drawText(g, ">", 117 + ox, 3, Pal::DIM, FONT_BIG, 1, Align::Right);

  static const char* const hdr[] = {"M", "T", "W", "T", "F", "S", "S"};
  const int colW = 16, x0 = 60 - 3 * colW + ox, y0 = 20, rowH = 7;
  for (int c = 0; c < 7; c++) drawText(g, hdr[c], x0 + c * colW, 13, c >= 5 ? Pal::PINK : Pal::DIM, FONT_TINY, 1, Align::Center);
  int first = (dayOfWeek(year, month, 1) + 6) % 7;  // Monday = 0
  int nd = daysIn(year, month);
  for (int d = 1; d <= nd; d++) {
    int idx = first + d - 1;
    int x = x0 + (idx % 7) * colW, y = y0 + (idx / 7) * rowH;
    snprintf(buf, sizeof(buf), "%d", d);
    if (monthShift == 0 && d == tm.tm_mday) {
      g.fillRect(x - 5, y - 1, 11, 7, C565(accent()));
      drawText(g, buf, x, y, 0x000000, FONT_TINY, 1, Align::Center);
    } else {
      drawText(g, buf, x, y, (idx % 7) >= 5 ? Pal::PINK : Pal::WHITE, FONT_TINY, 1, Align::Center);
    }
  }
}

// ------------------------------------------------------------------
// 5. Blob stats
// ------------------------------------------------------------------
static const int BTN_X = 82, BTN_W = 36, FEED_Y = 22, PLAY_Y = 34, BTN_H = 10;

static const char* moodWord() {
  switch (gBlob.mood()) {
    case Blob::Mood::Sleep: return "ZZZ";
    case Blob::Mood::Held: return "WHEEE!";
    case Blob::Mood::Dizzy: return "DIZZY";
    case Blob::Mood::Happy:
    case Blob::Mood::Celebrate: return "HAPPY!";
    case Blob::Mood::Eat: return "SNACK!";
    default: break;
  }
  if (gStats.hunger > 70) return "HUNGRY";
  if (gStats.energy < 25) return "SLEEPY";
  return "CHILL";
}

void StatsScreen::feed() {
  if (blob.hasFood()) return;
  blob.dropFood(random(60, 420));
}

void StatsScreen::onTap(int x, int y) {
  if (x < BTN_X - 2) return;
  if (y >= FEED_Y - 1 && y <= FEED_Y + BTN_H) feed();
  else if (y >= PLAY_Y - 1 && y <= PLAY_Y + BTN_H) {
    blob.celebrate();
    gStats.happy = fminf(100, gStats.happy + 6);
    gStats.energy = fmaxf(0, gStats.energy - 4);
  }
}

void StatsScreen::draw(Canvas& g, int ox) {
  char buf[48];
  fit(buf, sizeof(buf), gSettings.blobName, 80, FONT_BIG);
  // name at 2x if it fits
  if (textWidth(buf, FONT_BIG, 2) <= 80) drawText(g, buf, 2 + ox, 3, accent(), FONT_BIG, 2);
  else drawText(g, buf, 2 + ox, 6, accent());
  drawText(g, moodWord(), 117 + ox, 3, Pal::YELLOW, FONT_TINY, 1, Align::Right);

  time_t now = unixNow();
  if (gStats.born && now > (time_t)gStats.born) {
    uint32_t days = (now - gStats.born) / 86400;
    snprintf(buf, sizeof(buf), days ? "%u DAYS OLD" : "BORN TODAY", (unsigned)days);
  } else {
    snprintf(buf, sizeof(buf), "BRAND NEW");
  }
  drawText(g, buf, 2 + ox, 18, Pal::DIM, FONT_TINY);

  const char* labels[] = {"HAPPY", "FULL", "ENERGY"};
  float vals[] = {gStats.happy, 100 - gStats.hunger, gStats.energy};
  uint32_t cols[] = {Pal::PINK, Pal::ORANGE, Pal::BLUE};
  for (int i = 0; i < 3; i++) {
    int y = 25 + i * 7;
    drawText(g, labels[i], 2 + ox, y, Pal::DIM, FONT_TINY);
    ledBar(g, 27 + ox, y + 1, 50, 3, vals[i] / 100.0f, cols[i]);
  }

  box(g, BTN_X + ox, FEED_Y, BTN_W, BTN_H, Pal::ORANGE);
  drawText(g, "FEED", BTN_X + ox + BTN_W / 2, FEED_Y + 2, Pal::ORANGE, FONT_BIG, 1, Align::Center);
  box(g, BTN_X + ox, PLAY_Y, BTN_W, BTN_H, Pal::PINK);
  drawText(g, "PLAY", BTN_X + ox + BTN_W / 2, PLAY_Y + 2, Pal::PINK, FONT_BIG, 1, Align::Center);

  snprintf(buf, sizeof(buf), "PETS %u  FLINGS %u", (unsigned)gStats.pets, (unsigned)gStats.flings);
  drawText(g, buf, 2 + ox, 48, Pal::DIM, FONT_TINY);
  snprintf(buf, sizeof(buf), "SNACKS %u  HOPS %u", (unsigned)gStats.snacks, (unsigned)gStats.steps);
  drawText(g, buf, 2 + ox, 54, Pal::DIM, FONT_TINY);
}

// ------------------------------------------------------------------
// 6. Quote + to-do list
// ------------------------------------------------------------------
static const int TODO_Y = 31, TODO_ROW = 8;

void TodoScreen::onTap(int x, int y) {
  if (y < TODO_Y - 6 && x > 90 && gTodos.count > ROWS) {  // "+N" -> next page
    scroll = (scroll + ROWS) % gTodos.count;
    return;
  }
  for (int r = 0; r < ROWS; r++) {
    int i = rowIndex[r];
    if (i < 0) continue;
    int ry = TODO_Y + r * TODO_ROW;
    if (y >= ry - 1 && y < ry + TODO_ROW - 1) {
      gTodos.items[i].done = !gTodos.items[i].done;
      saveTodos();
      if (gTodos.items[i].done) {
        gBlob.pet();
        beep(2200, 30);
      }
      return;
    }
  }
}

void TodoScreen::draw(Canvas& g, int ox) {
  struct tm tm;
  int qi = localTime(tm) ? (tm.tm_yday + tm.tm_year) % QUOTE_COUNT : 0;
  g.fillRect(1 + ox, 3, 1, 21, C565(accent()));
  wrap(g, QUOTES[qi], 4 + ox, 3, 114, 3, Pal::WHITE);
  for (int x = 2; x < 118; x += 2) dot(g, x + ox, 27, Pal::FAINT);

  for (int r = 0; r < ROWS; r++) rowIndex[r] = -1;
  if (gTodos.count == 0) {
    drawText(g, "NO TO-DOS YET", 60 + ox, 34, Pal::DIM, FONT_BIG, 1, Align::Center);
    drawText(g, "ADD SOME AT " MDNS_NAME ".LOCAL", 60 + ox, 45, Pal::DIM, FONT_TINY, 1, Align::Center);
    return;
  }
  if (scroll >= gTodos.count) scroll = 0;
  if (gTodos.count > ROWS) {
    char more[12];
    snprintf(more, sizeof(more), "+%d >", gTodos.count - ROWS);
    drawText(g, more, 117 + ox, 21, accent(), FONT_TINY, 1, Align::Right);
  }
  char buf[48];
  for (int r = 0; r < ROWS && scroll + r < gTodos.count; r++) {
    int i = scroll + r;
    rowIndex[r] = i;
    const Todo& td = gTodos.items[i];
    int y = TODO_Y + r * TODO_ROW;
    uint32_t c = td.done ? accent() : Pal::DIM;
    g.drawRect(2 + ox, y + 1, 5, 5, C565(c));
    if (td.done) g.fillRect(3 + ox, y + 2, 3, 3, C565(c));
    fit(buf, sizeof(buf), td.text, 108, FONT_BIG);
    int w = drawText(g, buf, 10 + ox, y, td.done ? Pal::DIM : Pal::WHITE);
    if (td.done) g.drawFastHLine(10 + ox, y + 3, w, C565(Pal::DIM));
  }
}
