"""Compile and check the selected local PPU leaf against an integer oracle."""

import hashlib
import json
import random
import shutil
import struct
import subprocess
import sys
from pathlib import Path


PROJECT_DIRECTORY = Path(__file__).resolve().parents[1]
CANDIDATE_DIRECTORY = PROJECT_DIRECTORY / "local/ps3recomp"
ANALYSIS_DIRECTORY = PROJECT_DIRECTORY / "local/analysis-blus30285"
OUTPUT_DIRECTORY = ANALYSIS_DIRECTORY / "leaf"
EXPECTED_REVISION = "e85647a33ce5f9391788f0e3f52ab395a7fe6a89"
WORD_MASK = (1 << 32) - 1
REGISTER_MASK = (1 << 64) - 1
# Architectural encodings for the leaf shape accepted by this experiment.
ADDI_R3_R3_PREFIX = 0x3863
CLEAR_R3_HIGH_WORD_INSTRUCTION = 0x78630020
RETURN_THROUGH_LR_INSTRUCTION = 0x4E800020

sys.path.insert(0, str(CANDIDATE_DIRECTORY / "tools"))

from elf_parser import ELFFile
from msvc_env import environ
from ppu_disasm import disassemble_bytes
from ppu_lifter import FENCE_PREAMBLE, PPULifter
from ppu_loader import read_vaddr


def read_selection():
    selection_path = ANALYSIS_DIRECTORY / "selected-function.json"
    selection = json.loads(selection_path.read_text(encoding="utf-8"))
    function_start = int(selection["function"]["start"], 0)
    function_end = selection["end"]
    elf_path = PROJECT_DIRECTORY / "local/media-check/PS3_GAME/USRDIR/EBOOT.elf"
    elf = ELFFile(str(elf_path))
    elf.load()
    function_bytes = read_vaddr(elf, function_start, function_end - function_start)
    if function_bytes is None or len(function_bytes) != 12:
        raise ValueError("The selected leaf must contain exactly three instructions")

    add_word, truncate_word, return_word = struct.unpack(">3I", function_bytes)
    add_instruction_prefix = add_word >> 16
    if add_instruction_prefix != ADDI_R3_R3_PREFIX:
        raise ValueError("Expected addi r3, r3, immediate")
    if truncate_word != CLEAR_R3_HIGH_WORD_INSTRUCTION:
        raise ValueError("Expected rldicl r3, r3, 0, 32")
    if return_word != RETURN_THROUGH_LR_INSTRUCTION:
        raise ValueError("Expected an unconditional return through LR")

    increment = struct.unpack(">h", function_bytes[2:4])[0]
    instructions = disassemble_bytes(function_bytes, function_start, True)
    return instructions, function_start, function_end, increment, function_bytes


def make_cases(increment):
    arguments = [
        0,
        1,
        (1 << 31) - 1,
        1 << 31,
        WORD_MASK - 1,
        WORD_MASK,
        1 << 32,
        (1 << 32) + 1,
        (1 << 63) - 1,
        1 << 63,
        REGISTER_MASK - 1,
        REGISTER_MASK,
    ]
    arguments.append((-increment - 1) & REGISTER_MASK)
    arguments.append((-increment) & REGISTER_MASK)
    arguments.append((-increment + 1) & REGISTER_MASK)
    generator = random.Random(42)
    for _ in range(1024):
        arguments.append(generator.getrandbits(64))

    cases = []
    for argument in arguments:
        expected = (argument + increment) & WORD_MASK
        cases.append((argument, expected))
    return cases


