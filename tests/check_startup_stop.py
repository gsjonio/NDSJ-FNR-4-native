"""Require an explicit native diagnostic stop rather than a crash or fake success."""

import subprocess
import sys


STOP_REASONS = {
    "import": "unsupported firmware import",
    "instruction": "unsupported instruction",
    "target": "uncompiled target",
    "syscall": "unsupported syscall",
    "memory": "guest memory is not initialized",
}


def main() -> None:
    executable_path, action = sys.argv[1:]
    process = subprocess.run([executable_path, action], capture_output=True, text=True, timeout=20)
    expected_message = "[startup] stopped: " + STOP_REASONS[action]
    if process.returncode != 2:
        raise RuntimeError(f"Expected diagnostic exit code 2, got {process.returncode}")
    if expected_message not in process.stderr:
        raise RuntimeError("Native guard did not report its expected stop reason")
    print(f"Explicit native stop verified: {action}")


if __name__ == "__main__":
    main()
