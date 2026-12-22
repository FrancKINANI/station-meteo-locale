#include "simulation.h"

SimSnapshot simulation_generate(uint32_t cycle_index) {
  SimSnapshot snapshot;
  Measurements& m = snapshot.measurements;

  const float phase = static_cast<float>(cycle_index % 24U) / 23.0f;
  m.has_temperature_c = true;
  m.temperature_c = 18.0f + 4.0f * phase;
  m.has_humidity_pct = true;
  m.humidity_pct = 60.0f + 15.0f * (1.0f - phase);

  const uint32_t light_step = cycle_index % 10U;
  m.has_light_adc_raw = true;
  m.light_adc_raw = 300 + static_cast<int>(light_step) * 250;
  m.has_light_relative = true;
  m.light_relative = static_cast<float>(light_step) / 9.0f;

  const bool rain = (cycle_index % 12U) >= 10U;
  m.has_rain_detected = true;
  m.rain_detected = rain;
  m.has_rain_plate_adc = true;
  m.rain_plate_adc = rain ? 900 : 3200;

  m.has_gas_adc_raw = true;
  m.gas_adc_raw = 400 + static_cast<int>(cycle_index % 7U) * 25;

  snapshot.has_rssi_dbm = true;
  snapshot.rssi_dbm = -55;
  return snapshot;
}
