#!/bin/bash
# The SCI3 New and Legacy residents of all 15 accepted CD music readers, relinked from each reader's
# own build log (its compile and link commands) in the scratch tree WT, where build15.sh left the
# objects. New: the measuring sketch with -DKUI_SCI3=1 -DKUI_SCI3_SLICE=1. Legacy: sci3.c as it is with
# -DKUI_SCI3=1. Sizes only; nothing here runs. usage: room15.sh WT SCRATCH OUTDIR
WT=$(readlink -f "$1"); S=$(readlink -f "$2"); O=$(mkdir -p "$3" && readlink -f "$3")
E=$S/evidence; SK=$S/src/sci3-toy-sketch.c; BASE=$S/src/sci3.c
cd "$WT" || exit 1
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
args=()
for K in std exp cart D F G H I C J L V M V2 S; do
  LOG=$E/readers/logs/$K.log; [ -s "$LOG" ] || LOG=$E/logs/std-build.log
  mkdir -p "$O/$K-new" "$O/$K-legacy"
  python3 $E/scripts/from-sci3-spec/sketch_into.py "$LOG" build/r-$K/resident-sci.elf "$SK" "$O/$K-new" \
    -DKUI_SCI3=1 -DKUI_SCI3_SLICE=1 > "$O/$K-new.log" 2>&1 || echo "FAIL $K new"
  python3 $E/scripts/from-sci3-spec/sketch_into.py "$LOG" build/r-$K/resident-legacy.elf "$BASE" "$O/$K-legacy" \
    -DKUI_SCI3=1 > "$O/$K-legacy.log" 2>&1 || echo "FAIL $K legacy"
  args+=("$K New today=build/r-$K/resident-sci.elf" "$K New SCI3 sketch=$O/$K-new/reader.elf"
         "$K Legacy today=build/r-$K/resident-legacy.elf" "$K Legacy SCI3=$O/$K-legacy/reader.elf")
done
python3 $E/scripts/measure.py sh-elf-nm "${args[@]}" > "$O/sizes-15.txt"
cat "$O/sizes-15.txt"
