#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# B1 RAM-map round, step 0 (docs/cdda-b1-lease-home-study.md 6.1), as run. Host only; reads no game data.
# usage: TREE=<clean worktree of this branch, .deps linked> CTRL=<new folder> bash run.sh
# The CONTROL file: tools/build_startup_fixes.py at 116aa23527c4 (the tool the low-keep delivery used,
# docs/freestyle-low-keep-spec.md), from a worktree at that commit with the KOS environment sourced.
set -e
: "${TREE:?}" "${CTRL:?}"
H=$(cd "$(dirname "$0")" && pwd); O=$H/outputs; mkdir -p "$O"
FS=$TREE/docs/evidence/freestyle-low-keep-2026-12-09
MAP=$TREE/docs/evidence/cdda-speed-devils-ram-map/retail-native-standalone-51494846b661.kui
# 1. Identities.
if [ ! -d "$CTRL/out" ]; then
  git -C "$TREE" worktree add -q --detach "$CTRL/wt" 116aa23527c4; ln -sfn "$TREE/.deps" "$CTRL/wt/.deps"
  (cd "$CTRL/wt" && source .deps/kos/environ.sh && python3 tools/build_startup_fixes.py "$CTRL/out" --revision 116aa23527c4 --jobs 8)
fi
R=$CTRL/out/release
{
  echo "# The CONTROL rebuild: tools/build_startup_fixes.py at 116aa23527c4, against the low-keep package's inventory"
  python3 -I -c "
import hashlib,json,sys,os
inv=json.load(open(sys.argv[1]));rel=sys.argv[2];bad=0
for e in inv['changed']:
    n=os.path.basename(e['path'])
    if n=='retail-native-cdda.kui': continue
    h=hashlib.sha256(open(os.path.join(rel,n),'rb').read()).hexdigest()
    ok=h==e['sha256'];bad+=not ok
    print('%-30s %s %s' % (n,h,'= delivered' if ok else 'DIFFERS from delivered '+e['sha256']))
print('ALL SIX EQUAL TO THE DELIVERED FILES' if not bad else 'MISMATCH');sys.exit(bad)" "$FS/package-INVENTORY.json" "$R"
  echo
  echo "# Files of this round"
  for f in "$MAP" "$R/retail-native-standalone.kui" "$R/retail-native-dual.kui"; do
    python3 -I -c "
import hashlib,json,subprocess,sys
b=open(sys.argv[1],'rb').read();v=json.loads(subprocess.check_output([sys.executable,sys.argv[2],'verify',sys.argv[1]]))
print('%s bytes %d sha256 %s build %s payload %d CRC32 %s RAM-map-line %s' % (sys.argv[3],len(b),hashlib.sha256(b).hexdigest(),
  v['build'],v['payload_bytes'],v['crc32'].upper(),b'RAM MAP TEST - FREE PAGES MARKED' in b))" "$f" "$TREE/tools/runtime_package.py" "$(basename "$f")"
  done
  echo
  echo "# Later deliveries that changed either file (package inventories under docs/evidence), by date"
  for f in $(grep -rl "retail-native-dual.kui\|retail-native-standalone.kui" "$TREE/docs/evidence" --include=*.json); do python3 -I -c "
import json,sys
try: d=json.load(open(sys.argv[1]))
except Exception: sys.exit()
if not isinstance(d,dict) or not isinstance(d.get('changed'),list): sys.exit()
for e in d['changed']:
    p=str(e.get('path','')) if isinstance(e,dict) else ''
    if p.endswith(('retail-native-dual.kui','retail-native-standalone.kui')): print(d.get('prepared'),p,(e.get('runtime') or {}).get('build'))" "$f"; done | sort | tail -4
  echo
  echo "# The installed K-UI (docs/gui-lines.json)"
  (cd "$TREE" && python3 tools/check_gui_lines.py --installed | python3 -I -c "import json,sys;d=json.load(sys.stdin);print('installed',d['build'],'source',d['source'])")
} > "$O/identities.txt"
# 2. Admission with the installed K-UI's own functions (the fixed harness copy).
(cd "$TREE" && python3 "$H/admission.py" "$MAP" "$R/retail-native-standalone.kui" --combined "$R/retail-native-dual.kui" --gui 3b9385f0698b) > "$O/admission.txt"
# 3. Track map: combined slots from step 2, the map build's slots from step 2.
CS=$(sed -n 's/^combined .* map_slots=\([0-9]*\) .*/\1/p' "$O/admission.txt"); MS=$(sed -n 's/^map build .* map_slots=\([0-9]*\) .*/\1/p' "$O/admission.txt")
python3 -I "$H/map_slots.py" "$CS" "$MS" > "$O/map-slots.tsv"
# 4. The route reading.
python3 -I "$H/route.py" > "$O/route.tsv"
# 5. The K-UI line.
(cd "$TREE" && for r in 3b9385f0698b 618a538c14e8 6a3aecb173cf; do python3 tools/check_gui_lines.py --installed-has $r; done) > "$O/gui-lines.txt"
cat "$O"/identities.txt "$O"/admission.txt "$O"/gui-lines.txt; tail -1 "$O/map-slots.tsv"; tail -1 "$O/route.tsv"
