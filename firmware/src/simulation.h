#pragma once

#include <cstdint>

#include "model.h"

// Générateur déterministe pour SIM_MODE/Wokwi : valeurs plausibles bornées,
// jamais présentées comme des mesures physiques (src=sim forcé).
SimSnapshot simulation_generate(uint32_t cycle_index);
