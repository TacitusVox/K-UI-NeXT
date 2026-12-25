#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Every run of the start-up model that the study quotes, one line of answers each. Builds the model from the earlier
# studies' parts, makes the lists of file sizes and calls model.sh. A few minutes on an idle machine.
# usage: models.sh CORPUS SCRATCH     prints to stdout (outputs/model.txt)
set -e
H=$(cd "$(dirname "$0")" && pwd); F=$(cd "$H/.." && pwd)
export B2_CORPUS=$(readlink -f "$1"); mkdir -p "$2/runs"; S=$(readlink -f "$2")
export EMU=$S/emu SIZES=$S OUT=$S/runs STEPS=100000000 MAX=0
P=$F/cdda-early-sdk-pd107-penpen-memory-2026-12-13
python3 -I -B "$F/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$F/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$P/make_emu_pd107.py" "$F/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$F/cdda-f1-study-2026-12-11/emu.c" "$S/emu.c" >/dev/null
cc -O2 -w "$S/emu.c" -o "$S/emu"
for i in 581 582 662 1098 424; do python3 -I "$P/sizes.py" "$B2_CORPUS"/games/$i-*/startup-info.json > "$S/$i.sizes"; done
echo "### the heap start of L.O.L. (662) and Expendable (US, 424), no reader"
STEPS=8000000 bash "$H/model.sh" 662 0
STEPS=30000000 bash "$H/model.sh" 424 0
echo; echo "### Expendable (J): no reader; the largest lease that still fits and the next 32 bytes; the two readers; then"
echo "### the everyday reader with the two proposed halfwords, every request listed"
for l in 0 36f60 36f80 37000 47000; do bash "$H/model.sh" 1098 $l; done
MAX=60 bash "$H/model.sh" 1098 47000 8c044006:0089:0084 8c014266:0089:0084
echo; echo "### Incoming (E, 581, and US, 582): English, then the Italian bank's size, with no reader and with each lease"
for i in 581 582; do for l in 0 37000 47000; do
  bash "$H/model.sh" $i $l; bash "$H/model.sh" $i $l ENGLISH.OSB=1128064
done; done
echo; echo "### Incoming (US) with the everyday lease, every request listed"
MAX=60 bash "$H/model.sh" 582 47000
rm -rf "${S:?}/runs"
