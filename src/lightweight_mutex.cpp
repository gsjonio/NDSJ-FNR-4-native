#include "lightweight_mutex.hpp"
#include "system/sysPrxForUser.h"
#include "ps3emu/endian.h"

#include <cstring>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <limits>
#include <system_error>

namespace fnr4 {

struct LightweightMutexRegistry::State {
    std::condition_variable changed;
    sys_lwmutex_attribute_t attributes{};
    std::uint32_t protocol = 0;
    bool recursive = false;
    std::uint32_t queue_id = 0;
    std::uint32_t owner = 0;
    std::uint32_t recursion_depth = 0;
    std::uint64_t next_ticket = 1;
    std::deque<std::uint64_t> waiters;
};

namespace {

bool valid_thread_id(std::uint64_t thread_id) {
    return thread_id != 0 && thread_id < std::numeric_limits<std::uint32_t>::max();
}

std::chrono::steady_clock::time_point wait_deadline(std::uint64_t timeout_microseconds) {
    using Clock = std::chrono::steady_clock;
    const auto now = Clock::now();
    const auto maximum_wait = std::chrono::duration_cast<std::chrono::microseconds>(Clock::time_point::max() - now);
    if (timeout_microseconds >= static_cast<std::uint64_t>(maximum_wait.count())) {
        return Clock::time_point::max();
    }
    return now + std::chrono::microseconds(static_cast<std::int64_t>(timeout_microseconds));
}

}  // namespace

LightweightMutexRegistry::LightweightMutexRegistry(GuestMemory& memory) : memory_(memory) {}
LightweightMutexRegistry::~LightweightMutexRegistry() = default;

std::uint32_t LightweightMutexRegistry::object_view(
    std::uint64_t address, std::span<std::uint8_t>& destination) const {
    if (address == 0) {
        return CELL_EFAULT;
    }
    if (address % alignof(sys_lwmutex_t_hle) != 0) {
        return CELL_EALIGN;
    }
    try {
        destination = memory_.view(address, sizeof(sys_lwmutex_t_hle));
    } catch (const std::runtime_error&) {
        return CELL_EFAULT;
    }
    return CELL_OK;
}

std::uint32_t LightweightMutexRegistry::lookup(
    std::uint64_t address, State*& state, std::span<std::uint8_t>& destination) const {
    const auto status = object_view(address, destination);
    if (status != CELL_OK) {
        return status;
    }
    const auto found = states_.find(address);
    if (found == states_.end()) {
        return CELL_ESRCH;
    }
    state = found->second.get();
    sys_lwmutex_t_hle actual{};
    std::memcpy(&actual, destination.data(), sizeof(actual));
    const auto expected_attributes = state->protocol | (state->recursive ? SYS_SYNC_RECURSIVE : SYS_SYNC_NOT_RECURSIVE);
    const auto expected_lock = (static_cast<std::uint64_t>(state->owner) << 32) | state->waiters.size();
    if (ps3::endian::byte_swap(actual.attribute) != expected_attributes) {
        return CELL_ESTAT;
    }
    if (ps3::endian::byte_swap(actual.sleep_queue) != state->queue_id) {
        return CELL_ESTAT;
    }
    if (ps3::endian::byte_swap(actual.lock_var) != expected_lock) {
        return CELL_ESTAT;
    }
    if (ps3::endian::byte_swap(actual.recursive_count) != state->recursion_depth) {
        return CELL_ESTAT;
    }
    return CELL_OK;
}

void LightweightMutexRegistry::publish(const State& state, std::span<std::uint8_t> destination) {
    sys_lwmutex_t_hle initialized{};
    const auto lock_value = (static_cast<std::uint64_t>(state.owner) << 32) | state.waiters.size();
    const auto attributes = state.protocol | (state.recursive ? SYS_SYNC_RECURSIVE : SYS_SYNC_NOT_RECURSIVE);
    initialized.lock_var = ps3::endian::byte_swap(lock_value);
    initialized.attribute = ps3::endian::byte_swap(attributes);
    initialized.recursive_count = ps3::endian::byte_swap(state.recursion_depth);
    initialized.sleep_queue = ps3::endian::byte_swap(state.queue_id);
    std::memcpy(destination.data(), &initialized, sizeof(initialized));
}

std::uint32_t LightweightMutexRegistry::create(std::uint64_t address, std::uint64_t attributes_address) {
    static_assert(sizeof(sys_lwmutex_t_hle) == 24);
    static_assert(sizeof(sys_lwmutex_attribute_t) == 16);
    if (attributes_address == 0) {
        return CELL_EFAULT;
    }
    if (attributes_address % alignof(sys_lwmutex_attribute_t) != 0) {
        return CELL_EALIGN;
    }
    std::span<std::uint8_t> destination;
    const auto destination_status = object_view(address, destination);
    if (destination_status != CELL_OK) {
        return destination_status;
    }
    sys_lwmutex_attribute_t attributes;
    try {
        const auto source = memory_.view(attributes_address, sizeof(attributes));
        std::memcpy(&attributes, source.data(), source.size());
    } catch (const std::runtime_error&) {
        return CELL_EFAULT;
    }
    const auto protocol = ps3::endian::byte_swap(attributes.protocol);
    const auto recursive = ps3::endian::byte_swap(attributes.recursive);
    if (protocol == SYS_SYNC_PRIORITY_INHERIT) {
        return CELL_ENOSYS;
    }
    if (protocol != SYS_SYNC_FIFO && protocol != SYS_SYNC_PRIORITY) {
        return CELL_EINVAL;
    }
    if (recursive != SYS_SYNC_RECURSIVE && recursive != SYS_SYNC_NOT_RECURSIVE) {
        return CELL_EINVAL;
    }
    std::lock_guard guard(registry_lock_);
    if (states_.contains(address)) {
        return CELL_EBUSY;
    }
    if (next_queue_id_ == std::numeric_limits<std::uint32_t>::max()) {
        return CELL_EAGAIN;
    }
    try {
        auto state = std::make_unique<State>();
        state->attributes = attributes;
        state->protocol = protocol;
        state->recursive = recursive == SYS_SYNC_RECURSIVE;
        state->queue_id = next_queue_id_;
        states_.emplace(address, std::move(state));
    } catch (const std::bad_alloc&) {
        return CELL_ENOMEM;
    } catch (const std::system_error&) {
        return CELL_EKRESOURCE;
    }
    publish(*states_.at(address), destination);
    ++next_queue_id_;
    return CELL_OK;
}

std::uint32_t LightweightMutexRegistry::lock(
    std::uint64_t address, std::uint64_t thread_id, std::uint64_t timeout_microseconds) {
    return acquire(address, thread_id, timeout_microseconds, false);
}

std::uint32_t LightweightMutexRegistry::try_lock(std::uint64_t address, std::uint64_t thread_id) {
    return acquire(address, thread_id, 0, true);
}

std::uint32_t LightweightMutexRegistry::acquire(
    std::uint64_t address, std::uint64_t thread_id, std::uint64_t timeout_microseconds, bool nonblocking) {
    if (!valid_thread_id(thread_id)) {
        return CELL_ESRCH;
    }
    std::unique_lock guard(registry_lock_);
    State* state = nullptr;
    std::span<std::uint8_t> destination;
    const auto status = lookup(address, state, destination);
    if (status != CELL_OK) {
        return status;
    }
    if (state->owner == thread_id) {
        if (!state->recursive) {
            return CELL_EDEADLK;
        }
        if (state->recursion_depth == std::numeric_limits<std::uint32_t>::max()) {
            return CELL_EAGAIN;
        }
        ++state->recursion_depth;
        publish(*state, destination);
        return CELL_OK;
    }
    if (state->owner != 0 || !state->waiters.empty()) {
        if (nonblocking) {
            return CELL_EBUSY;
        }
        if (state->protocol != SYS_SYNC_FIFO) {
            return CELL_ENOSYS;
        }
        if (state->next_ticket == std::numeric_limits<std::uint64_t>::max() ||
            state->waiters.size() == std::numeric_limits<std::uint32_t>::max()) {
            return CELL_EAGAIN;
        }
        const auto ticket = state->next_ticket;
        try {
            state->waiters.push_back(ticket);
        } catch (const std::bad_alloc&) {
            return CELL_ENOMEM;
        }
        ++state->next_ticket;
        publish(*state, destination);
        const auto can_acquire = [&] { return state->owner == 0 && state->waiters.front() == ticket; };
        bool acquired = false;
        try {
            if (timeout_microseconds == 0) {
                state->changed.wait(guard, can_acquire);
                acquired = true;
            } else {
                acquired = state->changed.wait_until(guard, wait_deadline(timeout_microseconds), can_acquire);
            }
        } catch (...) {
            std::erase(state->waiters, ticket);
            publish(*state, destination);
            state->changed.notify_all();
            throw;
        }
        std::erase(state->waiters, ticket);
        if (!acquired) {
            publish(*state, destination);
            state->changed.notify_all();
            return CELL_ETIMEDOUT;
        }
    }
    state->owner = static_cast<std::uint32_t>(thread_id);
    state->recursion_depth = 1;
    publish(*state, destination);
    return CELL_OK;
}

std::uint32_t LightweightMutexRegistry::unlock(std::uint64_t address, std::uint64_t thread_id) {
    if (!valid_thread_id(thread_id)) {
        return CELL_ESRCH;
    }
    std::lock_guard guard(registry_lock_);
    State* state = nullptr;
    std::span<std::uint8_t> destination;
    const auto status = lookup(address, state, destination);
    if (status != CELL_OK) {
        return status;
    }
    if (state->owner != thread_id) {
        return CELL_EPERM;
    }
    --state->recursion_depth;
    if (state->recursion_depth == 0) {
        state->owner = 0;
    }
    publish(*state, destination);
    state->changed.notify_all();
    return CELL_OK;
}

std::uint32_t LightweightMutexRegistry::destroy(std::uint64_t address) {
    std::lock_guard guard(registry_lock_);
    State* state = nullptr;
    std::span<std::uint8_t> destination;
    const auto status = lookup(address, state, destination);
    if (status != CELL_OK) {
        return status;
    }
    if (state->owner != 0 || !state->waiters.empty()) {
        return CELL_EBUSY;
    }
    std::fill(destination.begin(), destination.end(), 0);
    states_.erase(address);
    return CELL_OK;
}

std::optional<LightweightMutexStatus> LightweightMutexRegistry::inspect(std::uint64_t address) {
    std::lock_guard guard(registry_lock_);
    const auto found = states_.find(address);
    if (found == states_.end()) {
        return std::nullopt;
    }
    const auto& state = *found->second;
    return LightweightMutexStatus{state.owner, state.recursion_depth, static_cast<std::uint32_t>(state.waiters.size())};
}

}  // namespace fnr4
