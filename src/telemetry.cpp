#include "tlm/telemetry.hpp"

namespace tlm {

std::vector<std::uint8_t> encode_power(const PowerTelemetry& t) {
    return {
        static_cast<std::uint8_t>(t.battery_mv >> 8),
        static_cast<std::uint8_t>(t.battery_mv & 0xFF),
        static_cast<std::uint8_t>(t.current_ma >> 8),
        static_cast<std::uint8_t>(t.current_ma & 0xFF),
    };
}

std::optional<PowerTelemetry> decode_power(std::span<const std::uint8_t> payload) {
    // Reject anything that isn't exactly 4 bytes before touching payload[...]:
    // reading past the end of a span is undefined behavior, not an error.
    if (payload.size() != kPowerPayloadSize) {
        return std::nullopt;
    }

    PowerTelemetry t;
    // Bytes 0 and 1: battery_mv, high byte first. Shift the high byte back
    // up into the top 8 bits, then OR the low byte into the bottom 8.
    t.battery_mv = static_cast<std::uint16_t>((payload[0] << 8) | payload[1]);
    t.current_ma = static_cast<std::uint16_t>((payload[2] << 8) | payload[3]);
    return t;
}

}  // namespace tlm
