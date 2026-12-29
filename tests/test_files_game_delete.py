#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Library options' "Delete this game" in the worker.

The rules run in tests/test_shell.c and tests/games_image.c. This checks the
two places in main.c that use them: the card proves that the folder is this
one game before the check and again before the delete, and only a delete that
Library options asked for carries a game.
"""
from pathlib import Path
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


class GameDelete(unittest.TestCase):
    def test_proof_before_check_and_delete(self):
        check = function("if(action==61) {\n                kui_sd_set_params")
        run = function("if(action==62) {\n                kui_sd_set_params")
        for block, call, proof in (
                (check, "kui_files_preview(", "const char *problem=files_game_problem();\n                if(problem) {"),
                (run, "kui_files_commit(", "if((game_problem=files_game_problem())) {")):
            self.assertEqual(main.count(call), 1)
            self.assertEqual(block.count(call), 1)
            self.assertLess(block.index(proof), block.index(call))
            # The operation is the else of the refusal.
            self.assertRegex(block, r"\} else " + call.replace("(", r"\("))
        self.assertIn('"The item or card changed. Review it again."', run)
        # Before the delete as before the check: a card that could not be
        # read is named as that, not as a folder that changed.
        proof = function("static const char *files_game_problem(void) {")
        self.assertEqual(main.count('static const char files_game_unread[]="Cannot read the SD card";'), 1)
        self.assertEqual(proof.count("files_game_unread"), 2)
        self.assertNotIn('"Cannot read the SD card"', proof)
        self.assertRegex(run, r'"%s",game_problem==files_game_unread\?game_problem:\s*'
                         r'"The item or card changed\. Review it again\."')

    def test_proof_reads_the_job_and_the_listed_image(self):
        proof = function("static const char *files_game_problem(void) {")
        self.assertIn("if(!files_game_pending[0])return NULL;", proof)
        self.assertIn("kui_games_folder_owns(files_job_pending.source,files_game_pending,kui_cancelled)", proof)
        steps = [proof.index(step) for step in ("kui_games_storage_open(", "kui_games_folder_owns(",
                 "kui_games_storage_done(true)", "kui_games_storage_release()", "return problem;")]
        self.assertEqual(steps, sorted(steps))
        # A folder that could not be read is not one that holds more.
        self.assertRegex(proof, r'kui_cancelled\(\)\?"Stopped":kui_games_folder_unread\(\)\?files_game_unread:\s*'
                         r'"This folder holds more than this game\. Use File Manager\."')

    def test_only_library_options_names_a_game(self):
        self.assertIn("files_job_pending=shell.files_job;\n"
                      "                files_game_pending[0]=0;\n"
                      "                if(shell.files_from_games && files_job_pending.op==KUI_FILES_OP_DELETE)\n"
                      "                    snprintf(files_game_pending,sizeof(files_game_pending),\"%s\",shell.games_edit_path);", main)
        self.assertEqual(main.count("files_game_pending"), 6)


if __name__ == "__main__":
    unittest.main()
