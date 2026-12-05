"""Check project discovery with the installed Codex CLI without running a model."""

import json
import re
import shutil
import subprocess
import tomllib
from pathlib import Path


PROJECT_DIRECTORY = Path(__file__).resolve().parents[1]
CODEX_DIRECTORY = PROJECT_DIRECTORY / ".codex"
SKILLS_DIRECTORY = PROJECT_DIRECTORY / ".agents" / "skills"


def codex_json(*arguments: str):
    executable = shutil.which("codex")
    if executable is None:
        raise FileNotFoundError("Codex CLI is missing from PATH")
    result = subprocess.run(
        [executable, *arguments], cwd=PROJECT_DIRECTORY, check=True,
        stdout=subprocess.PIPE, encoding="utf-8", timeout=60,
    )
    return json.loads(result.stdout)


def advertised_roles(messages: list[dict]) -> str:
    for message in messages:
        for namespace in message.get("tools", []):
            if namespace.get("name") != "collaboration":
                continue
            for tool in namespace.get("tools", []):
                if tool["name"] == "spawn_agent":
                    parameters = tool["parameters"]["properties"]
                    return parameters["agent_type"]["description"]
    raise ValueError("Codex did not advertise custom agent selection")


def verify_model(settings: dict, catalog: dict) -> None:
    model = settings["model"]
    effort = settings["model_reasoning_effort"]
    if model not in catalog:
        raise ValueError(f"Model missing from the bundled catalog: {model}")
    levels = catalog[model]["supported_reasoning_levels"]
    if effort not in {level["effort"] for level in levels}:
        raise ValueError(f"Unsupported reasoning effort for {model}: {effort}")


def verify_roles(description: str, catalog: dict) -> None:
    profiles = sorted((CODEX_DIRECTORY / "agents").glob("*.toml"))
    if len(profiles) != 8:
        raise ValueError("Expected eight project agent profiles")
    names = set()
    for path in profiles:
        profile = tomllib.loads(path.read_text(encoding="utf-8"))
        name = profile["name"]
        if name in names:
            raise ValueError(f"Duplicate project agent name: {name}")
        names.add(name)
        verify_model(profile, catalog)
        _, marker, remaining = description.partition(f"{name}: {{\n")
        block = remaining.partition("\n}")[0]
        model = profile["model"]
        effort = profile["model_reasoning_effort"]
        if not marker or profile["description"] not in block:
            raise ValueError(f"Codex did not advertise the configured profile: {name}")
        if f"model is set to `{model}`" not in block:
            raise ValueError(f"Codex advertised a different model for {name}")
        if f"reasoning effort is set to `{effort}`" not in block:
            raise ValueError(f"Codex advertised a different reasoning effort for {name}")
        print(f"Agent {name}: {model} / {effort}")


def verify_skills(messages: list[dict]) -> None:
    text = "\n".join(
        part["text"] for message in messages for part in message.get("content", [])
        if "text" in part
    ).replace("\\", "/")
    root_pattern = re.escape(SKILLS_DIRECTORY.as_posix())
    root_match = re.search(r"`(r\d+)` = `" + root_pattern + r"`", text, re.IGNORECASE)
    if root_match is None:
        raise ValueError("Codex did not load the project skills directory")
    skill_root = root_match.group(1)
    skills = sorted(SKILLS_DIRECTORY.glob("*/SKILL.md"))
    if len(skills) != 6:
        raise ValueError("Expected six project skills")
    for skill in skills:
        name = skill.parent.name
        if f"(file: {skill_root}/{name}/SKILL.md)" not in text:
            raise ValueError(f"Codex did not discover the project skill: {name}")
        print(f"Skill {name}: discovered")
    if "PS3_PROJECT_STATE.md" not in text:
        raise ValueError("Shared state instructions missing from the initial context")


def main() -> None:
    project = tomllib.loads((CODEX_DIRECTORY / "config.toml").read_text(encoding="utf-8"))
    codex_json("app-server", "--strict-config", "--print-startup-config")
    models = codex_json("debug", "models", "--bundled")["models"]
    catalog = {entry["slug"]: entry for entry in models}
    verify_model(project, catalog)
    messages = codex_json("debug", "prompt-input", "Check native port devkit discovery")
    verify_roles(advertised_roles(messages), catalog)
    verify_skills(messages)
    server = codex_json("mcp", "get", "ghidra", "--json")
    configured = project["mcp_servers"]["ghidra"]
    if server["enabled"] != configured["enabled"]:
        raise ValueError("Effective Ghidra activation differs from the project configuration")
    if set(server["enabled_tools"]) != set(configured["enabled_tools"]):
        raise ValueError("Effective Ghidra tool access differs from the project allowlist")
    print("Project configuration, model catalog and discovery checks passed")


if __name__ == "__main__":
    main()
