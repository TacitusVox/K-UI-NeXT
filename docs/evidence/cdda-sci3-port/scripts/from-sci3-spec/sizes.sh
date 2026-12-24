#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Link the SCI3 reference sketch into a copy of each delivered reader and
# print what each reader measures today and with the sketch. Prototype
# evidence: sizes only, nothing here runs.
#
#   sizes.sh <repository with the four recipes built> <sketch.c> <output directory>
#
# The repository tree is not written: every output goes to the output
# directory. Needs the pinned sh-elf toolchain on PATH.
set -eu
REPO=$(cd "$1" && pwd); SKETCH=$(cd "$(dirname "$2")" && pwd)/$(basename "$2"); OUT=$3
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
cd "$REPO"
KOS=${KOS_BASE:-$REPO/.deps/kos}
make -B -n -f Makefile.vmu-native-background-compact build/native-background-compact/resident-sci.elf \
    build/native-background-compact/resident-legacy.elf > "$OUT/dual.txt"
make -B -n -f Makefile.native-standalone-general build/native-standalone-general/resident-sci.elf > "$OUT/standalone.txt"
make -B -n -f Makefile.vmu-native-vmu-lite-paced build/native-vmu-lite-paced-sci/resident-sci.elf > "$OUT/lite.txt"
make -B -n -f Makefile.dc KOS_BASE="$KOS" build/retail/resident-scia.elf build/retail/resident-sci.elf > "$OUT/plain.txt"

measure() { # elf: code+data, bss, free
    sh-elf-nm "$1" | python3 -c '
import sys
s = {}
for line in sys.stdin:
    p = line.split()
    if len(p) == 3: s[p[2]] = int(p[0], 16)
end = s["__retail_resident_binary_end"]
print("%d %d %d" % (end - 0x8c004000, s["__retail_resident_bss_end"] - ((end + 31) & ~31),
                    s["__retail_hook_stack_bottom"] - s["__retail_resident_bss_end"]))'
}
row() { # label, dump, target, flags...
    label=$1; dump=$2; target=$3; shift 3
    dir="$OUT/$(echo "$label" | tr ' ,' '__')"
    mkdir -p "$dir"
    if ! python3 "$HERE/sketch_into.py" "$OUT/$dump.txt" "$target" "$SKETCH" "$dir" "$@" > "$dir/log.txt" 2>&1; then
        printf '%-44s DOES NOT LINK (%s)\n' "$label" "$(grep -m 1 'error\|region' "$dir/log.txt" | cut -c1-90)"
        return
    fi
    set -- $(measure "$target") $(measure "$dir/reader.elf")
    printf '%-44s %6d %5d %5d   %6d %5d %5d   %5d\n' "$label" "$1" "$2" "$3" "$4" "$5" "$6" "$(($1 - $4))"
}
printf '%-44s %18s   %18s   %s\n' "" "today" "with the sketch" "smaller"
printf '%-44s %6s %5s %5s   %6s %5s %5s   %5s\n' "reader" "code" "bss" "free" "code" "bss" "free" "by"
BG=build/native-background-compact
row "Background New" dual $BG/resident-sci.elf
row "Background Legacy" dual $BG/resident-legacy.elf
row "Background New, no virtual VMU" standalone build/native-standalone-general/resident-sci.elf
row "Plain Background" plain build/retail/resident-scia.elf
row "Standard, Virtual VMU On" lite build/native-vmu-lite-paced-sci/resident-sci.elf
row "Standard, Virtual VMU Off" plain build/retail/resident-sci.elf
echo "-- options (each off by default) --"
row "Background New + sliced waits" dual $BG/resident-sci.elf -DKUI_SCI3_SLICE=1
row "Background Legacy + sliced waits" dual $BG/resident-legacy.elf -DKUI_SCI3_SLICE=1
row "No virtual VMU + sliced waits" standalone build/native-standalone-general/resident-sci.elf -DKUI_SCI3_SLICE=1
row "No virtual VMU + revival" standalone build/native-standalone-general/resident-sci.elf -DKUI_SCI3_REVIVE=1
row "No virtual VMU + sliced waits + revival" standalone build/native-standalone-general/resident-sci.elf -DKUI_SCI3_SLICE=1 -DKUI_SCI3_REVIVE=1
row "Plain Background + revival" plain build/retail/resident-scia.elf -DKUI_SCI3_REVIVE=1
row "Standard, Virtual VMU On + retry" lite build/native-vmu-lite-paced-sci/resident-sci.elf -DKUI_SCI3_RETRY=1
row "Standard, Virtual VMU Off + retry" plain build/retail/resident-sci.elf -DKUI_SCI3_RETRY=1
