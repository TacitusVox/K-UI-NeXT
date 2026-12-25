#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""tests/test_native_heap_restart.py on Unreal Tournament (PAL) alone: the US
program of its second row is not at hand, and without it the tests skip.
usage: KUI_UT_PAL_STARTUP=... KUI_HEAP_RESTART_BUILD=... python3 -I ut_pal.py REPO [-v]"""
import sys
import unittest
sys.path.insert(0, sys.argv.pop(1) + "/tests")
import test_native_heap_restart as T  # noqa: E402
assert T.PAL and T.BUILD
T.HeapRestartTests.programs = T.FreeCheckTests.programs = lambda self: (("PAL", T.PAL),)
FreeCheckTests, HeapRestartTests = T.FreeCheckTests, T.HeapRestartTests
if __name__ == "__main__":
    unittest.main()
