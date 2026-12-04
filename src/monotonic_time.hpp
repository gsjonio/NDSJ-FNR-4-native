#pragma once

#include <cstdint>

namespace fnr4 {

inline constexpr std::uint64_t timebase_frequency_hz = 79800000;
std::uint64_t monotonic_microseconds();
std::uint64_t timebase_from_nanoseconds(std::uint64_t nanoseconds);
std::uint64_t monotonic_timebase();

}  // namespace fnr4
