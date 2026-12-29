#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Makes every file of outputs/ again (but wince.txt, see wince.sh) and says whether it came out the same. About 20
# minutes and 100 MB of scratch on a busy machine. Nothing is linked and nothing outside SCRATCH and outputs/ is
# written.
# usage: rerun.sh CORPUS SCRATCH [READER_BUILD]
#   CORPUS: the folder that holds games/ and library.json. SCRATCH: an empty folder outside the repository.
#   READER_BUILD: the build folder of any finished CD music reader, only read; without it compile.txt is left alone.
#   sound-ports.txt needs the Python packages unicorn and capstone; without them it is left alone.
set -e
H=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$H" rev-parse --show-toplevel); O=$H/outputs
export B2_CORPUS=$(readlink -f "$1"); mkdir -p "$2"; S=$(readlink -f "$2")
rm -rf "${S:?}/before"; cp -r "$O" "$S/before"; p() { python3 -I -B "$H/$1" "${@:2}"; }
{ p identity.py 581 582 662 1098 583 424 742; echo; echo "== runs of zeros of 4,096 bytes or more"
  p zero_spans.py 4096 581 582 662 1098; } > "$O/programs.txt"
{ for a in 581:8c096e4e 582:8c096f4e 1098:8c0b4d0e 424:8c0ba7ce 662:8c072e26; do p callers.py ${a%:*} ${a#*:} allocate; done
  p callers.py 662 8c072e12,8c072e1c "the two wrappers"; } > "$O/callers.txt"
for i in 581 582 1098 662 424 583; do p gd_requests.py $i; done > "$O/disc-commands.txt"
{ echo "# sound driver files, byte for byte the same (driver_hashes.py 581 582 1098 662)"; p driver_hashes.py 581 582 1098 662; echo
  echo "# addresses in sound memory that the code loads (sound_memory_words.py 581 582 1098 662)"
  p sound_memory_words.py 581 582 1098 662; } > "$O/sound.txt"
p incoming_memory.py > "$O/incoming-memory.txt"; p expendable_world.py > "$O/expendable-world.txt"
p once_only.py > "$O/once-only.txt"; p tail_routine.py 581 582 1098 424 742 > "$O/tail-routine.txt"
if python3 -I -c 'import unicorn, capstone' 2>/dev/null; then p sound_ports.py "$R" > "$O/sound-ports.txt"; fi
bash "$H/same_code.sh" > "$O/same-code.txt"
bash "$H/models.sh" "$1" "$S/models" > "$O/model.txt" 2> "$S/models.err"
bash "$H/trial.sh" "$1" "$S/trial" ${3:+"$3"} > "$S/trial.log" 2>&1
for f in "$O"/*; do n=$(basename "$f"); cmp -s "$f" "$S/before/$n" && echo "$n: same" || echo "$n: DIFFERENT"; done
