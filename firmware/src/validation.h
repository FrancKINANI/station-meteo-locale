#pragma once

// Validation métrologique et de plages : une valeur aberrante est rejetée,
// jamais publiée ni remplacée par 0.
bool validate_temperature_c(float value);
bool validate_humidity_pct(float value);
bool validate_adc_raw(int value);
bool validate_light_relative(float value);
