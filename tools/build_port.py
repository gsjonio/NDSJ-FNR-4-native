"""Configure, build and test the native host using the audited toolchain."""

import argparse
import json
import os
import subprocess
import sys
from pathlib import Path

from verify_runtime import (
    CANDIDATE_DIRECTORY, DEFAULT_COMPILER, PROJECT_DIRECTORY, verify_test_report, verify_toolchain,
)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cmake", type=Path, required=True)
    parser.add_argument("--ninja", type=Path, required=True)
    parser.add_argument("--compiler", type=Path, default=DEFAULT_COMPILER)
    parser.add_argument("--configuration", choices=("diagnostic", "release"), default="diagnostic")
    parser.add_argument("--game-dir", type=Path, default=PROJECT_DIRECTORY / "local/game-blus30285/PS3_GAME")
    parser.add_argument("--elf", type=Path, default=PROJECT_DIRECTORY / "local/game-blus30285/PS3_GAME/USRDIR/EBOOT.elf")
    parser.add_argument("--extend-from-trace", type=Path)
    arguments = parser.parse_args()
    arguments.cmake = arguments.cmake.resolve()
    arguments.ninja = arguments.ninja.resolve()
    arguments.compiler = arguments.compiler.resolve()
    revision, compiler = verify_toolchain(arguments)
    sys.path.insert(0, str(CANDIDATE_DIRECTORY / "tools"))
    from msvc_env import environ

    environment = environ()
    environment["PATH"] = str(arguments.compiler.parent) + os.pathsep + environment["PATH"]
    build_directory = PROJECT_DIRECTORY / "local/build" / arguments.configuration
    build_directory.mkdir(parents=True, exist_ok=True)
    result_path = build_directory / "result.json"
    result_path.write_text('{"status": "incomplete"}\n', encoding="utf-8")
    from generate_startup import DEFAULT_OUTPUT_DIRECTORY, generate_startup

    generate_startup(arguments.elf.resolve(strict=True), DEFAULT_OUTPUT_DIRECTORY, arguments.extend_from_trace)
    commands = [
        [str(arguments.cmake), "--preset", arguments.configuration,
         "-DCMAKE_MAKE_PROGRAM=" + str(arguments.ninja),
         "-DCMAKE_C_COMPILER=" + str(arguments.compiler),
         "-DCMAKE_CXX_COMPILER=" + str(arguments.compiler),
         "-DPython3_EXECUTABLE=" + sys.executable],
        [str(arguments.cmake), "--build", "--preset", arguments.configuration],
        [str(arguments.cmake.parent / "ctest.exe"), "--preset", arguments.configuration,
         "--output-junit", str(build_directory / "tests.xml")],
        [str(build_directory / "fnr4.exe"), "--game-dir", str(arguments.game_dir),
         "--elf", str(arguments.elf), "--validate-only"],
    ]
    for step_name, command in zip(("configure", "build", "test", "validate"), commands):
        with (build_directory / (step_name + ".log")).open("wb") as log_file:
            result = subprocess.run(
                command, cwd=PROJECT_DIRECTORY, env=environment,
                stdout=log_file, stderr=subprocess.STDOUT,
            )
        if result.returncode != 0:
            raise RuntimeError(f"Native host {step_name} failed; see {build_directory}")
        print(f"Native host {step_name} passed", flush=True)
    passed_tests = verify_test_report(
        build_directory / "tests.xml", [
            "game_inputs", "host_help", "host_requires_inputs", "process_context",
            "user_memory", "monotonic_time", "ppu_memory", "lightweight_mutex",
            "offline_network_control", "offline_network", "semaphore",
            "startup_guard_import", "startup_guard_instruction", "startup_guard_target",
            "startup_guard_syscall", "startup_guard_memory",
        ],
    )
    from verify_ppu_leaf import read_x64_executable

    executable_bytes = read_x64_executable(build_directory / "fnr4.exe")
    result_path.write_text(json.dumps({
        "status": "passed", "candidate_revision": revision, "compiler": compiler,
        "commands": commands, "passed_tests": passed_tests,
        "executable_size": len(executable_bytes),
        "scope": "Host build and synthetic tests; game execution unverified",
    }, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
