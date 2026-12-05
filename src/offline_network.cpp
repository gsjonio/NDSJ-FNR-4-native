#include <winsock2.h>

#include "offline_network.hpp"
#include "guest_memory.hpp"
#include "offline_network_control.hpp"
#include "ps3emu/endian.h"
#include "ps3emu/error_codes.h"

#include <cstring>
#include <limits>
#include <stdexcept>
#include <string>

namespace fnr4 {
namespace {

struct NetworkParameters {
    std::uint32_t address;
    std::uint32_t size;
    std::uint32_t flags;
};

static_assert(sizeof(NetworkParameters) == 12);

constexpr std::uint32_t default_network_flags = 0;
constexpr WORD winsock_version = MAKEWORD(2, 2);

NetworkPool read_network_pool(const GuestMemory& memory, std::uint64_t parameters_address) {
    if (parameters_address == 0 || parameters_address % alignof(NetworkParameters) != 0) {
        throw std::runtime_error("Network initialization requires aligned guest parameters");
    }

    NetworkParameters encoded{};
    const auto bytes = memory.view(parameters_address, sizeof(encoded));
    std::memcpy(&encoded, bytes.data(), bytes.size());
    const auto flags = ps3::endian::be_to_host(encoded.flags);
    if (flags != default_network_flags) {
        throw std::runtime_error("Unsupported network initialization flags");
    }

    const NetworkPool pool{
        ps3::endian::be_to_host(encoded.address),
        ps3::endian::be_to_host(encoded.size),
    };
    if (pool.address == 0 || pool.size == 0) {
        throw std::runtime_error("Network initialization requires a nonempty guest memory pool");
    }
    memory.view(pool.address, pool.size);
    return pool;
}

}  // namespace

OfflineNetwork::OfflineNetwork(GuestMemory& memory, OfflineNetworkControl& control)
    : memory_(memory), control_(control) {}

OfflineNetwork::~OfflineNetwork() {
    if (pool_) {
        WSACleanup();
    }
    if (load_count_ != 0) {
        control_.set_network_dependency(false);
    }
}

std::uint32_t OfflineNetwork::load() {
    const std::lock_guard lock(mutex_);
    if (load_count_ == std::numeric_limits<std::uint32_t>::max()) {
        return CELL_SYSMODULE_ERROR_FATAL;
    }
    if (load_count_ == 0) {
        control_.set_network_dependency(true);
    }
    ++load_count_;
    return CELL_OK;
}

std::uint32_t OfflineNetwork::unload() {
    const std::lock_guard lock(mutex_);
    if (load_count_ == 0) {
        return CELL_SYSMODULE_ERROR_UNLOADED;
    }
    if (load_count_ == 1) {
        if (pool_) {
            release_winsock();
        }
        control_.set_network_dependency(false);
    }
    --load_count_;
    return CELL_OK;
}

void OfflineNetwork::initialize(std::uint64_t parameters_address) {
    const std::lock_guard lock(mutex_);
    if (load_count_ == 0) {
        throw std::runtime_error("Network module is not loaded");
    }
    if (pool_) {
        throw std::runtime_error("Network is already initialized");
    }

    const auto pool = read_network_pool(memory_, parameters_address);
    WSADATA data{};
    const auto result = WSAStartup(winsock_version, &data);
    if (result != 0) {
        throw std::runtime_error("Winsock startup failed: " + std::to_string(result));
    }
    if (data.wVersion != winsock_version) {
        WSACleanup();
        throw std::runtime_error("Winsock did not provide version 2.2");
    }
    pool_ = pool;
}

void OfflineNetwork::finalize() {
    const std::lock_guard lock(mutex_);
    if (!pool_) {
        throw std::runtime_error("Network is not initialized");
    }
    release_winsock();
}

std::optional<NetworkPool> OfflineNetwork::pool() const {
    const std::lock_guard lock(mutex_);
    return pool_;
}

void OfflineNetwork::release_winsock() {
    if (WSACleanup() != 0) {
        const auto error = WSAGetLastError();
        throw std::runtime_error("Winsock cleanup failed: " + std::to_string(error));
    }
    pool_.reset();
}

}  // namespace fnr4
