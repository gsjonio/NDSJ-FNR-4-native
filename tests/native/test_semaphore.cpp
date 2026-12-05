#include "guest_memory.hpp"
#include "semaphore.hpp"
#include "ps3emu/error_codes.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <limits>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

constexpr std::size_t id_size = 4;
constexpr std::size_t attribute_size = 32;
constexpr std::size_t sharing_offset = 4;
constexpr std::size_t ipc_key_low_offset = 12;
constexpr std::size_t flags_offset = 16;
constexpr std::size_t padding_offset = 20;
constexpr std::size_t name_offset = 24;
constexpr std::uint64_t output_address = 4;
constexpr std::uint64_t attribute_address = 16;
constexpr std::uint64_t partial_output_address = 128;
constexpr std::uint64_t partial_attribute_address = 112;
constexpr std::size_t mapped_size = 130;
constexpr std::uint64_t unmapped_address = 136;
constexpr std::uint64_t outside_guest_space = 0x100000000ull;
constexpr std::uint8_t sentinel = 0xa5;
constexpr std::uint32_t fifo_protocol = 1;
constexpr std::uint32_t priority_protocol = 2;
constexpr std::uint32_t private_sharing = 0x200;
constexpr std::uint32_t process_sharing = 0x100;
constexpr std::int32_t observed_maximum = 100'000;
constexpr std::size_t semaphore_capacity = 256;

void require(bool condition, std::string_view reason) {
    if (!condition) {
        throw std::runtime_error(std::string(reason));
    }
}

DWORD open_handle_count() {
    DWORD count = 0;
    require(GetProcessHandleCount(GetCurrentProcess(), &count) != FALSE,
            "Cannot count native process handles");
    return count;
}

void encode_word(std::span<std::uint8_t> bytes, std::uint32_t value) {
    for (auto iterator = bytes.rbegin(); iterator != bytes.rend(); ++iterator) {
        *iterator = static_cast<std::uint8_t>(value & 0xff);
        value >>= 8;
    }
}

void prepare_buffer(const fnr4::GuestMemory& memory, std::uint32_t protocol = priority_protocol,
                    std::uint32_t sharing = private_sharing) {
    std::ranges::fill(memory.view(0, mapped_size), sentinel);
    auto attributes = memory.view(attribute_address, attribute_size);
    std::ranges::fill(attributes, std::uint8_t{0});
    encode_word(attributes.first(id_size), protocol);
    encode_word(attributes.subspan(sharing_offset, id_size), sharing);
    constexpr std::array<std::uint8_t, 8> name{'S', 'e', 'm', 'T', 'e', 's', 't', '!'};
    std::ranges::copy(name, attributes.subspan(name_offset).begin());
}

std::array<std::uint8_t, mapped_size> snapshot(const fnr4::GuestMemory& memory) {
    std::array<std::uint8_t, mapped_size> bytes{};
    std::ranges::copy(memory.view(0, mapped_size), bytes.begin());
    return bytes;
}

void check_creation(fnr4::SemaphoreRegistry& registry, const fnr4::GuestMemory& memory,
                    std::int32_t initial_count, std::int32_t maximum_count, std::uint32_t expected_id) {
    auto expected = snapshot(memory);
    encode_word(std::span(expected).subspan(output_address, id_size), expected_id);
    require(registry.create(output_address, attribute_address, initial_count, maximum_count) == CELL_OK,
            "Valid private semaphore creation failed");
    require(std::ranges::equal(memory.view(0, mapped_size), expected),
            "Creation did not write exactly the big-endian ID");
}

struct RejectedCreation {
    std::uint64_t output;
    std::uint64_t attributes;
    std::int32_t initial_count;
    std::int32_t maximum_count;
    std::uint32_t status;
    std::string_view reason;
};

void check_rejection(fnr4::SemaphoreRegistry& registry, const fnr4::GuestMemory& memory,
                     const RejectedCreation& request) {
    const auto original = snapshot(memory);
    const auto handles_before = open_handle_count();
    const auto result = registry.create(request.output, request.attributes,
                                        request.initial_count, request.maximum_count);
    require(result == request.status, request.reason);
    require(std::ranges::equal(memory.view(0, mapped_size), original),
            "Failed creation changed guest memory");
    require(open_handle_count() == handles_before, "Failed creation changed the native handle count");
}

