#pragma once

#include <cstdint>

#include "model.h"

// Diagnostic par capteur : un échec isolé n'arrête pas la publication ; l'état
// courant et le compteur d'erreurs sont exposés dans quality.
void diagnostics_init(bool dht11_enabled, bool rain_enabled, bool ldr_enabled,
                      bool gas_enabled, bool gas_pending);
void diagnostics_record(SensorKind kind, bool ok);

uint32_t diagnostics_read_errors();
SensorStatus diagnostics_sensor_status();
SensorHealth diagnostics_health(SensorKind kind);
Quality diagnostics_build_quality(ClockStatus clock_status);
