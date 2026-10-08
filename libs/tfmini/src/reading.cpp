#include <tfmini/reading.hpp>

#include <cstdint>

namespace tfmini {

namespace {

constexpr std::uint16_t kWeakestReliableStrength = 100;
constexpr std::uint16_t kOverexposedStrength = 65535;

constexpr float kTemperatureScale = 8.0f;
constexpr float kTemperatureOffset = 256.0f;

}  // namespace

bool is_reliable(const Measurement& m) {
  return m.strength >= kWeakestReliableStrength &&
         m.strength != kOverexposedStrength;
}

float temperature_celsius(const Measurement& m) {
  return static_cast<float>(m.temperature_raw) / kTemperatureScale -
         kTemperatureOffset;
}

}  // namespace tfmini
