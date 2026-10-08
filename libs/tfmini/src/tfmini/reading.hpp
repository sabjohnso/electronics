#pragma once

// What a measurement means, per the TFMini-S datasheet.

#include <tfmini/frame.hpp>

namespace tfmini {

// False when the signal is too weak (strength < 100) or the receiver is
// overexposed (strength == 65535); the distance is then meaningless.
bool is_reliable(const Measurement& m);

// Chip temperature in degrees Celsius: raw / 8 - 256.
float temperature_celsius(const Measurement& m);

}  // namespace tfmini
