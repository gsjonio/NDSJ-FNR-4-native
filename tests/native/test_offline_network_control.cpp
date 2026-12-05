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

namespace {

constexpr std::uint64_t output_address = 4;
constexpr std::uint64_t partial_output_address = 12;
constexpr std::size_t mapped_size = partial_output_address + 2;
constexpr std::uint64_t unmapped_output_address = 16;
constexpr std::uint64_t high_output_address = 0x100000000ull + output_address;
constexpr std::uint8_t sentinel = 0xa5;
constexpr std::array<std::uint8_t, 4> disconnected_state{0, 0, 0, CELL_NET_CTL_STATE_Disconnected};

void require(bool condition, std::string_view reason) {
    if (!condition) {
        throw std::runtime_error(std::string(reason));
    }
}

void reset_buffer(const fnr4::GuestMemory& guest) {
    std::ranges::fill(guest.view(0, mapped_size), sentinel);
}

void require_untouched(const fnr4::GuestMemory& guest) {
    const auto bytes = guest.view(0, mapped_size);
    require(std::ranges::all_of(bytes, [](auto byte) { return byte == sentinel; }),
            "Failed state query changed guest memory");
}

void check_uninitialized(fnr4::OfflineNetworkControl& control, const fnr4::GuestMemory& guest) {
    reset_buffer(guest);
    require(control.get_state(output_address) == CELL_NET_CTL_ERROR_NOT_INITIALIZED,
            "State query succeeded without initialization");
    require(control.get_state(0) == CELL_NET_CTL_ERROR_NOT_INITIALIZED,
            "State query validated the pointer before checking initialization");
    require_untouched(guest);
}

void check_disconnected(fnr4::OfflineNetworkControl& control, const fnr4::GuestMemory& guest) {
    reset_buffer(guest);
    require(control.get_state(output_address) == CELL_OK, "Initialized state query failed");
    std::array<std::uint8_t, mapped_size> expected;
    expected.fill(sentinel);
    const auto state_offset = static_cast<std::ptrdiff_t>(output_address);
    std::ranges::copy(disconnected_state, expected.begin() + state_offset);
    require(std::ranges::equal(guest.view(0, mapped_size), expected),
            "State query did not write exactly one disconnected word");
}

void check_lifecycle(fnr4::OfflineNetworkControl& control, const fnr4::GuestMemory& guest) {
    require(control.unload() == CELL_SYSMODULE_ERROR_UNLOADED, "Unloaded module accepted an unload");
    control.terminate();
    require(control.initialize() == CELL_NET_CTL_ERROR_NOT_INITIALIZED, "Initialization succeeded before load");
    check_uninitialized(control, guest);

    require(control.load() == CELL_OK, "First module load failed");
    check_uninitialized(control, guest);
    require(control.initialize() == CELL_OK, "Initialization failed after load");
    require(control.initialize() == CELL_NET_CTL_ERROR_NOT_TERMINATED, "Duplicate initialization was accepted");
    check_disconnected(control, guest);

    require(control.load() == CELL_OK, "Second module load failed");
    check_disconnected(control, guest);
    require(control.unload() == CELL_OK, "First module unload failed");
    check_disconnected(control, guest);
    require(control.unload() == CELL_OK, "Last module unload failed");
    check_uninitialized(control, guest);
    require(control.initialize() == CELL_NET_CTL_ERROR_NOT_INITIALIZED, "Initialization succeeded after last unload");
    require(control.unload() == CELL_SYSMODULE_ERROR_UNLOADED, "Unpaired unload was accepted");

    require(control.load() == CELL_OK, "Module reload failed");
    check_uninitialized(control, guest);
    require(control.initialize() == CELL_OK, "Initialization failed after reload");
    control.terminate();
    control.terminate();
    check_uninitialized(control, guest);
    require(control.initialize() == CELL_OK, "Reinitialization failed after termination");
    check_disconnected(control, guest);
    control.terminate();
    require(control.unload() == CELL_OK, "Termination discarded the module reference");
}

void check_invalid_output(fnr4::OfflineNetworkControl& control, const fnr4::GuestMemory& guest,
                          std::uint64_t address, std::string_view reason) {
    require(control.get_state(address) == CELL_NET_CTL_ERROR_INVALID_ADDR, reason);
    require_untouched(guest);
}

void check_invalid_outputs(fnr4::OfflineNetworkControl& control, const fnr4::GuestMemory& guest) {
    require(control.load() == CELL_OK, "Module load for output checks failed");
    require(control.initialize() == CELL_OK, "Initialization for output checks failed");
    reset_buffer(guest);

    check_invalid_output(control, guest, 0, "Mapped null output was accepted");
    check_invalid_output(control, guest, output_address + 1, "Unaligned output was accepted");
    check_invalid_output(control, guest, unmapped_output_address, "Unmapped output was accepted");
    check_invalid_output(control, guest, high_output_address, "Out-of-range output was truncated");
    check_invalid_output(control, guest, partial_output_address, "Partially mapped output was accepted");
    check_disconnected(control, guest);
    require(control.unload() == CELL_OK, "Module cleanup after output checks failed");
}

}  // namespace

int main() {
    try {
        // Map zero to exercise explicit null validation, with a short guest range within one host page.
        const fnr4::ElfImage image{{sentinel}, {{0, 0, 1, mapped_size, 7}},
                                  output_address, output_address, output_address, std::nullopt};
        fnr4::GuestMemory guest(image);
        fnr4::PpuMemory memory(guest);
        fnr4::OfflineNetworkControl control(memory);
        check_lifecycle(control, guest);
        check_invalid_outputs(control, guest);
        std::cout << "Offline network control lifecycle and state output checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
