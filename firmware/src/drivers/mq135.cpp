#include "mq135.h"

#include <Arduino.h>

#include "../config/pins.h"
#include "../config/settings.h"

void mq135_init() {
  pinMode(MQ135_PIN, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(MQ135_PIN, ADC_11db);
}

AnalogReading mq135_read() {
  long total = 0;
  for (int i = 0; i < ADC_SAMPLES; i++) {
    total += analogRead(MQ135_PIN);
    delay(2);
  }
  AnalogReading reading;
  reading.ok = true;
  reading.raw = static_cast<int>(total / ADC_SAMPLES);
  return reading;
}
