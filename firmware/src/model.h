#pragma once

#include <cstdint>
#include <string>

enum class SensorKind : uint8_t { Dht11, Rain, Ldr, Gas };

enum class SensorHealth : uint8_t { Ok, Error, Disabled, PendingIdentification };

enum class SensorStatus : uint8_t { Ok, Partial, Error };

enum class ClockStatus : uint8_t { Synced, Unsynced, Holdover };

struct DhtReading {
  bool ok = false;
  float temperature_c = 0.0f;
  float humidity_pct = 0.0f;
};

struct AnalogReading {
  bool ok = false;
  int raw = 0;
};

struct DigitalReading {
  bool ok = false;
  bool value = false;
};

struct Measurements {
  bool has_temperature_c = false;
  float temperature_c = 0.0f;
  bool has_humidity_pct = false;
  float humidity_pct = 0.0f;
  bool has_light_adc_raw = false;
  int light_adc_raw = 0;
  bool has_light_relative = false;
  float light_relative = 0.0f;
  bool has_rain_detected = false;
  bool rain_detected = false;
  bool has_rain_plate_adc = false;
  int rain_plate_adc = 0;
  bool has_gas_adc_raw = false;
  int gas_adc_raw = 0;
};

struct SensorHealthSet {
  SensorHealth dht11 = SensorHealth::Disabled;
  SensorHealth mh_rd = SensorHealth::Disabled;
  SensorHealth ldr = SensorHealth::Disabled;
  SensorHealth gas = SensorHealth::Disabled;
};

struct Quality {
  bool has_rssi_dbm = false;
  int rssi_dbm = 0;
  uint32_t read_errors = 0;
  SensorStatus sensor_status = SensorStatus::Error;
  ClockStatus clock_status = ClockStatus::Unsynced;
  SensorHealthSet sensor_health;
};

struct TelemetryMessage {
  std::string station_id;
  std::string boot_id;
  uint32_t seq = 0;
  std::string ts_utc;
  uint32_t ts_uptime_ms = 0;
  bool is_sim = false;
  std::string fw;
  Measurements measurements;
  Quality quality;
};

struct SimSnapshot {
  Measurements measurements;
  bool has_rssi_dbm = false;
  int rssi_dbm = 0;
};
