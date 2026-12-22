#include <Arduino.h>
#include <esp_system.h>

#include "acquisition.h"
#include "aggregation.h"
#include "clock.h"
#include "config/settings.h"
#include "identity.h"
#include "mqtt_publisher.h"

namespace {
uint32_t g_cycle_index = 0;
uint32_t g_last_cycle_ms = 0;
bool g_published = false;

const char* reset_reason_text(esp_reset_reason_t reason) {
  switch (reason) {
    case ESP_RST_POWERON:
      return "poweron";
    case ESP_RST_EXT:
      return "external";
    case ESP_RST_SW:
      return "software";
    case ESP_RST_PANIC:
      return "panic";
    case ESP_RST_INT_WDT:
      return "int_wdt";
    case ESP_RST_TASK_WDT:
      return "task_wdt";
    case ESP_RST_WDT:
      return "wdt";
    case ESP_RST_DEEPSLEEP:
      return "deepsleep";
    case ESP_RST_BROWNOUT:
      return "brownout";
    default:
      return "unknown";
  }
}
}  // namespace

void setup() {
  Serial.begin(115200);

#if SIM_MODE
  delay(50);
#else
  // Laisse le DHT11 et l'alimentation se stabiliser après le reset USB.
  delay(2000);
#endif

  identity_init(esp_random());
#if SIM_MODE
  clock_init(1767225600ULL, ClockStatus::Synced, 0);
#else
  clock_init(0ULL, ClockStatus::Unsynced, 0);
#endif
  acquisition_init();

  Serial.println("# station-meteo firmware " FW_VERSION);
  Serial.print("# reset_reason=");
  Serial.println(reset_reason_text(esp_reset_reason()));
}

void loop() {
  const uint32_t now = millis();
  const uint32_t interval_ms =
      static_cast<uint32_t>(SAMPLE_INTERVAL_S) * 1000UL;
  if (!g_published || (now - g_last_cycle_ms) >= interval_ms) {
    const TelemetryMessage message =
        acquisition_build_cycle(g_cycle_index, now, now);
    const std::string payload = serialize_telemetry(message);
    mqtt_publisher_publish(message, payload);
    g_last_cycle_ms = now;
    g_cycle_index++;
    g_published = true;
  }
  // Boucle non bloquante : laisse respirer le scheduler et le watchdog.
  delay(10);
}
