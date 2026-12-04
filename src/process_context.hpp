#pragma once

#include "guest_memory.hpp"
#include "ppu_recomp.h"

namespace fnr4 {
ppu_context prepare_process_context(GuestMemory& memory, const ElfImage& image);
void initialize_process_tls(GuestMemory& memory, const ElfImage& image, ppu_context& context);
}
