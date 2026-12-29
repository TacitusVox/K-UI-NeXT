#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Every file of outputs/, made again from the owner's programs, which are read in place. About two minutes.
# usage: run.sh CORPUS SCRATCH OUT     (CORPUS: the unpacked 20 November bundle with games/)
# While it runs, SCRATCH holds private copies of the game's program and memory (170 MB). They are deleted at the end.
set -euo pipefail
C=$(readlink -f "$1");mkdir -p "$2" "$3";W=$(readlink -f "$2");O=$(readlink -f "$3")
H=$(cd "$(dirname "$0")" && pwd);T=$(cd "$H/../../.." && pwd);E=$T/docs/evidence
P=$C/games/1252-T22904D-50-STUNT-GP/1ST_READ.BIN;export PYTHONDONTWRITEBYTECODE=1 TMPDIR=$W
trap 'rm -rf "${W:?}/model" "${W:?}/build"' EXIT
python3 "$H/facts.py" "$C" > "$O/facts.txt"
python3 -I "$H/disc_calls.py" "$P" > "$O/disc-calls.txt"
python3 -I "$H/sound.py" "$P" > "$O/sound.txt"
B2_CORPUS=$C python3 -I "$H/twins.py" "$E" > "$O/twins.txt"
python3 -I -B "$H/second_read.py" "$P" > "$O/second-read.txt"
bash "$H/model.sh" "$C" "$W/model" > "$O/model.txt"
bash "$H/build.sh" "$T" "$W/build" "$P"
"$W/build/record_proof" "$P" "$W/model/lease.ram" "$W/model/original.ram" 8c245460 > "$O/record-proof.txt"
cp "$W/build/large-row.inc" "$O/large-row.inc"
# shellcheck disable=SC2046
"$W/build/stage_proof" "$P" "$W/model/hook" $(cat "$W/model/hook.args") > "$O/stage-proof.txt"
ALL_PROGRAMS="$(python3 -I "$H/boot_programs.py" "$C")" bash "$H/launch_proof.sh" "$T" "$W/build/lines.txt" "$W/build/record_proof" \
    "$E/cdda-run-fix/retail-native-cdda-1897440c59f4.kui" "$P" "$C"/games/{1216,066,473,1230,1231,891}-*/1ST_READ.BIN > "$O/launch-proof.txt"
grep -c "every check passed" "$O/record-proof.txt" "$O/stage-proof.txt" "$O/launch-proof.txt"
