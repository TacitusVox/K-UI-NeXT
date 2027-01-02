#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The refusal of a game whose own CD music reader file is missing, or is another file, names that file.

Every reader of src/apps/games_cdda_trials.inc is in the build here, with the switches K-UI sets. Its two texts are
compared whole, and then placed as the console's log page places them: src/dreamcast/main.c cuts a line after 76
characters, wherever that falls, so the instruction starts the second row and the file's name stays whole.
tests/test_games_native_cdda_route.py gets both texts from the launcher itself."""
import re
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MISSING = "This game's own CD music reader file is missing or unreadable. Copy %s, or set CD music Off"
WRONG = "This game's own CD music reader file does not match this K-UI. Recopy %s, or set CD music Off"
SOURCE = r'''
#include "kui/game_metadata.h"
#include "kui/runtime.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "src/apps/games_cdda_trials.inc"
int main(void) {
    static const struct cdda_trial_reader *const readers[]={%s};
    for(unsigned i=0;i<sizeof(readers)/sizeof(readers[0]);++i) {
        /* The launcher makes both before it reads the file: neither may change the other. */
        const char *missing=cdda_trial_problem(readers[i],false),*wrong=cdda_trial_problem(readers[i],true);
        printf("%%s\n%%s\n%%s\n",readers[i]->path,missing,wrong);
    }
    (void)cdda_trial_find;(void)cdda_trial_runs_build;return 0;
}
'''


def main():
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    retail = (ROOT / 'src/apps/games_retail.c').read_text()
    console = (ROOT / 'src/dreamcast/main.c').read_text()
    names = sorted(set(re.findall(r'cdda_trial_reader (trial_\w+)=', trials)))
    switches = sorted(set(re.findall(r'#if (?:!\()?defined\((KUI_NATIVE_\w+)\)', trials)))
    paths = sorted(set(re.findall(r'"(0:/KUI/apps/games/[^"]+\.kui)"', trials)))
    assert len(names) == len(paths) >= 19 and len(switches) == 19, (names, switches)
    with tempfile.TemporaryDirectory(prefix='kui-trial-text-') as folder:
        binary = Path(folder) / 'text'
        subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined', '-I.',
                        '-Iinclude', '-I.deps/fatfs/source', *[f'-D{switch}=1' for switch in switches], '-x', 'c', '-', '-o', binary],
                       input=SOURCE % ','.join('&' + name for name in names), text=True, cwd=ROOT, check=True)
        lines = subprocess.run([binary], capture_output=True, text=True, check=True).stdout.splitlines()
    assert sorted(lines[::3]) == paths and len(lines) == 3 * len(names), lines
    row = int(re.search(r'#define LINE_BYTES (\d+)', console)[1]) - 1
    kept = int(re.search(r'static char last_refusal\[(\d+)\];', retail)[1]) - 1
    logged = int(re.search(r'void kui_log\(const char \*format, \.\.\.\) \{\n    char text\[(\d+)\];', console)[1]) - 1
    prefix = 'Retail boot: '
    assert f'log("{prefix}%s",problem);' in retail and f'kui_log("{prefix}%s",why)' in console and row == 76
    for path, missing, wrong in zip(lines[::3], lines[1::3], lines[2::3]):
        file = path.removeprefix('0:/')
        assert missing == MISSING % file and wrong == WRONG % file, (missing, wrong)
        for text in (missing, wrong):
            said = prefix + text
            assert len(text) <= kept and len(said) <= logged and len(said) <= 2 * row, text
            assert said[row:].startswith(('Copy ' + file, 'Recopy ' + file)), said
    for text in max(lines[1::3], key=len), max(lines[2::3], key=len):
        said = prefix + text
        print('\n'.join('  ' + said[at:at + row] for at in range(0, len(said), row)))
    print(f'PASS {len(names)} readers: both refusals name the file, whole in one row of the log page')


if __name__ == '__main__':
    main()
