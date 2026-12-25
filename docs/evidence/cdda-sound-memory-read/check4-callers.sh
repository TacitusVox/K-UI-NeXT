#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read, check 4's source half (docs/cdda-sound-memory-read-spec.md 6, "every caller of ops.map ...
# is listed, with what it passes as the first argument"): every C unit of the new reader's recipe (build.sh new's
# make line, as a dry run) preprocessed as compiled (-E -P), and each call through a map member listed by unit and
# first argument; and every write of a map member. Nothing is compiled. The linked half (the resident's indirect
# calls against the base's) is tests/test_native_gd_sound_linked.py.
# usage: check4-callers.sh TREE SCRATCH
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
T=$(readlink -f ${1:?}); S=$(readlink -f ${2:?}); mkdir -p $S/pp; cd $T
F="TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_HEAP_DIRECT=1"
make -n -B -f Makefile.vmu-native-toy-suite $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
  TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
  TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
  TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $F TOY_GD_SOUND_READ=1 BUILD_ID=000000000000 BUILD=build/snd-new \
  build/snd-new/retail-toy-test-105.kui 2>&1 | python3 -I -c 'import sys; print(sys.stdin.read().replace("\\\n", ""), end="")' > $S/listing.txt
grep -E '^sh-elf-gcc.* -c [^ ]*\.c -o ' $S/listing.txt | sort -u > $S/units
echo "# tree $(git rev-parse --short=12 HEAD); C units of the new recipe: $(wc -l < $S/units)"
while read -r line; do
  obj=$(echo "$line" | grep -o ' -o [^ ]*' | tail -1 | cut -c5-); name=$(echo "$obj" | sed 's#^build/[^/]*/##; s#/#__#g; s#\.o$#.i#')
  cmd=$(echo "$line" | sed 's# -MMD -MP##; s# -MMD##; s# -MF [^ ]*##; s# -flto##; s# -fcallgraph-info=su##; s# -fstack-usage##; s# -c # -E -P #; s# -o [^ ]*$# -o '"$S/pp/$name"'#')
  eval "$cmd" 2>/dev/null || echo "FAIL $obj"
done < $S/units
python3 -I - $S/pp <<'PY'
import os, re, sys
d = sys.argv[1]
calls, writes = [], []
for name in sorted(os.listdir(d)):
    text = open(os.path.join(d, name)).read()
    for m in re.finditer(r'(\w+(?:->|\.))(?:ops\.|ops->)?map\s*\(', text):
        head = text[m.start():m.start() + 200]
        if not re.match(r'\w+(?:->|\.)(?:ops\.|ops->)map\s*\(', head) and not re.match(r'\w+(?:->|\.)map\s*\(', head):
            continue
        args, depth, i = '', 0, m.end()
        while i < len(text):
            c = text[i]
            if c == '(':
                depth += 1
            elif c == ')':
                if depth == 0: break
                depth -= 1
            elif c == ',' and depth == 0: break
            args += c; i += 1
        calls.append((name, re.sub(r'\s+', ' ', head.split('(')[0]), re.sub(r'\s+', ' ', args.strip())))
    for m in re.finditer(r'(?:ops\.|ops->|\.)map\s*=[^=]', text):
        writes.append((name, re.sub(r'\s+', ' ', text[max(0, m.start() - 60):m.end() + 60]).strip()))
print('calls through a map member (unit, callee expression, first argument):')
for c in calls: print('  %s: %s(%s, ...)' % c)
print('writes of a map member (unit, text):')
for w in writes: print('  %s: ...%s...' % w)
PY
