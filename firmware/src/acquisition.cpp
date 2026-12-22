#include "acquisition.h"

#include "clock.h"
#include "config/settings.h"
#include "diagnostics.h"
#include "drivers/dht11.h"
#include "drivers/ldr.h"
#include "drivers/mq135.h"
#include "drivers/rain.h"
#include "identity.h"
#include "simulation.h"
#include "validation.h"

void acquisition_init() {
#if SIM_MODE
  diagnostics_init(true, true, true, true, false);
#else
  if (ENABLE_DHT11) {
    dht11_init();
  }
  if (ENABLE_LDR) {
    ldr_init();
  }
  if (ENABLE_RAIN) {
    rain_init();
  }
  if (ENABLE_GAS && GAS_IDENTITY_VERIFIED) {
    mq135_init();
  }
  const bool gas_pending = ENABLE_GAS && !GAS_IDENTITY_VERIFIED;
  diagnostics_init(ENABLE_DHT11, ENABLE_RAIN, ENABLE_LDR, ENABLE_GAS,
                   gas_pending);
#endif
}

TelemetryMessage acquisition_build_cycle(uint32_t cycle_index, uint32_t now_ms,
                                           uint32_t uptime_ms) {
  TelemetryMessage message;
  message.station_id = STATION_ID;
  message.boot_id = identity_boot_id();
  message.seq = identity_next_seq();
  message.ts_utc = clock_format_utc(clock_epoch_at(uptime_ms));
  message.ts_uptime_ms = uptime_ms;
  message.is_sim = SIM_MODE != 0;
  message.fw = FW_VERSION;

#if SIM_MODE
  (void)now_ms;
  const SimSnapshot snapshot = simulation_generate(cycle_index);
  diagnostics_record(SensorKind::Dht11, true);
  diagnostics_record(SensorKind::Rain, true);
  diagnostics_record(SensorKind::Ldr, true);
  diagnostics_record(SensorKind::Gas, true);
  message.measurements = snapshot.measurements;
  message.quality = diagnostics_build_quality(clock_get_status());
  message.quality.has_rssi_dbm = snapshot.has_rssi_dbm;
  message.quality.rssi_dbm = snapshot.rssi_dbm;
#else
  Measurements m;
  if (ENABLE_DHT11) {
    const DhtReading r = dht11_read(now_ms);
    const bool ok = r.ok && validate_temperature_c(r.temperature_c) &&
                    validate_humidity_pct(r.humidity_pct);
    diagnostics_record(SensorKind::Dht11, ok);
    if (ok) {
      m.has_temperature_c = true;
      m.temperature_c = r.temperature_c;
      m.has_humidity_pct = true;
      m.humidity_pct = r.humidity_pct;
    }
  }
  if (ENABLE_LDR) {
    const AnalogReading r = ldr_read();
    const bool ok = r.ok && validate_adc_raw(r.raw);
    diagnostics_record(SensorKind::Ldr, ok);
    if (ok) {
      m.has_light_adc_raw = true;
      m.light_adc_raw = r.raw;
    }
  }
  if (ENABLE_RAIN) {
    const DigitalReading r = rain_read();
    diagnostics_record(SensorKind::Rain, r.ok);
    if (r.ok) {
      m.has_rain_detected = true;
      m.rain_detected = r.value;
    }
  }
  if (ENABLE_GAS && GAS_IDENTITY_VERIFIED) {
    const AnalogReading r = mq135_read();
    const bool ok = r.ok && validate_adc_raw(r.raw);
    diagnostics_record(SensorKind::Gas, ok);
    if (ok) {
      m.has_gas_adc_raw = true;
      m.gas_adc_raw = r.raw;
    }
  }
  message.measurements = m;
  message.quality = diagnostics_build_quality(clock_get_status());
#endif
  return message;
}
