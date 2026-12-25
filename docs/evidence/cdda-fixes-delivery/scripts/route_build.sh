#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# K-UI's launch check as one host program per tree, built once and run in parts: the same sources, switches and changes
# as docs/evidence/cdda-cleopatra-build/routes.sh (route) and ../cdda-sg2-round-1/make_limit_route.py (route-limit, with
# the console's room for a whole program in BOOT_LIMIT). The route flag comes from the environment instead of a
# separate build: ROUTE=b1, pd202, early, exp or cart (what K-UI sets for the readers that a table row or a size names).
# usage: route_build.sh EVTREE TREE MAKELOG OUTDIR    (EVTREE: the tree whose evidence scripts are used)
set -e
EV=$(readlink -f "$1")/docs/evidence; TREE=$(readlink -f "$2"); ML=$(readlink -f "$3"); mkdir -p "$4"; O=$(readlink -f "$4")
W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
K=$EV/kui-launch-prep-speed; C=$EV/cdda-cl-batch2-failure
python3 -I "$EV/cdda-s3-zero-tail-store-spec/make_fixture.py" "$TREE/tests/test_games_native_cache.c" "$W/test_games_native_cache.c"
python3 -I "$C/make_real_route.py" "$K/kspeed_route.c" 0x37ff "$W/route.c"
python3 -I - "$W/route.c" "$TREE/src/apps/games_native_cache.inc" <<'P'
import sys
s = open(sys.argv[1]).read(); inc = open(sys.argv[2]).read(); old = '    vmu_route=getenv("VMU")'
assert s.count(old) == 1
add = ''.join(f'    native_cache_{v}_route=getenv("ROUTE") && !strcmp(getenv("ROUTE"),"{n}");\n'
              for n, v in (('b1', 'b1'), ('pd202', 'pd202'), ('early', 'early_rows'), ('exp', 'exp'), ('cart', 'cart')) if f'native_cache_{v}_route' in inc)
s = s.replace(old, add + old)
# The two small-lease readers (exp, cart) have their own lease size.
lease = 'if(caps!=1u || lease!=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES) return 3;'
assert s.count(lease) == 1
open(sys.argv[1], 'w').write(s.replace(lease, 'if(caps!=1u || (lease!=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES && !(getenv("ROUTE") && (!strcmp(getenv("ROUTE"),"exp") || !strcmp(getenv("ROUTE"),"cart"))))) return 3;'))
print(add)
s = open(sys.argv[1]).read()
# What the seeded record says, in the pages' own words, with the record's own digest.
seed = r'            digest(wire,1024u,d);hex(d,32,h);printf(",\"record\":\"%s\",\"named\":%u",h,(unsigned)get32(wire+24u));'
assert s.count(seed) == 1
open(sys.argv[1], 'w').write(s.replace(seed, seed + r'''
            struct kui_vmu_native_resolution v;uint8_t q[32];char qh[65]="none";
            if(kui_vmu_native_resolution_cache_record_digest(wire,1024u,q))hex(q,32,qh);
            if(kui_vmu_native_resolution_cache_inspect_config(wire,1024u,&v))
                printf(",\"digest\":\"%.16s\",\"fields\":\"driver %u submit %08X heap %u slot %08X pool %08X+%08X call %08X exits %u (%u)"
                    " tx %08X rx %08X\"",qh,v.driver.family,v.driver.submit,v.heap.family,v.heap.initializer_slot,v.call.entry_begin,
                    v.call.entry_bytes,v.call.call,v.exits.family,v.exits.count,v.layout.tx_base,v.layout.rx_base);'''))
P
python3 -I "$EV/cdda-sg2-round-1/make_limit_route.py" "$W/route.c" "$W/limit.c"
flags() { grep -E " $1( |$)" "$ML" | head -1 | tr ' ' '\n' | grep -E '^-D' | grep -v -e KUI_BUILD_ID -e CDDA_MANIFEST | tr '\n' ' '; }
source <(grep -E '^SRC=' "$K/kspeed_route.sh")
SRC="$SRC src/core/native_scan_index.c src/core/vmu_native_discovery_pd202.c src/core/hash.c src/core/data.c"
cd "$TREE"; objs=
for f in $SRC; do
  o="$W/$(basename "$f" .c).o"; F=$(flags "$f"); test -n "$F" || { echo "no flags for $f"; exit 5; }
  cc -std=c11 -O1 -g -w -fno-pie -c $F -I include "$f" -o "$o"; objs="$objs $o"
done
RF=$(flags src/apps/games_retail.c | tr " " "\n" | grep -v KUI_SMASH_LAUNCH_TIMING | tr "\n" " ")
B="cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update -Wl,--wrap=kui_native_scan_index_detach $RF -I include -I $W -I tests"
$B "$W/route.c" $objs -o "$O/route"
$B -DKUI_NATIVE_CACHE_BOOT_ALLOC=route_limit_alloc "$W/limit.c" $objs -o "$O/route-limit"
