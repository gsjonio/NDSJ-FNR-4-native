#pragma once

#include "guest_memory.hpp"

#include <map>
#include <mutex>

namespace fnr4 {

namespace user_memory_layout {
inline constexpr std::uint32_t pool_base = 0x11000000;
inline constexpr std::uint32_t pool_size = 213 * 1024 * 1024;
inline constexpr std::uint32_t page_size_64k = 64 * 1024;
inline constexpr std::uint32_t page_size_1m = 1024 * 1024;
inline constexpr std::uint64_t flag_page_64k = 0x200;
inline constexpr std::uint64_t flag_page_1m = 0x400;
inline constexpr std::uint64_t allocate_syscall = 348;
inline constexpr std::uint64_t free_syscall = 349;
inline constexpr std::uint64_t query_syscall = 352;
}

class UserMemory {
public:
    explicit UserMemory(GuestMemory& memory);
    std::uint32_t allocate(std::uint64_t size, std::uint64_t flags, std::uint64_t output_address);
    std::uint32_t release(std::uint64_t address);
    std::uint32_t query(std::uint64_t output_address);

private:
    std::uint32_t get_output(std::uint64_t address, std::size_t size, std::span<std::uint8_t>& output) const;
    std::uint32_t find_gap(std::uint32_t size, std::uint32_t alignment) const;

    GuestMemory& memory_;
    std::mutex mutex_;
    std::map<std::uint32_t, std::uint32_t> allocations_;
    std::uint32_t allocated_bytes_ = 0;
};

}  // namespace fnr4
