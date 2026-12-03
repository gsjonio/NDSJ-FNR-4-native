"""Regression checks for binary metadata boundaries using original synthetic data."""

import struct
import tempfile
import unittest
from pathlib import Path

from tools.inspect_disc import executable_header, sfb_title_id, sfo_fields


def make_sfo() -> bytearray:
    field_name = b"TITLE_ID\0"
    field_value = b"TEST00000\0"
    key_table_offset = 36
    value_table_offset = key_table_offset + len(field_name)

    header = struct.pack("<4s4I", b"\0PSF", 0x101, key_table_offset, value_table_offset, 1)
    entry = struct.pack("<HHIII", 0, 0x0204, len(field_value), len(field_value), 0)
    return bytearray(header + entry + field_name + field_value)


def make_sfb() -> bytearray:
    data = bytearray(80)
    data[:4] = b".SFB"
    directory_entry_offset = 32
    value_offset = 64
    value_capacity = 16
    struct.pack_into(">16sII", data, directory_entry_offset, b"TITLE_ID", value_offset, value_capacity)
    data[value_offset:value_offset + 10] = b"TEST-00000"
    return data


class SfoFieldsTests(unittest.TestCase):
    def test_value_ending_at_file_boundary_is_accepted(self):
        self.assertEqual(sfo_fields(make_sfo()), {"TITLE_ID": "TEST00000"})

    def test_header_requires_expected_signature(self):
        data = make_sfo()
        data[:4] = b"FAIL"
        with self.assertRaisesRegex(ValueError, "Invalid PARAM.SFO header"):
            sfo_fields(data)

    def test_entry_table_must_end_before_keys(self):
        data = make_sfo()
        key_table_offset_field = 8
        struct.pack_into("<I", data, key_table_offset_field, 35)
        with self.assertRaisesRegex(ValueError, "Invalid PARAM.SFO header"):
            sfo_fields(data)

    def test_keys_must_start_before_values(self):
        data = make_sfo()
        value_table_offset_field = 12
        struct.pack_into("<I", data, value_table_offset_field, 35)
        with self.assertRaisesRegex(ValueError, "Invalid PARAM.SFO header"):
            sfo_fields(data)

    def test_value_table_must_start_within_file(self):
        data = make_sfo()
        value_table_offset_field = 12
        struct.pack_into("<I", data, value_table_offset_field, len(data) + 1)
        with self.assertRaisesRegex(ValueError, "Invalid PARAM.SFO header"):
            sfo_fields(data)

    def test_text_field_requires_text_format(self):
        data = make_sfo()
        value_format_field = 22
        struct.pack_into("<H", data, value_format_field, 0)
        with self.assertRaisesRegex(ValueError, "Invalid PARAM.SFO field"):
            sfo_fields(data)

    def test_value_size_must_fit_capacity(self):
        data = make_sfo()
        value_capacity_field = 28
        struct.pack_into("<I", data, value_capacity_field, 1)
        with self.assertRaisesRegex(ValueError, "Invalid PARAM.SFO field"):
            sfo_fields(data)

    def test_value_must_end_within_file(self):
        data = make_sfo()
        value_offset_field = 32
        struct.pack_into("<I", data, value_offset_field, 1)
        with self.assertRaisesRegex(ValueError, "Invalid PARAM.SFO field"):
            sfo_fields(data)

    def test_unterminated_key_is_rejected(self):
        data = make_sfo()
        key_terminator_offset = 44
        data[key_terminator_offset] = ord("X")
        with self.assertRaises(ValueError):
            sfo_fields(data)

    def test_empty_title_id_is_rejected(self):
        data = make_sfo()
        value_table_offset = 45
        data[value_table_offset:] = bytes(10)
        with self.assertRaisesRegex(ValueError, "Missing TITLE_ID"):
            sfo_fields(data)

    def test_truncated_header_is_rejected(self):
        with self.assertRaises(struct.error):
            sfo_fields(b"\0PSF")


class SfbTitleIdTests(unittest.TestCase):
    def test_value_ending_at_file_boundary_is_accepted(self):
        self.assertEqual(sfb_title_id(make_sfb()), "TEST-00000")

    def test_value_must_end_within_file(self):
        data = make_sfb()
        value_offset_field = 48
        struct.pack_into(">I", data, value_offset_field, len(data))
        with self.assertRaisesRegex(ValueError, "Invalid TITLE_ID field"):
            sfb_title_id(data)

    def test_empty_value_is_rejected(self):
        data = make_sfb()
        value_size_field = 52
        struct.pack_into(">I", data, value_size_field, 0)
        with self.assertRaisesRegex(ValueError, "Invalid TITLE_ID field"):
            sfb_title_id(data)

    def test_incomplete_directory_record_is_skipped(self):
        complete_record_end = 64
        data = make_sfb()[:complete_record_end - 1]
        with self.assertRaisesRegex(ValueError, "Missing TITLE_ID"):
            sfb_title_id(data)

    def test_empty_directory_ends_search(self):
        data = bytearray(64)
        data[:4] = b".SFB"
        with self.assertRaisesRegex(ValueError, "Missing TITLE_ID"):
            sfb_title_id(data)

    def test_invalid_signature_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "Invalid PS3_DISC.SFB header"):
            sfb_title_id(b"FAIL")


class ExecutableHeaderTests(unittest.TestCase):
    def test_classifies_self_sce_elf_and_unknown_headers(self):
        self_header = b"SCE\0" + bytes(4) + struct.pack(">HH", 1, 1) + bytes(20)
        sce_header = b"SCE\0" + bytes(4) + struct.pack(">HH", 1, 2) + bytes(20)
        elf_header = b"\x7fELF" + bytes(12)
        cases = (
            (self_header, {"container": "SELF", "key_revision": 1}),
            (sce_header, {"container": "SCE", "key_revision": 1}),
            (elf_header, {"container": "ELF"}),
            (b"\x7fELF", {"container": "unknown"}),
            (self_header[:31], {"container": "unknown"}),
            (b"", {"container": "unknown"}),
        )
        with tempfile.TemporaryDirectory() as directory:
            executable_path = Path(directory) / "synthetic"
            for header, expected in cases:
                with self.subTest(expected=expected, size=len(header)):
                    executable_path.write_bytes(header)
                    self.assertEqual(executable_header(executable_path), expected)


if __name__ == "__main__":
    unittest.main()
