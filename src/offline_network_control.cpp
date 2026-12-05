#include "offline_network_control.hpp"

#include "network/cellNetCtl.h"
#include "ppu_memory.hpp"
#include "ps3emu/error_codes.h"

#include <limits>
#include <stdexcept>

namespace fnr4 {

OfflineNetworkControl::OfflineNetworkControl(PpuMemory& memory) : memory_(memory) {}

std::uint32_t OfflineNetworkControl::load() {
    const std::lock_guard lock(mutex_);
    if (load_count_ == std::numeric_limits<std::uint32_t>::max()) {
        return CELL_SYSMODULE_ERROR_FATAL;
    }
    ++load_count_;
    return CELL_OK;
}

std::uint32_t OfflineNetworkControl::unload() {
    const std::lock_guard lock(mutex_);
    if (load_count_ == 0) {
        return CELL_SYSMODULE_ERROR_UNLOADED;
    }
    --load_count_;
    reset_if_unloaded();
    return CELL_OK;
}

std::uint32_t OfflineNetworkControl::initialize() {
    const std::lock_guard lock(mutex_);
    if (!is_loaded()) {
        return CELL_NET_CTL_ERROR_NOT_INITIALIZED;
    }
    if (initialized_) {
        return CELL_NET_CTL_ERROR_NOT_TERMINATED;
    }
    initialized_ = true;
    return CELL_OK;
}

void OfflineNetworkControl::set_network_dependency(bool required) {
    const std::lock_guard lock(mutex_);
    network_dependency_ = required;
    reset_if_unloaded();
}

bool OfflineNetworkControl::is_loaded() const {
    return load_count_ != 0 || network_dependency_;
}

void OfflineNetworkControl::reset_if_unloaded() {
    if (!is_loaded()) {
        initialized_ = false;
    }
}

void OfflineNetworkControl::terminate() {
    const std::lock_guard lock(mutex_);
    initialized_ = false;
}

std::uint32_t OfflineNetworkControl::get_state(std::uint64_t output_address) {
    const std::lock_guard lock(mutex_);
    if (!initialized_) {
        return CELL_NET_CTL_ERROR_NOT_INITIALIZED;
    }

    constexpr auto state_size = sizeof(std::int32_t);
    if (output_address == 0 || output_address % state_size != 0) {
        return CELL_NET_CTL_ERROR_INVALID_ADDR;
    }
    try {
        memory_.write(output_address, state_size, CELL_NET_CTL_STATE_Disconnected);
    } catch (const std::runtime_error&) {
        return CELL_NET_CTL_ERROR_INVALID_ADDR;
    }
    return CELL_OK;
}

}  // namespace fnr4
