#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Card space's size table in main.c.

What the page and the worker do runs in tests/test_shell.c and
tests/files_image.c. This checks who holds the table: only the worker swaps,
changes and frees it, under the lock; the main loop reads it only inside its
locked region; and no other job leaves an old table behind.
"""
from pathlib import Path
import re
import unittest

main = (Path(__file__).resolve().parents[1] / "src/dreamcast/main.c").read_text()


def function(signature):
    begin = main.index(signature)
    at = main.index("{", begin) + 1
    depth = 1
    while depth:
        depth += {"{": 1, "}": -1}.get(main[at], 0)
        at += 1
    return main[begin:at]


setter = function("static void space_table_set(")
worker = function("static void *worker(void *unused) {")
loop = main[main.index("\nint main(void) {"):]


def locked(text, at):
    """The nearest lock step before this place takes the lock."""
    return text.rfind("mutex_lock(&lock)", 0, at) > text.rfind("mutex_unlock(&lock)", 0, at)


class CardSpace(unittest.TestCase):
    def test_swapped_under_the_lock_and_freed_after_it(self):
        steps = [setter.index(step) for step in ("mutex_lock(&lock);", "old=space_table;", "space_table=table;++space_generation;",
                 "mutex_unlock(&lock);", "free(old);")]
        self.assertEqual(steps, sorted(steps))
        self.assertEqual(len(re.findall(r"\bspace_table=(?!=)", main)), 1)
        self.assertNotIn("free(space_table", main)

    def test_any_other_job_drops_it_first(self):
        drop = worker.index("space_table_set(NULL);")
        rule = worker[worker.rindex("if(action && space_table", 0, drop):drop]
        self.assertIn("!(action==61 && files_job_pending.op==KUI_FILES_OP_SIZES)", rule)
        self.assertLess(drop, worker.index("if(games_action_changes_content(action)"))
        self.assertFalse(locked(worker, drop))

    def test_measuring_publishes_a_table_only_when_it_is_whole(self):
        block = function("if(action==61 && files_job_pending.op==KUI_FILES_OP_SIZES) {")
        steps = [block.index(step) for step in ("calloc(1,sizeof(*table))", "preview.ready=kui_files_sizes(files_job_pending.source,table,",
                 "if(!preview.ready) {free(table);table=NULL;}", "space_table_set(table);", "mutex_lock(&lock);files_preview_result=preview;")]
        self.assertEqual(steps, sorted(steps))
        self.assertIn('"Insufficient memory"', block)
        self.assertEqual(main.count("kui_files_sizes(files_job_pending"), 1)

    def test_the_main_loop_reads_it_only_while_it_holds_the_lock(self):
        self.assertEqual(loop.count("space_table"), 3)
        for use in re.finditer("space_table", loop):
            self.assertTrue(locked(loop, use.start()))
        shown = loop.index("if(shell.space_want) kui_shell_set_space(&shell,")
        self.assertRegex(loop[shown:], r"^[^;]*space_table && !strcmp\(space_table->path,shell\.files_path\)\?space_table:NULL,\s*space_generation\);")
        self.assertLess(loop.index("kui_shell_set_files_preview(&shell,&files_preview_result)"), shown)

if __name__ == "__main__":
    unittest.main()
