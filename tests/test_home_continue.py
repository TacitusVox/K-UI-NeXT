#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""X on Home opens the last game only after its list job has ended.

The rules themselves run in tests/test_shell.c. This checks the one place in
the main loop that asks for the second step: under the lock, after the worker's
rows are installed, before the controller, and never while a job is running.
"""
from pathlib import Path
import unittest

main = (Path(__file__).resolve().parents[1] / "src/dreamcast/main.c").read_text()
CALL = "if(!busy && requested==KUI_SHELL_NONE) requested=kui_shell_games_continue(&shell);"


class HomeContinue(unittest.TestCase):
    def test_order_in_the_main_loop(self):
        self.assertEqual(main.count("kui_shell_games_continue("), 1)
        call = main.index(CALL)
        rows = main.index("kui_shell_set_games_found_rows(&shell")
        requested = main.rindex("enum kui_shell_action requested=KUI_SHELL_NONE;", 0, call)
        page = main.rindex("page_before_input=shell.page;", 0, call)
        controller = main.index("kui_shell_input(&shell,shell_buttons(pressed),busy)", call)
        self.assertLess(rows, requested)
        self.assertLess(requested, page)
        self.assertIn("else if(requested==KUI_SHELL_NONE) {", main[call:controller])
        self.assertNotIn("mutex_unlock(&lock)", main[rows:controller])
        self.assertLess(controller, main.index("worker_action(requested)", controller))


if __name__ == "__main__":
    unittest.main()
