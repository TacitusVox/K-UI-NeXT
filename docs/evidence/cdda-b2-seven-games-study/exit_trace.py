#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""exit_trace.py VMU_NATIVE_EXIT_C OUT.c: a copy of K-UI's exit proof that reports which step of it refuses. Inside
exit_discover each `return false;` keeps its answer and records its source line; harness only."""
import re, sys
lines = open(sys.argv[1]).read().split("\n")
a = next(i for i, l in enumerate(lines) if l.startswith("static bool exit_discover("))
b = next(i for i in range(a, len(lines)) if lines[i] == "}")
for i in range(a, b):
    lines[i] = lines[i].replace("return false;", "return trace_exit(%d);" % (i + 1))
lines.insert(a, "unsigned trace_exit_line;static bool trace_exit(unsigned line) {trace_exit_line=line;return false;}")
open(sys.argv[2], "w").write("\n".join(lines))
