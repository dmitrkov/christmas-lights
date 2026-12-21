// Effect names for HA and the list of effects shown in the light's effect list.
#pragma once

#include <cstdint>
#include <vector>

namespace notamesh {

// "NN Name" for 0..121; an empty string for an unknown number.
const char *mode_name(uint8_t mode);

// Effects in the HA light list: 0..41 and the 30 distinct running fires (the first number of each group of
// identical ones).
const std::vector<uint8_t> &ha_effect_modes();

}  // namespace notamesh
