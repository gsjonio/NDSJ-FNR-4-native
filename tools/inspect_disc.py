"""Identify PS3 media and save hashes under local/ (Python 3.11+)."""

import argparse
import hashlib
import json
import struct
import subprocess
import tempfile
from pathlib import Path


LOCAL_DIRECTORY = Path(__file__).resolve().parents[1] / "local"
DISC_METADATA_MEMBER = "PS3_DISC.SFB"
GAME_METADATA_MEMBER = "PS3_GAME/PARAM.SFO"
EXECUTABLE_MEMBER = "PS3_GAME/USRDIR/EBOOT.BIN"
DISC_MEMBERS = (DISC_METADATA_MEMBER, GAME_METADATA_MEMBER, EXECUTABLE_MEMBER)

NULL_BYTE = b"\0"

# PARAM.SFO uses little-endian integers.
SFO_SIGNATURE = b"\0PSF"
SFO_HEADER_LAYOUT = struct.Struct("<4s4I")
SFO_ENTRY_LAYOUT = struct.Struct("<HHIII")
SFO_TEXT_FORMAT = 0x0204
SFO_METADATA_FIELDS = (
    "TITLE_ID",
    "TITLE",
    "APP_VER",
    "VERSION",
    "PS3_SYSTEM_VER",
    "CATEGORY",
)

# PS3_DISC.SFB uses big-endian integers and 32-byte directory records.
SFB_SIGNATURE = b".SFB"
SFB_DIRECTORY_OFFSET = 32
SFB_ENTRY_LAYOUT = struct.Struct(">16sII8x")

SCE_SIGNATURE = b"SCE\0"
SCE_HEADER_SIZE = 32
SCE_TYPE_LAYOUT = struct.Struct(">8xHH")
SELF_CONTAINER_TYPE = 1
ELF_SIGNATURE = b"\x7fELF"
ELF_IDENTIFICATION_SIZE = 16
EXECUTABLE_PROBE_SIZE = 64


def sfo_fields(data: bytes) -> dict[str, str]:
    """Read selected text fields after validating the SFO table boundaries."""
    (
        signature,
        _format_version,
        key_table_offset,
        value_table_offset,
        entry_count,
    ) = SFO_HEADER_LAYOUT.unpack_from(data)

    file_size = len(data)
    entry_table_size = SFO_ENTRY_LAYOUT.size * entry_count
    entry_table_end = SFO_HEADER_LAYOUT.size + entry_table_size

    if signature != SFO_SIGNATURE:
        raise ValueError("Invalid PARAM.SFO header")
    if entry_table_end > key_table_offset:
        raise ValueError("Invalid PARAM.SFO header")
    if key_table_offset > value_table_offset:
        raise ValueError("Invalid PARAM.SFO header")
    if value_table_offset > file_size:
        raise ValueError("Invalid PARAM.SFO header")

    fields = {}
    for entry_index in range(entry_count):
        entry_offset = SFO_HEADER_LAYOUT.size + SFO_ENTRY_LAYOUT.size * entry_index
        (
            key_offset,
            value_format,
            value_size,
            value_capacity,
            value_offset,
        ) = SFO_ENTRY_LAYOUT.unpack_from(data, entry_offset)

        key_start = key_table_offset + key_offset
        key_end = data.index(NULL_BYTE, key_start, value_table_offset)
        field_name = data[key_start:key_end].decode("ascii")
        if field_name not in SFO_METADATA_FIELDS:
            continue

        value_start = value_table_offset + value_offset
        value_end = value_start + value_size
        if value_format != SFO_TEXT_FORMAT:
            raise ValueError(f"Invalid PARAM.SFO field: {field_name}")
        if value_size > value_capacity:
            raise ValueError(f"Invalid PARAM.SFO field: {field_name}")
        if value_end > file_size:
            raise ValueError(f"Invalid PARAM.SFO field: {field_name}")

        value_bytes = data[value_start:value_end].rstrip(NULL_BYTE)
        fields[field_name] = value_bytes.decode("utf-8")

    if not fields.get("TITLE_ID"):
        raise ValueError("Missing TITLE_ID in PARAM.SFO")
    return fields


