#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sample disc's own start-up and seven of its scenes in the repository's start-up model, as
# ../cdda-unknown-sound-driver-study/startup_model.sh does it for the full game (its head explains the emulator), with the
# sample's addresses. Every file load is also held against the reader's own rule for a read's destination, which
# the first build's model did not have. The runs go four at a time. Addresses, sizes and counts only.
# usage: startup_model.sh CORPUS SCRATCH > startup_model.txt
set -euo pipefail
C=$1; O=$2; W=$(cd "$(dirname "$0")" && pwd); E=$(cd "$W/.." && pwd); H=$E/cdda-unknown-sound-driver-study; T=$(cd "$W/../../.." && pwd); mkdir -p "$O"
python3 -I "$E/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$E/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$E/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$E/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$E/cdda-f1-study-2026-12-11/emu.c" "$O/emu.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $O/emu.c" | sha256sum -c - >&2
patch -s -d "$O" -p0 < "$H/emu_additions.patch"; cc -O2 -w "$O/emu.c" -o "$O/emu"
G=$C/games/525-6107937-GUILTY-GEAR-X-SAMPLE
python3 -I - "$G/startup-info.json" > "$O/files.txt" <<'P'
import json,sys
inv=json.load(open(sys.argv[1]))["inventory"]; inv=inv.get("files",inv) if isinstance(inv,dict) else inv
for f in inv:
    if "/" not in f["path"].strip("/"): print(f["path"].strip("/"),f["bytes"])
P
B2_CORPUS=$C REPO_TREE=$T python3 -I -B "$W/ggs_edits.py" list > "$O/edits.txt"
SKIP=8c0ccc20=1,8c080490=0,8c080d20=0,8c0806a0=0,8c081210=0,8c0d07c0=0,8c0c1c00=0,8c0b06d4=0,8c0b06a4=0,8c0b06bc=0,8c07ad00=10000
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000,ffa00040=00008201,a05f688c=00000000
run() { # title steps range [ENV...]
  local title=$1 steps=$2 range=$3; shift 3; echo; echo "== $title"
  env EMU_HW=$HW EMU_SKIP=$SKIP EMU_JUMP=8c079c50=8c0c3c40 EMU_VB=8c0c3c40,8c13a500 EMU_RANGE=$range EMU_FS=8c0b05be,8c0afe06,$F EMU_FSFLAG=4c \
    EMU_TP=8c07ff30,8c024bcc,8c06cdf4,8c0806a0,8c0b06a4 "$@" "$X" "$G/IP.BIN" "$G/1ST_READ.BIN" 900000000 8c01014c,8c000002 $steps \
    > "$O/run.out" 2> "$O/run.err" || true
  python3 -I - "$O/run.out" "$O/run.err" "${LEASE:-0cf78000}" <<'P'
import json,re,sys
d=json.loads(open(sys.argv[1],errors="replace").read()); e=open(sys.argv[2],errors="replace").read().splitlines()
h=d["hits"][0] if d["hits"] else None
if h: print("borrowed hardware-init call %s after %s steps, stack %s"%(h["at"],format(h["steps"],","),h["sp"]))
LEASE=int(sys.argv[3],16); name=None; calls={"8c07ff30":"sound store","8c024bcc":"heap start","8c06cdf4":"tune loader","8c0806a0":"sound pack upload","8c0b06a4":"CD play"}
out=[]
for l in e:
    if l.startswith('{"fs_open"'):
        try: name=json.loads(l)
        except ValueError: out.append("a file whose name is not text (its table comes from a file that is not on hand)"); name=None
    elif l.startswith('{"fs_read"') and name:
        r=json.loads(l); b=int(r["buffer"],16)&0x1fffffff; e_=b+r["fs_read"]*2048; ok=b>=LEASE+0x47000 or e_<=LEASE-32
        out.append("load %s, %d sectors, to %08X-%08X%s"%(name["fs_open"],r["fs_read"],b,e_,"" if ok else ": THE READER REFUSES THIS READ")); name=None
    elif l.startswith("tp "):
        w=l.split(); out.append("%s %s(%s, %s, %s) from %s"%(calls.get(w[1],w[1]),w[1],w[3],w[5],w[7],w[9]))
last=None; n=0
for l in out+[None]:
    if l==last: n+=1; continue
    if last: print("  "+last+(" x%d"%n if n>1 else ""))
    last=l; n=1
at=[int(l.split()[6],16) for l in e if l.startswith("vb ")]
if at: print("  the list of what to draw: %d frames, at most %s bytes in one (it has room for 262,080)"%(len(at),format(max(at)-(min(at)&~0xfff),",")))
for l in e:
    if l.startswith("range "): print("  "+re.sub(r"range (\w+): 0, .*",r"range \1: none",l))
print("  ended: %s, %s steps, unknown instructions %s"%(d["end"],format(d["steps"],","),d["unknown"]))
P
}
echo "Guilty Gear X, sample disc, 1ST_READ.BIN $(sha256sum "$G/1ST_READ.BIN" | cut -c1-64)"
echo "edits: $(wc -l < "$O/edits.txt") halfwords from ggs_edits.py; watched 0CF78000-0CFBF000 (the reader's new home) unless a title says more"
A=0cf78000,0cfbf000
one() { ( O=$O/r$1; mkdir -p "$O"; shift; run "$@" > "$O/text" ) & }
O0=$O; ED=$O/edits.txt; F=$O/files.txt; X=$O/emu
one 1 "the program as it is; watched 0CF78000-0D000000" 60000000 0cf78000,0d000000
one 2 "with the edits" 60000000 $A EMU_EDITS=$ED EMU_RAMAT=8c0101f4,0,$O0/ram.bin
one 3 "only to save the memory" 3000000 $A EMU_EDITS=$ED EMU_RAMAT=8c010150,0,$O0/ram_install.bin
one 4 "with the edits; watched 0CFBF000-0D000000, the picture buffer's new home and above" 60000000 0cfbf000,0d000000 EMU_EDITS=$ED
wait; n=5
for s in "5 title" "b character select" "c stage select" "d versus" "e profile" "10 winner" "11 opening"; do set -- $s; k=$1; shift
  one $n "with the edits, scene state $k ($*)" 100000000 $A EMU_EDITS=$ED EMU_SET=8c06b7d8,8c09d088,$k; n=$((n+1)); if [ $n = 9 ]; then wait; fi; done
wait
for n in 1 2 4 5 6 7 8 9 10 11; do cat "$O/r$n/text"; done
