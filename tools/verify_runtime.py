"""Build the audited candidate runtime and verify selected native components."""

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import xml.etree.ElementTree as ElementTree
from pathlib import Path


PROJECT_DIRECTORY = Path(__file__).resolve().parents[1]
CANDIDATE_DIRECTORY = PROJECT_DIRECTORY / "local/ps3recomp"
BUILD_DIRECTORY = PROJECT_DIRECTORY / "local/runtime-build-llvm22"
DEFAULT_COMPILER = PROJECT_DIRECTORY / "local/toolchains/llvm-22.1.8/bin/clang-cl.exe"
EXPECTED_REVISION = "e85647a33ce5f9391788f0e3f52ab395a7fe6a89"
EXPECTED_COMPILER_VERSION = "22.1.8"
NATIVE_TEST_TARGETS = {
    "test_vm_write_watch": ("vm_write_watch", "vm_write_watch_off", "vm_write_watch_strict"),
    "test_vm_preserve": ("vm_preserve",),
    "test_log_first": ("log_first",),
    "test_rsx_present_policy": ("rsx_present_policy",),
    "test_rsx_gpu_wait": ("rsx_gpu_wait",),
    "test_rsx_fence_wait": ("rsx_fence_wait",),
    "test_vmx_fmaf": ("vmx_fmaf",),
    "test_vertex_current_color": ("vertex_current_color",),
    "test_gcm_report_clock": ("gcm_report_clock",),
}
RUNTIME_OPTIONS = {
    "CMAKE_BUILD_TYPE": "Release",
    "PS3RECOMP_BUILD_TESTS": "ON",
    "PS3RECOMP_RSX_VULKAN": "OFF",
    "PS3RECOMP_FFMPEG_RUNTIME": "OFF",
    "PS3RECOMP_ATRAC_LGPL": "ON",
}


def read_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cmake", type=Path, required=True, help="Path to cmake.exe")
    parser.add_argument("--ninja", type=Path, required=True, help="Path to ninja.exe")
    parser.add_argument("--compiler", type=Path, default=DEFAULT_COMPILER, help="Path to clang-cl.exe")
    return parser.parse_args()


def verify_candidate() -> str:
    """Require the audited revision and unchanged candidate build sources."""
    revision_command = ["git", "-C", str(CANDIDATE_DIRECTORY), "rev-parse", "HEAD"]
    revision = subprocess.check_output(revision_command, text=True).strip()
    if revision != EXPECTED_REVISION:
        raise ValueError("Candidate revision does not match the audited revision")
    source_status_command = [
        "git", "-C", str(CANDIDATE_DIRECTORY), "status", "--porcelain",
        "--untracked-files=all", "--", "CMakeLists.txt", "cmake", "include",
        "libs", "runtime", "tests", "third_party", "tools",
    ]
    source_status = subprocess.check_output(source_status_command, text=True).strip()
    if source_status:
        raise ValueError("Candidate build sources differ from the audited revision")
    return revision


def verify_toolchain(arguments: argparse.Namespace) -> tuple[str, str]:
    """Check explicit tool paths and the audited candidate/compiler versions."""
    ctest_path = arguments.cmake.parent / "ctest.exe"
    for tool_path in (arguments.cmake, arguments.ninja, arguments.compiler, ctest_path):
        if not tool_path.is_file():
            raise FileNotFoundError(f"Required build tool was not found: {tool_path}")
    revision = verify_candidate()

    compiler_command = [str(arguments.compiler), "--version"]
    compiler_output = subprocess.check_output(compiler_command, text=True)
    compiler_description = compiler_output.splitlines()[0]
    compiler_words = compiler_description.split()
    if compiler_words[:2] != ["clang", "version"]:
        raise ValueError("Expected a clang-cl compiler version description")
    if compiler_words[2:3] != [EXPECTED_COMPILER_VERSION]:
        raise ValueError("Compiler version does not match LLVM 22.1.8")
    return revision, compiler_description


def run_logged_step(command: list[str], environment: dict[str, str], log_name: str) -> None:
    """Keep complete command output locally and propagate nonzero exit codes."""
    log_path = BUILD_DIRECTORY / log_name
    with log_path.open("wb") as log_file:
        result = subprocess.run(
            command, env=environment, stdout=log_file, stderr=subprocess.STDOUT,
        )
    if result.returncode != 0:
        raise RuntimeError(f"Build verification step failed; see {log_path}")


