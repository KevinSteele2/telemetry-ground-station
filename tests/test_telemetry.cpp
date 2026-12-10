#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include "tlm/telemetry.hpp"
#include "tlm/space_packet.hpp"

namespace {

// 28100 mV = 0x6DC4, 1420 mA = 0x058C, each sent high byte first.
TEST(PowerTelemetry, EncodesToKnownBytes) {
    const tlm::PowerTelemetry t{28100, 1420};
    const std::vector<std::uint8_t> expected{0x6D, 0xC4, 0x05, 0x8C};
    EXPECT_EQ(tlm::encode_power(t), expected);
}

TEST(PowerTelemetry, DecodesKnownBytes) {
    const std::vector<std::uint8_t> bytes{0x6D, 0xC4, 0x05, 0x8C};
    const auto result = tlm::decode_power(bytes);
    ASSERT_TRUE(result.has_value());  // stop here if empty: *result would be invalid
    EXPECT_EQ(result->battery_mv, 28100);
    EXPECT_EQ(result->current_ma, 1420);
}

// A payload that's one byte short or one byte long isn't a power reading.
// decode_power must say so instead of reading past the end.
TEST(PowerTelemetry, RejectsWrongSize) {
    const std::vector<std::uint8_t> too_short{0x6D, 0xC4, 0x05};
    const std::vector<std::uint8_t> too_long{0x6D, 0xC4, 0x05, 0x8C, 0x00};
    const std::vector<std::uint8_t> empty{};

    EXPECT_FALSE(tlm::decode_power(too_short).has_value());
    EXPECT_FALSE(tlm::decode_power(too_long).has_value());
    EXPECT_FALSE(tlm::decode_power(empty).has_value());
}

// Whatever goes in through encode_power comes back out of decode_power.
TEST(PowerTelemetry, RoundTrip) {
    const tlm::PowerTelemetry original{24500, 870};

    const auto bytes = tlm::encode_power(original);
    const auto decoded = tlm::decode_power(bytes);

    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->battery_mv, original.battery_mv);
    EXPECT_EQ(decoded->current_ma, original.current_ma);
}

// The smallest and largest values a 16-bit field can hold. Bugs in bit
// code tend to show up at the edges (a sign problem shows up at 0xFFFF).
TEST(PowerTelemetry, BoundaryValues) {
    const tlm::PowerTelemetry zeros{0, 0};
    const tlm::PowerTelemetry maxes{65535, 65535};

    EXPECT_EQ(tlm::encode_power(zeros), (std::vector<std::uint8_t>{0x00, 0x00, 0x00, 0x00}));
    EXPECT_EQ(tlm::encode_power(maxes), (std::vector<std::uint8_t>{0xFF, 0xFF, 0xFF, 0xFF}));

    const auto decoded = tlm::decode_power(tlm::encode_power(maxes));
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->battery_mv, 65535);
    EXPECT_EQ(decoded->current_ma, 65535);
}

TEST(PowerTelemetry, DecodesSmallValues) {
    const std::vector<std::uint8_t> small{0x00, 0x01, 0x01, 0x00};
    const auto decoded = tlm::decode_power(small);
    ASSERT_TRUE(decoded.has_value());
    EXPECT_EQ(decoded->battery_mv, 1);
    EXPECT_EQ(decoded->current_ma, 256);
    
}

// The full path a reading takes: spacecraft encodes and wraps it in a packet,
// ground unwraps the packet and decodes the reading.
TEST(PowerTelemetry, SurvivesAPacketRoundTrip) {
    // 1. Arrange: the reading the "spacecraft" measured.
    const tlm::PowerTelemetry original{27300, 1150};

    // 2. Send side: reading -> 4 payload bytes -> complete packet bytes.
    const auto payload = tlm::encode_power(original);
    const auto packet_bytes = tlm::encode_packet(tlm::PacketType::Telemetry,
                                                 tlm::kPowerApid,
                                                 /*sequence_count=*/7,
                                                 payload);

    // 3. Receive side: check and unpack the packet.
    const auto result = tlm::decode_packet(packet_bytes);

    // 4. Assert. If the packet itself was rejected, nothing below makes sense.
    ASSERT_EQ(result.status, tlm::DecodeStatus::Ok);

    // check the APID in the packet's header is kPowerApid.
    ASSERT_EQ(result.packet.header.apid, tlm::kPowerApid);

    // decode_power the packet's payload, then check it holds a value
    const auto decoded = tlm::decode_power(result.packet.payload);
    ASSERT_TRUE(decoded.has_value());
    // and both fields match `original` (like the RoundTrip test above).
    EXPECT_EQ(decoded->battery_mv, original.battery_mv);
    EXPECT_EQ(decoded->current_ma, original.current_ma);
}

}  // namespace
