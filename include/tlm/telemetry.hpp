#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace tlm {

constexpr std::uint16_t kPowerApid = 0x100;
constexpr std::size_t kPowerPayloadSize = 4;  // two 16-bit fields, big-endian

struct PowerTelemetry {
    std::uint16_t battery_mv = 0;  // battery voltage in millivolts (28.1 V = 28100)
    std::uint16_t current_ma = 0;  // current draw in milliamps (1.42 A = 1420)
};

std::vector<std::uint8_t> encode_power(const PowerTelemetry& t);

// The reverse of encode_power. Returns std::nullopt if the payload isn't
// exactly kPowerPayloadSize bytes: bad data from the link is expected, so
// it's reported instead of thrown (same rule as decode_packet).
std::optional<PowerTelemetry> decode_power(std::span<const std::uint8_t> payload);

}  // namespace tlm
