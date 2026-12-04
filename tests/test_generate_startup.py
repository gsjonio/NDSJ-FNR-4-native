"""Verify that bounded PPU generation preserves supported code and rejects gaps."""

import sys
import unittest
from pathlib import Path


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from generate_startup import LiftedFunction, StrictStartupLifter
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


if __name__ == "__main__":
    unittest.main()
