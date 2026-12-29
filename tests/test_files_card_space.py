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
view = function("static void space_view_locked(void) {")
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
        self.assertIn("!(action==62 && files_job_pending.op==KUI_FILES_OP_DELETE_MARKED)", rule)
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
        # Outside the worker only these two functions name the table.
        named = sum(text.count("space_table") for text in (setter, view, worker, "static struct kui_files_sizes *space_table;"))
        self.assertEqual(main.count("space_table"), named)
        self.assertIn("space_table && !strcmp(space_table->path,shell.files_path)?space_table:NULL", view)
        self.assertEqual(main.count("space_view_locked();"), 2)
        for use in re.finditer(r"if\(shell\.space_want\) space_view_locked\(\);", loop):
            self.assertTrue(locked(loop, use.start()))

    def test_the_rows_come_with_the_key_that_asks_for_them(self):
        """X turns the list into the question: it is not painted over other rows."""
        first = loop.index("if(shell.space_want) space_view_locked();")
        self.assertLess(loop.index("kui_shell_set_files_preview(&shell,&files_preview_result)"), first)
        self.assertLess(loop.index("kui_shell_set_files_status(&shell,&files_result)"), first)
        key = loop.index("kui_shell_input(&shell,shell_buttons(pressed),busy);")
        second = loop.index("if(shell.space_want) space_view_locked();", first + 1)
        between = re.sub(r"/\*.*?\*/", "", loop[key:second], flags=re.S)
        self.assertEqual(between.split(";", 1)[1].strip(), "")
        self.assertLess(second, loop.index("draw_shell_frame("))

    def test_the_marks_are_of_the_table_they_were_made_in(self):
        pick = loop[loop.index("files_job_pending=shell.files_job;"):]
        self.assertIn("memcpy(space_marks_pending,shell.space_marks,sizeof(space_marks_pending));\n"
                      "                space_generation_pending=shell.space_generation;", pick[:pick.index("files_status=")])
        run = function("if(files_job_pending.op==KUI_FILES_OP_DELETE_MARKED) {")
        self.assertRegex(run, r"if\(space_table && space_generation==space_generation_pending &&\s*"
                         r"!strcmp\(space_table->path,files_job_pending\.source\)\)\s*"
                         r"kui_files_sizes_delete\(space_table,space_marks_pending,gone,&status,")
        self.assertIn("The item or card changed. Review it again.", run)
        self.assertEqual(main.count("kui_files_sizes_delete("), 1)
        steps = [run.index(step) for step in ("uint32_t gone[2]={0};", "kui_files_sizes_delete(", "mutex_lock(&lock);",
                 "if(space_table) kui_files_sizes_drop(space_table,gone);", "++space_generation;", "mutex_unlock(&lock);")]
        self.assertEqual(steps, sorted(steps))

    def test_the_free_space_after_a_delete_is_the_new_one(self):
        run = function("if(action==62) {\n                kui_sd_set_params")
        steps = [run.index(step) for step in ("kui_files_list(&files_request_pending,&page,kui_log,NULL);",
                 "if(files_job_pending.op==KUI_FILES_OP_DELETE_MARKED && space_table) {", "space_table->free_known=page.ok && page.free_known;",
                 "space_table->free_bytes=page.free_bytes;space_table->total_bytes=page.total_bytes;", "files_result=status;++files_result_generation;")]
        self.assertEqual(steps, sorted(steps))
        self.assertNotIn("mutex_unlock", run[steps[1]:steps[-1]])
        self.assertTrue(locked(run, steps[1]))

    def test_games_hears_of_a_delete(self):
        self.assertRegex(function("static bool files_job_changes_games("), r"case KUI_FILES_OP_DELETE:[^\n]*case KUI_FILES_OP_DELETE_MARKED: return false;")


if __name__ == "__main__":
    unittest.main()
