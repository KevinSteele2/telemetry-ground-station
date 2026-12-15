// Spacecraft simulator.
//
// Step 1: makes up power readings and prints one per second.
// Later steps wrap each reading in a packet and send it over UDP.
//
// Stop it with Ctrl+C.

#include <chrono>
#include <cstdint>
#include <iostream>
#include <random>
#include <thread>
#include <iomanip>

#include "tlm/space_packet.hpp"
#include "tlm/telemetry.hpp"

int main() {
    // Random number setup: `seed` gives one truly random number to start
    // from, `rng` turns it into a long stream of random-looking numbers, and
    // `current_noise` shapes them into whole numbers from -50 to 50.
    std::random_device seed;
    std::mt19937 rng(seed());
    std::uniform_int_distribution<int> current_noise(-50, 50);

    int battery_mv = 28100;           // starts fully charged: 28.1 V
    std::uint16_t sequence_count = 0;

    while (true) {
        tlm::PowerTelemetry reading;
        reading.battery_mv = static_cast<std::uint16_t>(battery_mv);
        reading.current_ma = static_cast<std::uint16_t>(1400 + current_noise(rng));
        const auto payload = tlm::encode_power(reading);
        const auto packet_bytes = tlm::encode_packet(tlm::PacketType::Telemetry,
                                                 tlm::kPowerApid,
                                                 sequence_count,
                                                 payload);

        std::cout << "seq " << sequence_count
                  << "   battery " << reading.battery_mv << " mV"
                  << "   current " << reading.current_ma << " mA"
                  << std::endl;
                  
        for (std::uint8_t byte : packet_bytes) {
            std::cout << std::hex << std::setw(2) << std::setfill('0')
                    << static_cast<int>(byte) << ' ';
        }
        std::cout << std::dec << std::endl;

        if (battery_mv > 22000){
            battery_mv -= 5;  // drains a little every second
        };
        sequence_count = static_cast<std::uint16_t>((sequence_count + 1) & tlm::kMaxSequenceCount);
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}
