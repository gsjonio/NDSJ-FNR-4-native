#include "monotonic_time.hpp"

#include <windows.h>

#include <array>
#include <chrono>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <thread>

namespace {

std::int64_t read_counter() {
    LARGE_INTEGER counter{};
    if (!QueryPerformanceCounter(&counter)) {
        throw std::runtime_error("Cannot read the independent performance counter");
    }
    return counter.QuadPart;
}

bool readings_are_monotonic() {
    auto previous = fnr4::monotonic_microseconds();
    auto previous_ticks = fnr4::monotonic_timebase();
    for (unsigned index = 0; index < 10000; ++index) {
        const auto current = fnr4::monotonic_microseconds();
        const auto current_ticks = fnr4::monotonic_timebase();
        if (current < previous || current_ticks < previous_ticks) {
            return false;
        }
        previous = current;
        previous_ticks = current_ticks;
    }
    return true;
}

void check_timebase_conversion() {
    constexpr std::array<std::uint64_t, 10> samples = {
        0, 1, 12, 13, 999, 1000, 999999999, 1000000000,
        std::numeric_limits<std::uint32_t>::max(), std::numeric_limits<std::uint64_t>::max(),
    };
    for (const auto nanoseconds : samples) {
        const auto wide_product = static_cast<unsigned __int128>(nanoseconds) * 79800000;
        const auto expected = static_cast<std::uint64_t>(wide_product / 1000000000);
        if (fnr4::timebase_from_nanoseconds(nanoseconds) != expected) {
            throw std::runtime_error("Timebase conversion differs from the independent 128-bit oracle");
        }
    }
}

void check_clock_origin() {
    const auto before_microseconds = fnr4::monotonic_microseconds();
    const auto ticks = fnr4::monotonic_timebase();
    const auto after_microseconds = fnr4::monotonic_microseconds();
    const auto lower_bound = fnr4::timebase_from_nanoseconds(before_microseconds * 1000);
    const auto upper_bound = fnr4::timebase_from_nanoseconds((after_microseconds + 1) * 1000);
    if (ticks < lower_bound || ticks > upper_bound) {
        throw std::runtime_error("System time and PPU timebase have different origins");
    }
}

}  // namespace

int main() {
    try {
        check_timebase_conversion();
        check_clock_origin();
        LARGE_INTEGER frequency{};
        if (!QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0) {
            throw std::runtime_error("Cannot read the independent counter frequency");
        }
        const auto first_before = read_counter();
        const auto first_time = fnr4::monotonic_microseconds();
        const auto first_ticks = fnr4::monotonic_timebase();
        const auto first_after = read_counter();
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        std::array<bool, 2> monotonic{};
        std::array<std::uint64_t, 2> timestamps{};
        std::thread first([&] {
            monotonic[0] = readings_are_monotonic();
            timestamps[0] = fnr4::monotonic_microseconds();
        });
        std::thread second([&] {
            monotonic[1] = readings_are_monotonic();
            timestamps[1] = fnr4::monotonic_microseconds();
        });
        first.join();
        second.join();
        const auto second_before = read_counter();
        const auto second_time = fnr4::monotonic_microseconds();
        const auto second_ticks = fnr4::monotonic_timebase();
        const auto second_after = read_counter();
        constexpr double microseconds_per_second = 1000000.0;
        constexpr double rounding_tolerance = 2.0;
        const auto minimum_elapsed = static_cast<double>(second_before - first_after)
            * microseconds_per_second / static_cast<double>(frequency.QuadPart);
        const auto maximum_elapsed = static_cast<double>(second_after - first_before)
            * microseconds_per_second / static_cast<double>(frequency.QuadPart);
        const auto actual_elapsed = static_cast<double>(second_time - first_time);
        if (actual_elapsed < minimum_elapsed - rounding_tolerance ||
            actual_elapsed > maximum_elapsed + rounding_tolerance) {
            throw std::runtime_error("System time advanced at a different rate from the host counter");
        }
        const auto timebase_elapsed = static_cast<double>(second_ticks - first_ticks)
            * microseconds_per_second / 79800000.0;
        if (timebase_elapsed < minimum_elapsed - rounding_tolerance ||
            timebase_elapsed > maximum_elapsed + rounding_tolerance) {
            throw std::runtime_error("PPU timebase advanced at a different rate from the host counter");
        }
        for (std::size_t index = 0; index < monotonic.size(); ++index) {
            if (!monotonic[index] || timestamps[index] < first_time || timestamps[index] > second_time) {
                throw std::runtime_error("Concurrent clock readings have inconsistent origins or ordering");
            }
        }
        std::cout << "Monotonic system time and timebase matched independent host counter bounds\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
