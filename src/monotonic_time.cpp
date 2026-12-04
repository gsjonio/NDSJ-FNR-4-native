#include "monotonic_time.hpp"

#include <chrono>
#include <stdexcept>

namespace fnr4 {

std::uint64_t monotonic_microseconds() {
    using Clock = std::chrono::steady_clock;
    static_assert(Clock::is_steady);
    const auto elapsed = Clock::now().time_since_epoch();
    const auto microseconds = std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
    if (microseconds < 0) {
        throw std::runtime_error("Host monotonic clock returned a negative timestamp");
    }
    return static_cast<std::uint64_t>(microseconds);
}

}  // namespace fnr4
