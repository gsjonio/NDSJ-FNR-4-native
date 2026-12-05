"""Check the optional Ghidra MCP bridge with the audited synthetic PowerPC ELF."""

import asyncio
import os
import subprocess
import sys
import tempfile
import tomllib
from pathlib import Path

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client

from inspect_disc import fingerprint
from verify_runtime import CANDIDATE_DIRECTORY, PROJECT_DIRECTORY, verify_candidate


async def verify_connection(image: Path) -> None:
    config_path = PROJECT_DIRECTORY / ".codex/config.toml"
    settings = tomllib.loads(config_path.read_text(encoding="utf-8"))["mcp_servers"]["ghidra"]
    arguments = list(settings["args"])
    target_index = arguments.index("--binary") + 1
    arguments[target_index] = str(image)
    environment = {}
    for name in settings["env_vars"]:
        if not os.environ.get(name):
            raise ValueError(f"Missing Ghidra environment variable: {name}")
        environment[name] = os.environ[name]
    server = StdioServerParameters(
        command=settings["command"], args=arguments, env=environment, cwd=PROJECT_DIRECTORY,
    )
    async with stdio_client(server) as (reader, writer):
        async with ClientSession(reader, writer) as session:
            await session.initialize()
            available = await session.list_tools()
            names = {tool.name for tool in available.tools}
            missing = set(settings["enabled_tools"]) - names
            if missing:
                raise ValueError(f"Missing Ghidra analysis tools: {sorted(missing)}")
            response = await session.call_tool("get_program_info", {})
            if response.isError or not response.structuredContent:
                raise ValueError(f"Ghidra program inspection failed: {response.content}")
            info = response.structuredContent
            if info["sha256"].lower() != fingerprint(image)["sha256"]:
                raise ValueError("Ghidra opened a different image")
            if info["processor"] != "PowerPC" or info["endian"] != "big":
                raise ValueError("Unexpected synthetic ELF architecture")
            if info["pointer_size"] != 8:
                raise ValueError("Expected a 64-bit PowerPC program")
            print("Ghidra verified the synthetic ELF identity, PowerPC architecture and byte order")


def main() -> None:
    verify_candidate()
    output_directory = PROJECT_DIRECTORY / "local/devkit"
    output_directory.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output_directory) as directory:
        image = Path(directory) / "probe.elf"
        generator = CANDIDATE_DIRECTORY / "tools/make_smoke_elf.py"
        subprocess.run([sys.executable, str(generator), "--out", str(image)], check=True)
        asyncio.run(asyncio.wait_for(verify_connection(image), timeout=120))


if __name__ == "__main__":
    main()
