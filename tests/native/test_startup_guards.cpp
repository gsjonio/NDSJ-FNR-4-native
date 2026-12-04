#include "startup_bridge.hpp"
#include "ppu_recomp.h"

#include <string_view>

extern "C" void ps3_hle_call(unsigned int nid, ppu_context* context);
extern "C" void lv2_syscall(ppu_context* context);

int main(int count, char* values[]) {
    if (count != 2) {
        return 1;
    }
    ppu_context context{};
    const std::string_view action(values[1]);
    if (action == "import") {
        ps3_hle_call(0, &context);
    } else if (action == "instruction") {
        fnr4_missing_instruction(&context, 0);
    } else if (action == "target") {
        fnr4_missing_target(&context, 0);
    } else if (action == "syscall") {
        lv2_syscall(&context);
    } else if (action == "memory") {
        vm_read32(0);
    }
    return 1;
}