def sfb_title_id(data: bytes) -> str:
    """Find TITLE_ID in the SFB directory and validate its byte range."""
    if not data.startswith(SFB_SIGNATURE):
        raise ValueError("Invalid PS3_DISC.SFB header")

    file_size = len(data)
    last_complete_entry_offset = file_size - SFB_ENTRY_LAYOUT.size
    directory_end = last_complete_entry_offset + 1
    for entry_offset in range(SFB_DIRECTORY_OFFSET, directory_end, SFB_ENTRY_LAYOUT.size):
        key_bytes, value_offset, value_size = SFB_ENTRY_LAYOUT.unpack_from(data, entry_offset)
        if not key_bytes.strip(NULL_BYTE):
            break

        field_name = key_bytes.rstrip(NULL_BYTE)
        if field_name != b"TITLE_ID":
            continue

        value_end = value_offset + value_size
        if value_size == 0:
            raise ValueError("Invalid TITLE_ID field in PS3_DISC.SFB")
        if value_end > file_size:
            raise ValueError("Invalid TITLE_ID field in PS3_DISC.SFB")

        title_id_bytes = data[value_offset:value_end].rstrip(NULL_BYTE)
        return title_id_bytes.decode("ascii")

    raise ValueError("Missing TITLE_ID in PS3_DISC.SFB")


def executable_header(path: Path) -> dict[str, object]:
    with path.open("rb") as executable_file:
        header = executable_file.read(EXECUTABLE_PROBE_SIZE)

    has_sce_header = header.startswith(SCE_SIGNATURE) and len(header) >= SCE_HEADER_SIZE
    if has_sce_header:
        key_revision, container_type = SCE_TYPE_LAYOUT.unpack_from(header)
        container_name = "SCE"
        if container_type == SELF_CONTAINER_TYPE:
            container_name = "SELF"
        return {"container": container_name, "key_revision": key_revision}

    has_elf_header = header.startswith(ELF_SIGNATURE) and len(header) >= ELF_IDENTIFICATION_SIZE
    if has_elf_header:
        return {"container": "ELF"}
    return {"container": "unknown"}


def fingerprint(path: Path) -> dict[str, object]:
    with path.open("rb") as source_file:
        digest = hashlib.file_digest(source_file, "sha256")
    return {"bytes": path.stat().st_size, "sha256": digest.hexdigest()}


def inspect(iso: Path, seven_zip: str, work: Path) -> dict[str, object]:
    """Extract selected disc members, cross-check their identity and hash them."""
    extraction_command = [
        seven_zip,
        "e",
        "-tiso",
        "-y",
        f"-o{work}",
        "--",
        str(iso.resolve()),
        *DISC_MEMBERS,
    ]
    subprocess.run(extraction_command, check=True, stdout=subprocess.DEVNULL)

    extracted_paths = {}
    for member_name in DISC_MEMBERS:
        extracted_paths[member_name] = work / Path(member_name).name

    game_metadata_path = extracted_paths[GAME_METADATA_MEMBER]
    disc_metadata_path = extracted_paths[DISC_METADATA_MEMBER]
    executable_path = extracted_paths[EXECUTABLE_MEMBER]

    fields = sfo_fields(game_metadata_path.read_bytes())
    disc_title_id = sfb_title_id(disc_metadata_path.read_bytes())
    normalized_disc_title_id = disc_title_id.replace("-", "")
    if normalized_disc_title_id != fields["TITLE_ID"]:
        raise ValueError("TITLE_ID mismatch between PS3_DISC.SFB and PARAM.SFO")

    member_fingerprints = {}
    for member_name, extracted_path in extracted_paths.items():
        member_fingerprints[member_name] = fingerprint(extracted_path)

    return {
        "iso": fingerprint(iso),
        "sfo": fields,
        "sfb_title_id": disc_title_id,
        "eboot": executable_header(executable_path),
        "members": member_fingerprints,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path)
    parser.add_argument("--seven-zip", default="7z", help="path to 7z.exe")
    arguments = parser.parse_args()
    LOCAL_DIRECTORY.mkdir(exist_ok=True)
    report_path = LOCAL_DIRECTORY / "disc-inventory.json"
    with tempfile.TemporaryDirectory(dir=LOCAL_DIRECTORY) as temporary_directory:
        working_directory = Path(temporary_directory)
        inventory = inspect(arguments.iso, arguments.seven_zip, working_directory)
        report_json = json.dumps(inventory, indent=2, ensure_ascii=False) + "\n"

        # Publish the report only after extraction and validation have succeeded.
        pending_report_path = working_directory / report_path.name
        pending_report_path.write_text(report_json, encoding="utf-8")
        pending_report_path.replace(report_path)
    print(report_path)


if __name__ == "__main__":
    main()
