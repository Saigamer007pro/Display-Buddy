// WiFi setup, internet time, location and weather.
//
// - WiFi: first boot opens a hotspot "DisplayBuddy-Setup". Join it with your
//   phone, pick your WiFi, done. It remembers it after that.
// - Time: NTP (UTC) + the UTC offset of the chosen city (from Open-Meteo).
// - Location: the city you type on the settings page, or a guess from your
//   internet connection if you leave it empty.
// - Weather: Open-Meteo (free, no API key) every 15 minutes.
//
// Network calls are slow, so they run in their own task on core 0 and never
// freeze the blob animation (which runs on core 1).
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <WiFiManager.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include "App.h"
#include "config.h"

static WiFiManager wm;
static volatile bool locationDirty = true;
static volatile bool weatherDirty = true;
static bool mdnsStarted = false;
static char statusText[64] = "Starting WiFi...";

bool netConnected() { return WiFi.status() == WL_CONNECTED; }
const char* netStatusText() { return statusText; }
String netIp() { return netConnected() ? WiFi.localIP().toString() : String(MDNS_NAME ".local"); }
void netRequestLocationUpdate() { locationDirty = true; }

time_t unixNow() { return time(nullptr); }
bool timeValid() { return unixNow() > 1700000000; }

bool localTime(struct tm& out) {
  if (!timeValid()) return false;
  time_t t = unixNow() + gWeather.utcOffset;
  gmtime_r(&t, &out);
  return true;
}

const char* weatherText(int c) {
  if (c == 0) return "Clear sky";
  if (c == 1) return "Mostly clear";
  if (c == 2) return "Partly cloudy";
  if (c == 3) return "Cloudy";
  if (c == 45 || c == 48) return "Foggy";
  if (c >= 51 && c <= 57) return "Drizzle";
  if (c >= 61 && c <= 67) return c >= 65 ? "Heavy rain" : "Rain";
  if (c >= 71 && c <= 77) return "Snow";
  if (c >= 80 && c <= 82) return "Showers";
  if (c == 85 || c == 86) return "Snow showers";
  if (c >= 95) return "Thunderstorm";
  return "Weather";
}

static String urlEncode(const char* s) {
  String out;
  const char* hex = "0123456789ABCDEF";
  for (; *s; s++) {
    char c = *s;
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.') out += c;
    else if (c == ' ') out += "%20";
    else { out += '%'; out += hex[(c >> 4) & 0xF]; out += hex[c & 0xF]; }
  }
  return out;
}

static bool getJson(const String& url, JsonDocument& doc) {
  HTTPClient http;
  WiFiClientSecure secure;
  WiFiClient plain;
  bool https = url.startsWith("https");
  if (https) {
    secure.setInsecure();  // public weather data; skip certificate pinning
    http.begin(secure, url);
  } else {
    http.begin(plain, url);
  }
  http.setTimeout(8000);
  int code = http.GET();
  bool ok = false;
  if (code == 200) ok = !deserializeJson(doc, http.getString());
  http.end();
  return ok;
}

// City name -> lat/lon. Empty city -> guess from internet connection.
static bool resolveLocation() {
  char city[48];
  xSemaphoreTake(gDataMutex, portMAX_DELAY);
  snprintf(city, sizeof(city), "%s", gSettings.city);
  xSemaphoreGive(gDataMutex);

  JsonDocument doc;
  float lat, lon;
  char place[48];
  if (city[0]) {
    String url = "https://geocoding-api.open-meteo.com/v1/search?count=1&language=en&format=json&name=" + urlEncode(city);
    if (!getJson(url, doc) || doc["results"].isNull() || doc["results"].size() == 0) {
      snprintf(statusText, sizeof(statusText), "Can't find city \"%s\"", city);
      return false;
    }
    JsonObject r = doc["results"][0];
    lat = r["latitude"];
    lon = r["longitude"];
    const char* cc = r["country_code"] | "";
    snprintf(place, sizeof(place), "%s%s%s", (const char*)(r["name"] | city), cc[0] ? ", " : "", cc);
  } else {
    if (!getJson("http://ip-api.com/json/?fields=status,city,countryCode,lat,lon", doc) ||
        strcmp(doc["status"] | "", "success") != 0) {
      snprintf(statusText, sizeof(statusText), "Can't detect location");
      return false;
    }
    lat = doc["lat"];
    lon = doc["lon"];
    snprintf(place, sizeof(place), "%s, %s", (const char*)(doc["city"] | "?"), (const char*)(doc["countryCode"] | ""));
  }
  xSemaphoreTake(gDataMutex, portMAX_DELAY);
  gSettings.lat = lat;
  gSettings.lon = lon;
  snprintf(gSettings.place, sizeof(gSettings.place), "%s", place);
  xSemaphoreGive(gDataMutex);
  return true;
}

