#include "rain.h"

#include <Arduino.h>

#include "../config/pins.h"
#include "../config/settings.h"

void rain_init() { pinMode(RAIN_PIN, INPUT); }

DigitalReading rain_read() {
  int high_count = 0;
  for (int i = 0; i < 5; i++) {
    if (digitalRead(RAIN_PIN) == HIGH) {
      high_count++;
    }
    delay(5);
  }
  const bool level_high = high_count >= 3;
  DigitalReading reading;
  reading.ok = true;
  reading.value =
      RAIN_ACTIVE_LOW ? !level_high : level_high;
  return reading;
}
