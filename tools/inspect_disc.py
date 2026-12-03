"""Identifica a mídia de PS3 e grava os hashes apenas em local/ (Python 3.11+)."""

import argparse
import hashlib
import json
import struct
import subprocess
import tempfile
from pathlib import Path


LOCAL = Path(__file__).resolve().parents[1] / "local"
MEMBERS = ("PS3_DISC.SFB", "PS3_GAME/PARAM.SFO", "PS3_GAME/USRDIR/EBOOT.BIN")


def sfo_fields(data):
    magic, _, keys, values, count = struct.unpack_from("<4s4I", data)
    if magic != b"\0PSF" or not 20 + 16 * count <= keys <= values <= len(data):
        raise ValueError("cabeçalho PARAM.SFO inválido")
    fields = {}
    for index in range(count):
        key, fmt, size, capacity, offset = struct.unpack_from("<HHIII", data, 20 + 16 * index)
        start = keys + key
        name = data[start:data.index(b"\0", start, values)].decode("ascii")
        if name in ("TITLE_ID", "TITLE", "APP_VER", "VERSION", "PS3_SYSTEM_VER", "CATEGORY"):
            start = values + offset
            if fmt != 0x0204 or size > capacity or start + size > len(data):
                raise ValueError(f"campo PARAM.SFO inválido: {name}")
            fields[name] = data[start:start + size].rstrip(b"\0").decode("utf-8")
    if not fields.get("TITLE_ID"):
        raise ValueError("TITLE_ID ausente em PARAM.SFO")
    return fields


def sfb_title_id(data):
    if not data.startswith(b".SFB"):
        raise ValueError("cabeçalho PS3_DISC.SFB inválido")
    for pos in range(32, len(data) - 31, 32):
        key, offset, size = struct.unpack_from(">16sII", data, pos)
        if not key.strip(b"\0"):
            break
        if key.rstrip(b"\0") == b"TITLE_ID":
            if not size or offset + size > len(data):
                raise ValueError("campo TITLE_ID inválido em PS3_DISC.SFB")
            return data[offset:offset + size].rstrip(b"\0").decode("ascii")
    raise ValueError("TITLE_ID ausente em PS3_DISC.SFB")


def executable_header(path):
    with path.open("rb") as src:
        header = src.read(64)
    if len(header) >= 32 and header.startswith(b"SCE\0"):
        revision, kind = struct.unpack_from(">HH", header, 8)
        return {"container": "SELF" if kind == 1 else "SCE", "key_revision": revision}
    if len(header) >= 16 and header.startswith(b"\x7fELF"):
        return {"container": "ELF"}
    return {"container": "desconhecido"}


def fingerprint(path):
    with path.open("rb") as src:
        digest = hashlib.file_digest(src, "sha256")
    return {"bytes": path.stat().st_size, "sha256": digest.hexdigest()}


def inspect(iso, seven_zip, work):
    subprocess.run([seven_zip, "e", "-tiso", "-y", f"-o{work}", "--",
                    str(iso.resolve()), *MEMBERS], check=True, stdout=subprocess.DEVNULL)
    sfb, sfo, eboot = (work / Path(member).name for member in MEMBERS)
    fields = sfo_fields(sfo.read_bytes())
    disc_id = sfb_title_id(sfb.read_bytes())
    if disc_id.replace("-", "") != fields["TITLE_ID"]:
        raise ValueError("TITLE_ID divergente entre PS3_DISC.SFB e PARAM.SFO")
    return {
        "iso": fingerprint(iso),
        "sfo": fields,
        "sfb_title_id": disc_id,
        "eboot": executable_header(eboot),
        "membros": {member: fingerprint(work / Path(member).name) for member in MEMBERS},
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path)
    parser.add_argument("--seven-zip", default="7z", help="caminho do 7z.exe")
    args = parser.parse_args()
    LOCAL.mkdir(exist_ok=True)
    report = LOCAL / "disc-inventory.json"
    with tempfile.TemporaryDirectory(dir=LOCAL) as tmp:
        work = Path(tmp)
        data = inspect(args.iso, args.seven_zip, work)
        staged = work / report.name
        staged.write_text(json.dumps(data, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        staged.replace(report)
    print(report)


if __name__ == "__main__":
    main()
