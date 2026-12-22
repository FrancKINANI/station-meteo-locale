#pragma once

#include <cstdint>

#include "../model.h"

void dht11_init();
DhtReading dht11_read(uint32_t now_ms);
