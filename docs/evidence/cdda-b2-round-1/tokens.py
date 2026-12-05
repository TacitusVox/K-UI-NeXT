#!/usr/bin/env python3
"""tokens.py OLD_TREE NEW_TREE: each shared source the round touched, preprocessed with neither
exit-rule condition set, compared as C tokens (so line breaks and spacing do not count)."""
import difflib, re, subprocess, sys
old, new = sys.argv[1:3]
TOKEN = re.compile(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|[A-Za-z_]\w*|0[xX][0-9A-Fa-f]+\w*|\d[\w.]*|'
                   r'<<=|>>=|\.\.\.|->|\+\+|--|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\S')
def tokens(tree, args, text=None):
    out = subprocess.run(["cc", "-E", "-P", "-std=c11", "-Iinclude", "-Isrc/loader", *args], cwd=tree, input=text,
                         capture_output=True, text=True, check=True).stdout
    return TOKEN.findall(out)
cases = []
for f in ("src/core/vmu_native_exit.c", "src/core/vmu_native_resolution_cache.c"):
    for flags in ([], ["-DKUI_GUI_DIGEST_REUSE=1"], ["-DKUI_NATIVE_STAGE_FAST_SCAN=1"],
                  ["-DKUI_VMU_NATIVE_HEAP_PROBE=1", "-DKUI_VMU_NATIVE_PASSIVE_PROBE=1"]):
        cases.append((f + " " + " ".join(flags), flags + [f], None))
for h in ("kui/vmu_native_exit.h", "kui/vmu_native_resolution_cache.h", "kui/native_sdk_proof_capability.h"):
    text = '#include <stdbool.h>\n#include <stddef.h>\n#include <stdint.h>\n#include <string.h>\n#include "%s"\n' % h
    cases.append(("include/" + h, ["-x", "c", "-"], text))
bad = 0
for name, args, text in cases:
    a, b = tokens(old, args, text), tokens(new, args, text)
    if a == b:
        print("same %6d tokens  %s" % (len(a), name))
    else:
        bad += 1
        print("DIFFERENT (%d -> %d tokens)  %s" % (len(a), len(b), name))
        for line in list(difflib.unified_diff(a, b, lineterm="", n=2))[:40]:
            print("    " + line)
sys.exit(1 if bad else 0)
