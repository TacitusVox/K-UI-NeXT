#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The reader half of prototype.patch, without building a reader: make's own command list for the everyday recipe
# (../cdda-run-fix/recipes/standard) before the patch, with it and the switch off, and with the switch on; then the entry
# program alone, assembled by those commands, for the sixteen bytes that K-UI reads at payload +0x0F0.
# usage: recipe_check.sh TREE SCRATCH      (about half a minute; the tree is only linked to, never written)
set -euo pipefail
T=$(readlink -f "$1");mkdir -p "$2";W=$(readlink -f "$2");H=$(cd "$(dirname "$0")" && pwd)
set +eu;source "$T/.deps/kos/environ.sh" >/dev/null 2>&1;set -eu
export PATH=$T/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
for t in before after;do
  rm -rf "${W:?}/$t";mkdir -p "$W/$t/docs/evidence"
  for d in src include tools config tests;do cp -rs "$T/$d" "$W/$t/$d";done
  for f in "$T"/Makefile* "$T/.deps";do ln -s "$f" "$W/$t/$(basename "$f")";done
  ln -s "$T"/docs/evidence/* "$W/$t/docs/evidence/"
done
for f in $(sed -n 's#^+++ b/##p' "$H/prototype.patch");do rm "$W/after/$f";cp "$T/$f" "$W/after/$f";done
patch -s -p1 -d "$W/after" < "$H/prototype.patch"
ARGS="$(tr '\n' ' ' < "$T/docs/evidence/cdda-edc-study-2026-12-05/switches.txt") TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1
  TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1
  TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1
  TOY_GAME_STACK=1 TOY_TMU2_RESET=1 $(cat "$T/docs/evidence/cdda-run-fix/recipes/standard") KUI_SCI3=1 KUI_CDDA_RUN=1"
B=$W/b;mkdir -p "$B"
list() { # tree name [switch ...]
  # shellcheck disable=SC2086
  ( cd "$W/$1" && make -n -f Makefile.vmu-native-toy-suite-sci3-test $ARGS "${@:3}" BUILD_ID=000000000000 BUILD="$B" \
      "$B/retail-toy-test-105.kui" ) > "$W/$2.txt" 2> "$W/$2.err"
}
list before before;list after off;list after on TOY_STUNT_GP=1
cmp -s "$W/before.txt" "$W/off.txt" && echo "switch off: make's $(wc -l < "$W/off.txt") command lines are the same as before the patch"
python3 -I - "$W/off.txt" "$W/on.txt" "$B" <<'P'
import difflib, os, sys
a, b = (open(p).read().replace('\\\n', ' ').splitlines() for p in sys.argv[1:3])
gone = [l for l in difflib.ndiff(a, b) if l[0] in '+-']
objects = [l.split(' -o ')[1].split()[0] for l in b if '-DKUI_NATIVE_STUNT_GP=1' in l]
link = [l for l in b if ' -Tsrc/loader/retail_stage.ld ' in l][0].split()  # what the start-up stage is linked from
stage = [o for o in objects if o in link or 'stage_asm' in o]
print('switch on: %d commands carry the switch: the entry program %d, objects of the start-up stage %d, anything else %d' % (
    len(objects), sum('entry_asm' in o for o in objects), len(stage), len(objects) - len(stage) - sum('entry_asm' in o for o in objects)))
same = {l.replace(' -DKUI_NATIVE_STUNT_GP=1', '') for l in b} ^ set(a)
print('every other difference between the two lists: %d lines%s' % (len(same), ', all of the record of switches' if same and all('toy-suite-config' in l or 'TOY_STUNT_GP=1' in l for l in same) else ''))
P
for bad in "TOY_PORT_SPLIT=0" "TOY_MEMORY_FIT=0" "TOY_STUNT_GP=2";do
  if list after refused TOY_STUNT_GP=1 $bad;then echo "NOT refused: $bad";else echo "refused with $bad: $(sed -n 's/.*\*\*\* \(.*\)  Stop\./\1/p' "$W/refused.err" | head -1)";fi
done
head -c 64 /dev/zero > "$B/stub.bin"
for t in before:before off:after on:after;do
  c=$(sed -e ':a' -e '/\\$/N; s/\\\n/ /; ta' "$W/${t%:*}.txt" | grep -- '-c src/loader/retail_entry.S ' | sed -E "s#(-DKUI_RETAIL_STAGE_BIN=)[^ ]*#\\1'\"$B/stub.bin\"'#")
  ( cd "$W/${t#*:}" && eval "$c" );sh-elf-objcopy -O binary -j .entry "$B/entry_asm.o" "$W/${t%:*}.bin"
done
python3 -I - "$W/before.bin" "$W/off.bin" "$W/on.bin" <<'P'
import sys
a, b, c = (open(p, 'rb').read() for p in sys.argv[1:4])
print('entry program alone: %d bytes before the patch, the same with the switch off: %s' % (len(a), 'yes' if a == b else 'NO'))
print('with it on: the same %d bytes first: %s; then zeros to +0x0F0: %s; then "%s", version %d, bits %08X; it ends at +0x%03X, where the file\'s header starts' % (
    len(a), 'yes' if c[:len(a)] == a else 'NO', 'yes' if not any(c[len(a):0xf0]) else 'NO', c[0xf0:0xf8].decode(),
    int.from_bytes(c[0xf8:0xfc], 'little'), int.from_bytes(c[0xfc:0x100], 'little'), len(c)))
P
rm -rf "${W:?}/before" "${W:?}/after" "$B"
