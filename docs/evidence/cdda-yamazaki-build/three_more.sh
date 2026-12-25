#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Check 1's three readers outside the two lists of ../cdda-run-fix and ../cdda-b1-build: round B1's reader, the
# everyday stand-alone reader and Deep Fighter's, rebuilt from HEAD by their own recipes and compared with the files kept.
# usage: three_more.sh BUILD_ROOT   (a new folder outside the tree; each build is removed once compared)
H=$(cd "$(dirname "$0")" && pwd); WT=$(git -C "$H" rev-parse --show-toplevel); O=${1:?usage: three_more.sh BUILD_ROOT}
E=$WT/docs/evidence; cd "$WT" || exit 1; mkdir -p "$O"; bad=0
source .deps/kos/environ.sh >/dev/null 2>&1 || true
export PATH=$WT/.deps/sh-elf/bin:$PATH PYTHONDONTWRITEBYTECODE=1
echo "commit $(git rev-parse HEAD) changes $(git status --porcelain --untracked-files=no | wc -l)"
same() { # LABEL BUILT KEPT
  if cmp -s "$2" "$3"; then echo "same      $1 $(sha256sum "$2" | cut -d' ' -f1)"
  else echo "DIFFERENT $1 $(sha256sum "$2" 2>/dev/null | cut -d' ' -f1) kept $(sha256sum "$3" | cut -d' ' -f1)"; bad=1; fi
}
bash "$E/cdda-b1-build/build.sh" b1 "$O/b1" > "$O/b1.log" 2>&1 < /dev/null
same "b1 9b45e89e94cc" "$O/b1/retail-toy-test-105.kui" "$E/cdda-b1-build/retail-native-cdda-b1-9b45e89e94cc.kui"
rm -rf "${O:?}/b1"
python3 tools/build_standalone_runs.py "$O/alone" --revision HEAD --jobs 3 > "$O/alone.log" 2>&1 < /dev/null
tail -n1 "$O/alone.log"
same "stand-alone 8ba142e721b5" "$O/alone/retail-native-standalone.kui" resources/distribution/apps/games/retail-native-standalone.kui
rm -rf "${O:?}/alone"
make -j3 -f Makefile.native-standalone-deep-fighter-test BUILD_ID=f6419bb24044 BUILD="$O/df" "$O/df/retail-native-standalone.kui" > "$O/df.log" 2>&1 < /dev/null
same "Deep Fighter f6419bb24044" "$O/df/retail-native-standalone.kui" "$E/cdda-deep-fighter-run-reader/retail-native-standalone-f6419bb24044.kui"
rm -rf "${O:?}/df"
exit $bad
