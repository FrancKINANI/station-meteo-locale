#pragma once

#include <cstdint>
#include <string>

void identity_init(uint32_t seed);
const std::string& identity_boot_id();
uint32_t identity_next_seq();
