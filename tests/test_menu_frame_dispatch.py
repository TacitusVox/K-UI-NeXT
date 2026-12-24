#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run main.c's own job-end and menu-frame rules on the host.

main.c is not compiled on the host, so each rule is cut from its text and
compiled as it stands.
"""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "src/dreamcast/main.c").read_text()


def run(name, program):
    with tempfile.TemporaryDirectory(prefix="kui-menu-dispatch-") as work:
        test = Path(work) / (name + ".c")
        binary = Path(work) / name
        test.write_text(program)
        subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                        "-I" + str(ROOT / "include"), "-I" + str(ROOT / ".deps/fatfs/source"),
                        "-I" + str(ROOT / "firmware/kui-wifi/components/kwlink/include"),
                        "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-fsanitize=address,undefined",
                        "-fno-omit-frame-pointer", str(test), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True, env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))


# The worker's closing log line. A page turn is a job of its own: two lines
# for each would push everything older out of the 1,500-line log.
closing = SOURCE.index('kui_log("Operation ended. Diagnostics page: Y saves the log to SD.");')
closing = SOURCE[SOURCE.rindex("if(action!=12", 0, closing):SOURCE.index("\n", closing)]
run("job_end", r'''
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
bool games_refresh_pending;
static unsigned logged;
static void kui_log(const char *text) {assert(text);++logged;}
static bool ends_with_line(unsigned action) {
    logged=0;
''' + closing + r'''
    return logged==1u;
}
int main(void) {
    for(unsigned refresh=0;refresh<2;refresh++) {
        games_refresh_pending=refresh;
        for(unsigned action=1;action<256u;action++) {
            /* The startup job, a disc's title read, a File Manager listing
             * and a Games page turn. A library refresh reads the card for
             * the owner and still says that it ended. */
            bool quiet=action==12u || action==27u || action==60u || (action==54u && !refresh);
            assert(ends_with_line(action)==!quiet);
        }
    }
    puts("PASS job end line: a Games page turn is quiet, a library refresh and every other job still say so");
    return 0;
}
''')
