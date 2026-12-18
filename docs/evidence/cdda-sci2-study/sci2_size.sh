#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The CD music study of SCI2 (docs/cdda-sci2-study.md): SCI2's read path compiled for the SH-4 with the reader's
# own flags, once at -Os (the readers' size setting) and once at -O2, and linked with --gc-sections behind
# sci2_read_harness.c, so that only the code a reader would carry is left. Nothing is run. Prints each object's
# sections before the link, what each file keeps after it, and the largest functions kept.
# usage: sci2_size.sh REPO OUT   (OUT: an empty scratch folder; REPO is only read)
R=${1:?repository}; O=${2:?output folder}; H=$(cd "$(dirname "$0")" && pwd)
export PATH=$R/.deps/sh-elf/bin:$PATH
FLAGS="-std=c11 -Wall -Wextra -m4-single -ml -mdiv=call-div1 -mfixed-range=fr0-fr15,fpul-fpul -ffreestanding \
-fno-builtin -fno-stack-protector -fno-pic -ffunction-sections -fdata-sections -fno-jump-tables -DKUI_ON_CONSOLE=1"
echo "sh-elf-gcc $(sh-elf-gcc -dumpfullversion); flags: $FLAGS"
for opt in Os O2; do
  d=$O/$opt; mkdir -p "$d"
  for s in sh4 card reader; do
    sh-elf-gcc $FLAGS -$opt -I"$R/include" -I"$R/src/experimental/sci2" -c "$R/src/experimental/sci2/$s.c" -o "$d/$s.o" || exit 1
  done
  sh-elf-gcc $FLAGS -$opt -I"$R/include" -I"$R/src/loader" -c "$R/src/loader/minic.c" -o "$d/minic.o" || exit 1
  sh-elf-gcc $FLAGS -$opt -I"$R/include" -I"$R/src/experimental/sci2" -c "$H/sci2_read_harness.c" -o "$d/harness.o" || exit 1
  sh-elf-gcc -nostdlib -Wl,--gc-sections -Wl,-Ttext=0x8c010000 -Wl,-e,_start -Wl,-Map="$d/read.map" \
    -o "$d/read.elf" "$d/harness.o" "$d/sh4.o" "$d/card.o" "$d/reader.o" "$d/minic.o" -lgcc || exit 1
  echo; echo "== -$opt: every function compiled (before the link)"
  (cd "$d" && sh-elf-size sh4.o card.o reader.o)
  echo "== -$opt: linked behind the harness (--gc-sections): bytes kept per file and kind"
  python3 -I - "$d/read.map" <<'PY'
import collections, re, sys
kept, on, pending = collections.defaultdict(collections.Counter), False, None
for line in open(sys.argv[1]):
    if line.startswith('Linker script and memory map'):
        on = True
        continue
    if not on:
        continue
    # An input section's name stands alone on its line when it is long; its address, size and file follow.
    alone = re.match(r'^ (\.\S+)\s*$', line)
    if alone:
        pending = alone.group(1)
        continue
    m = re.match(r'^ (\.\S+)?\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+\.o|\S+\.a\(\S+\))\s*$', line)
    section, pending = (m.group(1) or pending) if m else None, None
    if not m or not section or not int(m.group(3), 16):
        continue
    name = section.split('.')[1]
    kind = 'text' if name == 'text' else 'rodata' if name == 'rodata' else 'bss' if name == 'bss' else 'data' if name == 'data' else name
    kept[m.group(4).split('/')[-1]][kind] += int(m.group(3), 16)
total = collections.Counter()
for f in sorted(kept):
    print('   %-28s %s' % (f, ', '.join('%s %d' % (k, kept[f][k]) for k in ('text', 'rodata', 'data', 'bss') if kept[f][k])))
    total.update(kept[f])
print('   %-28s %s' % ('all', ', '.join('%s %d' % (k, total[k]) for k in ('text', 'rodata', 'data', 'bss') if total[k])))
sci2 = sum(kept[f][k] for f in ('sh4.o', 'card.o', 'reader.o') for k in ('text', 'rodata'))
print('   SCI2 code and constants (sh4.o, card.o, reader.o): %d bytes' % sci2)
PY
  echo "== -$opt: the twelve largest functions kept"
  sh-elf-nm -S --size-sort "$d/read.elf" | grep -i ' t ' | tail -12 | awk '{printf "   %6d  %s\n", strtonum("0x"$2), $4}'
done