def verify_test_report(report_path: Path, expected_names: list[str]) -> list[str]:
    """Reject missing, duplicate, failed or skipped tests in the CTest report."""
    report = ElementTree.parse(report_path).getroot()
    test_cases = report.findall("testcase")
    observed_names = [test_case.attrib["name"] for test_case in test_cases]
    if sorted(observed_names) != sorted(expected_names):
        raise ValueError("CTest report does not contain exactly the selected native tests")
    for test_case in test_cases:
        if test_case.attrib.get("status") != "run":
            raise ValueError(f"Native test was not executed: {test_case.attrib['name']}")
        for failure_tag in ("failure", "error", "skipped"):
            if test_case.find(failure_tag) is not None:
                raise ValueError(f"Native test did not pass: {test_case.attrib['name']}")
    return observed_names


def main() -> None:
    arguments = read_arguments()
    arguments.cmake = arguments.cmake.resolve()
    arguments.ninja = arguments.ninja.resolve()
    arguments.compiler = arguments.compiler.resolve()
    revision, compiler_description = verify_toolchain(arguments)

    sys.path.insert(0, str(CANDIDATE_DIRECTORY / "tools"))
    from msvc_env import environ

    environment = environ()
    environment["PATH"] = str(arguments.compiler.parent) + os.pathsep + environment["PATH"]
    BUILD_DIRECTORY.mkdir(parents=True, exist_ok=True)
    result_path = BUILD_DIRECTORY / "result.json"
    result_path.write_text(json.dumps({"status": "incomplete"}) + "\n", encoding="utf-8")

    configure_command = [
        str(arguments.cmake), "-S", str(CANDIDATE_DIRECTORY),
        "-B", str(BUILD_DIRECTORY), "-G", "Ninja",
        "-DCMAKE_MAKE_PROGRAM=" + str(arguments.ninja),
        "-DCMAKE_C_COMPILER=" + str(arguments.compiler),
        "-DCMAKE_CXX_COMPILER=" + str(arguments.compiler),
        "-DPython3_EXECUTABLE=" + sys.executable,
    ]
    for option_name, option_value in RUNTIME_OPTIONS.items():
        configure_command.append(f"-D{option_name}={option_value}")
    run_logged_step(configure_command, environment, "configure.log")
    print("Runtime configuration passed", flush=True)

    build_command = [
        str(arguments.cmake), "--build", str(BUILD_DIRECTORY), "--parallel", "4",
        "--target", "ps3recomp_runtime", *NATIVE_TEST_TARGETS,
    ]
    run_logged_step(build_command, environment, "build.log")
    print("Runtime and selected native test targets built", flush=True)

    expected_test_names = []
    for target_test_names in NATIVE_TEST_TARGETS.values():
        expected_test_names.extend(target_test_names)
    escaped_test_names = [re.escape(name) for name in expected_test_names]
    selection_pattern = "^(" + "|".join(escaped_test_names) + ")$"
    test_report_path = BUILD_DIRECTORY / "native-tests.xml"
    test_command = [
        str(arguments.cmake.parent / "ctest.exe"), "--test-dir", str(BUILD_DIRECTORY),
        "--output-on-failure", "--no-tests=error",
        "--output-junit", str(test_report_path), "-R", selection_pattern,
    ]
    run_logged_step(test_command, environment, "ctest.log")
    passed_tests = verify_test_report(test_report_path, expected_test_names)

    runtime_path = BUILD_DIRECTORY / "ps3recomp_runtime.lib"
    runtime_bytes = runtime_path.read_bytes()
    if not runtime_bytes:
        raise ValueError("Runtime archive is empty")
    result = {
        "status": "passed",
        "candidate_revision": revision,
        "compiler": compiler_description,
        "python_executable": sys.executable,
        "runtime_options": RUNTIME_OPTIONS,
        "configure_command": configure_command,
        "build_command": build_command,
        "test_command": test_command,
        "passed_tests": passed_tests,
        "runtime_size": len(runtime_bytes),
        "runtime_sha256": hashlib.sha256(runtime_bytes).hexdigest(),
        "scope": "Native component tests with synthetic data; game execution remains unverified",
    }
    result_path.write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"Native runtime: {len(passed_tests)} selected component tests passed")


if __name__ == "__main__":
    main()
