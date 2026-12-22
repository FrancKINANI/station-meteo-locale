#include "validation.h"

#include <cmath>

bool validate_temperature_c(float value) {
  return std::isfinite(value) && value >= -40.0f && value <= 60.0f;
}

bool validate_humidity_pct(float value) {
  return std::isfinite(value) && value >= 0.0f && value <= 100.0f;
}

bool validate_adc_raw(int value) { return value >= 0 && value <= 4095; }

bool validate_light_relative(float value) {
  return std::isfinite(value) && value >= 0.0f && value <= 1.0f;
}
