#include "identity.h"

#include <cstdio>

namespace {
std::string g_boot_id;
uint32_t g_seq = 0;
}  // namespace

void identity_init(uint32_t seed) {
  char buffer[9];
  std::snprintf(buffer, sizeof(buffer), "%08x", static_cast<unsigned>(seed));
  g_boot_id = buffer;
  g_seq = 0;
}

const std::string& identity_boot_id() { return g_boot_id; }

uint32_t identity_next_seq() {
  const uint32_t value = g_seq;
  g_seq++;
  return value;
}
