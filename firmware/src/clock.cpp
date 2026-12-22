#include "clock.h"

#include <cstdio>

namespace {
uint64_t g_base_epoch = 0;
uint32_t g_base_uptime_ms = 0;
ClockStatus g_status = ClockStatus::Unsynced;
}  // namespace

void clock_init(uint64_t epoch_s, ClockStatus status, uint32_t uptime_ms) {
  g_base_epoch = epoch_s;
  g_base_uptime_ms = uptime_ms;
  g_status = status;
}

void clock_set_synced(uint64_t epoch_s, uint32_t uptime_ms) {
  g_base_epoch = epoch_s;
  g_base_uptime_ms = uptime_ms;
  g_status = ClockStatus::Synced;
}

uint64_t clock_epoch_at(uint32_t uptime_ms) {
  const uint32_t elapsed_ms = uptime_ms >= g_base_uptime_ms
                                  ? uptime_ms - g_base_uptime_ms
                                  : 0;
  return g_base_epoch + static_cast<uint64_t>(elapsed_ms / 1000UL);
}

ClockStatus clock_get_status() { return g_status; }

std::string clock_format_utc(uint64_t epoch_s) {
  const uint32_t days = static_cast<uint32_t>(epoch_s / 86400ULL);
  const uint32_t seconds_of_day = static_cast<uint32_t>(epoch_s % 86400ULL);

  // Conversion jours civils -> date grégorienne (algorithme de Hinnant).
  const int64_t z = static_cast<int64_t>(days) + 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const uint32_t doe = static_cast<uint32_t>(z - era * 146097);
  const uint32_t yoe =
      (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int64_t year = static_cast<int64_t>(yoe) + era * 400;
  const uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const uint32_t mp = (5 * doy + 2) / 153;
  const uint32_t day = doy - (153 * mp + 2) / 5 + 1;
  const uint32_t month = mp + (mp < 10 ? 3 : -9);
  year += (month <= 2);

  char buffer[64];
  std::snprintf(buffer, sizeof(buffer), "%04lld-%02u-%02uT%02u:%02u:%02uZ",
                static_cast<long long>(year), static_cast<unsigned>(month),
                static_cast<unsigned>(day),
                static_cast<unsigned>(seconds_of_day / 3600),
                static_cast<unsigned>((seconds_of_day % 3600) / 60),
                static_cast<unsigned>(seconds_of_day % 60));
  return buffer;
}
