#include "lightweight_mutex.hpp"
#include "system/sysPrxForUser.h"
#include "ps3emu/endian.h"

#include <cstring>
#include <limits>
#include <system_error>

namespace fnr4 {

struct LightweightMutexRegistry::State {
    std::recursive_timed_mutex native_mutex;
    sys_lwmutex_attribute_t attributes{};
    std::uint32_t queue_id = 0;
};

LightweightMutexRegistry::LightweightMutexRegistry(GuestMemory& memory) : memory_(memory) {}
LightweightMutexRegistry::~LightweightMutexRegistry() = default;

std::uint32_t LightweightMutexRegistry::create(std::uint64_t address, std::uint64_t attributes_address) {
    static_assert(sizeof(sys_lwmutex_t_hle) == 24);
    static_assert(sizeof(sys_lwmutex_attribute_t) == 16);
    if (address == 0 || attributes_address == 0) {
        return CELL_EFAULT;
    }
    if (address % alignof(sys_lwmutex_t_hle) != 0) {
        return CELL_EALIGN;
    }
    if (attributes_address % alignof(sys_lwmutex_attribute_t) != 0) {
        return CELL_EALIGN;
    }
    std::span<std::uint8_t> destination;
    sys_lwmutex_attribute_t attributes;
    try {
        destination = memory_.view(address, sizeof(sys_lwmutex_t_hle));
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
        state->queue_id = next_queue_id_;
        states_.emplace(address, std::move(state));
    } catch (const std::bad_alloc&) {
        return CELL_ENOMEM;
    } catch (const std::system_error&) {
        return CELL_EKRESOURCE;
    }
    sys_lwmutex_t_hle initialized{};
    initialized.attribute = ps3::endian::byte_swap(protocol | recursive);
    initialized.sleep_queue = ps3::endian::byte_swap(next_queue_id_);
    std::memcpy(destination.data(), &initialized, sizeof(initialized));
    ++next_queue_id_;
    return CELL_OK;
}

}  // namespace fnr4
