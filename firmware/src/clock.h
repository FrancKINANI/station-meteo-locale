#pragma once

#include <cstdint>
#include <string>

#include "model.h"

// Horloge UTC : en l'absence de NTP (T-014), l'état est explicitement
// unsynced et l'horodatage reste une donnée lisible, pas une vérité serveur.
void clock_init(uint64_t epoch_s, ClockStatus status, uint32_t uptime_ms);
void clock_set_synced(uint64_t epoch_s, uint32_t uptime_ms);
uint64_t clock_epoch_at(uint32_t uptime_ms);
ClockStatus clock_get_status();
std::string clock_format_utc(uint64_t epoch_s);
