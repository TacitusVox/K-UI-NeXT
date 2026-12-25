#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Guilty Gear X's own start-up and seven of its scenes in the repository's start-up model, with the program as it is and with
# this study's edits. Addresses, sizes and counts only.
# usage: startup_model.sh CORPUS SCRATCH > startup_model.txt     (about two minutes; the disc's folder is read in place)
# The emulator is the one ../cdda-odd-yamazaki/model.sh builds (before its EMU_POKE), with emu_additions.patch on top:
# EMU_EDITS (the halfwords of ggx_edits.py, put into the loaded copy before the first step, as the reader's stage does),
# EMU_RANGE (every CPU access to one address range), EMU_TP (prints each arrival at an address), EMU_SET (sets one word
# of memory at the first arrival at an address: here the number of the scene to run), EMU_RAMAT (saves the memory at an
# address for ggx_record.sh: ram_install.bin right after the borrowed call, ram.bin after the controller start), EMU_VB
# (the picture library's write pointers at each frame's end) and larger tables. Disc reads come back with zero-filled
# buffers: the files are not on hand. The model has no picture interrupt, so the function that waits for it at each
# frame's end (8C089FF0) is replaced by the one it calls to empty the list of what to draw (8C0D9400).
set -euo pipefail
C=$1; O=$2; H=$(cd "$(dirname "$0")" && pwd); E=$(cd "$H/.." && pwd); T=$(cd "$H/../../.." && pwd); mkdir -p "$O"
python3 -I "$E/cdda-early-sdk-pd107-round-3-step0/make_emu_r3s.py" "$E/cdda-early-sdk-pd107-round-3-spec/make_emu_r3.py" \
  "$E/cdda-early-sdk-pd107-penpen-memory-2026-12-13/make_emu_pd107.py" \
  "$E/cdda-early-sdk-cart-sound-buffer-2026-12-13/make_emu_sound.py" "$E/cdda-f1-study-2026-12-11/emu.c" "$O/emu.c"
echo "8d18426024ec7d60a2fe383b222a93d3bc4d86a1c5153febd2c7c433e6f3bb63  $O/emu.c" | sha256sum -c - >&2
patch -s -d "$O" -p0 < "$H/emu_additions.patch"; cc -O2 -w "$O/emu.c" -o "$O/emu"
G=$C/games/524-T-2402M-GUILTY-GEAR-X
python3 -I - "$G/startup-info.json" > "$O/files.txt" <<'P'
import json,sys
inv=json.load(open(sys.argv[1]))["inventory"]; inv=inv.get("files",inv) if isinstance(inv,dict) else inv
for f in inv:
    if "/" not in f["path"].strip("/"): print(f["path"].strip("/"),f["bytes"])
P
B2_CORPUS=$C REPO_TREE=$T python3 -I -B "$H/ggx_edits.py" list > "$O/edits.txt"
SKIP=8c0e1d20=1,8c090830=0,8c0910c0=0,8c090a40=0,8c0915b0=0,8c0e58c0=0,8c0d73c0=0,8c0c5434=0,8c0c5404=0,8c0c541c=0,8c08b0a0=10000
HW=a05f8000=17fd11db,a05f8004=00000011,a05f689c=0000000b,a0710000=00000000,a0710004=00000000,ffa00040=00008201,a05f688c=00000000
run() { # title steps range [ENV...]
  local title=$1 steps=$2 range=$3; shift 3; echo; echo "== $title"
  env EMU_HW=$HW EMU_SKIP=$SKIP EMU_JUMP=8c089ff0=8c0d9400 EMU_VB=8c0d9400,8c1494b4 EMU_RANGE=$range EMU_FS=8c0c531e,8c0c4b66,$O/files.txt EMU_FSFLAG=4c \
    EMU_TP=8c0902d0,8c025f10,8c073c48,8c090a40,8c0c5404 "$@" "$O/emu" "$G/IP.BIN" "$G/1ST_READ.BIN" 900000000 8c01014c,8c000002 $steps \
    > "$O/run.out" 2> "$O/run.err" || true
  python3 -I - "$O/run.out" "$O/run.err" <<'P'
import json,re,sys
d=json.loads(open(sys.argv[1],errors="replace").read()); e=open(sys.argv[2],errors="replace").read().splitlines()
h=d["hits"][0] if d["hits"] else None
if h: print("borrowed hardware-init call %s after %s steps, stack %s"%(h["at"],format(h["steps"],","),h["sp"]))
name=None; calls={"8c0902d0":"sound store","8c025f10":"heap start","8c073c48":"tune loader","8c090a40":"sound pack upload","8c0c5404":"CD play"}
out=[]
for l in e:
    if l.startswith('{"fs_open"'):
        try: name=json.loads(l)
        except ValueError: out.append("a file whose name is not text (its table comes from a file that is not on hand)"); name=None
    elif l.startswith('{"fs_read"') and name:
        r=json.loads(l); b=int(r["buffer"],16); out.append("load %s, %d sectors, to %08X-%08X"%(name["fs_open"],r["fs_read"],b,b+r["fs_read"]*2048)); name=None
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
echo "Guilty Gear X (J), 1ST_READ.BIN $(sha256sum "$G/1ST_READ.BIN" | cut -c1-64)"
echo "edits: $(wc -l < "$O/edits.txt") halfwords from ggx_edits.py"
run "the program as it is; watched 0CF72000-0D000000" 60000000 0cf72000,0d000000
run "with the edits; watched 0CF72000-0CFB9000, the reader's new home" 60000000 0cf72000,0cfb9000 EMU_EDITS=$O/edits.txt EMU_RAMAT=8c0101f4,0,$O/ram.bin
run "only to save the memory" 3000000 0cf72000,0cfb9000 EMU_EDITS=$O/edits.txt EMU_RAMAT=8c010150,0,$O/ram_install.bin > /dev/null
for s in "5 title" "b character select" "c stage select" "d versus" "e profile" "10 winner" "11 opening"; do set -- $s; n=$1; shift
  run "with the edits, scene state $n ($*); watched the reader's new home" 120000000 0cf72000,0cfb9000 EMU_EDITS=$O/edits.txt EMU_SET=8c0724a4,8c0b1cf8,$n; done