def write_driver(lifter, function, cases):
    preamble = lifter._preamble_lines()
    context_include = '#include "ppu_context.h"\n#include <stdint.h>\n'
    preamble[0] = preamble[0].replace(
        '#include "ppu_recomp.h"',
        context_include + FENCE_PREAMBLE,
    )
    source_parts = [
        "#define _CRT_SECURE_NO_WARNINGS",
        "#define PPU_NO_INLINE_LOADS",
        *preamble,
        "__declspec(noinline) static void selected_leaf(ppu_context* ctx) {",
        *function.body_lines,
        "}",
        "struct LeafCase { uint64_t argument; uint64_t expected; };",
        "static const LeafCase cases[] = {",
    ]
    for argument, expected in cases:
        source_parts.append(f"    {{ 0x{argument:016X}ULL, 0x{expected:016X}ULL }},")
    source_parts.append("};")
    source_parts.append("""
int main() {
    const size_t case_count = sizeof(cases) / sizeof(cases[0]);
    for (size_t case_index = 0; case_index < case_count; ++case_index) {
        ppu_context actual;
        ppu_context expected;
        memset(&actual, 0xA5, sizeof(actual));
        actual.gpr[3] = cases[case_index].argument;
        memcpy(&expected, &actual, sizeof(expected));
        expected.gpr[3] = cases[case_index].expected;

        selected_leaf(&actual);
        if (memcmp(&actual, &expected, sizeof(actual)) != 0) {
            fprintf(stderr, "Context mismatch at case %zu\\n", case_index);
            return 1;
        }
    }
    printf("Real PPU leaf: %zu cases passed, full context checked\\n", case_count);
    return 0;
}
""")
    source_path = OUTPUT_DIRECTORY / "leaf_driver.cpp"
    source_path.write_text("\n".join(source_parts), encoding="utf-8")
    return source_path


def main():
    revision = subprocess.check_output(
        ["git", "-C", str(CANDIDATE_DIRECTORY), "rev-parse", "HEAD"],
        text=True,
    ).strip()
    if revision != EXPECTED_REVISION:
        raise ValueError("Candidate revision does not match the audited revision")

    instructions, start, end, increment, function_bytes = read_selection()
    lifter = PPULifter()
    function = lifter.lift_function(instructions, start, end)
    if function.calls or function.fallthrough_to:
        raise ValueError("The selected leaf must return without calling another function")
    cases = make_cases(increment)
    OUTPUT_DIRECTORY.mkdir(exist_ok=True)
    source_path = write_driver(lifter, function, cases)
    executable_path = OUTPUT_DIRECTORY / "leaf_driver.exe"
    compiler_environment = environ()
    compiler_path = shutil.which("cl", path=compiler_environment["PATH"])
    if compiler_path is None:
        raise RuntimeError("MSVC compiler was not found")

    compile_command = [
        compiler_path,
        "/nologo",
        "/O2",
        "/EHsc",
        "/I" + str(CANDIDATE_DIRECTORY / "runtime/ppu"),
        "/Fe:" + str(executable_path),
        str(source_path),
    ]
    with (OUTPUT_DIRECTORY / "compile.log").open("wb") as log_file:
        subprocess.run(
            compile_command,
            cwd=OUTPUT_DIRECTORY,
            env=compiler_environment,
            stdout=log_file,
            stderr=subprocess.STDOUT,
            check=True,
        )
    executable_bytes = executable_path.read_bytes()
    pe_offset = struct.unpack_from("<I", executable_bytes, 60)[0]
    machine_type = struct.unpack_from("<H", executable_bytes, pe_offset + 4)[0]
    if machine_type != 0x8664:
        raise ValueError("Expected an x64 PE executable")

    result = subprocess.run([str(executable_path)], capture_output=True, text=True, check=True)
    expected_output = f"Real PPU leaf: {len(cases)} cases passed, full context checked"
    if result.stdout.strip() != expected_output:
        raise RuntimeError("Unexpected leaf test output")
    (OUTPUT_DIRECTORY / "run.log").write_text(result.stdout, encoding="utf-8")
    report = {
        "candidate_revision": revision,
        "function_bytes_sha256": hashlib.sha256(function_bytes).hexdigest(),
        "driver_sha256": hashlib.sha256(source_path.read_bytes()).hexdigest(),
        "executable_sha256": hashlib.sha256(executable_bytes).hexdigest(),
        "case_count": len(cases),
        "seed": 42,
        "machine": "x64",
        "return_code": result.returncode,
        "output": result.stdout.strip(),
    }
    (OUTPUT_DIRECTORY / "result.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(result.stdout.strip())


if __name__ == "__main__":
    main()
