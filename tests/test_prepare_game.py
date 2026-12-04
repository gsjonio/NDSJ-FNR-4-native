"""Check preservation and archive boundaries in local game preparation."""

import json
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from prepare_game import (
    LOCAL_DIRECTORY, fingerprint, verify_archive_paths, verify_existing, verify_local_destination,
)


class PreparationBoundaryTests(unittest.TestCase):
    def test_destination_stays_in_dedicated_local_directory(self):
        self.assertEqual(
            verify_local_destination(LOCAL_DIRECTORY / "prepared-test"),
            LOCAL_DIRECTORY.resolve() / "prepared-test",
        )
        for invalid_path in (LOCAL_DIRECTORY, LOCAL_DIRECTORY / "../outside"):
            with self.subTest(path=invalid_path):
                with self.assertRaises(ValueError):
                    verify_local_destination(invalid_path)

    def test_archive_rejects_paths_and_links_that_escape_extraction(self):
        invalid_listings = (
            "Path = ../outside", "Path = /outside", "Path = C:\\outside",
            "Path = PS3_GAME\\..\\outside", "Path = PS3_GAME/file\nSymbolic Link = target",
        )
        for listing in invalid_listings:
            with self.subTest(listing=listing):
                with patch("prepare_game.subprocess.check_output", return_value=listing):
                    with self.assertRaises(ValueError):
                        verify_archive_paths(Path("unused.iso"), "7z")
        with patch("prepare_game.subprocess.check_output", return_value="Path = PS3_GAME/PARAM.SFO"):
            verify_archive_paths(Path("unused.iso"), "7z")

    def test_existing_preparation_rejects_changed_missing_and_extra_files(self):
        for mutation in ("none", "iso", "elf", "changed", "missing", "extra"):
            with self.subTest(mutation=mutation):
                with tempfile.TemporaryDirectory() as temporary_directory:
                    root = Path(temporary_directory)
                    iso_path = root / "source.iso"
                    elf_path = root / "source.elf"
                    iso_path.write_bytes(b"synthetic media")
                    elf_path.write_bytes(b"synthetic executable")
                    prepared = root / "prepared"
                    prepared.mkdir()
                    data_path = prepared / "data"
                    data_path.write_bytes(b"synthetic asset")
                    manifest = {
                        "source_iso": fingerprint(iso_path),
                        "source_elf": fingerprint(elf_path),
                        "files": {"data": fingerprint(data_path)},
                    }
                    (prepared / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")
                    if mutation == "iso":
                        iso_path.write_bytes(b"other media")
                    elif mutation == "elf":
                        elf_path.write_bytes(b"other executable")
                    elif mutation == "changed":
                        data_path.write_bytes(b"changed asset")
                    elif mutation == "missing":
                        data_path.unlink()
                    elif mutation == "extra":
                        (prepared / "extra").write_bytes(b"untracked asset")
                    if mutation == "none":
                        verify_existing(prepared, iso_path, elf_path)
                    else:
                        with self.assertRaises(ValueError):
                            verify_existing(prepared, iso_path, elf_path)


if __name__ == "__main__":
    unittest.main()
