// Shared app state: settings, pet stats, to-dos, weather, time helpers.
#pragma once
#include <Arduino.h>
#include <time.h>

// ---------------- Settings (saved to flash) ----------------
struct Settings {
  char city[48] = "";          // empty = detect from internet (IP location)
  float lat = NAN, lon = NAN;  // resolved from city
  char place[48] = "";         // label shown on screen, e.g. "London, UK"
  bool use24h = true;
  bool fahrenheit = false;
  uint32_t blobColor = 0x5EE6B0;  // RGB888
  char blobName[20] = "Blob";
  uint8_t focusMin = 25;
  uint8_t breakMin = 5;
  uint8_t brightness = 200;  // 10-255
  bool nightDim = true;      // dim + blob sleeps 22:00-07:00
};

// ---------------- Pet stats (saved to flash) ----------------
struct Stats {
  uint32_t born = 0;   // unix time of first boot with internet time
  float hunger = 20;   // 0 = full, 100 = starving
  float happy = 80;    // 0-100
  float energy = 90;   // 0-100
  uint32_t pets = 0, flings = 0, snacks = 0, steps = 0;
};

// ---------------- To-dos (saved to flash) ----------------
constexpr int MAX_TODOS = 8;
struct Todo {
  char text[48];
  bool done;
};
struct TodoList {
  uint8_t count = 0;
  Todo items[MAX_TODOS];
};

// ---------------- Weather (filled by the network task) ----------------
struct DayForecast {
  float hiC, loC;
  int code;
};
struct Weather {
  bool valid = false;
  float tempC = 0, feelsC = 0, windKmh = 0;
  int humidity = 0, code = 0;
  bool isDay = true;
  DayForecast days[4];
  int32_t utcOffset = 0;  // seconds, for the chosen city
  uint32_t fetchedMs = 0;
};

extern Settings gSettings;
extern Stats gStats;
extern TodoList gTodos;
extern Weather gWeather;
extern SemaphoreHandle_t gDataMutex;  // guards gWeather + location fields

// Storage (Storage.cpp)
void storageBegin();
void saveSettings();
void saveStats();
void saveTodos();

// Time helpers (Net.cpp)
bool timeValid();
bool localTime(struct tm& out);  // local time of the chosen city
time_t unixNow();

// Network (Net.cpp)
void netBegin();
void netLoop();          // call from loop(): WiFi portal + web server
void netRequestLocationUpdate();  // after city changed
bool netConnected();
const char* netStatusText();
String netIp();

// Web settings page (WebUI.cpp)
void webBegin();
void webLoop();

// UI helpers (main.cpp)
void showToast(const char* msg, uint32_t ms = 2500);
void beep(int freq, int ms);
void applyBlobColor();

// Units
inline float toUserTemp(float c) { return gSettings.fahrenheit ? c * 9.0f / 5.0f + 32.0f : c; }
inline const char* tempUnit() { return gSettings.fahrenheit ? "F" : "C"; }

// Weather code -> words
const char* weatherText(int code);
