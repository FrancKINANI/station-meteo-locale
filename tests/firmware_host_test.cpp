// Test hôte des modules firmware sans dépendance Arduino (T-013).
// Les assertions couvrent le rejet des valeurs aberrantes et les états de
// diagnostic ; stdout émet des messages telemetry-v1 simulés à valider côté
// Python contre le JSON Schema.
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>

#include "aggregation.h"
#include "clock.h"
#include "diagnostics.h"
#include "identity.h"
#include "model.h"
#include "simulation.h"
#include "validation.h"

namespace {

void test_validation() {
  assert(validate_temperature_c(18.2f));
  assert(validate_temperature_c(-40.0f));
  assert(validate_temperature_c(60.0f));
  assert(!validate_temperature_c(-40.1f));
  assert(!validate_temperature_c(60.1f));
  assert(!validate_temperature_c(std::numeric_limits<float>::quiet_NaN()));
  assert(!validate_temperature_c(std::numeric_limits<float>::infinity()));

  assert(validate_humidity_pct(0.0f));
  assert(validate_humidity_pct(100.0f));
  assert(!validate_humidity_pct(-0.1f));
  assert(!validate_humidity_pct(100.1f));
  assert(!validate_humidity_pct(std::numeric_limits<float>::quiet_NaN()));

  assert(validate_adc_raw(0));
  assert(validate_adc_raw(4095));
  assert(!validate_adc_raw(-1));
  assert(!validate_adc_raw(4096));

  assert(validate_light_relative(0.0f));
  assert(validate_light_relative(1.0f));
  assert(!validate_light_relative(-0.01f));
  assert(!validate_light_relative(1.01f));
  assert(!validate_light_relative(std::numeric_limits<float>::quiet_NaN()));
}

void test_diagnostics_partial_and_failures() {
  diagnostics_init(true, true, true, false, false);
  diagnostics_record(SensorKind::Dht11, true);
  diagnostics_record(SensorKind::Rain, true);
  diagnostics_record(SensorKind::Ldr, false);

  assert(diagnostics_health(SensorKind::Dht11) == SensorHealth::Ok);
  assert(diagnostics_health(SensorKind::Rain) == SensorHealth::Ok);
  assert(diagnostics_health(SensorKind::Ldr) == SensorHealth::Error);
  assert(diagnostics_health(SensorKind::Gas) == SensorHealth::Disabled);
  assert(diagnostics_read_errors() == 1);
  assert(diagnostics_sensor_status() == SensorStatus::Partial);

  const Quality quality = diagnostics_build_quality(ClockStatus::Synced);
  assert(quality.sensor_status == SensorStatus::Partial);
  assert(quality.clock_status == ClockStatus::Synced);
  assert(quality.read_errors == 1);

  diagnostics_init(true, false, false, false, false);
  diagnostics_record(SensorKind::Dht11, false);
  assert(diagnostics_sensor_status() == SensorStatus::Error);
  assert(diagnostics_read_errors() == 1);

  diagnostics_init(true, true, true, true, true);
  assert(diagnostics_health(SensorKind::Gas) ==
         SensorHealth::PendingIdentification);
  diagnostics_record(SensorKind::Gas, false);
  assert(diagnostics_read_errors() == 0);

  diagnostics_init(true, true, true, false, true);
  assert(diagnostics_health(SensorKind::Gas) == SensorHealth::Disabled);
}

void test_identity_and_clock() {
  identity_init(0x1a2b3c4d);
  assert(identity_boot_id() == "1a2b3c4d");
  assert(identity_next_seq() == 0);
  assert(identity_next_seq() == 1);

  clock_init(0ULL, ClockStatus::Unsynced, 0);
  assert(clock_format_utc(clock_epoch_at(0)) == "1970-01-01T00:00:00Z");
  assert(clock_get_status() == ClockStatus::Unsynced);

  clock_set_synced(1767225600ULL, 1000);
  assert(clock_get_status() == ClockStatus::Synced);
  assert(clock_epoch_at(61000) == 1767225660ULL);
  assert(clock_format_utc(clock_epoch_at(61000)) ==
         "2026-01-01T00:01:00Z");
}

void test_minimal_message_has_no_invented_measurement() {
  TelemetryMessage message;
  message.station_id = "st-meteo-01";
  message.boot_id = "deadbeef";
  message.seq = 0;
  message.ts_utc = "2026-01-01T00:00:00Z";
  message.ts_uptime_ms = 0;
  message.is_sim = false;
  message.fw = "0.1.0-t013";
  message.quality.read_errors = 0;
  message.quality.sensor_status = SensorStatus::Error;
  message.quality.clock_status = ClockStatus::Unsynced;
  message.quality.sensor_health.dht11 = SensorHealth::Error;
  message.quality.sensor_health.mh_rd = SensorHealth::Disabled;
  message.quality.sensor_health.ldr = SensorHealth::Disabled;
  message.quality.sensor_health.gas = SensorHealth::Disabled;

  const std::string payload = serialize_telemetry(message);
  assert(payload.find("\"measurements\":{}") != std::string::npos);
  assert(payload.find("\"src\":\"real\"") != std::string::npos);
  assert(payload.find("temperature_c") == std::string::npos);
  assert(payload.find("gas_adc_raw") == std::string::npos);
  assert(payload.find("lux") == std::string::npos);
}

void emit_simulated_messages() {
  identity_init(0x1a2b3c4d);
  clock_init(1767225600ULL, ClockStatus::Synced, 0);
  diagnostics_init(true, true, true, true, false);

  for (uint32_t cycle = 0; cycle < 3; cycle++) {
    SimSnapshot snapshot = simulation_generate(cycle);
    diagnostics_record(SensorKind::Dht11, true);
    diagnostics_record(SensorKind::Rain, true);
    diagnostics_record(SensorKind::Ldr, true);
    diagnostics_record(SensorKind::Gas, true);

    const uint32_t uptime_ms = cycle * 5000UL;
    TelemetryMessage message;
    message.station_id = "sim-01";
    message.boot_id = identity_boot_id();
    message.seq = identity_next_seq();
    message.ts_utc = clock_format_utc(clock_epoch_at(uptime_ms));
    message.ts_uptime_ms = uptime_ms;
    message.is_sim = true;
    message.fw = "0.1.0-t013";
    message.measurements = snapshot.measurements;
    message.quality = diagnostics_build_quality(clock_get_status());
    message.quality.has_rssi_dbm = snapshot.has_rssi_dbm;
    message.quality.rssi_dbm = snapshot.rssi_dbm;

    std::cout << serialize_telemetry(message) << '\n';
  }
}

}  // namespace

int main() {
  test_validation();
  test_diagnostics_partial_and_failures();
  test_identity_and_clock();
  test_minimal_message_has_no_invented_measurement();
  emit_simulated_messages();
  return 0;
}
