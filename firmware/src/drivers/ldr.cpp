#include "ldr.h"

#include <Arduino.h>

#include "../config/pins.h"
#include "../config/settings.h"

void ldr_init() {
  pinMode(LDR_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(LDR_PIN, ADC_11db);
}

AnalogReading ldr_read() {
  long total = 0;
  for (int i = 0; i < ADC_SAMPLES; i++) {
    total += analogRead(LDR_PIN);
    delay(2);
  }
  AnalogReading reading;
  reading.ok = true;
  reading.raw = static_cast<int>(total / ADC_SAMPLES);
  return reading;
}
