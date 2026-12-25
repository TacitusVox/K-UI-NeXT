#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Rebuild one reader from a clean tree and compare it with the bytes kept. The recipes, the build labels and the
# expected bytes are those of the evidence folders of the tree itself.
# usage: one_reader.sh TREE OUT LIST NAME [LABEL SHA256 EVIDENCE_FILE]
#   LIST: runs (../cdda-run-fix/reader-builds-run-fix.txt), delivered (../cdda-b1-build/readers15.sh), own
#   (docs/evidence/NAME-folder's build.sh, NAME = FOLDER/RECIPE), standalone, deepfighter
set -u
T=$1 O=$2 K=$3 N=$4; E=$T/docs/evidence; F=retail-toy-test-105.kui
D=$O/$K-${N//\//-}; L=$D.log; rm -rf "${D:?}"
export REPO=$T PYTHONDONTWRITEBYTECODE=1
cd "$T" || exit 2
[ -z "$(git status --porcelain --untracked-files=no)" ] || { echo "tree has changes"; exit 2; }
t0=$SECONDS; lab=- kept=""
case $K in
runs) read -r _ lab want < <(awk -v n="$N" '$1==n' "$E/cdda-run-fix/reader-builds-run-fix.txt")
  bash "$E/cdda-run-fix/build.sh" "$N" "$D" "$lab" >"$L" 2>&1 </dev/null
  kept=$(ls "$E"/cdda-run-fix/retail-native-cdda*"-$lab.kui");;
delivered) want=$(awk -v n="$N" '$1==n{print $2}' "$E/cdda-run-fix/results/delivered-readers.txt")
  # The list's own script, told where it lives and to run one of its fifteen.
  mkdir -p "$D"; sed -e "s|^H=.*; WT=|H=$E/cdda-b1-build; WT=|" -e 's|^  local n=\$1 got want; shift$|  local n=$1 got want; shift; [ "$n" = "$ONLY" ] \|\| return 0|' \
    -e 's|^  rm -rf .*||' "$E/cdda-b1-build/readers15.sh" >"$D.sh"
  ONLY=$N bash "$D.sh" "$D" >"$L" 2>&1 </dev/null; D2=$D/$N
  lab=$(sed -n "s/.*[ ;]$N:\([0-9a-f]\{12\}\):.*/\1/p; s/^one $N bash .* \([0-9a-f]\{12\}\)\( .*\)\{0,1\}$/\1/p" "$E/cdda-b1-build/readers15.sh" | head -1);;
own) want=$6; lab=$5; kept=$E/$7
  bash "$E/${N%/*}/build.sh" "${N#*/}" "$D" >"$L" 2>&1 </dev/null;;
standalone) kept=$T/resources/distribution/apps/games/retail-native-standalone.kui; want=$(sha256sum "$kept"|cut -d' ' -f1); F=retail-native-standalone.kui; lab=8ba142e721b5
  export PATH=$T/.deps/sh-elf/bin:$PATH; set +u; source .deps/kos/environ.sh >/dev/null 2>&1; set -u
  python3 tools/build_standalone_runs.py "$D" --revision HEAD --jobs 3 >"$L" 2>&1 </dev/null;;
deepfighter) lab=f6419bb24044; kept=$E/cdda-deep-fighter-run-reader/retail-native-standalone-$lab.kui; want=$(sha256sum "$kept"|cut -d' ' -f1); F=retail-native-standalone.kui
  export PATH=$T/.deps/sh-elf/bin:$PATH; set +u; source .deps/kos/environ.sh >/dev/null 2>&1; set -u
  make -j3 -f Makefile.native-standalone-deep-fighter-test BUILD_ID=$lab BUILD="$D" "$D/$F" >"$L" 2>&1 </dev/null;;
esac
B=${D2:-$D}/$F; got=$(sha256sum "$B" 2>/dev/null | cut -d' ' -f1); r=DIFFERENT
if [ -n "$got" ] && [ "$got" = "$want" ]; then r="same     "; fi
k="no kept file"; if [ -n "$kept" ]; then if cmp -s "$B" "$kept"; then k="kept file same"; else k="kept file DIFFERENT"; r=DIFFERENT; fi; fi
in=no; [ -n "$lab" ] && grep -aq "$lab" "$B" 2>/dev/null && in=yes
echo "$r $K $N label $lab (in file: $in) $(stat -c%s "$B" 2>/dev/null) bytes sha256 $got want $want; $k; $((SECONDS-t0)) s"
[ "$r" = DIFFERENT ] && [ -f "$B" ] && cp "$B" "$D.differs.kui"
rm -rf "${D:?}" "$D.sh"
[ "$r" != DIFFERENT ]
