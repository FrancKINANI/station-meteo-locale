#include "aggregation.h"

#include <cstdio>
#include <cstdlib>

namespace {

void append_escaped(std::string& out, const std::string& value) {
  out += '"';
  for (char c : value) {
    switch (c) {
      case '"':
        out += "\\\"";
        break;
      case '\\':
        out += "\\\\";
        break;
      case '\n':
        out += "\\n";
        break;
      case '\r':
        out += "\\r";
        break;
      case '\t':
        out += "\\t";
        break;
      default:
        out += c;
        break;
    }
  }
  out += '"';
}

void append_key(std::string& out, const char* key) {
  out += '"';
  out += key;
  out += "\":";
}

void append_float(std::string& out, float value, int decimals) {
  char buffer[32];
  const char* format = decimals == 2 ? "%.2f" : "%.3f";
  std::snprintf(buffer, sizeof(buffer), format, static_cast<double>(value));
  out += buffer;
}

const char* health_text(SensorHealth health) {
  switch (health) {
    case SensorHealth::Ok:
      return "ok";
    case SensorHealth::Error:
      return "error";
    case SensorHealth::Disabled:
      return "disabled";
    case SensorHealth::PendingIdentification:
      return "pending_identification";
  }
  return "error";
}

const char* status_text(SensorStatus status) {
  switch (status) {
    case SensorStatus::Ok:
      return "ok";
    case SensorStatus::Partial:
      return "partial";
    case SensorStatus::Error:
      return "error";
  }
  return "error";
}

const char* clock_text(ClockStatus status) {
  switch (status) {
    case ClockStatus::Synced:
      return "synced";
    case ClockStatus::Unsynced:
      return "unsynced";
    case ClockStatus::Holdover:
      return "holdover";
  }
  return "unsynced";
}

}  // namespace

std::string serialize_telemetry(const TelemetryMessage& message) {
  std::string out;
  out.reserve(640);

  out += "{\"schema_version\":1,";
  append_key(out, "station_id");
  append_escaped(out, message.station_id);
  out += ',';
  append_key(out, "boot_id");
  append_escaped(out, message.boot_id);
  out += ',';
  append_key(out, "seq");
  out += std::to_string(message.seq);
  out += ',';
  append_key(out, "ts_utc");
  append_escaped(out, message.ts_utc);
  out += ',';
  append_key(out, "ts_uptime_ms");
  out += std::to_string(message.ts_uptime_ms);
  out += ',';
  append_key(out, "src");
  out += message.is_sim ? "\"sim\"" : "\"real\"";
  if (!message.fw.empty()) {
    out += ',';
    append_key(out, "fw");
    append_escaped(out, message.fw);
  }

  out += ',';
  append_key(out, "measurements");
  out += '{';
  bool first = true;
  auto separator = [&out, &first]() {
    if (!first) {
      out += ',';
    }
    first = false;
  };

  const Measurements& m = message.measurements;
  if (m.has_temperature_c) {
    separator();
    append_key(out, "temperature_c");
    append_float(out, m.temperature_c, 2);
  }
  if (m.has_humidity_pct) {
    separator();
    append_key(out, "humidity_pct");
    append_float(out, m.humidity_pct, 2);
  }
  if (m.has_light_adc_raw) {
    separator();
    append_key(out, "light_adc_raw");
    out += std::to_string(m.light_adc_raw);
  }
  if (m.has_light_relative) {
    separator();
    append_key(out, "light_relative");
    append_float(out, m.light_relative, 3);
  }
  if (m.has_rain_detected) {
    separator();
    append_key(out, "rain_detected");
    out += m.rain_detected ? "true" : "false";
  }
  if (m.has_rain_plate_adc) {
    separator();
    append_key(out, "rain_plate_adc");
    out += std::to_string(m.rain_plate_adc);
  }
  if (m.has_gas_adc_raw) {
    separator();
    append_key(out, "gas_adc_raw");
    out += std::to_string(m.gas_adc_raw);
  }
  out += "},";
  append_key(out, "quality");
  out += '{';
  bool first_quality = true;
  auto qsep = [&out, &first_quality]() {
    if (!first_quality) {
      out += ',';
    }
    first_quality = false;
  };

  const Quality& q = message.quality;
  if (q.has_rssi_dbm) {
    qsep();
    append_key(out, "rssi_dbm");
    out += std::to_string(q.rssi_dbm);
  }
  qsep();
  append_key(out, "read_errors");
  out += std::to_string(q.read_errors);
  qsep();
  append_key(out, "sensor_status");
  out += '"';
  out += status_text(q.sensor_status);
  out += '"';
  qsep();
  append_key(out, "clock_status");
  out += '"';
  out += clock_text(q.clock_status);
  out += '"';
  qsep();
  append_key(out, "sensor_health");
  out += "{\"dht11\":\"";
  out += health_text(q.sensor_health.dht11);
  out += "\",\"mh_rd\":\"";
  out += health_text(q.sensor_health.mh_rd);
  out += "\",\"ldr\":\"";
  out += health_text(q.sensor_health.ldr);
  out += "\",\"gas\":\"";
  out += health_text(q.sensor_health.gas);
  out += "\"}";
  out += "}}";
  return out;
}
