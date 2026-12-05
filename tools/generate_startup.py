"""Translate a bounded real PPU entry path and emit explicit diagnostic stops."""

import argparse
import bisect
import json
import re
import subprocess
import sys
from pathlib import Path

from inspect_disc import fingerprint
from prepare_game import verify_local_destination
from verify_runtime import CANDIDATE_DIRECTORY, PROJECT_DIRECTORY, verify_candidate


DEFAULT_OUTPUT_DIRECTORY = PROJECT_DIRECTORY / "local/generated/startup"
ADDRESS_PATTERN = re.compile(r"0x[0-9A-Fa-f]+")

sys.path.insert(0, str(CANDIDATE_DIRECTORY / "tools"))
from elf_parser import ELFFile
from ppu_disasm import disassemble_bytes
from ppu_lifter import LiftedFunction, PPULifter
from ppu_loader import code_ranges, read_vaddr

MAX_STARTUP_RANGES = 256
MAX_TRANSLATED_RANGE_BYTES = 64 * 1024
REGISTER_INDEX_MASK = 0x1F
SOURCE_REGISTER_SHIFT = 21
BASE_REGISTER_SHIFT = 16
INDEX_REGISTER_SHIFT = 11
RESERVATION_LOAD_SIZES = {"lwarx": 4, "ldarx": 8}
RESERVATION_STORE_SIZES = {"stwcx": 4, "stwcx.": 4, "stdcx": 8, "stdcx.": 8}


def translate_reservation(instruction) -> str | None:
    mnemonic = instruction.mnemonic
    is_load = mnemonic in RESERVATION_LOAD_SIZES
    is_store = mnemonic in RESERVATION_STORE_SIZES
    if not is_load and not is_store:
        return None
    source_register = (instruction.raw >> SOURCE_REGISTER_SHIFT) & REGISTER_INDEX_MASK
    base_register = (instruction.raw >> BASE_REGISTER_SHIFT) & REGISTER_INDEX_MASK
    index_register = (instruction.raw >> INDEX_REGISTER_SHIFT) & REGISTER_INDEX_MASK
    address = f"ctx->gpr[{index_register}]"
    if base_register != 0:
        address = f"ctx->gpr[{base_register}] + {address}"
    if is_load:
        size = RESERVATION_LOAD_SIZES[mnemonic]
        return f"ctx->gpr[{source_register}] = fnr4_load_reserve(ctx, {address}, {size});"
    size = RESERVATION_STORE_SIZES[mnemonic]
    return (
        f"{{ int stored = fnr4_store_conditional(ctx, {address}, {size}, ctx->gpr[{source_register}]); "
        "uint32_t summary_overflow = (ctx->xer >> 31) & 1u; "
        "uint32_t condition = (stored ? 2u : 0u) | summary_overflow; "
        "ctx->cr = (ctx->cr & 0x0FFFFFFFu) | (condition << 28); }"
    )


class StrictStartupLifter(PPULifter):
    """Keep upstream lowering and replace unsupported instruction no-ops with stops."""

    def _translate(self, instruction, function):
        reservation = translate_reservation(instruction)
        if reservation is not None:
            return reservation
        code = super()._translate(instruction, function)
        if not code:
            return code
        if code.startswith("/* TODO") or "unsupported SPR" in code:
            return f"fnr4_missing_instruction(ctx, 0x{instruction.addr:08X}u);"
        return code


def translation_range_end(start: int, function_starts: list[int], executable_ranges: list[tuple[int, int]]) -> int:
    if start % 4 != 0:
        raise ValueError("Observed PPU target is not instruction-aligned")
    segment_end = None
    for lower_bound, upper_bound in executable_ranges:
        if start < lower_bound:
            continue
        if start >= upper_bound:
            continue
        segment_end = upper_bound
        break
    if segment_end is None:
        raise ValueError("Observed PPU target is outside executable ELF memory")
    next_index = bisect.bisect_right(function_starts, start)
    next_boundary = segment_end
    if next_index < len(function_starts):
        next_boundary = function_starts[next_index]
    return min(next_boundary, segment_end, start + MAX_TRANSLATED_RANGE_BYTES)


def observed_target_from_trace(trace_path: Path, elf_identity: dict, translated_targets: set[int]) -> int:
    trace = json.loads(trace_path.read_text(encoding="utf-8"))
    if trace.get("status") != "stopped":
        raise ValueError("Startup expansion requires a controlled diagnostic stop")
    if trace.get("return_code") != 2:
        raise ValueError("Startup expansion requires diagnostic exit code 2")
    if trace.get("stop_reason") != "uncompiled target":
        raise ValueError("Startup trace did not stop at an uncompiled target")
    if trace.get("elf") != elf_identity:
        raise ValueError("Startup trace belongs to a different ELF")
    target = trace.get("uncompiled_target")
    if type(target) is not int:
        raise ValueError("Startup trace does not identify one uncompiled target")
    if target in translated_targets:
        raise ValueError("Observed target is already translated; inspect the boundary and dispatch")
    return target


