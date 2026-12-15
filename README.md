# Telemetry Ground Station

[![build-and-test](https://github.com/KevinSteele2/telemetry-ground-station/actions/workflows/ci.yml/badge.svg)](https://github.com/KevinSteele2/telemetry-ground-station/actions/workflows/ci.yml)

A spacecraft telemetry ground station written in C++20. Spacecraft send
their data to the ground as CCSDS Space Packets (standard CCSDS 133.0-B, Space Packet Protocol),
the standard packet format used by NASA, ESA and most commercial missions.
This project encodes and decodes those packets, and detects packets that
were corrupted or truncated on the way down.

## Status

| Part | State |
|---|---|
| Packet library: CCSDS primary header, CRC-16, validation | Done, 21 tests |
| Power telemetry: battery voltage and current, encode/decode (APID `0x100`) | Done, 7 tests |
| Spacecraft simulator: generates power readings and packets once per second | In progress: prints packets, UDP sending next |
| Ground station receiver: decodes packets, tracks lost and corrupted packets | Planned |
| Live telemetry display and limit alarms | Planned |

## Packet format

Every packet has a 6-byte primary header, followed by the payload and a
2-byte CRC:

```
 header (6 bytes)                                         data field
┌─────────┬──────┬─────────┬──────┬───────┬──────────┬────────┬─────────┬────────┐
│ version │ type │ sec hdr │ APID │ seq   │ sequence │ data   │ payload │ CRC-16 │
│ 3 bits  │ 1    │ 1       │ 11   │ flags │ count 14 │ length │         │ 2 bytes│
│         │      │         │      │ 2     │          │ 16     │         │        │
└─────────┴──────┴─────────┴──────┴───────┴──────────┴────────┴─────────┴────────┘
```

- **APID** identifies which subsystem sent the packet, for example power or thermal.
- **Sequence count** goes up by one with each packet from that APID. A gap in it means packets were lost.
- **Data length** is the size of the payload plus the CRC, minus one, as the CCSDS standard specifies.
- **CRC-16/CCITT-FALSE** covers the header and the payload, so a flipped bit anywhere in the packet is detected.

All fields are big-endian. The full bit layout is documented in
[`space_packet.hpp`](include/tlm/space_packet.hpp).

## Design decisions

- **Bad packets return a status instead of throwing.** Corruption is normal
  on a radio link, so `decode_packet()` reports why a packet was rejected
  (`TooShort`, `BadVersion`, `LengthMismatch` or `BadCrc`) and the caller keeps
  running. Invalid arguments to the encoder, such as an APID that doesn't
  fit in 11 bits, are programming errors, so those throw.
- **Field ranges are checked before packing.** Without the checks, an
  oversized APID would silently overwrite the neighboring header bits.
- **The CRC is checked against its published check value** (`0x29B1` for the
  input `"123456789"`). This shows it matches the variant CCSDS specifies, not
  just a variant that agrees with itself.
- **Strict compiler warnings** (`-Wconversion -Wsign-conversion`) catch
  silent narrowing conversions, a common source of bugs in bit-packing code.

## Building and testing

You need CMake 3.20 or newer and a C++20 compiler (GCC 10+, Clang 12+ or
MSVC 2022). GoogleTest is downloaded automatically the first time you
configure.

**First time only**, to set up the build folder:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
```

`-G Ninja` uses the Ninja build tool. Without it, CMake on Windows looks for
Visual Studio. On Linux or macOS you can leave it out.

**Every time** after that:

```sh
cmake --build build                          # compile what changed
ctest --test-dir build --output-on-failure   # run the tests
```

GitHub Actions runs the same build and tests on Linux for every push.

To run the spacecraft simulator (stop it with Ctrl+C):

```sh
./build/spacecraft_sim
```

Each second it prints a power reading and the packet bytes that carry it:

```
seq 1   battery 28095 mV   current 1416 mA
01 00 c0 01 00 05 6d bf 05 88 43 f4
```

## Tests

- **Known bytes:** headers are checked against byte values worked out by hand
  from the standard, not only by encoding and decoding them again.
- **Boundaries:** every field at its maximum and at zero, an empty payload,
  and the largest possible payload.
- **Corruption:** every single-bit flip in the payload and CRC is detected.
  Truncated packets, extra bytes and wrong version numbers are each rejected
  with the right status.
- **Telemetry payloads:** power readings are checked against hand-worked
  bytes, round-tripped through encode and decode, tested at `0` and `65535`,
  and rejected when the payload is the wrong size. One test sends a reading
  through the full path: payload, packet, decoded packet, reading.

## Project layout

```
include/tlm/     public headers
src/             packet library implementation
apps/            programs built on the library (spacecraft simulator)
tests/           GoogleTest unit tests
.github/         CI workflow
```
