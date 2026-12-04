#pragma once

#include "guest_memory.hpp"

#include <map>
#include <mutex>

namespace fnr4 {

class PpuMemory {
public:
    explicit PpuMemory(GuestMemory& memory);
    std::uint64_t read(std::uint64_t address, std::size_t size);
    void write(std::uint64_t address, std::size_t size, std::uint64_t value);
    std::uint64_t load_reserve(const void* context, std::uint64_t address, std::size_t size);
    bool store_conditional(const void* context, std::uint64_t address, std::size_t size, std::uint64_t value);
    void invalidate_reservations();

private:
    struct Reservation {
        std::uint64_t address;
        std::size_t size;
    };
    static void validate_integer_size(std::size_t size);
    static void validate_reservation(const void* context, std::uint64_t address, std::size_t size);
    void invalidate_range(std::uint64_t address, std::size_t size);

    GuestMemory& memory_;
    std::mutex mutex_;
    std::map<const void*, Reservation> reservations_;
};

}  // namespace fnr4
