"""Verify that bounded PPU generation preserves supported code and rejects gaps."""

import sys
import json
import tempfile
import unittest
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from generate_startup import (
    LiftedFunction, StrictStartupLifter, MAX_TRANSLATED_RANGE_BYTES,
    observed_target_from_trace, translation_range_end,
)
from ppu_disasm import decode


class StrictGenerationTests(unittest.TestCase):
    def test_unknown_word_becomes_an_explicit_stop(self):
        instruction = decode(0, 0x1000)
        function = LiftedFunction(name="synthetic", start_addr=0x1000, end_addr=0x1004)
        body = StrictStartupLifter()._translate(instruction, function)
        self.assertIn("fnr4_missing_instruction(ctx, 0x00001000u)", body)
        self.assertNotIn("/* TODO", body)

    def test_supported_integer_instruction_keeps_upstream_lowering(self):
        instruction = decode(0x38630001, 0x1000)
        function = LiftedFunction(name="synthetic", start_addr=0x1000, end_addr=0x1004)
        body = StrictStartupLifter()._translate(instruction, function)
        self.assertIn("ctx->gpr[3]", body)
        self.assertNotIn("fnr4_missing_instruction", body)

    def test_translation_range_respects_code_boundaries_and_size_limit(self):
        self.assertEqual(translation_range_end(0x1000, [0x1000, 0x1100], [(0x1000, 0x2000)]), 0x1100)
        self.assertEqual(translation_range_end(0x1000, [], [(0x1000, 0x1080)]), 0x1080)
        self.assertEqual(
            translation_range_end(0x1000, [], [(0x1000, 0x100000)]),
            0x1000 + MAX_TRANSLATED_RANGE_BYTES,
        )
        for invalid in (0x1001, 0, 0x2000):
            with self.subTest(address=invalid):
                with self.assertRaises(ValueError):
                    translation_range_end(invalid, [], [(0x1000, 0x2000)])

    def test_observed_target_requires_matching_controlled_trace(self):
        elf_identity = {"bytes": 64, "sha256": "synthetic"}
        valid = {
            "status": "stopped", "return_code": 2, "stop_reason": "uncompiled target",
            "elf": elf_identity, "uncompiled_target": 0x1000,
        }
        with tempfile.TemporaryDirectory() as temporary_directory:
            trace_path = Path(temporary_directory) / "result.json"
            trace_path.write_text(json.dumps(valid), encoding="utf-8")
            self.assertEqual(observed_target_from_trace(trace_path, elf_identity, set()), 0x1000)
            with self.assertRaises(ValueError):
                observed_target_from_trace(trace_path, elf_identity, {0x1000})
            mutations = {
                "status": "external_timeout", "return_code": 0,
                "stop_reason": "unsupported firmware import", "elf": {}, "uncompiled_target": True,
            }
            for key, value in mutations.items():
                with self.subTest(field=key):
                    invalid = dict(valid)
                    invalid[key] = value
                    trace_path.write_text(json.dumps(invalid), encoding="utf-8")
                    with self.assertRaises(ValueError):
                        observed_target_from_trace(trace_path, elf_identity, set())


if __name__ == "__main__":
    unittest.main()
