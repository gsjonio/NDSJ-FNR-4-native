---
name: native-build
description: Reproduce Windows x64 port builds, CTest results and controlled startup stops.
---

# native build

Use docs/development-environment.md for the checkout paths, external Poetry environment and pinned LLVM. Run poetry env info --path and confirm the requested preset. Use poetry run python tools/build_port.py --help to identify supported overrides. Follow the documented CMake/Ninja command for diagnostic or release.

On failure, inspect the first failing configure, compile, link, test or preflight step in local/build/<preset>/. Match the candidate revision, compiler and generated manifest before comparing runs. Reuse tests independent of game data when testing automation: poetry run python -m unittest discover -s tests.

For an integrated host, distinguish --validate-only from actual startup. Use poetry run python tools/trace_startup.py --configuration diagnostic and inspect the stop reason in the private result. Exit 2 identifies a diagnostic stop. For a crash, retain symbols and record the first failing native frame. Return command, preset, exit status, matching test result and evidence path.
