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
from ppu_loader import read_vaddr


class StrictStartupLifter(PPULifter):
    """Keep upstream lowering and replace unsupported instruction no-ops with stops."""

    def _translate(self, instruction, function):
        code = super()._translate(instruction, function)
        if not code:
            return code
        if code.startswith("/* TODO") or "unsupported SPR" in code:
            return f"fnr4_missing_instruction(ctx, 0x{instruction.addr:08X}u);"
        return code


def generate_startup(elf_path: Path, output_directory: Path) -> None:
    revision = verify_candidate()
    output_directory = verify_local_destination(output_directory)
    output_directory.mkdir(parents=True, exist_ok=True)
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

    def read_function(start):
        next_index = bisect.bisect_right(function_starts, start)
        if next_index == len(function_starts):
            raise ValueError("Bounded startup function has no following OPD boundary")
        end = function_starts[next_index]
        function_bytes = read_vaddr(elf_file, start, end - start)
        if function_bytes is None:
            raise ValueError("Startup function is outside initialized ELF memory")
        return disassemble_bytes(function_bytes, start, True), end

    entry_instructions, entry_end = read_function(entry)
    first_target = None
    for instruction in entry_instructions:
        if instruction.mnemonic in ("bl", "bla"):
            addresses = ADDRESS_PATTERN.findall(instruction.operands)
            if addresses:
                first_target = int(addresses[-1], 16)
                break
    if first_target is None:
        raise ValueError("ELF entry has no supported direct call for the bounded experiment")
    called_instructions, called_end = read_function(first_target)
    lifter = StrictStartupLifter()
    lifter.hle_stub_nids = {int(item["stub"], 0): int(item["nid"], 0) for item in imports}
    for instructions, start, end in (
        (entry_instructions, entry, entry_end),
        (called_instructions, first_target, called_end),
    ):
        function = lifter.lift_function(instructions, start, end)
        function.body_lines.insert(0, f"ctx->cia = 0x{start:08X}u; fnr4_trace_function(ctx);")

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
    elf_identity = fingerprint(elf_path)
    identity_header = (
        "#pragma once\n"
        f'inline constexpr char startup_elf_sha256[] = "{elf_identity["sha256"]}";\n'
    )
    lifter.write_if_changed(str(output_directory / "startup_identity.hpp"), identity_header)
    manifest = {
        "candidate_revision": revision, "elf": elf_identity,
        "entry": loader, "translated_ranges": [
            {"start": entry, "end": entry_end}, {"start": first_target, "end": called_end},
        ],
        "explicit_boundary_targets": sorted(required_targets - defined_targets),
        "source": fingerprint(output_directory / "ppu_recomp.cpp"),
        "scope": "Two OPD-bounded PPU ranges; complete function boundaries remain unverified",
    }
    (output_directory / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print("Bounded startup generated: 2 real PPU ranges with explicit boundary handlers")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT_DIRECTORY)
    arguments = parser.parse_args()
    generate_startup(arguments.elf.resolve(strict=True), arguments.output)


if __name__ == "__main__":
    main()
