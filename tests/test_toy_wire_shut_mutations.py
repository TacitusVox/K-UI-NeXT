#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check that Test 105's scenarios notice a wrong version of its rule.

The rule (TOY_WIRE_SHUT, docs/cdda-edc-rule-study.md): a window that holds
nothing is given up when its next sector fails its check a second time,
read whole by the low reader; three such windows in a row, with no sector
accepted between them, and no window is opened for the rest of the session.
Each mutation is one wrong version of that. It is written into a private
copy of the sources, and the reader's integration test is built there with
the recipe's switches and run for the rule's scenarios alone
(KUI_SHUT_ONLY). A mutation that the scenarios pass is a gap in them. This
checks the tests, not the Dreamcast.

Run by `make ... TOY_WIRE_SHUT=1 toy-wire-shut-mutation-check`, which hands
over the recipe's switches.
"""
import os
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
GLUE = "src/loader/toy_wire_ahead.inc"
HEAD = "include/kui/toy_wire_report.h"
SWITCHES = os.environ.get("TOY_WIRE_SWITCHES", "").split()
COND = ("    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&\n"
        "       A.verified==A.first && !A.error) {\n")
ROW = "        k->head_fad=k->head_fad<KUI_TOY_WIRE_SHUT_AFTER?k->head_fad+1u:0u;\n"
WORD = "        k->report.shut=((k->report.shut&~UINT32_C(15))+16u)|k->head_fad;\n"
FLAG = "        if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)C.suite_source=0u;\n"
GIVE = "        A.error=true;\n    }\n#endif\n"
LIMIT = "enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };\n"
# name, file, the rule's text, the wrong text
MUTATIONS = [
    ("counted at the stall limit and not given up early (the first form)", GLUE,
     COND + ROW + WORD + "        /* At three the disc is no source of windows for the rest of\n"
     "         * the session: every request is then one the dispatcher does\n"
     "         * not select, as on a disc whose data track is not raw. */\n" + FLAG + GIVE,
     "    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&\n"
     "       k->stalls>=TOY_WIRE_STALL_LIMIT && !A.error) {\n" + ROW + WORD + FLAG + "    }\n#endif\n"),
    ("a window that still holds sectors is given up too", GLUE, COND,
     "    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u && !A.error) {\n"),
    ("counted at the first failed check, without the mark of the rewind before", GLUE, COND,
     "    if(why==KUI_TOY_WIRE_STOP_SECTOR && A.verified==A.first && !A.error) {\n"),
    ("counted and not given up", GLUE, GIVE, "    }\n#endif\n"),
    ("the limit at two", HEAD, LIMIT, "enum { KUI_TOY_WIRE_SHUT_AFTER = 2 };\n"),
    ("the limit at four", HEAD, LIMIT, "enum { KUI_TOY_WIRE_SHUT_AFTER = 4 };\n"),
    ("the row begun at one over an address", GLUE, ROW,
     "        k->head_fad=k->head_fad<KUI_TOY_WIRE_SHUT_AFTER?k->head_fad+1u:1u;\n"),
    ("the row not ended by an accepted sector", GLUE, ROW,
     "        {static uint32_t row; row=row<KUI_TOY_WIRE_SHUT_AFTER?row+1u:0u; k->head_fad=row;}\n"),
    ("the row never above one", GLUE, ROW, "        k->head_fad=k->head_fad?0u:1u;\n"),
    ("the flag not cleared", GLUE, FLAG, "        if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)(void)0;\n"),
    ("the flag set to another value than 0", GLUE, FLAG,
     "        if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)C.suite_source=2u;\n"),
    ("the flag cleared at the first counted window", GLUE, FLAG, "        C.suite_source=0u;\n"),
    ("the word's count stepped by one", GLUE, WORD,
     "        k->report.shut=((k->report.shut&~UINT32_C(15))+1u)|k->head_fad;\n"),
    ("the word without the row", GLUE, WORD, "        k->report.shut=(k->report.shut&~UINT32_C(15))+16u;\n"),
    ("the word not counted", GLUE, WORD, "        k->report.shut=(k->report.shut&~UINT32_C(15))|k->head_fad;\n"),
]


def copy(tree):
    for part in ("src", "include", "tests", "fatfs"):
        shutil.copytree(ROOT / part, tree / part, symlinks=True)
    for makefile in ROOT.glob("Makefile*"):
        shutil.copy(makefile, tree / makefile.name)


def build_and_run(tree):
    env = dict(os.environ, KUI_SHUT_ONLY="1", ASAN_OPTIONS="detect_leaks=0")
    env.pop("MAKEFLAGS", None)
    env.pop("MAKEOVERRIDES", None)
    try:
        return subprocess.run(["make", "-f", "Makefile.vmu-native-toy-suite", *SWITCHES, "BUILD=build/m",
                               "toy-wire-integration-host-test"], cwd=tree, env=env, stdout=subprocess.DEVNULL,
                              stderr=subprocess.DEVNULL, timeout=900).returncode
    except subprocess.TimeoutExpired:
        return 124  # a wrong version that hangs is caught too


def main():
    if "TOY_WIRE_SHUT=1" not in SWITCHES:
        sys.exit("run it by `make ... TOY_WIRE_SHUT=1 toy-wire-shut-mutation-check`")
    for name, path, old, new in MUTATIONS:
        if (ROOT / path).read_text().count(old) != 1:
            sys.exit("%s: the rule's text is not in %s once" % (name, path))
    workers = int(os.environ.get("TOY_WIRE_MUTATION_JOBS", "4"))
    with TemporaryDirectory(prefix="kui-shut-mutants-") as tmp:
        trees = [Path(tmp) / ("tree%d" % i) for i in range(workers)]
        for tree in trees:
            copy(tree)
        # The scenarios have to pass as they stand: where they fail without
        # a mutation, every mutation would count as caught.
        if build_and_run(trees[0]) != 0:
            sys.exit("the rule's scenarios fail without a mutation")
        free = list(trees)

        def one(m):
            name, path, old, new = m
            tree = free.pop()
            file = tree / path
            text = file.read_text()
            file.write_text(text.replace(old, new))
            code = build_and_run(tree)
            file.write_text(text)
            free.append(tree)
            return name, code

        with ThreadPoolExecutor(workers) as pool:
            results = list(pool.map(one, MUTATIONS))
    survived = [name for name, code in results if code == 0]
    for name, code in results:
        print("%-9s %s" % ("SURVIVED" if code == 0 else "caught", name))
    if survived:
        sys.exit("%d of %d wrong versions pass the scenarios" % (len(survived), len(results)))
    print("PASS Test 105 wrong versions: %d of %d caught" % (len(results), len(results)))


if __name__ == "__main__":
    main()
