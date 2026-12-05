#include "semaphore.hpp"

#include "guest_memory.hpp"
#include "ps3emu/endian.h"
#include "ps3emu/error_codes.h"
#include "startup_layout.hpp"

#include <windows.h>

#include <cstddef>
#include <cstring>
#include <span>
#include <stdexcept>
#include <utility>

namespace fnr4 {
namespace {

constexpr std::uint32_t fifo_protocol = 0x1;
constexpr std::uint32_t priority_protocol = 0x2;
constexpr std::uint32_t process_shared = 0x100;
constexpr std::uint32_t process_private = 0x200;

bool is_guest_pointer(std::uint64_t address) {
    return address != 0 && address < startup_layout::address_space_size;
}

}  // namespace

void SemaphoreRegistry::CloseSemaphore::operator()(void* handle) const noexcept {
    CloseHandle(handle);
}

SemaphoreRegistry::SemaphoreRegistry(GuestMemory& memory) : memory_(memory) {}

std::uint32_t SemaphoreRegistry::create(std::uint64_t output_address, std::uint64_t attribute_address,
                                        std::int32_t initial_count, std::int32_t maximum_count) {
    struct Attributes {
        std::uint32_t protocol;
        std::uint32_t sharing;
        std::uint64_t ipc_key;
        std::int32_t flags;
        std::uint32_t padding;
        std::array<std::uint8_t, name_size> name;
    };
    static_assert(sizeof(Attributes) == 32);
    static_assert(alignof(Attributes) == 8);
    static_assert(offsetof(Attributes, name) == 24);

    if (!is_guest_pointer(output_address) || !is_guest_pointer(attribute_address)) {
        return CELL_EFAULT;
    }
    if (output_address % alignof(std::uint32_t) != 0 || attribute_address % alignof(Attributes) != 0) {
        return CELL_EALIGN;
    }

    const std::lock_guard lock(mutex_);
    std::span<std::uint8_t> output;
    Attributes attributes{};
    try {
        output = memory_.view(output_address, sizeof(std::uint32_t));
        const auto attribute_bytes = memory_.view(attribute_address, sizeof(attributes));
        std::memcpy(&attributes, attribute_bytes.data(), attribute_bytes.size());
    } catch (const std::runtime_error&) {
        return CELL_EFAULT;
    }

    if (maximum_count <= 0 || initial_count < 0 || initial_count > maximum_count) {
        return CELL_EINVAL;
    }
    const auto protocol = ps3::endian::be_to_host(attributes.protocol);
    if (protocol != fifo_protocol && protocol != priority_protocol) {
        return CELL_EINVAL;
    }
    const auto sharing = ps3::endian::be_to_host(attributes.sharing);
    if (sharing == process_shared) {
        return CELL_ENOSYS;
    }
    if (sharing != process_private) {
        return CELL_EINVAL;
    }
    if (count_ == semaphore_layout::capacity) {
        return CELL_EAGAIN;
    }

    NativeSemaphore handle{CreateSemaphoreW(nullptr, initial_count, maximum_count, nullptr)};
    if (!handle) {
        return CELL_EAGAIN;
    }

    semaphores_[count_] = Semaphore{std::move(handle), protocol, attributes.name};
    ++count_;
    const auto encoded_id = ps3::endian::host_to_be(count_);
    std::memcpy(output.data(), &encoded_id, sizeof(encoded_id));
    return CELL_OK;
}

}  // namespace fnr4
