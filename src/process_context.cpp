#include "process_context.hpp"
#include "startup_layout.hpp"
#include "ps3emu/endian.h"

#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace fnr4 {
namespace {

std::uint32_t align_stack(std::uint32_t size) {
    const auto alignment = startup_layout::stack_alignment;
    const auto remainder = size % alignment;
    return remainder == 0 ? size : size + alignment - remainder;
}

void write_pointer(GuestMemory& memory, std::uint64_t address, std::uint64_t value) {
    const auto big_endian = ps3::endian::byte_swap(value);
    const auto destination = memory.view(address, sizeof(value));
    std::memcpy(destination.data(), &big_endian, sizeof(big_endian));
}

}  // namespace

ppu_context prepare_process_context(GuestMemory& memory, const ElfImage& image) {
    const auto pointer_table_size = startup_layout::argument_pointer_count * startup_layout::argument_pointer_size;
    const auto string_offset = align_stack(pointer_table_size);
    const auto argument_size = string_offset + sizeof(startup_layout::boot_path);
    const auto reserve = align_stack(startup_layout::entry_frame_size + argument_size);
    if (reserve >= startup_layout::stack_size) {
        throw std::runtime_error("Process arguments do not fit the main stack");
    }
    const auto entry_stack = startup_layout::stack_top - reserve;
    const auto argv = entry_stack + startup_layout::entry_frame_size;
    const auto path_address = argv + string_offset;
    const auto envp = argv + 2 * startup_layout::argument_pointer_size;
    const auto path_memory = memory.view(path_address, sizeof(startup_layout::boot_path));
    std::memcpy(path_memory.data(), startup_layout::boot_path, path_memory.size());
    write_pointer(memory, argv, path_address);
    write_pointer(memory, argv + startup_layout::argument_pointer_size, 0);
    write_pointer(memory, envp, 0);

    ppu_context context{};
    context.gpr[1] = entry_stack;
    context.gpr[2] = image.entry_toc;
    context.gpr[3] = 1;
    context.gpr[4] = argv;
    context.gpr[5] = envp;
    context.gpr[7] = 1;
    if (image.tls && image.tls->memory_size != 0) {
        context.gpr[8] = image.tls->address;
        context.gpr[9] = image.tls->file_size;
        context.gpr[10] = image.tls->memory_size;
        context.gpr[13] = startup_layout::tls_image_base + startup_layout::tls_thread_pointer_offset;
    }
    context.gpr[12] = startup_layout::process_page_size;
    context.thread_id = 1;
    return context;
}

void initialize_process_tls(GuestMemory& memory, const ElfImage& image, ppu_context& context) {
    if (!image.tls || image.tls->memory_size == 0) {
        throw std::runtime_error("The ELF has no active TLS template");
    }
    if (context.gpr[3] != context.thread_id || context.thread_id != 1) {
        throw std::runtime_error("TLS initialization thread does not match the main context");
    }
    if (context.gpr[4] != image.tls->address) {
        throw std::runtime_error("TLS initialization address differs from the ELF template");
    }
    if (context.gpr[5] != image.tls->file_size) {
        throw std::runtime_error("TLS initialization file size differs from the ELF template");
    }
    if (context.gpr[6] != image.tls->memory_size) {
        throw std::runtime_error("TLS initialization memory size differs from the ELF template");
    }
    const auto source = memory.view(image.tls->address, static_cast<std::size_t>(image.tls->file_size));
    const auto destination = memory.view(startup_layout::tls_image_base, static_cast<std::size_t>(image.tls->memory_size));
    std::copy(source.begin(), source.end(), destination.begin());
    std::fill(destination.begin() + static_cast<std::ptrdiff_t>(source.size()), destination.end(), 0);
    if (!std::equal(source.begin(), source.end(), destination.begin())) {
        throw std::runtime_error("TLS initialized bytes do not match their template");
    }
    const auto tail = destination.subspan(source.size());
    if (!std::all_of(tail.begin(), tail.end(), [](auto byte) { return byte == 0; })) {
        throw std::runtime_error("TLS tail was not zero-filled");
    }
    context.gpr[13] = startup_layout::tls_image_base + startup_layout::tls_thread_pointer_offset;
    context.gpr[3] = 0;
}

}  // namespace fnr4