def generate_startup(elf_path: Path, output_directory: Path, trace_path: Path | None = None) -> None:
    revision = verify_candidate()
    output_directory = verify_local_destination(output_directory)
    output_directory.mkdir(parents=True, exist_ok=True)
    elf_identity = fingerprint(elf_path)
    manifest_path = output_directory / "manifest.json"
    observed_targets = set()
    if manifest_path.exists():
        previous = json.loads(manifest_path.read_text(encoding="utf-8"))
        if previous["elf"] != elf_identity:
            raise ValueError("Existing startup generation belongs to a different ELF")
        observed_targets.update(previous.get("observed_targets", []))
    loader_command = [
        sys.executable, str(CANDIDATE_DIRECTORY / "tools/ppu_loader.py"),
        str(elf_path), "--output", str(output_directory / "analysis"),
    ]
    with (output_directory / "loader.log").open("wb") as log_file:
        subprocess.run(loader_command, stdout=log_file, stderr=subprocess.STDOUT, check=True)
    metadata_prefix = output_directory / "analysis" / elf_path.stem
    loader = json.loads(metadata_prefix.with_suffix(".loader.json").read_text())
    functions = json.loads(metadata_prefix.with_suffix(".functions.json").read_text())
    imports = json.loads(metadata_prefix.with_suffix(".imports.json").read_text())
    function_starts = sorted(int(function["start"], 0) for function in functions)
    entry = int(loader["entry_code"], 0)
    elf_file = ELFFile(str(elf_path))
    elf_file.load()
    executable_ranges = code_ranges(elf_file)

    def read_function(start):
        end = translation_range_end(start, function_starts, executable_ranges)
        function_bytes = read_vaddr(elf_file, start, end - start)
        if function_bytes is None:
            raise ValueError("Startup function is outside initialized ELF memory")
        return disassemble_bytes(function_bytes, start, True), end

    entry_instructions, _ = read_function(entry)
    first_target = None
    for instruction in entry_instructions:
        if instruction.mnemonic in ("bl", "bla"):
            addresses = ADDRESS_PATTERN.findall(instruction.operands)
            if addresses:
                first_target = int(addresses[-1], 16)
                break
    if first_target is None:
        raise ValueError("ELF entry has no supported direct call for the bounded experiment")
    translated_targets = {entry, first_target} | observed_targets
    if trace_path is not None:
        observed_targets.add(observed_target_from_trace(trace_path, elf_identity, translated_targets))
        translated_targets = {entry, first_target} | observed_targets
    if len(translated_targets) > MAX_STARTUP_RANGES:
        raise ValueError("Startup expansion exceeds the bounded range limit")
    lifter = StrictStartupLifter()
    lifter.hle_stub_nids = {int(item["stub"], 0): int(item["nid"], 0) for item in imports}
    lifter.function_entries = set(function_starts) | translated_targets
    translated_ranges = []
    for start in sorted(translated_targets):
        instructions, end = read_function(start)
        function = lifter.lift_function(instructions, start, end)
        function.body_lines.insert(0, f"ctx->cia = 0x{start:08X}u; fnr4_trace_function(ctx);")
        translated_ranges.append({"start": start, "end": end})

    required_targets = set(lifter.call_targets) | set(lifter.branch_targets)
    for function in lifter.functions:
        if function.fallthrough_to:
            required_targets.add(function.fallthrough_to)
    defined_targets = {function.start_addr for function in lifter.functions}
    for target in sorted(required_targets - defined_targets):
        if target in lifter.hle_stub_nids:
            nid = lifter.hle_stub_nids[target]
            body = f"ps3_hle_call(0x{nid:08X}u, ctx);"
        else:
            body = f"fnr4_missing_target(ctx, 0x{target:08X}u);"
        lifter.functions.append(LiftedFunction(
            name=f"func_{target:08X}", start_addr=target, end_addr=target,
            body_lines=["    " + body],
        ))
    header = lifter.emit_header()
    source = lifter.emit_source().replace(
        '#include "ppu_recomp.h"', '#include "ppu_recomp.h"\n#include "startup_bridge.hpp"',
    )
    source = re.sub(
        r"loc_([0-9A-F]+): ; /\* branch into undecoded region \*/",
        r"loc_\1: fnr4_missing_instruction(ctx, 0x\1u);", source,
    )
    if "/* TODO" in source or "emitting halt" in source or "missing continuation" in source:
        raise ValueError("Generated startup source contains an unresolved silent path")
    lifter.write_if_changed(str(output_directory / "ppu_recomp.h"), header)
    lifter.write_if_changed(str(output_directory / "ppu_recomp.cpp"), source)
    identity_header = (
        "#pragma once\n"
        f'inline constexpr char startup_elf_sha256[] = "{elf_identity["sha256"]}";\n'
    )
    lifter.write_if_changed(str(output_directory / "startup_identity.hpp"), identity_header)
    manifest = {
        "candidate_revision": revision, "elf": elf_identity,
        "entry": loader, "translated_ranges": translated_ranges,
        "observed_targets": sorted(observed_targets),
        "explicit_boundary_targets": sorted(required_targets - defined_targets),
        "source": fingerprint(output_directory / "ppu_recomp.cpp"),
        "scope": "Bounded PPU ranges extended from observed targets; function boundaries remain unverified",
    }
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(f"Bounded startup generated: {len(translated_targets)} real PPU ranges with explicit boundary handlers")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT_DIRECTORY)
    parser.add_argument("--extend-from-trace", type=Path)
    arguments = parser.parse_args()
    generate_startup(arguments.elf.resolve(strict=True), arguments.output, arguments.extend_from_trace)


if __name__ == "__main__":
    main()
