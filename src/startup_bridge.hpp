#pragma once

#include <cstdint>

struct ppu_context;

extern "C" {
void fnr4_trace_function(ppu_context* context);
std::uint64_t fnr4_load_reserve(ppu_context* context, std::uint64_t address, std::uint32_t size);
int fnr4_store_conditional(ppu_context* context, std::uint64_t address, std::uint32_t size, std::uint64_t value);
[[noreturn]] void fnr4_missing_instruction(ppu_context* context, std::uint32_t address);
[[noreturn]] void fnr4_missing_target(ppu_context* context, std::uint32_t address);
}
