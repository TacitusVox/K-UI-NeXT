#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The two games' own start-up, run on the host beside the CD music reader's memory (lease), then the reader's live check of
# the controller layout on the memory each start-up leaves behind. Addresses, sizes, steps and answers only.
# usage: model.sh CORPUS SCRATCH > outputs/model.txt     (half a minute; CORPUS is read in place)
#   SCRATCH is the folder of trees.sh and build.sh: h/records and h/bind are used. The model's 16 MiB memory files hold the
#   programs; they stay in SCRATCH/m and are deleted after each check.
# The emulator is ../cdda-odd-yamazaki/model.sh's, with its EMU_POKE and one more setting: EMU_HITS=n stops after n breaks.
set -euo pipefail
C=${1:?usage: model.sh CORPUS SCRATCH}; S=$(readlink -f "${2:?usage: model.sh CORPUS SCRATCH}")
H=$(cd "$(dirname "$0")" && pwd); V=$(cd "$H/.." && pwd); M=$S/m; mkdir -p "$M/wire"; export PYTHONDONTWRITEBYTECODE=1
python3 -I "$V/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" \
  "$V/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$V/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$V/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" \
  "$V/cdda-f1-study-2026-12-11/emu.c" "$M/emu.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $M/emu.c" | sha256sum -c - >&2
python3 -I - "$M/emu.c" <<'PY'
import sys
p = sys.argv[1]; s = open(p).read()
def once(a, b):
    global s
    assert s.count(a) == 1; s = s.replace(a, b)
once('    size_t n=fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);\n', '''    size_t n=fread(ram+0x10000u,1,RAMB-0x10000u,f);fclose(f);
    if(getenv("EMU_POKE")){char *e=getenv("EMU_POKE");uint32_t a=(uint32_t)strtoul(e,&e,16)&0xffffffu;++e;
        unsigned o=(unsigned)strtoul(e,&e,16);++e;unsigned v=(unsigned)strtoul(e,&e,16);
        if((ram[a]|ram[a+1]<<8)!=(int)o){fprintf(stderr,"poke mismatch\\n");return 2;}
        ram[a]=(unsigned char)v;ram[a+1]=(unsigned char)(v>>8);}
''')
once('            if(++hits>=6)stop=1,why="six hits";\n',
     '            if(++hits>=(getenv("EMU_HITS")?(unsigned)atoi(getenv("EMU_HITS")):6u))stop=1,why="the hit limit";\n')
open(p, 'w').write(s)
PY
cc -O2 -w "$M/emu.c" -o "$M/emu"
export EMU_HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000 EMU_SEED=0
A=$(ls -d "$C"/games/714-*); B=$(ls -d "$C"/games/1108-*); D=$(ls -d "$C"/games/715-*)
show() { python3 -I - "$M/run.out" "$M/run.err" <<'PY'
import json, sys
d = json.load(open(sys.argv[1])); last = None; more = 0
span = lambda w: 'none' if int(w[0], 16) > int(w[1], 16) else '%s-%s' % tuple(w)
def flush():
    global more
    if more: print('    ... %d more breaks at %s' % (more, last)); more = 0
for h in d['hits']:
    if h['at'] == last: more += 1; continue
    flush(); last = h['at']
    print('  %s at step %d: R4 %s R5 %s PR %s SP %s, lowest SP %s; writes into the stage window: %s, into the reader\'s low area: %s' % (
        h['at'], h['steps'], h['r4'], h['r5'], h['pr'], h['sp'], h['minsp'], span(h['stage_writes']), span(h['reader_low_writes'])))
flush()
for line in open(sys.argv[2]):
    if not line.startswith('{'): continue
    e = json.loads(line)
    if 'lease_calls' in e: print('  the reader\'s memory: placeholder at %s, lease at %s' % tuple(e['lease_calls'][:2]))
    if 'alloc_log' in e:
        for x in e['alloc_log']:
            print('  %s %s from %s%s (step %d)' % (x['kind'], x['r4'], x['caller'], ' -> ' + x['r0'] if x['kind'] == 'allocate' else '', x['step']))
        print('  end: %s at %s after %d steps' % (e['end'], e['pc'], e['steps']))
PY
}
echo "== 714 Marionette Handler with the lease: start-up, then the main loop (the graphics set-up is skipped)"
EMU_HITS=30 EMU_JUMP=8c018846=8c018a70,8c0c53b8=8c0c53e0 EMU_SKIP=8c096412=0 EMU_LEASE=8c015c80,8c0983f6,8c0984a8,93ce40,47000 \
  EMU_ALLOCLOG=8c0983f6,8c0984a8 "$M/emu" "$A/IP.BIN" "$A/1ST_READ.BIN" 400000000 \
  8c015ca0,8c0154d6,8c018cb0,8c018ce0,8c098348,8c0154dc,8c015564 200000000 > "$M/run.out" 2> "$M/run.err"; show
echo; echo "== 1108 Seventh Cross Evolution with the lease: start-up, then on to its first wait"
EMU_HITS=30 EMU_SKIP=8c0ec126=0 EMU_LEASE=8c0100cc,8c0ee9d6,8c0eeaa4,801e40,47000 EMU_ALLOCLOG=8c0ee9d6,8c0eeaa4 \
  "$M/emu" "$B/IP.BIN" "$B/1ST_READ.BIN" 300000000 8c0100cc,8c0ee8f4,8c0100e6,8c0102a4,8c0101f0,8c01020e 150000000 \
  > "$M/run.out" 2> "$M/run.err"; show
printf '714\t%s\n1108\t%s\n715\t%s\n' "$A/1ST_READ.BIN" "$B/1ST_READ.BIN" "$D/1ST_READ.BIN" > "$M/three.tsv"
WIRE_OUT="$M/wire" "$S/h/records" 37ff < "$M/three.tsv" > /dev/null
live() { # title id folder steps break poke
  echo; echo "== $1"
  env EMU_DUMP="$M/ram" ${6:+EMU_POKE=$6} "$M/emu" "$3/IP.BIN" "$3/1ST_READ.BIN" "$4" "$5" 1 > /dev/null 2>&1 || true
  "$S/h/bind" "$3/1ST_READ.BIN" "$M/wire/$2" "$M/ram" | sed 's/^/  /' || true
  rm -f "${M:?}/ram"
}
live "714: the reader's live check after the start-up call (at 8C015CA0)" 714 "$A" 120000000 8c015ca0
live "1108: the same (at 8C0100E6), the program as it is" 1108 "$B" 120000000 8c0100e6
live "1108: the same with the halfword 8C124886 changed from A000 to 0000" 1108 "$B" 120000000 8c0100e6 8c124886:a000:0000
live "715 Marionette Handler 2, which plays: the same (at 8C04963E)" 715 "$D" 160000000 8c04963e
