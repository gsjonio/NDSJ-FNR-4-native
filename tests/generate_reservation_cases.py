"""Generate original synthetic PPU reservation cases for native execution tests."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from generate_startup import (
    LiftedFunction, StrictStartupLifter,
    SOURCE_REGISTER_SHIFT, BASE_REGISTER_SHIFT, INDEX_REGISTER_SHIFT,
)
from ppu_disasm import decode


def encode_instruction(register: int, base: int, index: int, extended_opcode: int, record: int) -> int:
    opcode_field = 31 << 26
    register_field = register << SOURCE_REGISTER_SHIFT
    base_field = base << BASE_REGISTER_SHIFT
    index_field = index << INDEX_REGISTER_SHIFT
    extended_opcode_field = extended_opcode << 1
    instruction_word = opcode_field | register_field | base_field | index_field
    return instruction_word | extended_opcode_field | record


def generate(output_path: Path) -> None:
    cases = (
        ("synthetic_lwarx", encode_instruction(3, 0, 4, 20, 0), "lwarx"),
        ("synthetic_stwcx", encode_instruction(6, 0, 4, 150, 1), "stwcx."),
        ("synthetic_ldarx", encode_instruction(3, 5, 4, 84, 0), "ldarx"),
        ("synthetic_stdcx", encode_instruction(6, 5, 4, 214, 1), "stdcx."),
    )
    lines = ['#pragma once', '#include "startup_bridge.hpp"', '']
    for name, word, mnemonic in cases:
        instruction = decode(word, 0x1000)
        if instruction.mnemonic != mnemonic:
            raise ValueError("Synthetic reservation instruction did not decode as expected")
        function = LiftedFunction(name=name, start_addr=0x1000, end_addr=0x1004)
        body = StrictStartupLifter()._translate(instruction, function)
        lines.extend((f"void {name}(ppu_context* ctx) {{", "    " + body, "}", ""))
    StrictStartupLifter.write_if_changed(str(output_path), "\n".join(lines))


if __name__ == "__main__":
    generate(Path(sys.argv[1]))
