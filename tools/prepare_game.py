"""Prepare verified local game files without changing the original media."""

import argparse
import json
import shutil
import subprocess
import tempfile
from pathlib import Path, PurePosixPath

from inspect_disc import fingerprint, inspect, sfo_fields


PROJECT_DIRECTORY = Path(__file__).resolve().parents[1]
LOCAL_DIRECTORY = PROJECT_DIRECTORY / "local"
DEFAULT_OUTPUT_DIRECTORY = LOCAL_DIRECTORY / "game-blus30285"
EXPECTED_TITLE_ID = "BLUS30285"
EXPECTED_APP_VERSION = "01.00"
ELF_HEADER_SIZE = 64
ELF_IDENTITY = b"\x7fELF\x02\x02\x01"


def verify_local_destination(output_directory: Path) -> Path:
    resolved_directory = output_directory.resolve()
    local_root = LOCAL_DIRECTORY.resolve()
    if not resolved_directory.is_relative_to(local_root):
        raise ValueError("Prepared game files must stay under local/")
    if resolved_directory == local_root:
        raise ValueError("The output must be a dedicated directory under local/")
    return resolved_directory


def verify_archive_paths(iso_path: Path, seven_zip: str) -> None:
    command = [seven_zip, "l", "-tiso", "-slt", "-ba", "--", str(iso_path)]
    listing = subprocess.check_output(command, text=True, encoding="utf-8")
    for line in listing.splitlines():
        if line.startswith("Symbolic Link = ") and line != "Symbolic Link = ":
            raise ValueError("Archive symbolic links are not supported")
        if not line.startswith("Path = "):
            continue
        member_name = line.removeprefix("Path = ").replace("\\", "/")
        member_path = PurePosixPath(member_name)
        if member_path.is_absolute():
            raise ValueError("Archive contains an absolute member path")
        if ".." in member_path.parts:
            raise ValueError("Archive member path leaves the extraction directory")
        if ":" in member_name:
            raise ValueError("Archive contains a drive-qualified member path")


def verify_identity(inventory: dict, elf_path: Path, original_self: Path) -> None:
    fields = inventory["sfo"]
    if fields["TITLE_ID"] != EXPECTED_TITLE_ID:
        raise ValueError("This prototype requires BLUS30285")
    if fields.get("APP_VER") != EXPECTED_APP_VERSION:
        raise ValueError("This prototype requires application version 01.00")
    with elf_path.open("rb") as elf_file:
        elf_header = elf_file.read(ELF_HEADER_SIZE)
    if len(elf_header) != ELF_HEADER_SIZE:
        raise ValueError("The decrypted ELF header is truncated")
    if not elf_header.startswith(ELF_IDENTITY):
        raise ValueError("Expected a decrypted big-endian ELF64 file")
    with original_self.open("rb") as self_file:
        self_header = self_file.read(4096)
    if elf_header not in self_header:
        raise ValueError("ELF header does not match the original SELF header")


def verify_existing(output_directory: Path, iso_path: Path, elf_path: Path) -> None:
    manifest_path = output_directory / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    if manifest["source_iso"] != fingerprint(iso_path):
        raise ValueError("Prepared directory belongs to different media")
    if manifest["source_elf"] != fingerprint(elf_path):
        raise ValueError("Prepared directory belongs to a different ELF")
    expected_paths = set(manifest["files"])
    observed_paths = set()
    for file_path in output_directory.rglob("*"):
        if file_path.is_symlink():
            raise ValueError("Prepared game directory must not contain symbolic links")
        if not file_path.is_file() or file_path == manifest_path:
            continue
        member_name = file_path.relative_to(output_directory).as_posix()
        observed_paths.add(member_name)
        if member_name not in expected_paths:
            raise ValueError(f"Unexpected prepared file: {member_name}")
        if fingerprint(file_path) != manifest["files"][member_name]:
            raise ValueError(f"Prepared file changed: {member_name}")
    if observed_paths != expected_paths:
        raise ValueError("Prepared game directory is incomplete")


def prepare_game(iso_path: Path, elf_path: Path, seven_zip: str, output_directory: Path) -> Path:
    iso_path = iso_path.resolve(strict=True)
    elf_path = elf_path.resolve(strict=True)
    output_directory = verify_local_destination(output_directory)
    LOCAL_DIRECTORY.mkdir(exist_ok=True)
    if output_directory.exists():
        verify_existing(output_directory, iso_path, elf_path)
        return output_directory / "manifest.json"

    output_directory.parent.mkdir(parents=True, exist_ok=True)

    verify_archive_paths(iso_path, seven_zip)
    with tempfile.TemporaryDirectory(dir=LOCAL_DIRECTORY) as temporary_directory:
        staging_directory = Path(temporary_directory)
        metadata_directory = staging_directory / "metadata"
        metadata_directory.mkdir()
        inventory = inspect(iso_path, seven_zip, metadata_directory)
        verify_identity(inventory, elf_path, metadata_directory / "EBOOT.BIN")
        prepared_directory = staging_directory / "prepared"
        prepared_directory.mkdir()
        extraction_command = [
            seven_zip, "x", "-tiso", "-y", f"-o{prepared_directory}", "--",
            str(iso_path), "PS3_GAME/*", "PS3_DISC.SFB",
        ]
        with (staging_directory / "extraction.log").open("wb") as log_file:
            subprocess.run(extraction_command, stdout=log_file, stderr=subprocess.STDOUT, check=True)
        extracted_sfo = prepared_directory / "PS3_GAME/PARAM.SFO"
        if sfo_fields(extracted_sfo.read_bytes()) != inventory["sfo"]:
            raise ValueError("Extracted game metadata differs from inspected media")
        shutil.copyfile(elf_path, prepared_directory / "PS3_GAME/USRDIR/EBOOT.elf")
        if fingerprint(prepared_directory / "PS3_GAME/USRDIR/EBOOT.elf") != fingerprint(elf_path):
            raise ValueError("Copied ELF differs from the supplied executable")
        extracted_self = prepared_directory / "PS3_GAME/USRDIR/EBOOT.BIN"
        expected_self = inventory["members"]["PS3_GAME/USRDIR/EBOOT.BIN"]
        if fingerprint(extracted_self) != expected_self:
            raise ValueError("Extracted SELF differs from inspected media")
        file_fingerprints = {}
        for file_path in sorted(prepared_directory.rglob("*")):
            if file_path.is_file():
                member_name = file_path.relative_to(prepared_directory).as_posix()
                file_fingerprints[member_name] = fingerprint(file_path)
        manifest = {
            "schema_version": 1,
            "source_iso": inventory["iso"],
            "source_elf": fingerprint(elf_path),
            "sfo": inventory["sfo"],
            "files": file_fingerprints,
            "scope": "Verified local extraction; game execution remains unverified",
        }
        (prepared_directory / "manifest.json").write_text(
            json.dumps(manifest, indent=2) + "\n", encoding="utf-8",
        )
        prepared_directory.rename(output_directory)
    return output_directory / "manifest.json"


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path)
    parser.add_argument("--elf", type=Path, required=True)
    parser.add_argument("--seven-zip", default="7z")
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT_DIRECTORY)
    arguments = parser.parse_args()
    manifest_path = prepare_game(arguments.iso, arguments.elf, arguments.seven_zip, arguments.output)
    print(f"Prepared game manifest: {manifest_path}")


if __name__ == "__main__":
    main()
