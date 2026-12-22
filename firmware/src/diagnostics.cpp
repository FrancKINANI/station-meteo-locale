#include "diagnostics.h"

namespace {

struct SensorState {
  bool enabled = false;
  bool pending = false;
  bool last_ok = false;
  uint32_t errors = 0;
};

SensorState g_states[4];

SensorState& state_for(SensorKind kind) {
  return g_states[static_cast<uint8_t>(kind)];
}

}  // namespace

void diagnostics_init(bool dht11_enabled, bool rain_enabled, bool ldr_enabled,
                      bool gas_enabled, bool gas_pending) {
  g_states[static_cast<uint8_t>(SensorKind::Dht11)] = {dht11_enabled, false, false, 0};
  g_states[static_cast<uint8_t>(SensorKind::Rain)] = {rain_enabled, false, false, 0};
  g_states[static_cast<uint8_t>(SensorKind::Ldr)] = {ldr_enabled, false, false, 0};
  g_states[static_cast<uint8_t>(SensorKind::Gas)] = {
      gas_enabled && !gas_pending, gas_enabled && gas_pending, false, 0};
}

void diagnostics_record(SensorKind kind, bool ok) {
  SensorState& state = state_for(kind);
  if (!state.enabled) {
    return;
  }
  if (ok) {
    state.last_ok = true;
  } else {
    state.last_ok = false;
    state.errors++;
  }
}

uint32_t diagnostics_read_errors() {
  uint32_t total = 0;
  for (const SensorState& state : g_states) {
    total += state.errors;
  }
  return total;
}

SensorHealth diagnostics_health(SensorKind kind) {
  const SensorState& state = state_for(kind);
  if (kind == SensorKind::Gas && state.pending) {
    return SensorHealth::PendingIdentification;
  }
  if (!state.enabled) {
    return SensorHealth::Disabled;
  }
  return state.last_ok ? SensorHealth::Ok : SensorHealth::Error;
}

SensorStatus diagnostics_sensor_status() {
  uint32_t active = 0;
  uint32_t ok = 0;
  for (SensorKind kind :
       {SensorKind::Dht11, SensorKind::Rain, SensorKind::Ldr, SensorKind::Gas}) {
    const SensorState& state = state_for(kind);
    if (!state.enabled) {
      continue;
    }
    active++;
    if (state.last_ok) {
      ok++;
    }
  }
  if (active == 0 || ok == 0) {
    return SensorStatus::Error;
  }
  return ok == active ? SensorStatus::Ok : SensorStatus::Partial;
}

Quality diagnostics_build_quality(ClockStatus clock_status) {
  Quality quality;
  quality.read_errors = diagnostics_read_errors();
  quality.sensor_status = diagnostics_sensor_status();
  quality.clock_status = clock_status;
  quality.sensor_health.dht11 = diagnostics_health(SensorKind::Dht11);
  quality.sensor_health.mh_rd = diagnostics_health(SensorKind::Rain);
  quality.sensor_health.ldr = diagnostics_health(SensorKind::Ldr);
  quality.sensor_health.gas = diagnostics_health(SensorKind::Gas);
  return quality;
}
