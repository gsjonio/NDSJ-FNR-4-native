#include <winsock2.h>

#include "guest_memory.hpp"
#include "offline_network.hpp"
#include "offline_network_control.hpp"
#include "ppu_memory.hpp"
#include "network/cellNetCtl.h"
#include "ps3emu/error_codes.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace {

constexpr std::uint8_t sentinel = 0xa5;
constexpr std::uint64_t parameters_address = 0x20;
constexpr std::uint64_t unaligned_address = 0x11;
constexpr std::uint64_t partial_address = 0x30;
constexpr std::uint64_t high_address = 0x100000000ull + parameters_address;
constexpr std::size_t partial_size = 8;
constexpr std::size_t parameter_mapping_size = partial_address + partial_size;
constexpr std::uint32_t pool_address = 0x00123450;
constexpr std::uint32_t pool_size = 0x00000123;
constexpr std::uint64_t pool_mapping_address = pool_address - 1;
constexpr std::size_t pool_mapping_size = pool_size + 2;
constexpr std::uint32_t edge_pool_address = pool_address + 1;
constexpr std::uint32_t partial_pool_address = edge_pool_address + 1;
constexpr std::size_t pool_address_low_byte = 3;
constexpr std::size_t pool_size_offset = 4;
constexpr std::size_t flags_offset = 8;
constexpr auto valid_parameters = std::to_array<std::uint8_t>({
    0x00, 0x12, 0x34, 0x50,  // Pool address.
    0x00, 0x00, 0x01, 0x23,  // Pool size.
    0x00, 0x00, 0x00, 0x00,  // Flags.
});

void require(bool condition, std::string_view failure) {
    if (!condition) {
        throw std::runtime_error(std::string(failure));
    }
}

