#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026). Wrong versions of the prototype
rule, each written into a scratch tree that carries the rule and the
measuring scenario, built, and run over the study's tables: which table
tells each from the rule.

usage: python3 -I mutants.py RULE_TREE SWITCHES_FILE TABLES_DIR OUT.txt

RULE_TREE is a scratch tree with rule_prototype.py and scenario.py applied
(it is changed and put back for each wrong version). TABLES_DIR holds the
rule's own tables (tables.py). Each wrong version is one edit of the rule's
six lines or of its limit; a table tells it apart when its text differs
in any place or a check of the model fails."""
import os, subprocess, sys

tree, switches, tables, out = sys.argv[1:5]
SW = open(switches).read().split()
INC = os.path.join(tree, "src/loader/toy_wire_ahead.inc")
HDR = os.path.join(tree, "include/kui/toy_wire_report.h")
COND = ("    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&\n"
        "       k->stalls>=TOY_WIRE_STALL_LIMIT && !A.error) {\n")
ROW = "        k->head_fad=k->head_fad<KUI_TOY_WIRE_SHUT_AFTER?k->head_fad+1u:1u;\n"
WORD = "        k->report.shut=((k->report.shut&~UINT32_C(15))+16u)|k->head_fad;\n"
CLEAR = "        if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)C.suite_source=0u;\n"
MUTANTS = [
    ("the limit at two", HDR, "enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };", "enum { KUI_TOY_WIRE_SHUT_AFTER = 2 };"),
    ("the limit at four", HDR, "enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };", "enum { KUI_TOY_WIRE_SHUT_AFTER = 4 };"),
    ("counted without the mark of the rewind before", INC, COND,
     "    if(why==KUI_TOY_WIRE_STOP_SECTOR &&\n       k->stalls>=TOY_WIRE_STALL_LIMIT && !A.error) {\n"),
    ("counted at every failed programmed read, not at the stall limit", INC, COND,
     "    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&\n       !A.error) {\n"),
    ("counted one stall early as well", INC, COND,
     "    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&\n       k->stalls>=TOY_WIRE_STALL_LIMIT-1u && !A.error) {\n"),
    ("counted only past the stall limit (never)", INC, COND,
     "    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&\n       k->stalls>TOY_WIRE_STALL_LIMIT && !A.error) {\n"),
    ("counted for any reason of the rewind", INC, COND,
     "    if(k->solid==A.verified+1u &&\n       k->stalls>=TOY_WIRE_STALL_LIMIT && !A.error) {\n"),
    ("counted with the window's error already set", INC, COND,
     "    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==A.verified+1u &&\n       k->stalls>=TOY_WIRE_STALL_LIMIT) {\n"),
    ("the row never begun anew over an address", INC, ROW,
     "        if(k->head_fad<KUI_TOY_WIRE_SHUT_AFTER)++k->head_fad;\n"),
    ("the row not ended by an accepted sector (all such windows counted)", INC, ROW,
     "        k->head_fad=(k->report.shut>>4)+1u<KUI_TOY_WIRE_SHUT_AFTER?(k->report.shut>>4)+1u:KUI_TOY_WIRE_SHUT_AFTER;\n"),
    ("a row begun anew starts at none, not at one", INC, ROW,
     "        k->head_fad=k->head_fad<KUI_TOY_WIRE_SHUT_AFTER?k->head_fad+1u:0u;\n"),
    ("the flag set to 2, not 0", INC, CLEAR, "        if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)C.suite_source=2u;\n"),
    ("the flag not cleared", INC, CLEAR, ""),
    ("the word's count stepped by one, not sixteen", INC, WORD,
     "        k->report.shut=((k->report.shut&~UINT32_C(15))+1u)|k->head_fad;\n"),
    ("the word without the row", INC, WORD, "        k->report.shut+=16u;\n"),
]
RUNS = [  # name, stale, R, N, extra
    ("good-r4", "none", 4, 40, {}), ("all-r1", "all", 1, 40, {}), ("all-r4", "all", 4, 40, {}),
    ("all-r16", "all", 16, 14, {}), ("region-r4", "45100-45140", 4, 60, {}), ("region-r16", "45100-45140", 16, 15, {}),
    ("single-45065", "45065", 4, 60, {}), ("single-45081", "45081", 4, 60, {}), ("single-45090", "45090", 4, 60, {}),
    ("two-then-good", "45015-45023", 4, 12, {}), ("three-starts", "45015-45027", 4, 40, {}),
    ("gesture-2", "all", 4, 8, {"EDC_GESTURE": "2"}), ("gesture-4", "all", 4, 8, {"EDC_GESTURE": "4"}),
    ("crc26-all", "all", 4, 40, {"EDC_CRC": "26"}),
    ("movie-good", "none", 13, 12, {"EDC_MOVIE": "1"}), ("movie-all", "all", 13, 12, {"EDC_MOVIE": "1"}),
]
lines = []
for i, (name, path, old, new) in enumerate(MUTANTS):
    text = open(path).read()
    assert text.count(old) == 1, (name, text.count(old))
    open(path, "w").write(text.replace(old, new))
    build = "build/m%d" % i
    try:
        env = dict(os.environ, EDC_PROTO="none")
        r = subprocess.run(["make", "-f", "Makefile.vmu-native-toy-suite"] + SW + ["TOY_WIRE_SHUT=1", "BUILD=" + build,
                            "toy-wire-integration-host-test"], cwd=tree, env=env, capture_output=True, text=True)
        binary = os.path.join(tree, build, "test-toy-wire-integration")
        if not os.path.exists(binary):
            lines.append("%-66s does not build" % name)
            continue
        told = []
        for run, stale, rr, n, extra in RUNS:
            env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0", EDC_PROTO=stale, EDC_R=str(rr), EDC_N=str(n),
                       EDC_AT="45010", **extra)
            got = subprocess.run([binary], env=env, capture_output=True, text=True)
            want = open(os.path.join(tables, run + "-rule.txt")).read()
            if got.returncode or got.stdout != want:
                told.append(run + ("" if not got.returncode else " (a check of the model fails)"))
        lines.append("%-66s %s" % (name, "told apart by: " + ", ".join(told) if told else "NOT told apart by any table"))
    finally:
        open(path, "w").write(text)
    print(lines[-1], flush=True)
open(out, "w").write("Wrong versions of the prototype rule, and the study's tables that tell each from it\n"
                     "(the rule's own tables are out/*-rule.txt; a table tells a wrong version apart when its\n"
                     "text differs in any place or a check of the model fails).\n\n" + "\n".join(lines) + "\n")
