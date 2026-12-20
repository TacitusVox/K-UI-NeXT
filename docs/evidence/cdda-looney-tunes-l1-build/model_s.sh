#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Looney Tunes L1 build: the spec's SH-4 model of the first pool request, run with the
# edit list as linked in trial reader S (read from S's stage.elf symbol and stage.bin,
# not from the spec), and with two mutations of it; compared with the spec's runs.
# usage: model_s.sh TREE BUILD_DIR LT EMU OUTDIR
#   TREE: the clean worktree; BUILD_DIR: S's build folder; LT: folder with IP.BIN and
#   SPACERACE.BIN (read in place, never written); EMU: the model binary built by the
#   spec's model_l1.sh (rerun.sh's OUT/model/emu_l1); OUTDIR: a new folder.
set -euo pipefail
T=$(readlink -f "$1"); B=$(readlink -f "$2"); L=$(readlink -f "$3"); EMU=$(readlink -f "$4"); mkdir -p "$5"; O=$(readlink -f "$5")
H=$T/docs/evidence/cdda-looney-tunes-l1-spec-2026-12-20
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
read -r POKE CHECK < <(python3 -I - "$B" "$L/SPACERACE.BIN" <<'PY'
import struct, subprocess, sys
b, prog = sys.argv[1], sys.argv[2]
STAGE = 0x8CE00000          # tests/test_stage_tv60.py: the stage image's load address
syms = {}
for line in subprocess.run(['sh-elf-nm', '-S', b + '/stage.elf'], capture_output=True, text=True, check=True).stdout.split('\n'):
    t = line.split()
    if len(t) == 4: syms[t[3]] = (int(t[0], 16), int(t[1], 16))
img = open(b + '/stage.bin', 'rb').read()
addr, size = syms['_kui_memory_fit_space_race_eu']
edits = [struct.unpack_from('<IHH', img, addr - STAGE + 8 * k) for k in range(size // 8)]
data = open(prog, 'rb').read()
ok = all(struct.unpack_from('<H', data, off)[0] == exp for off, exp, _ in edits)
print(','.join('%x=%04x' % (off, rep) for off, _, rep in edits), 'before-halfwords-hold' if ok else 'BEFORE-HALFWORDS-DIFFER')
PY
)
echo "S's linked edit list (stage.elf _kui_memory_fit_space_race_eu, read from stage.bin): $POKE; on SPACERACE.BIN: $CHECK"
HW='a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000'
LEASE=8c078cd4,8c09f1e4,8c09f2b0,d79e40,47000
LOG=8c09f1e4,8c09f2b0
BRK=8c078cd4,8c0788f2,8c0cd0bc,8c078dcc,8c078ef0
run() { local name=$1; shift
  env EMU_HW=$HW EMU_SEED=0 EMU_ALLOCLOG=$LOG EMU_LEASE=$LEASE "$@" "$EMU" "$L/IP.BIN" "$L/SPACERACE.BIN" \
      2000000000 $BRK 100000000 > "$O/$name.out" 2> "$O/$name.err" || true
  python3 -I -B "$H/model_summary.py" "$O/$name.out" "$O/$name.err" > "$O/$name.txt"; }
run s-edit EMU_POKE=$POKE
HIGH=${POKE#*,}; LOW=${POKE%%,*}
run s-high-only EMU_POKE=$HIGH
run s-low-only EMU_POKE=$LOW
# The spec's "lease and L1" section, for comparison.
awk '/^== The lease and L1 \(/{f=1;next} /^== /{f=0} f && NF' "$H/outputs/model.txt" > "$O/spec-lease-l1.txt"
awk '/^== Mutation/{f=1;next} /^== /{f=0} f && NF' "$H/outputs/model.txt" > "$O/spec-lease-low.txt"
echo; echo "== The lease and S's linked edit"; cat "$O/s-edit.txt"
cmp -s "$O/s-edit.txt" "$O/spec-lease-l1.txt" && echo "-> identical to the spec's 'lease and L1' run" || { echo "-> DIFFERS from the spec's run:"; diff "$O/spec-lease-l1.txt" "$O/s-edit.txt" || true; }
echo; echo "== Mutation: the lease and S's low halfword only ($LOW)"; cat "$O/s-low-only.txt"
cmp -s "$O/s-low-only.txt" "$O/spec-lease-low.txt" && echo "-> identical to the spec's low-halfword mutation" || { echo "-> DIFFERS from the spec's mutation:"; diff "$O/spec-lease-low.txt" "$O/s-low-only.txt" || true; }
echo; echo "== Mutation: the lease and S's high halfword only ($HIGH)"; cat "$O/s-high-only.txt"
