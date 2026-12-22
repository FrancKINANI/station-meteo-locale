#include "dht11.h"

#include <Arduino.h>
#include <DHT.h>

#include <cmath>

#include "../config/pins.h"
#include "../config/settings.h"

namespace {
DHT g_dht(DHT_PIN, DHT11);
uint32_t g_last_read_ms = 0;
bool g_has_read = false;
}  // namespace

void dht11_init() { g_dht.begin(); }

DhtReading dht11_read(uint32_t now_ms) {
  DhtReading reading;
  if (g_has_read && (now_ms - g_last_read_ms) < DHT_MIN_INTERVAL_MS) {
    return reading;
  }
  g_has_read = true;
  g_last_read_ms = now_ms;

  const float temperature = g_dht.readTemperature();
  const float humidity = g_dht.readHumidity();
  if (std::isnan(temperature) || std::isnan(humidity)) {
    return reading;
  }
  reading.ok = true;
  reading.temperature_c = temperature;
  reading.humidity_pct = humidity;
  return reading;
}
