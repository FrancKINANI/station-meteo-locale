#pragma once

#include <cstdint>

#include "model.h"

void acquisition_init();
TelemetryMessage acquisition_build_cycle(uint32_t cycle_index, uint32_t now_ms,
                                           uint32_t uptime_ms);
