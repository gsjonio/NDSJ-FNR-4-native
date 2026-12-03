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
WORD_BIT_COUNT = 32
REGISTER_BIT_COUNT = 64
WORD_MODULUS = 1 << WORD_BIT_COUNT
WORD_MASK = WORD_MODULUS - 1
REGISTER_MASK = (1 << REGISTER_BIT_COUNT) - 1
WORD_SIGN_BIT = 1 << (WORD_BIT_COUNT - 1)
REGISTER_SIGN_BIT = 1 << (REGISTER_BIT_COUNT - 1)

RANDOM_SEED = 42
RANDOM_CASE_COUNT = 1024

# Architectural encodings for the leaf shape accepted by this experiment.
LEAF_INSTRUCTIONS_LAYOUT = struct.Struct(">3I")
SIGNED_IMMEDIATE_LAYOUT = struct.Struct(">h")
ADDI_IMMEDIATE_OFFSET = 2
INSTRUCTION_PREFIX_BIT_COUNT = 16
ADDI_R3_R3_PREFIX = 0x3863
CLEAR_R3_HIGH_WORD_INSTRUCTION = 0x78630020
RETURN_THROUGH_LR_INSTRUCTION = 0x4E800020

# The DOS header stores the PE header offset as a little-endian integer.
PE_HEADER_POINTER_OFFSET = 0x3C
PE_HEADER_POINTER_LAYOUT = struct.Struct("<I")
PE_SIGNATURE_SIZE = 4
PE_MACHINE_LAYOUT = struct.Struct("<H")
X64_MACHINE_TYPE = 0x8664

sys.path.insert(0, str(CANDIDATE_DIRECTORY / "tools"))

from elf_parser import ELFFile
from msvc_env import environ
from ppu_disasm import Instruction, disassemble_bytes
from ppu_lifter import FENCE_PREAMBLE, LiftedFunction, PPULifter
from ppu_loader import read_vaddr


def read_selection() -> tuple[list[Instruction], int, int, int, bytes]:
    """Read the selected leaf and validate the instruction shape used by the oracle."""
    selection_path = ANALYSIS_DIRECTORY / "selected-function.json"
    selection = json.loads(selection_path.read_text(encoding="utf-8"))
    function_start = int(selection["function"]["start"], 0)
    function_end = selection["end"]
    elf_path = PROJECT_DIRECTORY / "local/media-check/PS3_GAME/USRDIR/EBOOT.elf"
    elf_file = ELFFile(str(elf_path))
    elf_file.load()
    function_size = function_end - function_start
    function_bytes = read_vaddr(elf_file, function_start, function_size)
    if function_bytes is None:
        raise ValueError("The selected leaf must contain exactly three instructions")
    if len(function_bytes) != LEAF_INSTRUCTIONS_LAYOUT.size:
        raise ValueError("The selected leaf must contain exactly three instructions")

    add_word, truncate_word, return_word = LEAF_INSTRUCTIONS_LAYOUT.unpack(function_bytes)
    add_instruction_prefix = add_word >> INSTRUCTION_PREFIX_BIT_COUNT
    if add_instruction_prefix != ADDI_R3_R3_PREFIX:
        raise ValueError("Expected addi r3, r3, immediate")
    if truncate_word != CLEAR_R3_HIGH_WORD_INSTRUCTION:
        raise ValueError("Expected rldicl r3, r3, 0, 32")
    if return_word != RETURN_THROUGH_LR_INSTRUCTION:
        raise ValueError("Expected an unconditional return through LR")

    increment = SIGNED_IMMEDIATE_LAYOUT.unpack_from(function_bytes, ADDI_IMMEDIATE_OFFSET)[0]
    instructions = disassemble_bytes(function_bytes, function_start, True)
    return instructions, function_start, function_end, increment, function_bytes


def make_cases(increment: int) -> list[tuple[int, int]]:
    """Build the fixed boundary cases and deterministic 64-bit argument corpus."""
    arguments = [
        0,
        1,
        WORD_SIGN_BIT - 1,
        WORD_SIGN_BIT,
        WORD_MASK - 1,
        WORD_MASK,
        WORD_MODULUS,
        WORD_MODULUS + 1,
        REGISTER_SIGN_BIT - 1,
        REGISTER_SIGN_BIT,
        REGISTER_MASK - 1,
        REGISTER_MASK,
    ]
    zero_result_boundary = -increment
    arguments.append((zero_result_boundary - 1) & REGISTER_MASK)
    arguments.append(zero_result_boundary & REGISTER_MASK)
    arguments.append((zero_result_boundary + 1) & REGISTER_MASK)

    random_generator = random.Random(RANDOM_SEED)
    for _ in range(RANDOM_CASE_COUNT):
        random_argument = random_generator.getrandbits(REGISTER_BIT_COUNT)
        arguments.append(random_argument)

    cases = []
    for argument in arguments:
        addition_result = argument + increment
        expected_result = addition_result & WORD_MASK
        cases.append((argument, expected_result))
    return cases


