#include "monotonic_time.hpp"

#include <chrono>
#include <stdexcept>

namespace fnr4 {
namespace {

constexpr std::uint64_t nanoseconds_per_second = 1000000000;
constexpr std::uint64_t nanoseconds_per_microsecond = 1000;

std::uint64_t monotonic_nanoseconds() {
    using Clock = std::chrono::steady_clock;
    static_assert(Clock::is_steady);
    const auto elapsed = Clock::now().time_since_epoch();
    const auto nanoseconds = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
    if (nanoseconds < 0) {
        throw std::runtime_error("Host monotonic clock returned a negative timestamp");
    }
    return static_cast<std::uint64_t>(nanoseconds);
}

}  // namespace

std::uint64_t monotonic_microseconds() {
    return monotonic_nanoseconds() / nanoseconds_per_microsecond;
}

std::uint64_t timebase_from_nanoseconds(std::uint64_t nanoseconds) {
    const auto seconds = nanoseconds / nanoseconds_per_second;
    const auto remaining_nanoseconds = nanoseconds % nanoseconds_per_second;
    const auto whole_second_ticks = seconds * timebase_frequency_hz;
    const auto fractional_ticks = remaining_nanoseconds * timebase_frequency_hz / nanoseconds_per_second;
    return whole_second_ticks + fractional_ticks;
}

std::uint64_t monotonic_timebase() {
    return timebase_from_nanoseconds(monotonic_nanoseconds());
}

}  // namespace fnr4
