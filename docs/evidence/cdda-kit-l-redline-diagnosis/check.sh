#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Kit L (Redline Racer) diagnosis: the stage's finder object and the late wait's detail 0x0D.
# usage: B2_CORPUS=... SH_BIN=<sh-elf bin dir> check.sh TREE READER.kui OUT_DIR
#   TREE    a clean checkout of 273f0f6037af (kit L's reader commit)
#   READER  docs/evidence/cdda-cl-batch2-port/retail-native-cdda-l-273f0f6037af.kui
set -e
TREE=$(readlink -f "$1"); READER=$(readlink -f "$2"); OUT=$(readlink -m "$3"); H=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$OUT"; W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
REPO_TREE=$(cd "$H/../../.." && pwd)
san() { sed "s#$TREE#<tree>#g; s#${B2_CORPUS:?}#<corpus>#g; s#$W#<work>#g; s#$REPO_TREE#<repo>#g"; }
IDS="987 425 1284 1285 206 207"
# 1. The recipe's compile lines for the stage TU and the stage's finder object (dry run, no build).
( cd "$TREE" && PATH="${SH_BIN:?}:$PATH" make -n -f Makefile.vmu-native-toy-suite \
  $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
  TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
  TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
  TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 \
  TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 \
  TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1 \
  TOY_REDLINE=1 BUILD_ID=273f0f6037af BUILD="$W/b" "$W/b/retail-toy-test-105.kui" ) > "$W/make-n.txt"
python3 -I - "$W/make-n.txt" > "$OUT/compile-switches.txt" <<'PY'
import sys
lines=open(sys.argv[1]).read().replace('\\\n',' ').splitlines()
for name in ('vmu_native_heap_probe_stage.c','native_sdk_sci_route.c','native_sdk_sci_family.c'):
    for l in lines:
        if l.startswith('sh-elf-gcc') and ('-c src/' in l) and l.split(' -c ')[1].split()[0].endswith(name) and '/stage/' in l:
            f=set(l.split())
            print('%-32s SCI_EARLY_LOOP=%d SCI_EARLY_UNROLLED=%d LATE_ROUTE=%d REDLINE=%d CACHED_ROUTE_BIND=%d' % (name,
                '-DKUI_NATIVE_SCI_EARLY_LOOP=1' in f,'-DKUI_NATIVE_SCI_EARLY_UNROLLED=1' in f,'-DKUI_NATIVE_LATE_ROUTE=1' in f,
                '-DKUI_NATIVE_REDLINE=1' in f,'-DKUI_NATIVE_CACHED_ROUTE_BIND=1' in f))
            if name=='native_sdk_sci_family.c': open(sys.argv[1]+'.family.sh','w').write(l+'\n')
PY
# 2. Build the stage's finder object by its own recipe line; compare with the delivered reader.
( cd "$TREE" && mkdir -p "$W/b/stage/src/core" && PATH="$SH_BIN:$PATH" bash "$W/make-n.txt.family.sh" )
"$SH_BIN/sh-elf-objcopy" -O binary -j .text.kui_native_sdk_sci_family_find "$W/b/stage/src/core/native_sdk_sci_family.o" "$W/find.text"
python3 -I "$H/reader_finder.py" "$TREE/src/core/native_sdk_sci_family.inc" "$READER" "$W/find.text" | san > "$OUT/reader-finder.txt"
# 3. The host finder (tools/native_sci_family_probe.c) with the stage object's switches and with the stage TU's.
for set in object tu; do
  D=; [ $set = tu ] && D="-DKUI_NATIVE_SCI_EARLY_LOOP=1 -DKUI_NATIVE_SCI_EARLY_UNROLLED=1"
  ( cd "$TREE" && cc -std=c11 -O1 $D -I include -I src/core tools/native_sci_family_probe.c \
      src/core/native_sdk_sci_family.c src/core/hash.c src/core/data.c -o "$W/probe-$set" )
done
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$REPO_TREE/docs/evidence/cdda-b2-study-2026-12-05" $IDS > "$W/paths.tsv"
{ while IFS=$'\t' read -r id path; do
    printf '%s\tstage-object %s\tstage-TU %s\n' "$id" "$("$W/probe-object" "$path")" "$("$W/probe-tu" "$path")"
  done < "$W/paths.tsv"; } > "$OUT/finder-results.tsv"
# 4. The programs (in place): shapes, Redline's page addresses and late mark.
python3 -I "$H/programs.py" "$REPO_TREE" $IDS | san > "$OUT/programs.txt"
echo done