def write_driver(
    lifter: PPULifter,
    function: LiftedFunction,
    cases: list[tuple[int, int]],
) -> Path:
    """Write the emitted leaf, expected results and full-context comparison driver."""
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
        "struct LeafCase {",
        "    uint64_t argument;",
        "    uint64_t expected;",
        "};",
        "static const LeafCase cases[] = {",
    ]
    for argument, expected_result in cases:
        source_parts.append(f"    {{ 0x{argument:016X}ULL, 0x{expected_result:016X}ULL }},")
    source_parts.append("};")
    source_parts.append("""
int main() {
    const int argument_register_index = 3;
    const int initial_context_byte = 0xA5;
    const size_t case_count = sizeof(cases) / sizeof(cases[0]);

    for (size_t case_index = 0; case_index < case_count; ++case_index) {
        const LeafCase& test_case = cases[case_index];
        ppu_context actual_context;
        ppu_context expected_context;

        memset(&actual_context, initial_context_byte, sizeof(actual_context));
        actual_context.gpr[argument_register_index] = test_case.argument;
        memcpy(&expected_context, &actual_context, sizeof(expected_context));
        expected_context.gpr[argument_register_index] = test_case.expected;

        selected_leaf(&actual_context);

        const int context_difference = memcmp(
            &actual_context,
            &expected_context,
            sizeof(actual_context)
        );
        if (context_difference != 0) {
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


def compile_driver(source_path: Path) -> Path:
    """Compile the generated driver using the existing MSVC environment."""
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
    return executable_path


def read_x64_executable(executable_path: Path) -> bytes:
    """Read the compiled executable and verify its PE machine field."""
    executable_bytes = executable_path.read_bytes()
    pe_header_offset = PE_HEADER_POINTER_LAYOUT.unpack_from(
        executable_bytes,
        PE_HEADER_POINTER_OFFSET,
    )[0]
    machine_field_offset = pe_header_offset + PE_SIGNATURE_SIZE
    machine_type = PE_MACHINE_LAYOUT.unpack_from(executable_bytes, machine_field_offset)[0]
    if machine_type != X64_MACHINE_TYPE:
        raise ValueError("Expected an x64 PE executable")
    return executable_bytes


def run_driver(
    executable_path: Path,
    expected_case_count: int,
) -> subprocess.CompletedProcess[str]:
    """Execute the native driver and confirm that every expected case passed."""
    execution_result = subprocess.run(
        [str(executable_path)],
        capture_output=True,
        text=True,
        check=True,
    )
    expected_output = f"Real PPU leaf: {expected_case_count} cases passed, full context checked"
    actual_output = execution_result.stdout.strip()
    if actual_output != expected_output:
        raise RuntimeError("Unexpected leaf test output")

    run_log_path = OUTPUT_DIRECTORY / "run.log"
    run_log_path.write_text(execution_result.stdout, encoding="utf-8")
    return execution_result


def main() -> None:
    revision_command = ["git", "-C", str(CANDIDATE_DIRECTORY), "rev-parse", "HEAD"]
    candidate_revision = subprocess.check_output(revision_command, text=True).strip()
    if candidate_revision != EXPECTED_REVISION:
        raise ValueError("Candidate revision does not match the audited revision")

    (
        instructions,
        function_start,
        function_end,
        increment,
        function_bytes,
    ) = read_selection()
    lifter = PPULifter()
    lifted_function = lifter.lift_function(instructions, function_start, function_end)
    if lifted_function.calls:
        raise ValueError("The selected leaf must return without calling another function")
    if lifted_function.fallthrough_to:
        raise ValueError("The selected leaf must return without calling another function")

    cases = make_cases(increment)
    OUTPUT_DIRECTORY.mkdir(exist_ok=True)
    source_path = write_driver(lifter, lifted_function, cases)
    executable_path = compile_driver(source_path)
    executable_bytes = read_x64_executable(executable_path)
    execution_result = run_driver(executable_path, len(cases))

    function_hash = hashlib.sha256(function_bytes).hexdigest()
    driver_hash = hashlib.sha256(source_path.read_bytes()).hexdigest()
    executable_hash = hashlib.sha256(executable_bytes).hexdigest()
    output_message = execution_result.stdout.strip()
    report = {
        "candidate_revision": candidate_revision,
        "function_bytes_sha256": function_hash,
        "driver_sha256": driver_hash,
        "executable_sha256": executable_hash,
        "case_count": len(cases),
        "seed": RANDOM_SEED,
        "machine": "x64",
        "return_code": execution_result.returncode,
        "output": output_message,
    }
    report_path = OUTPUT_DIRECTORY / "result.json"
    report_json = json.dumps(report, indent=2)
    report_path.write_text(report_json, encoding="utf-8")
    print(output_message)


if __name__ == "__main__":
    main()
