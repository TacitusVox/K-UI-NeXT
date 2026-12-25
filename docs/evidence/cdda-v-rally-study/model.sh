#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Both V-Rally programs' start-up in the shared host model, as they are and with the six halfwords
# of rows.py: what happens to the reader's proposed place, whether the memory-card library starts,
# and the game's own heap afterwards, walked block by block. With the six halfwords also: the writes
# into the reader's low memory and into its start-up part. Addresses, sizes and counts only.
#
# usage: model.sh CORPUS SCRATCH > outputs/model.txt
#   CORPUS holds games/<id>/; it is read in place. SCRATCH (about 20 MB while it runs) holds the
#   model and one RAM image, which contains the program: keep it out of the repository and delete it.
# About a minute. The model runs from the game's first instruction to its sound driver's start.
# It answers no hardware wait: the display and frame waits named in SKIP and JUMP are stepped over.
set -euo pipefail
C=$1; W=$2
H=$(cd "$(dirname "$0")" && pwd); E=$(cd "$H/.." && pwd)
mkdir -p "$W"
python3 -I "$E/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" \
  "$E/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$E/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$E/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$E/cdda-f1-study-2026-12-11/emu.c" "$W/emu0.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $W/emu0.c" | sha256sum -c - >&2
python3 -I "$H/make_model.py" "$W/emu0.c" "$W/emu.c"
cc -O2 -w "$W/emu.c" -o "$W/emu"
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000
run() { # title program-folder hook place-begin place-end base-cell size-cell r0-at break alloc,free skip jump [pokes]
    echo; echo "== $1"
    env EMU_HW=$HW EMU_SEED=${SEED:-0} ${MEMSEED:+EMU_MEMSEED=$MEMSEED} EMU_PLACE="$3,$4,$5" EMU_R0="$8" EMU_ALLOCLOG="${10}" EMU_SKIP="${11}" EMU_JUMP="${12}" \
        EMU_DUMP="$W/ram" ${13:+EMU_POKES=${13}} nice "$W/emu" "$C/games/$2/IP.BIN" "$C/games/$2/1ST_READ.BIN" \
        200000000 "$9" 1 > "$W/out" 2> "$W/err"
    python3 -I - "$W/out" "$W/err" <<'PY'
import json, sys
out = json.loads(open(sys.argv[1]).read())
hit = out["hits"][0]
print("reached the sound driver's start %s after %d steps; deepest stack %s" % (hit["at"].upper(), hit["steps"], hit["minsp"].upper()))
for line in open(sys.argv[2]):
    if not line.startswith("{"):
        continue
    d = json.loads(line)
    if "r0_at" in d:
        print("memory-card library start returned %s" % d["r0"].upper())
    if "place" in d:
        print("place %s-%s: writes before the hook %d (first by %s), all zero at the hook: %s, writes after the hook %d%s" % (
            d["place"][0].upper(), d["place"][1].upper(), d["writes_before"], d["first_before"][0].upper(),
            "yes" if d["zero_at_hook"] == 1 else "no", d["writes_after"],
            " (first by %s at %s)" % (d["first_after"][0].upper(), d["first_after"][1].upper()) if d["writes_after"] else ""))
PY
    python3 -I "$H/heap_walk.py" "$W/ram" "$6" "$7" "$4" "$5"
    rm -f "${W:?}/ram" "${W:?}/out" "${W:?}/err"
}
U="1314-T15110N-TEST-DRIVE-V-RALLY 8c0b32a4 8c35fa80 8c3a6a80 8c2c7020 8c2c7024 8c0a038a 8c0bd4ea 8c0be32e,8c0be5b0 8c210864=0,8c210290=0,8c0b1e00=0 8c21122e=8c211230"
V="1393-T15105D-50-V-RALLY-2-EXPERT-EDITION 8c0b2c74 8c35f360 8c3a6360 8c2c691c 8c2c6920 8c09fdee 8c0bcf16 8c0bdd36,8c0bdfb8 8c210224=0,8c20fc50=0,8c0b17f8=0 8c210bee=8c210bf0"
PU=8c0bde54:e47a:e421,8c0bde74:a100:1100,8c0bde76:0007:0002,8c24cd2c:fa80:6a80,8c24cd2e:8c35:8c3a,8c0b9cd0:e040:e03e
PV=8c0bd880:e47a:e421,8c0bd8a0:a100:1100,8c0bd8a2:0007:0002,8c24c6ec:f360:6360,8c24c6ee:8c35:8c3a,8c0b96fc:e040:e03e
again() { # the arguments of a run: the same run from random memory, then with random hardware answers too
    run "$@" > "$W/plain"; cat "$W/plain"
    echo
    for s in 1 2 3; do
        MEMSEED=$s run "$@" > "$W/again"
        python3 -I - "$W/plain" "$W/again" "$s" <<'PY'
import re, sys
a, b = (open(x).read() for x in sys.argv[1:3])
steps = [int(re.search(r"after (\d+) steps", x).group(1)) for x in (a, b)]
same = re.sub(r"after \d+ steps", "", a) == re.sub(r"after \d+ steps", "", b)
print("from random memory, seed %s: every line above %s, %d steps more" % (sys.argv[3], "the same" if same else "DIFFERS", steps[1] - steps[0]))
PY
    done
    for s in 1 2 3; do
        SEED=$s run "$@" > "$W/again"
        sed -n "s/^place \(.*writes before.*\)$/random memory, registers and hardware answers, seed $s: place \1/p" "$W/again"
    done
    rm -f "${W:?}/plain" "${W:?}/again"
}
area() { # name begin end, then the arguments of a run: the writes into that memory around the same call
    local name=$1 lo=$2 hi=$3; shift 3
    run "$1" "$2" "$3" "$lo" "$hi" "${@:6}" > "$W/area"
    sed -n "s/^place \([^:]*\): writes before the hook \([0-9]*\) .*, writes after the hook \([0-9]*\).*$/$name, \1: writes before the hook \2, after it \3/p" "$W/area"
    rm -f "${W:?}/area"
}
areas() { # the arguments of a run
    echo
    area "the reader's low memory" 8c004000 8c00c000 "$@"
    area "the window of its start-up part" 8ce00000 8cf00000 "$@"
}
run "1314 Test Drive V-Rally (U), as it is" $U
again "1314 Test Drive V-Rally (U), with the six halfwords" $U $PU
areas "1314 Test Drive V-Rally (U), with the six halfwords" $U $PU
run "1393 V-Rally 2 Expert Edition (E), as it is" $V
again "1393 V-Rally 2 Expert Edition (E), with the six halfwords" $V $PV
areas "1393 V-Rally 2 Expert Edition (E), with the six halfwords" $V $PV