template <typename Operation>
void require_rejected(Operation operation, std::string_view failure) {
    try {
        operation();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error(std::string(failure));
}

template <typename Operation>
void require_memory_preserved(const fnr4::GuestMemory& guest, Operation operation) {
    const auto parameters = guest.view(0, parameter_mapping_size);
    const std::vector parameter_snapshot(parameters.begin(), parameters.end());
    const auto pool = guest.view(pool_mapping_address, pool_mapping_size);
    const std::vector pool_snapshot(pool.begin(), pool.end());

    operation();

    require(std::ranges::equal(guest.view(0, parameter_mapping_size), parameter_snapshot),
            "Network service modified the guest parameter mapping");
    require(std::ranges::equal(guest.view(pool_mapping_address, pool_mapping_size), pool_snapshot),
            "Network service modified the guest pool or its guards");
}

void require_winsock_active() {
    const SOCKET probe = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    require(probe != INVALID_SOCKET, "Winsock did not provide a socket after network initialization");
    require(closesocket(probe) == 0, "Failed to close the Winsock probe socket");
}

void require_winsock_inactive() {
    const SOCKET probe = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (probe != INVALID_SOCKET) {
        closesocket(probe);
        throw std::runtime_error("Winsock retained a startup reference");
    }
    const int error = WSAGetLastError();
    require(error == WSANOTINITIALISED, "Winsock socket failed for a reason other than missing startup");
}

void check_rejected_parameters(const fnr4::GuestMemory& guest, fnr4::OfflineNetwork& network,
                               std::uint64_t address, std::string_view failure) {
    require_memory_preserved(guest, [&] {
        require_rejected([&] { network.initialize(address); }, failure);
    });
    require(!network.pool(), "Rejected initialization retained a guest pool");
    require_winsock_inactive();
}

void require_active_pool(const fnr4::OfflineNetwork& network, std::uint32_t expected_address = pool_address) {
    const auto pool = network.pool();
    require(pool && pool->address == expected_address && pool->size == pool_size,
            "Network service did not preserve the expected big-endian pool fields");
    require_winsock_active();
}

void initialize_and_check(const fnr4::GuestMemory& guest, fnr4::OfflineNetwork& network,
                          std::uint32_t expected_address = pool_address) {
    require_memory_preserved(guest, [&] { network.initialize(parameters_address); });
    require_active_pool(network, expected_address);
}

void check_parameter_lifecycle(fnr4::GuestMemory& guest, fnr4::OfflineNetworkControl& control) {
    fnr4::OfflineNetwork network(guest, control);
    require(network.unload() == CELL_SYSMODULE_ERROR_UNLOADED, "NET accepted an unload before load");
    check_rejected_parameters(guest, network, parameters_address, "NET initialized before load");
    require(network.load() == CELL_OK, "NET load failed");
    require_rejected([&] { network.finalize(); }, "NET finalized before initialization");
    require_winsock_inactive();

    check_rejected_parameters(guest, network, 0, "NET accepted a mapped null parameter pointer");
    check_rejected_parameters(guest, network, unaligned_address, "NET accepted an unaligned parameter pointer");
    check_rejected_parameters(guest, network, parameter_mapping_size, "NET accepted an unmapped parameter block");
    check_rejected_parameters(guest, network, high_address, "NET truncated the parameter pointer to 32 bits");
    check_rejected_parameters(guest, network, partial_address, "NET accepted a partially mapped parameter block");

    const auto parameters = guest.view(parameters_address, valid_parameters.size());
    parameters[pool_address_low_byte] = static_cast<std::uint8_t>(partial_pool_address);
    check_rejected_parameters(guest, network, parameters_address, "NET accepted a partially mapped pool");
    parameters[pool_address_low_byte] = valid_parameters[pool_address_low_byte];

    std::ranges::fill(parameters.subspan(pool_size_offset, sizeof(std::uint32_t)), 0);
    check_rejected_parameters(guest, network, parameters_address, "NET accepted an empty pool");
    std::ranges::copy(valid_parameters, parameters.begin());

    parameters[flags_offset] = 0x80;
    check_rejected_parameters(guest, network, parameters_address, "NET accepted unknown initialization flags");
    parameters[flags_offset] = valid_parameters[flags_offset];

    initialize_and_check(guest, network);
    require_memory_preserved(guest, [&] {
        require_rejected([&] { network.initialize(parameters_address); }, "NET accepted duplicate initialization");
    });
    require_active_pool(network);
    require_memory_preserved(guest, [&] { network.finalize(); });
    require(!network.pool(), "NET retained the pool after explicit finalization");
    require_winsock_inactive();
    require_rejected([&] { network.finalize(); }, "NET accepted duplicate finalization");

    parameters[pool_address_low_byte] = static_cast<std::uint8_t>(edge_pool_address);
    initialize_and_check(guest, network, edge_pool_address);
    require_memory_preserved(guest, [&] { require(network.unload() == CELL_OK, "NET unload failed"); });
    require(!network.pool(), "NET retained the pool after the last unload");
    require_winsock_inactive();
    require(control.initialize() == CELL_NET_CTL_ERROR_NOT_INITIALIZED, "NET leaked its NETCTL dependency");
    parameters[pool_address_low_byte] = valid_parameters[pool_address_low_byte];
    check_rejected_parameters(guest, network, parameters_address, "NET initialized after the last unload");
}

void check_module_references(fnr4::GuestMemory& guest, fnr4::OfflineNetworkControl& control) {
    fnr4::OfflineNetwork network(guest, control);
    require(network.load() == CELL_OK, "NET load failed for the module reference check");
    require(control.initialize() == CELL_OK, "NET load did not make NETCTL available");
    require(control.unload() == CELL_SYSMODULE_ERROR_UNLOADED, "NETCTL unloaded an internal NET reference");
    require(control.initialize() == CELL_NET_CTL_ERROR_NOT_TERMINATED, "NETCTL lost its initialization");

    require(control.load() == CELL_OK, "Explicit NETCTL load failed");
    require(network.load() == CELL_OK, "Second NET load failed");
    initialize_and_check(guest, network);
    require_memory_preserved(guest, [&] { require(network.unload() == CELL_OK, "First NET unload failed"); });
    require_active_pool(network);

    require_memory_preserved(guest, [&] { require(network.unload() == CELL_OK, "Last NET unload failed"); });
    require(!network.pool(), "NET retained the pool after both unloads");
    require_winsock_inactive();
    require(control.initialize() == CELL_NET_CTL_ERROR_NOT_TERMINATED,
            "Last NET unload terminated the independently loaded NETCTL");
    require(control.unload() == CELL_OK, "Explicit NETCTL reference was lost");
    require(control.initialize() == CELL_NET_CTL_ERROR_NOT_INITIALIZED, "NETCTL retained an extra reference");
}

void check_scope_cleanup(fnr4::GuestMemory& guest, fnr4::OfflineNetworkControl& control) {
    struct UnwindProbe {};
    require_memory_preserved(guest, [&] {
        try {
            fnr4::OfflineNetwork network(guest, control);
            require(network.load() == CELL_OK, "NET load failed for the scope cleanup check");
            initialize_and_check(guest, network);
            throw UnwindProbe{};
        } catch (const UnwindProbe&) {
            require_winsock_inactive();
        }
    });
    require(control.initialize() == CELL_NET_CTL_ERROR_NOT_INITIALIZED, "NET destruction leaked its NETCTL dependency");
}

}  // namespace

int main() {
    try {
        const fnr4::ElfImage image{{sentinel}, {{0, 0, 1, parameter_mapping_size, 7},
                                               {0, pool_mapping_address, 1, pool_mapping_size, 7}},
                                  parameters_address, parameters_address, parameters_address, std::nullopt};
        fnr4::GuestMemory guest(image);
        std::ranges::fill(guest.view(0, parameter_mapping_size), sentinel);
        std::ranges::fill(guest.view(pool_mapping_address, pool_mapping_size), sentinel);
        // Keep valid contents at rejected pointers to isolate pointer validation from field validation.
        for (const auto address : {std::uint64_t{0}, unaligned_address, parameters_address}) {
            std::ranges::copy(valid_parameters, guest.view(address, valid_parameters.size()).begin());
        }
        // The flags fall beyond the logical mapping, inside the same committed host page.
        std::ranges::copy(guest.view(parameters_address, partial_size), guest.view(partial_address, partial_size).begin());

        fnr4::PpuMemory memory(guest);
        fnr4::OfflineNetworkControl control(memory);
        require_winsock_inactive();
        check_parameter_lifecycle(guest, control);
        check_module_references(guest, control);
        check_scope_cleanup(guest, control);
        std::cout << "Offline network parameter, module reference, and Winsock lifecycle checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
