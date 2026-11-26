// Saves settings / stats / to-dos in the ESP32's flash (NVS).
#include <Preferences.h>
#include "App.h"

Settings gSettings;
Stats gStats;
TodoList gTodos;
Weather gWeather;
SemaphoreHandle_t gDataMutex = nullptr;

static Preferences prefs;
static const uint32_t SETTINGS_VERSION = 1;

void storageBegin() {
  gDataMutex = xSemaphoreCreateMutex();
  prefs.begin("buddy", false);
  if (prefs.getUInt("ver", 0) != SETTINGS_VERSION) {
    // First boot (or layout changed): keep defaults and write them.
    prefs.clear();
    prefs.putUInt("ver", SETTINGS_VERSION);
    saveSettings();
    saveStats();
    saveTodos();
    return;
  }
  if (prefs.getBytesLength("set") == sizeof(Settings)) prefs.getBytes("set", &gSettings, sizeof(Settings));
  if (prefs.getBytesLength("stats") == sizeof(Stats)) prefs.getBytes("stats", &gStats, sizeof(Stats));
  if (prefs.getBytesLength("todo") == sizeof(TodoList)) prefs.getBytes("todo", &gTodos, sizeof(TodoList));
  gSettings.city[sizeof(gSettings.city) - 1] = 0;
  gSettings.place[sizeof(gSettings.place) - 1] = 0;
  gSettings.blobName[sizeof(gSettings.blobName) - 1] = 0;
  if (gTodos.count > MAX_TODOS) gTodos.count = 0;
}

void saveSettings() { prefs.putBytes("set", &gSettings, sizeof(Settings)); }
void saveStats() { prefs.putBytes("stats", &gStats, sizeof(Stats)); }
void saveTodos() { prefs.putBytes("todo", &gTodos, sizeof(TodoList)); }
