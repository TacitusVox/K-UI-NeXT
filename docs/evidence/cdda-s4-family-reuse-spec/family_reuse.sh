#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# S4 spec step 0 (docs/cdda-s4-family-reuse-spec.md 7): builds family_reuse.c against the prototype tree (PROTO,
# the base with proto.patch) and the base tree (BASE) in a scratch folder (OUT), and runs it on the corpus through
# feed_all.py (python3 -I). Host only. usage: CORPUS=... PROTO=... BASE=... OUT=... [MUTATE=n] family_reuse.sh [id ...]
set -euo pipefail
H=$(cd "$(dirname "$0")" && pwd)
C=${CORPUS:?} P=$(readlink -f "${PROTO:?}") B=$(readlink -f "${BASE:?}") O=$(readlink -f "${OUT:?}")
mkdir -p "$O"; cd "$O"
EARLY="-DKUI_NATIVE_SCI_EARLY_LOOP=1 -DKUI_NATIVE_SCI_EARLY_UNROLLED=1"
CF="-std=c11 -O2 -w"
cc $CF -I"$P/include" -DKUI_NATIVE_SDK_SCI_FAMILY_REUSE=1 $EARLY -Dkui_native_sdk_sci_route_admit=proto_admit \
   -c "$P/src/core/native_sdk_sci_route.c" -o route_proto.o
cc $CF -I"$B/include" $EARLY -Dkui_native_sdk_sci_route_discover=base_discover -Dkui_native_sdk_sci_route_admit=base_admit \
   -c "$B/src/core/native_sdk_sci_route.c" -o route_base.o
cc $CF -I"$B/include" -Dkui_native_sdk_sci_family_find=finder_reader -c "$B/src/core/native_sdk_sci_family.c" -o fam_reader.o
cc $CF -I"$B/include" $EARLY -Dkui_native_sdk_sci_family_find=finder_flagged -c "$B/src/core/native_sdk_sci_family.c" -o fam_flagged.o
cc $CF -I"$B/include" -c "$B/src/core/hash.c" -o hash.o
cc $CF -I"$P/include" -DKUI_NATIVE_SDK_SCI_FAMILY_REUSE=1 "$H/family_reuse.c" route_proto.o route_base.o fam_reader.o \
   fam_flagged.o hash.o -Wl,--unresolved-symbols=ignore-all -o family_reuse
echo "built: proto $(sha256sum < "$P/src/core/native_sdk_sci_route.c" | cut -c1-16) base $(sha256sum < "$B/src/core/native_sdk_sci_route.c" | cut -c1-16) finder $(sha256sum < "$B/src/core/native_sdk_sci_family.c" | cut -c1-16) inc $(sha256sum < "$B/src/core/native_sdk_sci_family.inc" | cut -c1-16)"
python3 -I "$H/feed_all.py" "$C" "$@" | ./family_reuse
