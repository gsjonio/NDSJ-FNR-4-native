---
name: ps3-recompilation
description: Trace and correct PPU or SPU static translation gaps in a pinned PS3Recomp pipeline.
---

# PS3 recompilation

Start with the active criterion and the last private trace. Compare the ELF identity with the manifest before using a target from another run. Check the pinned revision in docs/ps3recomp-audit.md.

For PPU, confirm that a reported uncompiled target lies in executable bytes, identify its descriptor, TOC and inputs, and extend through tools/build_port.py --extend-from-trace only for that stop reason. For an unsupported instruction, reproduce operand width, condition flags and memory effects with original synthetic inputs. Apply changes to the generator or reviewed upstream patch and regenerate.

For SPU, compare the file offset of each PT_LOAD with its local-store address, permissions, file size and memory size. Verify entry points, holes, aliases and direct and indirect destinations. Inspect the canonical pipeline diagnostics under local/ before accepting coverage. Compilation of an object, registration of its workload and execution through DMA/SPURS each need their own evidence.

Use the project’s native tests and a fresh trace. Keep generated C/C++ and diagnostic bytes in local/. Reference: docs/architecture.md and the pinned ps3recomp tools under local/ps3recomp/tools/.
