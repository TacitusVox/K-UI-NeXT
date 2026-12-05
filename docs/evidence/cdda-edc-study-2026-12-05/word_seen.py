#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026). In a COPY of the whole reader's
host model that already carries the prototype rule (rule_prototype.py),
note the largest value the rule's word takes at any step of any of the
model's own scenarios, and how often a step found a word it had not seen
at the step before, and print both ahead of the model's last line.

usage: python3 -I word_seen.py TREE"""
import sys, pathlib
p = pathlib.Path(sys.argv[1]) / "tests/test_toy_wire_integration.c"
t = p.read_text()
def once(old, new):
    global t
    assert t.count(old) == 1, (t.count(old), old[:60])
    t = t.replace(old, new)
once("static void invariants(void) {\n",
     "static uint32_t shut_seen, shut_last, shut_changes;\n"
     "static void invariants(void) {\n"
     "#if defined(KUI_TOY_WIRE_SHUT) && KUI_TOY_WIRE_SHUT\n"
     "    if(report()->shut > shut_seen) shut_seen = report()->shut;\n"
     "    if(report()->shut && report()->shut != shut_last) ++shut_changes;\n"
     "    shut_last = report()->shut;\n"
     "#endif\n")
once('    printf("PASS Test %u reader integration: %u checks\\n",',
     '    printf("the rule\'s word in the model\'s own scenarios: largest value %08x, %u steps that found a new value other than 0\\n",\n'
     '        (unsigned)shut_seen, (unsigned)shut_changes);\n'
     '    printf("PASS Test %u reader integration: %u checks\\n",')
p.write_text(t)
print("patched", p)
