#include "weather.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WiFi.h>
#include "config.h"
#include "state.h"

static const char *describe(int code) {
  if (code <= 0) return "Clear";
  if (code <= 1) return "Mostly clear";
  if (code == 2) return "Partly cloudy";
  if (code == 3) return "Overcast";
  if (code <= 48) return "Fog";
  if (code <= 57) return "Drizzle";
  if (code <= 67) return "Rain";
  if (code <= 77) return "Snow";
  if (code <= 82) return "Showers";
  if (code <= 86) return "Snow showers";
  return "Thunderstorm";
}

static bool fetch(const String &url, JsonDocument &doc) {
  HTTPClient http;
  http.useHTTP10(true);  // no chunked replies
  http.setTimeout(8000);
  if (!http.begin(url)) return false;
  bool ok = http.GET() == 200 && !deserializeJson(doc, http.getStream());
  http.end();
  return ok;
}

static String encoded(const String &s) {
  String out;
  for (unsigned char c : s) {
    if (isalnum(c)) out += (char)c;
    else {
      char hex[4];
      snprintf(hex, sizeof(hex), "%%%02X", c);
      out += hex;
    }
  }
  return out;
}

// "Dublin" or "Dublin, IE" -> coordinates
static bool locate(const String &city, float &lat, float &lon) {
  int comma = city.indexOf(',');
  String name = comma < 0 ? city : city.substring(0, comma);
  String country = comma < 0 ? String() : city.substring(comma + 1);
  name.trim();
  country.trim();
  JsonDocument doc;
  if (!fetch("http://geocoding-api.open-meteo.com/v1/search?count=10&name=" + encoded(name), doc)) return false;
  for (JsonObject item : doc["results"].as<JsonArray>())
    if (country.isEmpty() || country.equalsIgnoreCase(item["country_code"] | "")) {
      lat = item["latitude"];
      lon = item["longitude"];
      return true;
    }
  return false;
}

void weatherPoll() {
  static uint32_t next = 0;
  static float lat, lon;
  static bool located = false;
  if (WiFi.status() != WL_CONNECTED || (int32_t)(millis() - next) < 0) return;
  next = millis() + 60000;  // retry in a minute unless this works
  if (!located) {
    Preferences prefs;
    prefs.begin("knob", true);
    String city = prefs.getString("city", DEFAULT_CITY);
    prefs.end();
    located = locate(city, lat, lon);
    if (!located) return;
  }
  JsonDocument doc;
  if (!fetch("http://api.open-meteo.com/v1/forecast?latitude=" + String(lat, 4) + "&longitude=" + String(lon, 4) +
             "&current=temperature_2m,weather_code"
             "&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max&timezone=auto&forecast_days=1", doc))
    return;
  if (!doc["current"]["temperature_2m"].is<float>()) return;
  std::lock_guard<std::mutex> g(state.lock);
  state.hasWeather = true;
  state.temp = lroundf(doc["current"]["temperature_2m"].as<float>());
  state.high = lroundf(doc["daily"]["temperature_2m_max"][0].as<float>());
  state.low = lroundf(doc["daily"]["temperature_2m_min"][0].as<float>());
  state.rain = doc["daily"]["precipitation_probability_max"][0] | 0;
  state.sky = describe(doc["current"]["weather_code"] | 0);
  state.version++;
  next = millis() + 900000;
}
