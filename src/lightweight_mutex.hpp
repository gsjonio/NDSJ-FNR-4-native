#pragma once

#include "guest_memory.hpp"

#include <mutex>
#include <unordered_map>

namespace fnr4 {

class LightweightMutexRegistry {
public:
    explicit LightweightMutexRegistry(GuestMemory& memory);
    ~LightweightMutexRegistry();
    std::uint32_t create(std::uint64_t address, std::uint64_t attributes_address);

private:
    struct State;
    GuestMemory& memory_;
    std::mutex registry_lock_;
    std::unordered_map<std::uint64_t, std::unique_ptr<State>> states_;
    std::uint32_t next_queue_id_ = 1;
};

}  // namespace fnr4
