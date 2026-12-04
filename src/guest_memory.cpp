#include "guest_memory.hpp"
#include "startup_layout.hpp"

#include <windows.h>

#include <algorithm>
#include <cstring>
#include <mutex>
#include <stdexcept>

namespace fnr4 {

void GuestMemory::release_arena(std::uint8_t* pointer) {
    if (pointer) {
        VirtualFree(pointer, 0, MEM_RELEASE);
    }
}

GuestMemory::GuestMemory(const ElfImage& image)
    : arena_(static_cast<std::uint8_t*>(VirtualAlloc(
          nullptr, startup_layout::address_space_size, MEM_RESERVE, PAGE_NOACCESS)), release_arena) {
    if (!arena_) {
        throw std::runtime_error("Cannot reserve the guest address space");
    }
    for (const auto& segment : image.load_segments) {
        if (segment.file_offset > image.bytes.size()) {
            throw std::runtime_error("Load segment file offset is outside the ELF");
        }
        if (segment.file_size > image.bytes.size() - segment.file_offset) {
            throw std::runtime_error("Load segment file bytes are outside the ELF");
        }
        if (segment.file_size > segment.memory_size) {
            throw std::runtime_error("Load segment file bytes exceed its memory size");
        }
        map(segment.address, segment.memory_size);
        std::memcpy(arena_.get() + segment.address, image.bytes.data() + segment.file_offset,
                    static_cast<std::size_t>(segment.file_size));
        const auto zero_size = segment.memory_size - segment.file_size;
        std::memset(arena_.get() + segment.address + segment.file_size, 0,
                    static_cast<std::size_t>(zero_size));
    }
    map(startup_layout::stack_top - startup_layout::stack_size, startup_layout::stack_size);
    if (image.tls && image.tls->memory_size != 0) {
        if (image.tls->memory_size > startup_layout::tls_image_size) {
            throw std::runtime_error("TLS template exceeds the diagnostic TLS region");
        }
        if (image.tls->file_size > image.tls->memory_size) {
            throw std::runtime_error("TLS template file size exceeds its memory size");
        }
        const auto source = view(image.tls->address, static_cast<std::size_t>(image.tls->file_size));
        map(startup_layout::tls_image_base, startup_layout::tls_image_size);
        std::memcpy(arena_.get() + startup_layout::tls_image_base, source.data(), source.size());
    }
    verify_image(image);
}

std::uint8_t* GuestMemory::base() const { return arena_.get(); }

std::span<std::uint8_t> GuestMemory::view(std::uint64_t address, std::size_t size) const {
    std::shared_lock lock(ranges_mutex_);
    for (const auto& range : ranges_) {
        if (address < range.address || address > range.end) {
            continue;
        }
        if (size <= range.end - address) {
            return {arena_.get() + address, size};
        }
    }
    throw std::runtime_error("Address range is outside mapped guest memory");
}

bool GuestMemory::is_available(std::uint64_t address, std::uint64_t size) const {
    if (size == 0 || address >= startup_layout::address_space_size) {
        return false;
    }
    if (size > startup_layout::address_space_size - address) {
        return false;
    }
    const auto end = address + size;
    std::shared_lock lock(ranges_mutex_);
    return std::none_of(ranges_.begin(), ranges_.end(), [address, end](const Range& range) {
        return address < range.end && end > range.address;
    });
}

void GuestMemory::commit_region(std::uint32_t address, std::uint32_t size) {
    SYSTEM_INFO system_info{};
    GetSystemInfo(&system_info);
    if (address % system_info.dwPageSize != 0 || size % system_info.dwPageSize != 0) {
        throw std::runtime_error("Dynamic guest regions must use whole host pages");
    }
    map(address, size, true);
}

void GuestMemory::release_region(std::uint32_t address, std::uint32_t size) {
    std::unique_lock lock(ranges_mutex_);
    const auto end = static_cast<std::uint64_t>(address) + size;
    const auto region = std::find_if(ranges_.begin(), ranges_.end(), [address, end](const Range& range) {
        return range.dynamic && range.address == address && range.end == end;
    });
    if (region == ranges_.end()) {
        throw std::runtime_error("Cannot release a region not owned by the dynamic allocator");
    }
    if (!VirtualFree(arena_.get() + address, size, MEM_DECOMMIT)) {
        throw std::runtime_error("Cannot decommit guest memory");
    }
    ranges_.erase(region);
}

void GuestMemory::map(std::uint64_t address, std::uint64_t size, bool dynamic) {
    if (size == 0) {
        throw std::runtime_error("Guest mapping must not be empty");
    }
    if (address > startup_layout::address_space_size) {
        throw std::runtime_error("Guest mapping starts beyond the address space");
    }
    if (size > startup_layout::address_space_size - address) {
        throw std::runtime_error("Guest mapping exceeds the address space");
    }
    std::unique_lock lock(ranges_mutex_);
    for (const auto& range : ranges_) {
        if (address < range.end && address + size > range.address) {
            throw std::runtime_error("Guest mapping overlaps an existing region");
        }
    }
    ranges_.push_back({address, address + size, dynamic});
    if (!VirtualAlloc(arena_.get() + address, static_cast<SIZE_T>(size), MEM_COMMIT, PAGE_READWRITE)) {
        ranges_.pop_back();
        throw std::runtime_error("Cannot commit guest memory");
    }
}

void GuestMemory::verify_image(const ElfImage& image) const {
    for (const auto& segment : image.load_segments) {
        const auto initialized = view(segment.address, static_cast<std::size_t>(segment.file_size));
        const auto source_begin = image.bytes.begin() + static_cast<std::ptrdiff_t>(segment.file_offset);
        if (!std::equal(initialized.begin(), initialized.end(), source_begin)) {
            throw std::runtime_error("Loaded segment differs from its ELF bytes");
        }
        const auto bss_address = segment.address + segment.file_size;
        const auto bss_size = segment.memory_size - segment.file_size;
        const auto zero_fill = view(bss_address, static_cast<std::size_t>(bss_size));
        if (!std::all_of(zero_fill.begin(), zero_fill.end(), [](auto byte) { return byte == 0; })) {
            throw std::runtime_error("Loaded segment BSS was not zero-filled");
        }
    }
    if (image.tls && image.tls->memory_size != 0) {
        const auto initialized = view(startup_layout::tls_image_base, static_cast<std::size_t>(image.tls->file_size));
        const auto source = view(image.tls->address, initialized.size());
        if (!std::equal(initialized.begin(), initialized.end(), source.begin())) {
            throw std::runtime_error("Initial TLS image differs from the template");
        }
        const auto zero_fill = view(startup_layout::tls_image_base + image.tls->file_size,
                                   static_cast<std::size_t>(image.tls->memory_size - image.tls->file_size));
        if (!std::all_of(zero_fill.begin(), zero_fill.end(), [](auto byte) { return byte == 0; })) {
            throw std::runtime_error("Initial TLS tail was not zero-filled");
        }
    }
}

}  // namespace fnr4
