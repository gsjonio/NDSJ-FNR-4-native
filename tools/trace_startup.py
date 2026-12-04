"""Run the bounded native startup with a timeout and preserve its actual outcome."""

import argparse
import json
import re
import subprocess
from pathlib import Path

from inspect_disc import fingerprint
from verify_runtime import PROJECT_DIRECTORY


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--configuration", choices=("diagnostic", "release"), default="diagnostic")
    parser.add_argument("--game-dir", type=Path, default=PROJECT_DIRECTORY / "local/game-blus30285/PS3_GAME")
    parser.add_argument("--elf", type=Path, default=PROJECT_DIRECTORY / "local/game-blus30285/PS3_GAME/USRDIR/EBOOT.elf")
    arguments = parser.parse_args()
    output_directory = PROJECT_DIRECTORY / "local/startup-trace" / arguments.configuration
    output_directory.mkdir(parents=True, exist_ok=True)
    executable_path = PROJECT_DIRECTORY / "local/build" / arguments.configuration / "fnr4.exe"
    command = [str(executable_path), "--game-dir", str(arguments.game_dir), "--elf", str(arguments.elf), "--trace-startup"]
    result = {
        "command": command, "executable": fingerprint(executable_path),
        "elf": fingerprint(arguments.elf), "scope": "Bounded native startup",
    }
    with (output_directory / "trace.log").open("wb") as log_file:
        try:
            process = subprocess.run(command, stdout=log_file, stderr=subprocess.STDOUT, timeout=20)
            result["return_code"] = process.returncode
            result["status"] = "stopped" if process.returncode == 2 else "unexpected_result"
        except subprocess.TimeoutExpired:
            result["status"] = "external_timeout"
            result["return_code"] = 124
    trace_text = (output_directory / "trace.log").read_text(encoding="utf-8", errors="replace")
    reasons = re.findall(r"\[startup\] stopped: ([^\r\n]+)", trace_text)
    result["stop_reason"] = reasons[-1] if reasons else None
    targets = re.findall(r"\[startup\] uncompiled target 0x([0-9A-Fa-f]+)", trace_text)
    if len(targets) == 1:
        result["uncompiled_target"] = int(targets[0], 16)
    (output_directory / "result.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(f"Native startup {result['status']}; exit code {result['return_code']}; log {output_directory / 'trace.log'}")
    raise SystemExit(result["return_code"])


if __name__ == "__main__":
    main()
