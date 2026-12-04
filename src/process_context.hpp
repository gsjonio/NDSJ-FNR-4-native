#pragma once

#include "guest_memory.hpp"
#include "ppu_recomp.h"

namespace fnr4 {
ppu_context prepare_process_context(GuestMemory& memory, const ElfImage& image);
void initialize_process_tls(GuestMemory& memory, const ElfImage& image, ppu_context& context);
std::uint32_t query_thread_id(GuestMemory& memory, const ppu_context& context, std::uint64_t output_address);
}
