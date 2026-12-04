#include "user_memory.hpp"
#include "ps3emu/endian.h"
#include "ps3emu/error_codes.h"

#include <cstring>
#include <limits>
#include <stdexcept>

namespace fnr4 {
namespace {

std::uint64_t align_up(std::uint64_t address, std::uint32_t alignment) {
    const auto padding = alignment - 1;
    return (address + padding) & ~static_cast<std::uint64_t>(padding);
}

void write_word(std::span<std::uint8_t> destination, std::uint32_t value) {
    const auto encoded = ps3::endian::byte_swap(value);
    std::memcpy(destination.data(), &encoded, sizeof(encoded));
}

}  // namespace

UserMemory::UserMemory(GuestMemory& memory) : memory_(memory) {
    if (!memory_.is_available(user_memory_layout::pool_base, user_memory_layout::pool_size)) {
        throw std::runtime_error("User memory pool overlaps an existing guest region");
    }
}

std::uint32_t UserMemory::get_output(
    std::uint64_t address, std::size_t size, std::span<std::uint8_t>& output) const {
    if (address == 0) {
        return CELL_EFAULT;
    }
    if (address % alignof(std::uint32_t) != 0) {
        return CELL_EALIGN;
    }
    try {
        output = memory_.view(address, size);
    } catch (const std::runtime_error&) {
        return CELL_EFAULT;
    }
    return CELL_OK;
}

std::uint32_t UserMemory::find_gap(std::uint32_t size, std::uint32_t alignment) const {
    std::uint64_t candidate = user_memory_layout::pool_base;
    for (const auto& [address, allocation_size] : allocations_) {
        candidate = align_up(candidate, alignment);
        if (candidate + size <= address) {
            return static_cast<std::uint32_t>(candidate);
        }
        candidate = static_cast<std::uint64_t>(address) + allocation_size;
    }
    candidate = align_up(candidate, alignment);
    const auto pool_end = static_cast<std::uint64_t>(user_memory_layout::pool_base) + user_memory_layout::pool_size;
    if (candidate + size > pool_end) {
        return 0;
    }
    return static_cast<std::uint32_t>(candidate);
}

std::uint32_t UserMemory::allocate(std::uint64_t size, std::uint64_t flags, std::uint64_t output_address) {
    std::uint32_t page_size;
    if (flags == user_memory_layout::flag_page_64k) {
        page_size = user_memory_layout::page_size_64k;
    } else if (flags == user_memory_layout::flag_page_1m) {
        page_size = user_memory_layout::page_size_1m;
    } else {
        return CELL_EINVAL;
    }
    if (size == 0 || size > std::numeric_limits<std::uint32_t>::max()) {
        return CELL_EINVAL;
    }
    const auto rounded_size = align_up(size, page_size);
    if (rounded_size > std::numeric_limits<std::uint32_t>::max()) {
        return CELL_EINVAL;
    }
    std::lock_guard lock(mutex_);
    std::span<std::uint8_t> output;
    const auto output_status = get_output(output_address, sizeof(std::uint32_t), output);
    if (output_status != CELL_OK) {
        return output_status;
    }
    if (rounded_size > user_memory_layout::pool_size - allocated_bytes_) {
        return CELL_ENOMEM;
    }
    const auto allocation_size = static_cast<std::uint32_t>(rounded_size);
    const auto address = find_gap(allocation_size, page_size);
    if (address == 0) {
        return CELL_ENOMEM;
    }
    try {
        allocations_.emplace(address, allocation_size);
        memory_.commit_region(address, allocation_size);
    } catch (const std::bad_alloc&) {
        allocations_.erase(address);
        return CELL_ENOMEM;
    } catch (const std::runtime_error&) {
        allocations_.erase(address);
        return CELL_ENOMEM;
    }
    std::memset(memory_.base() + address, 0, allocation_size);
    allocated_bytes_ += allocation_size;
    write_word(output, address);
    return CELL_OK;
}

std::uint32_t UserMemory::release(std::uint64_t address) {
    if (address > std::numeric_limits<std::uint32_t>::max()) {
        return CELL_EINVAL;
    }
    std::lock_guard lock(mutex_);
    const auto allocation = allocations_.find(static_cast<std::uint32_t>(address));
    if (allocation == allocations_.end()) {
        return CELL_EINVAL;
    }
    memory_.release_region(allocation->first, allocation->second);
    allocated_bytes_ -= allocation->second;
    allocations_.erase(allocation);
    return CELL_OK;
}

std::uint32_t UserMemory::query(std::uint64_t output_address) {
    constexpr std::size_t output_size = 2 * sizeof(std::uint32_t);
    std::lock_guard lock(mutex_);
    std::span<std::uint8_t> output;
    const auto output_status = get_output(output_address, output_size, output);
    if (output_status != CELL_OK) {
        return output_status;
    }
    const auto available_bytes = user_memory_layout::pool_size - allocated_bytes_;
    write_word(output.first(sizeof(std::uint32_t)), user_memory_layout::pool_size);
    write_word(output.subspan(sizeof(std::uint32_t)), available_bytes);
    return CELL_OK;
}

}  // namespace fnr4
