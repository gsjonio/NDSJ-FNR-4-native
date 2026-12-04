#pragma once

#include <cstdint>

struct ppu_context;

extern "C" {
void fnr4_trace_function(ppu_context* context);
[[noreturn]] void fnr4_missing_instruction(ppu_context* context, std::uint32_t address);
[[noreturn]] void fnr4_missing_target(ppu_context* context, std::uint32_t address);
}
