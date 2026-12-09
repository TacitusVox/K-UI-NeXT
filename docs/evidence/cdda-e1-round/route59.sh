#!/bin/bash
# Rule E1, production routing over the 59 (route59.c): the new reader's published word, then H2-A's
# (the control: today's text). The 28 must be READY with family 5, layout 3; the other 31 must give the
# control's result and text.
# usage: route59.sh REPO NEW_READER.kui CONTROL_READER.kui OUT_DIR   (B2_CORPUS set; the 59 from
#        docs/evidence/cdda-e1-spec-2026-12-09/discs-e1.json)
set -e
LIST=docs/evidence/cdda-e1-spec-2026-12-09/discs-e1.json
REPO=$1; NEW=$2; CONTROL=$3; OUT=$4; E=$(cd "$(dirname "$0")" && pwd); mkdir -p $OUT
cd $REPO
# The one change to the test's fixture: for an original program, the production builder with heap_v201.
sed 's|^    return fixture_build_layout(image,bytes,address,wire,wire_bytes,out,marks,rules,proof,layout_rule);$|    if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap(image,bytes,address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);}\n&|' \
  tests/test_games_native_cache.c > $OUT/test_games_native_cache.c
test "$(grep -c 'if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap' $OUT/test_games_native_cache.c)" = 1
# Makefile's NATIVE_CACHE_SOURCES (the launch check test's sources).
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c"
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update \
  -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 \
  -DKUI_NATIVE_HEAP_V201_ALLOWED=1 -I include -I $OUT -I tests \
  $E/route59.c $SRC src/core/hash.c src/core/data.c -o $OUT/route59
python3 -I -c "
import json,os,sys;sys.path.insert(0,'$REPO/docs/evidence/cdda-b2-study-2026-12-05');import corpus
c=corpus.load();ids=[r['id'] for r in json.load(open('$LIST'))]
print('\n'.join(c[i]['path'] for i in ids))" > $OUT/paths59.txt
test "$(wc -l < $OUT/paths59.txt)" = 59
for t in new control; do m=$NEW; [ $t = control ] && m=$CONTROL
  ASAN_OPTIONS=detect_leaks=0 xargs -d '\n' $OUT/route59 $m < $OUT/paths59.txt > $OUT/route-$t.jsonl; done
python3 -I - $LIST $OUT/route-new.jsonl $OUT/route-control.jsonl <<'PY'
import json,sys
ids=[r['id'] for r in json.load(open(sys.argv[1]))]
new=[json.loads(l) for l in open(sys.argv[2])]; ctl=[json.loads(l) for l in open(sys.argv[3])]
line="Native reader: allocator syMalloc 2.01"
ready=[i for i,r in zip(ids,new) if r['result']=='READY']
good=[i for i,r in zip(ids,new) if r['result']=='READY' and r.get('replay') and r['heap_family']==5 and r['heap_layout']==3]
same=[i for i,r,c in zip(ids,new,ctl) if r['result']!='READY' and r['result']==c['result'] and r.get('text')==c.get('text')]
print("new reader: READY %d (family 5 layout 3, replayed: %d); not READY %d, with the control's result and text %d"
      % (len(ready),len(good),len(ids)-len(ready),len(same)))
print("control reader: results", {k:sum(1 for c in ctl if c['result']==k) for k in sorted({c['result'] for c in ctl})})
print("new reader, not READY: results", {k:sum(1 for r in new if r['result']==k and r['result']!='READY') for k in sorted({r['result'] for r in new}) if k!='READY'})
print("2.01 log line: %d of the new reader's launches, 0 expected with the control: %d"
      % (sum(1 for r in new if line in r['log']),sum(1 for c in ctl if line in c['log'])))
json.dump([dict(id=i,new=r,control=c) for i,r,c in zip(ids,new,ctl)],open(sys.argv[2].replace('route-new.jsonl','route59.json'),'w'),indent=1)
for i,r,c in zip(ids,new,ctl):
    if r['result']!='READY' and (r['result']!=c['result'] or r.get('text')!=c.get('text')): print("DIFFERS", i, r['result'], c['result'])
PY