void check_errors(fnr4::SemaphoreRegistry& registry, const fnr4::GuestMemory& memory) {
    prepare_buffer(memory);
    auto partial_attributes = memory.view(partial_attribute_address, mapped_size - partial_attribute_address);
    encode_word(partial_attributes.first(id_size), priority_protocol);
    encode_word(partial_attributes.subspan(sharing_offset, id_size), private_sharing);
    constexpr RejectedCreation requests[]{
        {0, attribute_address, 0, 1, CELL_EFAULT, "Mapped null ID pointer was accepted"},
        {output_address + 1, attribute_address, 0, 1, CELL_EALIGN, "Misaligned ID pointer was accepted"},
        {unmapped_address, attribute_address, 0, 1, CELL_EFAULT, "Unmapped ID pointer was accepted"},
        {partial_output_address, attribute_address, 0, 1, CELL_EFAULT, "Partial ID word was accepted"},
        {outside_guest_space + output_address, attribute_address, 0, 1, CELL_EFAULT, "ID pointer was truncated"},
        {output_address, 0, 0, 1, CELL_EFAULT, "Mapped null attribute pointer was accepted"},
        {output_address, attribute_address + 4, 0, 1, CELL_EALIGN, "Misaligned attribute pointer was accepted"},
        {output_address, unmapped_address, 0, 1, CELL_EFAULT, "Unmapped attribute pointer was accepted"},
        {output_address, partial_attribute_address, 0, 1, CELL_EFAULT, "Partial attributes were accepted"},
        {output_address, outside_guest_space + attribute_address, 0, 1, CELL_EFAULT, "Attribute pointer was truncated"},
        {output_address, attribute_address, -1, 1, CELL_EINVAL, "Negative initial count was accepted"},
        {output_address, attribute_address, 0, 0, CELL_EINVAL, "Zero maximum count was accepted"},
        {output_address, attribute_address, 0, -1, CELL_EINVAL, "Negative maximum count was accepted"},
        {output_address, attribute_address, 2, 1, CELL_EINVAL, "Initial count above maximum was accepted"},
    };
    for (const auto& request : requests) {
        check_rejection(registry, memory, request);
    }

    prepare_buffer(memory, 3);
    check_rejection(registry, memory, {output_address, attribute_address, 0, 1, CELL_EINVAL,
                                       "Priority inheritance protocol was accepted"});
    prepare_buffer(memory, priority_protocol, 0);
    check_rejection(registry, memory, {output_address, attribute_address, 0, 1, CELL_EINVAL,
                                       "Invalid sharing policy was accepted"});
    prepare_buffer(memory, priority_protocol, process_sharing);
    auto attributes = memory.view(attribute_address, attribute_size);
    constexpr std::uint32_t ipc_create = 1;
    encode_word(attributes.subspan(ipc_key_low_offset, id_size), 1);
    encode_word(attributes.subspan(flags_offset, id_size), ipc_create);
    check_rejection(registry, memory, {output_address, attribute_address, 0, 1, CELL_ENOSYS,
                                       "Interprocess sharing was accepted"});
}

void check_lifetime(fnr4::GuestMemory& memory) {
    const auto handles_before = open_handle_count();
    {
        fnr4::SemaphoreRegistry registry(memory);
        check_errors(registry, memory);

        prepare_buffer(memory);
        check_creation(registry, memory, 0, observed_maximum, 1);
        require(open_handle_count() == handles_before + 1, "Creation did not acquire one native handle");

        prepare_buffer(memory, fifo_protocol);
        auto attributes = memory.view(attribute_address, attribute_size);
        encode_word(attributes.subspan(ipc_key_low_offset, id_size), 123);
        encode_word(attributes.subspan(flags_offset, id_size), 0xdeadbeef);
        encode_word(attributes.subspan(padding_offset, id_size), 0xffffffff);
        constexpr auto maximum_count = std::numeric_limits<std::int32_t>::max();
        check_creation(registry, memory, maximum_count, maximum_count, 2);
        require(open_handle_count() == handles_before + 2, "Independent creation reused the native handle");

        prepare_buffer(memory);
        for (std::uint32_t id = 3; id <= semaphore_capacity; ++id) {
            check_creation(registry, memory, 0, 1, id);
        }
        require(open_handle_count() == handles_before + semaphore_capacity,
                "Live semaphores do not match the native handle count");
        check_rejection(registry, memory, {output_address, attribute_address, 0, 1, CELL_EAGAIN,
                                           "Full registry accepted another semaphore"});
    }
    require(open_handle_count() == handles_before, "Registry destruction leaked native handles");
}

}  // namespace

int main() {
    try {
        const fnr4::ElfImage image{{sentinel}, {{0, 0, 1, mapped_size, 7}},
                                  output_address, output_address, output_address, std::nullopt};
        fnr4::GuestMemory memory(image);
        check_lifetime(memory);
        std::cout << "Semaphore creation, validation and native handle lifetime checks passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
