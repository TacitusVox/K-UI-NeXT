#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CD music group E round 1, step 0 and check 4 (docs/cdda-group-e-round-1-spec.md 0 and 5): today's production
# launch check over the 426, read in place, for each K-UI tree given, with the CD music reader S5 713ffc33dbcf's
# actual file (its published word and lease). The harness is S3's replay build (docs/evidence/
# cdda-s3-zero-tail-store/replay/build.sh): the launch-preparation speed-up's kspeed_route.c (two launches per
# program on one fresh card: first, then repeat) through the S3 spec's make_fixture.py, compiled with
# kspeed_route.sh's DEF (K-UI's games_retail.o switches, S2's marks and round 2b's restart rows) and the K-UI's
# other build switches: the scan index, K2's GMCACHE listing, S3's store, and this round's KUI_NATIVE_ENTRY_ROOT
# (Makefile.dc sets each on games_retail.o and the native objects; in a tree without the round's code the last
# changes nothing). Four processes per tree. Writes OUT/step0-NAME.jsonl and a log per tree.
# usage: B2_CORPUS=... KUI_MASK=0x... step0c.sh OUT NAME=TREE...
# step0c: step0b.sh with the K-UI exit rule bits set to KUI_MASK, the tree's real KUI_NATIVE_EXIT_RULE_KUI_BITS.
set -e
H=/home/user/K-UI-NeXT/docs/evidence/cdda-group-e-round-1; R=$(git -C "$H" rev-parse --show-toplevel); EV=$R/docs/evidence
O=$(readlink -f "$1"); shift
MODULE=${MODULE_OVERRIDE:?}
K=$EV/kui-launch-prep-speed
WP=$(mktemp -d); WN=w; W="$WP/$WN"; mkdir "$W"; trap 'rm -rf "${WP:?}/${WN:?}"; rmdir "${WP:?}"' EXIT
python3 -I "$EV/cdda-s3-zero-tail-store/replay/paths.py" "$R" > "$W/paths.tsv"
test "$(wc -l < "$W/paths.tsv")" = 426
split -n r/4 -d "$W/paths.tsv" "$W/part."
for arg in "$@"; do
  name=${arg%%=*}; tree=$(readlink -f "${arg#*=}"); B="$W/$name"; mkdir -p "$B"
  python3 -I "$EV/cdda-s3-zero-tail-store-spec/make_fixture.py" "$tree/tests/test_games_native_cache.c" "$B/test_games_native_cache.c"
  # S3's replay: every name asked enters the digest (the fixture keeps 20).
  sed 's/i<io.gmcache_stats \&\& i<16u/i<io.gmcache_stats \&\& i<sizeof(io.gmcache)\/sizeof(io.gmcache[0])/; /struct kui_sha256 names;/i\    if(io.gmcache_stats>sizeof(io.gmcache)/sizeof(io.gmcache[0])) abort();
    ' "$K/kspeed_route.c" > "$B/route.c"
  # K-UI's own exit rule set in place of the fixture's historical 0x3ff (KUI_NATIVE_EXIT_RULE_KUI_BITS).
  sed -i "s/test_kui_exit_rule_bits=0x3ffu;/test_kui_exit_rule_bits=${KUI_MASK:?}u;/" "$B/route.c"
  grep -q "test_kui_exit_rule_bits=${KUI_MASK}u;" "$B/route.c"
  EXTRA_DEF="-DKUI_NATIVE_SCAN_INDEX=1 -DKUI_NATIVE_GMCACHE_LIST=1 -DKUI_NATIVE_ZERO_TAIL_STORE=1 -DKUI_NATIVE_ENTRY_ROOT=1 ${FORM3_DEF}"
  source <(grep -E '^(SRC|DEF)=' "$K/kspeed_route.sh")
  ( cd "$tree" && cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update -Wl,--wrap=kui_native_scan_index_detach \
      $DEF -I include -I "$B" -I tests "$B/route.c" $SRC src/core/native_scan_index.c src/core/hash.c src/core/data.c -o "$B/route" )
  for k in 0 1 2 3; do
    ASAN_OPTIONS=detect_leaks=0 "$B/route" "$MODULE" < "$W/part.0$k" > "$B/out.$k" 2> "$B/err.$k" &
  done
  wait
  python3 -I -c "
import json,sys
rows=[json.loads(l) for k in range(4) for l in open(sys.argv[1]+'/out.%d'%k)]
order=[l.split('\t')[0] for l in open(sys.argv[2])]
assert sorted(r['id'] for r in rows)==sorted(order)
rows.sort(key=lambda r:order.index(r['id']))
open(sys.argv[3],'w').write(''.join(json.dumps(r,separators=(',',':'))+'\n' for r in rows))" "$B" "$W/paths.tsv" "$O/step0-$name.jsonl"
  { echo "tree $name: commit $(git -C "$tree" rev-parse HEAD 2>/dev/null || echo '?'), worktree changes $(git -C "$tree" status --porcelain --untracked-files=no 2>/dev/null | wc -l)"
    echo "module $(sha256sum < "$MODULE" | cut -c1-64)"
    echo "switches: $DEF"
    echo "K-UI exit rule bits: $KUI_MASK"
    echo "rows $(wc -l < "$O/step0-$name.jsonl")"; cat "$B"/err.* | sort | uniq -c | sort -rn | head -5; } > "$O/step0-$name.log"
  sed -i "s#$B2_CORPUS#<corpus>#g; s#$tree#<tree $name>#g" "$O/step0-$name.log"
done
