#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tools/decode_native_ram_map.py --low/--pool-begin on the rows the spec
predicts for US Speed Devils (docs/cdda-speed-devils-ram-map.md)."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'tools'))
import decode_native_ram_map as decode

POOL_US = 0x8c3763e0


def words(free):
    return [sum(int(free[32*w+i]) << i for i in range(32)) for w in range(4)]


def low_row(written):
    return words([0x8c370000+i*0x2000 >= 0x8c378000 and 0x8c370000+i*0x2000 not in written
                  for i in range(128)])


def ram_row(written):
    return words([0x8c380000 <= 0x8c000000+i*0x20000 < 0x8ce00000 and 0x8c000000+i*0x20000 not in written
                  for i in range(128)])


class LowRow(unittest.TestCase):
    def test_predicted_race(self):
        # Channel 1's header at 8C3AA3A0 (page 8C3AA000), its body over 8C3A0000-8C3C0000.
        r = decode.low_bounds(ram_row({0x8c3a0000}), low_row({0x8c3aa000}), POOL_US)
        self.assertEqual(r['first_marked_low_page'], '0x8c378000')
        self.assertEqual(r['R'], 212000)
        self.assertEqual(r['U_at_most'], 0x8c3c0000-0x8c3aa000)

    def test_lowest_written_page_wins(self):
        r = decode.low_bounds(ram_row(set()), low_row({0x8c3aa000, 0x8c380000, 0x8c46e000}), POOL_US)
        self.assertEqual(r['R'], 0x8c380000-POOL_US)
        self.assertEqual(r['U_at_most'], 0x8c3a0000-0x8c380000)

    def test_pages_below_the_first_marked_page_do_not_count(self):
        # The program's own page and the pool's first 7,200 bytes are never marked.
        r = decode.low_bounds(ram_row(set()), low_row(set()), POOL_US)
        self.assertIsNone(r['R'])
        self.assertEqual(r['R_at_least'], 0x8c470000-POOL_US)

    def test_row_needs_four_words(self):
        with self.assertRaises(ValueError):
            decode.unused_pages([0, 0, 0])


if __name__ == '__main__':
    unittest.main()