static bool fetchWeather() {
  float lat, lon;
  xSemaphoreTake(gDataMutex, portMAX_DELAY);
  lat = gSettings.lat;
  lon = gSettings.lon;
  xSemaphoreGive(gDataMutex);
  if (isnan(lat) || isnan(lon)) return false;

  char url[400];
  snprintf(url, sizeof(url),
           "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m,is_day"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=auto&forecast_days=4",
           lat, lon);
  JsonDocument doc;
  if (!getJson(url, doc)) {
    snprintf(statusText, sizeof(statusText), "Weather server didn't answer");
    return false;
  }
  Weather w;
  JsonObject cur = doc["current"];
  w.tempC = cur["temperature_2m"] | 0.0f;
  w.feelsC = cur["apparent_temperature"] | 0.0f;
  w.humidity = cur["relative_humidity_2m"] | 0;
  w.windKmh = cur["wind_speed_10m"] | 0.0f;
  w.code = cur["weather_code"] | 0;
  w.isDay = (cur["is_day"] | 1) == 1;
  JsonObject d = doc["daily"];
  for (int i = 0; i < 4; i++) {
    w.days[i].hiC = d["temperature_2m_max"][i] | 0.0f;
    w.days[i].loC = d["temperature_2m_min"][i] | 0.0f;
    w.days[i].code = d["weather_code"][i] | 0;
  }
  w.utcOffset = doc["utc_offset_seconds"] | 0;
  w.valid = true;
  w.fetchedMs = millis();
  xSemaphoreTake(gDataMutex, portMAX_DELAY);
  gWeather = w;
  xSemaphoreGive(gDataMutex);
  return true;
}

static void netTask(void*) {
  bool timeStarted = false;
  uint32_t lastWeather = 0;
  for (;;) {
    if (netConnected()) {
      if (!timeStarted) {
        configTime(0, 0, "pool.ntp.org", "time.google.com");
        timeStarted = true;
      }
      if (locationDirty) {
        if (resolveLocation()) {
          locationDirty = false;
          weatherDirty = true;
          xSemaphoreTake(gDataMutex, portMAX_DELAY);
          saveSettings();
          xSemaphoreGive(gDataMutex);
        } else {
          vTaskDelay(pdMS_TO_TICKS(20000));  // try again later
        }
      }
      if (!locationDirty && (weatherDirty || millis() - lastWeather > WEATHER_REFRESH_MS || lastWeather == 0)) {
        if (fetchWeather()) {
          weatherDirty = false;
          lastWeather = millis();
          snprintf(statusText, sizeof(statusText), "Online");
        } else {
          vTaskDelay(pdMS_TO_TICKS(20000));
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void netBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(MDNS_NAME);
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(0);
  wm.setTitle("Display Buddy");
  if (wm.autoConnect(WIFI_SETUP_AP_NAME)) {
    snprintf(statusText, sizeof(statusText), "Connected");
  } else {
    snprintf(statusText, sizeof(statusText), "Join WiFi \"" WIFI_SETUP_AP_NAME "\" to set up");
  }
  xTaskCreatePinnedToCore(netTask, "net", 12288, nullptr, 1, nullptr, 0);
}

void netLoop() {
  wm.process();
  if (netConnected() && !mdnsStarted) {
    if (MDNS.begin(MDNS_NAME)) MDNS.addService("http", "tcp", 80);
    mdnsStarted = true;
    webBegin();
    if (strcmp(statusText, "Online") != 0) snprintf(statusText, sizeof(statusText), "Connected - getting weather");
  }
  if (mdnsStarted) webLoop();
}
