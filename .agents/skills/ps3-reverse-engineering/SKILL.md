---
name: ps3-reverse-engineering
description: Identify PS3 media, ELF layouts, imports and bounded call paths using local inventories or Ghidra.
---

# PS3 reverse engineering

Read the current question in PS3_PROJECT_STATE.md. Reuse the private inventory for the identified Title ID and revision. For new media, inspect tools/inspect_disc.py --help via Poetry and preserve original files. Distinguish SELF, ELF, descriptor address and code address before naming an entry point.

When the binary view resolves a concrete ambiguity, follow docs/devkit.md to open GhidraMCP. Call get_program_info to verify architecture and program identity before reading functions or imports. Check a reference against the disassembly and its mapped section; use the decompiler as a hypothesis. Bound queries to the relevant routine or caller.

Report how the evidence distinguishes the candidate interpretations. Keep raw examples, addresses, hashes and the Ghidra database under local/. In the public SDD record the verified contract, the tool/version and remaining ambiguity. The pinned interface inventory in docs/ps3recomp-audit.md is a starting point for matching a firmware import.
