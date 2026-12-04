#include "monotonic_time.hpp"

#include <windows.h>

#include <array>
#include <chrono>
#include <iostream>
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
    for (unsigned index = 0; index < 10000; ++index) {
        const auto current = fnr4::monotonic_microseconds();
        if (current < previous) {
            return false;
        }
        previous = current;
    }
    return true;
}

}  // namespace

int main() {
    try {
        LARGE_INTEGER frequency{};
        if (!QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0) {
            throw std::runtime_error("Cannot read the independent counter frequency");
        }
        const auto first_before = read_counter();
        const auto first_time = fnr4::monotonic_microseconds();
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
        for (std::size_t index = 0; index < monotonic.size(); ++index) {
            if (!monotonic[index] || timestamps[index] < first_time || timestamps[index] > second_time) {
                throw std::runtime_error("Concurrent clock readings have inconsistent origins or ordering");
            }
        }
        std::cout << "Monotonic time matched independent host counter bounds\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
