#pragma once

#include "guest_memory.hpp"

#include <mutex>
#include <optional>
#include <unordered_map>

namespace fnr4 {

struct LightweightMutexStatus {
    std::uint32_t owner;
    std::uint32_t recursion_depth;
    std::uint32_t waiter_count;
};

class LightweightMutexRegistry {
public:
    explicit LightweightMutexRegistry(GuestMemory& memory);
    ~LightweightMutexRegistry();
    std::uint32_t create(std::uint64_t address, std::uint64_t attributes_address);
    std::uint32_t lock(std::uint64_t address, std::uint64_t thread_id, std::uint64_t timeout_microseconds);
    std::uint32_t try_lock(std::uint64_t address, std::uint64_t thread_id);
    std::uint32_t unlock(std::uint64_t address, std::uint64_t thread_id);
    std::uint32_t destroy(std::uint64_t address);
    std::optional<LightweightMutexStatus> inspect(std::uint64_t address);

private:
    struct State;
    std::uint32_t object_view(std::uint64_t address, std::span<std::uint8_t>& destination) const;
    std::uint32_t lookup(std::uint64_t address, State*& state, std::span<std::uint8_t>& destination) const;
    static void publish(const State& state, std::span<std::uint8_t> destination);
    std::uint32_t acquire(std::uint64_t address, std::uint64_t thread_id,
                          std::uint64_t timeout_microseconds, bool nonblocking);
    GuestMemory& memory_;
    std::mutex registry_lock_;
    std::unordered_map<std::uint64_t, std::unique_ptr<State>> states_;
    std::uint32_t next_queue_id_ = 1;
};

}  // namespace fnr4
