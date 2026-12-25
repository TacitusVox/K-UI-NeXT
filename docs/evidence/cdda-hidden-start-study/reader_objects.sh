#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# What the two reader switches change, without building a reader: every command of the everyday reader's build with the
# patches and the switches off, then on; then the nine objects the switches can reach, compiled and compared.
# usage: reader_objects.sh SCRATCH STANDARD_BUILD > outputs/reader_objects.txt     (under a minute)
#   SCRATCH         the folder of trees.sh
#   STANDARD_BUILD  a finished build folder of the everyday recipe (../cdda-run-fix/build.sh standard DIR): its generated
#                   headers and blobs are copied, nothing in it changes
set -e
S=$(readlink -f "${1:?usage: reader_objects.sh SCRATCH STANDARD_BUILD}"); D=$(readlink -f "${2:?}")
lines() { # tree, extra switches
  ( cd "$S/$1"; source .deps/kos/environ.sh >/dev/null 2>&1 || true; export PATH=$PWD/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
    make -n -B -f Makefile.vmu-native-toy-suite-sci3-test $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
      TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 \
      TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 \
      TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat docs/evidence/cdda-run-fix/recipes/standard) $2 \
      BUILD_ID=000000000000 BUILD=build/w KUI_SCI3=1 KUI_CDDA_RUN=1 build/w/retail-toy-test-105.kui ) 2>&1; }
ON="TOY_HEAP_CALLERS=1 TOY_SEVENTH_CROSS_FIT=1"
lines base "" > "$S/base.n"; lines rows "" > "$S/off.n"; lines rows "$ON" > "$S/on.n"
for bad in "TOY_HEAP_CALLERS=2" "TOY_SEVENTH_CROSS_FIT=2" "TOY_HEAP_CALLERS=1 TOY_BURRRN=1" "TOY_HEAP_CALLERS=1 TOY_HEAP_DIRECT=1"; do
  lines rows "$bad" > "$S/bad.n" && echo "$bad: ACCEPTED" || echo "$bad: refused, $(grep -o '\*\*\*.*Stop' "$S/bad.n" | head -1 | cut -c5-)"; done
python3 -I - "$S" <<'PY'
import re, sys
S = sys.argv[1]
read = lambda n: [l for l in open(S + '/' + n).read().replace('\\\n', ' ').split('\n') if l.strip()]
base, off, on = read('base.n'), read('off.n'), read('on.n')
new = ('TOY_HEAP_CALLERS', 'TOY_SEVENTH_CROSS_FIT')
own = lambda ls: [l for l in ls if not any(l.lstrip().startswith(('printf', 'echo')) and n in l for n in new)]
rec = lambda ls: [l for l in ls if any(n in l for n in new)]
print('commands: %d without the patches, %d with them; switches off, the same but for %d line(s) of the switch record: %s' % (
    len(base), len(off), len(rec(off)), 'yes' if own(base) == own(off) else 'NO'))
macros = ('-DKUI_NATIVE_HEAP_RESTART_DIRECT=1', '-DKUI_NATIVE_HEAP_RESTART_CALLERS=1', '-DKUI_NATIVE_SEVENTH_CROSS_FIT=1')
a = {l.split(' -o ')[-1].split()[0]: l.split() for l in off if ' -c ' in l and ' -o ' in l}
b = {l.split(' -o ')[-1].split()[0]: l.split() for l in on if ' -c ' in l and ' -o ' in l}
kinds = {}
for o in a:
    more = tuple(m[6:] for m in macros if b[o].count(m) > a[o].count(m)); rest = [x for x in b[o] if x not in macros]
    assert rest == [x for x in a[o] if x not in macros], o
    kinds.setdefault(more, []).append(o)
for k, v in sorted(kinds.items(), key=lambda x: -len(x[1])):
    where = {'/'.join(o.split('/')[2:3]) for o in v}
    print('switches on: %d objects get %s%s' % (len(v), ' and '.join(x.replace('=1', '') for x in k) or 'nothing', '' if not k else ' (' + ', '.join(sorted(where)) + ')'))
want = ('src/loader/vmu_native_passive.c', 'src/core/vmu_native_layout.c', 'src/loader/vmu_native_heap_probe_stage.c',
        'src/loader/vmu_native_passive_hooks.S', 'src/core/vmu_native_heap.c', 'src/core/vmu_native_resolution_cache.c', 'src/loader/retail_entry.S')
for name, ls in (('base', base), ('off', off), ('on', on)):
    pick = [re.sub(r'build/w\b', 'build/' + name, l) for l in ls if any(' ' + w + ' ' in l + ' ' and ' -c ' in l for w in want)]
    dirs = sorted({x.rsplit('/', 1)[0] for l in pick for x in l.split() if x.startswith('build/') and x.endswith('.o')})
    open('%s/%s.sh' % (S, name), 'w').write('set -e\nmkdir -p ' + ' '.join(dirs) + '\n' + '\n'.join(pick) + '\n')
PY
for x in "base base" "rows off" "rows on"; do set -- $x
  ( cd "$S/$1"; mkdir -p "build/$2"; cp "$D"/*.h "$D"/*.bin "$D"/*.reloc "build/$2/"; source .deps/kos/environ.sh >/dev/null 2>&1 || true
    export PATH=$PWD/.deps/sh-elf/bin:$PATH; bash "$S/$2.sh" 2>&1 | grep -i "error\|warning" || true
    cd "build/$2"; for o in $(find . -name '*.o' | sort); do sh-elf-strip -g -o "$o.s" "$o"; done
    find . -name '*.o.s' | sort | xargs sha256sum > "$S/$2.sum"; sh-elf-size $(find . -name '*.o' | sort) | awk 'NR>1{print $6,$1,$2,$3}' > "$S/$2.size" ); done
cmp -s "$S/base.sum" "$S/off.sum" && echo "switches off: the same code and data in all $(wc -l < "$S/off.sum") compiled objects as without the patches" || echo "switches off: OBJECTS DIFFER"
echo "object, then text data bss: without the switches, with them"; join "$S/off.size" "$S/on.size" | awk '{print $1": "$2" "$3" "$4", "$5" "$6" "$7 (($2==$5&&$3==$6&&$4==$7)?"":"   <- changes")}'
