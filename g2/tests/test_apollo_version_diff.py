# SPDX-License-Identifier: MIT
import csv
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest


BASE = 0x438000
TOOL = Path(__file__).resolve().parents[1] / "tools" / "apollo_version_diff.py"


@unittest.skipUnless(shutil.which("arm-none-eabi-objdump"), "Arm objdump unavailable")
class ApolloVersionDiffTests(unittest.TestCase):
    def test_gap_pairing_reserves_an_out_of_order_match(self):
        # The last old function moves into the gap between the left and right
        # neighbours. Its new body resembles the unmatched old function.
        functions = [
            (0x10, 0x10, "left", "00b500bf40f2010000bd00bf"),
            (0x20, None, "unmatched", "0020013002307047"),
            (0x50, 0x50, "right_first", "00b500bf40f2030000bd00bf"),
            (0x60, 0x60, "right_second", "00b500bf40f2040000bd00bf"),
            (0x90, 0x30, "moved", "072008300230704700bf00bf"),
        ]
        old, new = bytearray(0xC0), bytearray(0xC0)
        symbols = ["address\tsize\tname\tmodule\tconfidence"]
        for old_offset, new_offset, name, body_hex in functions:
            body = bytes.fromhex(body_hex)
            old[old_offset:old_offset + len(body)] = body
            if new_offset is not None:
                new[new_offset:new_offset + len(body)] = body
            symbols.append(f"{BASE + old_offset:#x}\t{len(body)}\t{name}\tfixture\tStrong")
        struct.pack_into("<II", new, 0xB0, BASE + 0x31, BASE + 0x3D)

        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "old.fwpk").write_bytes(bytes(32) + old)
            (root / "new.fwpk").write_bytes(bytes(32) + new)
            (root / "old.tsv").write_text("\n".join(symbols) + "\n")
            outputs = []
            for label, options in (("legacy", []), ("reserved", ["--exclude-matched-spans"])):
                out = root / label
                subprocess.run(
                    [sys.executable, str(TOOL), "--old-ota", str(root / "old.fwpk"),
                     "--new-ota", str(root / "new.fwpk"), "--symbols", str(root / "old.tsv"),
                     "--code-end", hex(BASE + 0xA0), "--out-dir", str(out), *options],
                    check=True, capture_output=True, text=True,
                )
                with (out / "functions.tsv").open() as stream:
                    outputs.append({row["name"]: row for row in csv.DictReader(stream, delimiter="\t")})
        legacy, reserved = outputs
        expected = f"0x{BASE + 0x30:08X}"
        self.assertEqual(legacy["moved"]["new_address"], expected)
        self.assertEqual(legacy["unmatched"]["new_address"], expected)
        self.assertEqual(reserved["moved"]["new_address"], expected)
        self.assertEqual(reserved["unmatched"]["new_address"], "")
