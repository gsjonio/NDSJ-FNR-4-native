#include "ppu_memory.hpp"

#include <stdexcept>

namespace fnr4 {
namespace {

constexpr std::uint64_t reservation_granule_size = 128;

std::uint64_t read_big_endian(std::span<const std::uint8_t> bytes) {
    std::uint64_t value = 0;
    for (const auto byte : bytes) {
        value = (value << 8) | byte;
    }
    return value;
}

void write_big_endian(std::span<std::uint8_t> bytes, std::uint64_t value) {
    for (auto iterator = bytes.rbegin(); iterator != bytes.rend(); ++iterator) {
        *iterator = static_cast<std::uint8_t>(value);
        value >>= 8;
    }
}

}  // namespace

PpuMemory::PpuMemory(GuestMemory& memory) : memory_(memory) {}

void PpuMemory::validate_integer_size(std::size_t size) {
    if (size != 1 && size != 2 && size != 4 && size != 8) {
        throw std::runtime_error("PPU memory access requires a supported integer size");
    }
}

void PpuMemory::validate_reservation(const void* context, std::uint64_t address, std::size_t size) {
    if (!context) {
        throw std::runtime_error("PPU reservation requires a context");
    }
    if (size != 4 && size != 8) {
        throw std::runtime_error("PPU reservation requires a word or doubleword");
    }
    if (address % size != 0) {
        throw std::runtime_error("PPU reservation address is misaligned");
    }
}

std::uint64_t PpuMemory::read(std::uint64_t address, std::size_t size) {
    validate_integer_size(size);
    std::lock_guard lock(mutex_);
    return read_big_endian(memory_.view(address, size));
}

void PpuMemory::invalidate_range(std::uint64_t address, std::size_t size) {
    const auto end = address + size;
    for (auto iterator = reservations_.begin(); iterator != reservations_.end();) {
        const auto reserved_address = iterator->second.address;
        const auto line_start = reserved_address - reserved_address % reservation_granule_size;
        const auto line_end = line_start + reservation_granule_size;
        if (address < line_end && end > line_start) {
            iterator = reservations_.erase(iterator);
        } else {
            ++iterator;
        }
    }
}

void PpuMemory::write(std::uint64_t address, std::size_t size, std::uint64_t value) {
    validate_integer_size(size);
    std::lock_guard lock(mutex_);
    auto destination = memory_.view(address, size);
    invalidate_range(address, size);
    write_big_endian(destination, value);
}

std::uint64_t PpuMemory::load_reserve(const void* context, std::uint64_t address, std::size_t size) {
    std::lock_guard lock(mutex_);
    reservations_.erase(context);
    validate_reservation(context, address, size);
    const auto value = read_big_endian(memory_.view(address, size));
    reservations_.emplace(context, Reservation{address, size});
    return value;
}

bool PpuMemory::store_conditional(
    const void* context, std::uint64_t address, std::size_t size, std::uint64_t value) {
    std::lock_guard lock(mutex_);
    const auto iterator = reservations_.find(context);
    const bool has_reservation = iterator != reservations_.end();
    Reservation reservation{};
    if (has_reservation) {
        reservation = iterator->second;
        reservations_.erase(iterator);
    }
    validate_reservation(context, address, size);
    auto destination = memory_.view(address, size);
    if (!has_reservation || reservation.address != address || reservation.size != size) {
        return false;
    }
    invalidate_range(address, size);
    write_big_endian(destination, value);
    return true;
}

void PpuMemory::invalidate_reservations() {
    std::lock_guard lock(mutex_);
    reservations_.clear();
}

}  // namespace fnr4
