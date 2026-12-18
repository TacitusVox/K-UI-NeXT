#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
S=$(realpath "$1")
mode=${2:-compact}
case "$mode" in
    compact|strict) slots=34; compact=1; extra="-DKUI_TOY_CART_LEASE=1 -DKUI_TOY_EXP_LEASE=1" ;;
    full) slots=62; compact=0; extra="" ;;
    *) exit 2 ;;
esac
ulimit -c 0
echo "Host fixture $mode ($slots slots)"
export PATH="$S/.deps/sh-elf/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
W=$(mktemp -d)
trap 'rm -rf -- "$W"' EXIT
cd "$S"
# The full-size fixture finds the stream after 62 slots. Use 34 here.
sed "s/arena + 62u \*/arena + $slots */g" tests/test_toy_wire_integration.c > "$W/test_toy_wire_integration.c"
sed "s@tests/test_toy_wire_integration.c@$W/test_toy_wire_integration.c@g" Makefile.vmu-native-toy-suite > "$W/host.mk"
# This newer host switch needs the same offset getter as test_toy_wire_stream.c.
grep -qxF "#define KUI_NATIVE_SDK_SCI_LATE_OFFSET 0u" include/kui/native_sdk_sci_late.h
echo "uint32_t kui_wire_test_late_offset(void) { return 0u; }" >> "$W/test_toy_wire_integration.c"
# Log the original restart criterion even in the retry-aware run.
python3 -B - "$W" "$mode" <<'PYTHON'
from pathlib import Path
import sys
assert __debug__
text=Path('tests/test_toy_cdda_card.inc').read_text()
base='const uint32_t streams = mail->wire.starts, polled = mail->seek_blocks + mail->seek_waits;'
check='CHECK(cap.bytes > bytes && cap.begun == 2u && stream_on() && mail->wire.starts == streams + 1u && !mail->yields);'
assert text.count(base)==1 and text.count(check)==1
text=text.replace(base,base+'\n    const uint32_t initial_rereads=mail->rereads;')
probe=r"""
    const uint32_t retries=mail->rereads-initial_rereads;
    printf("  PLAY after window, stall mean %u dense %u, bytes +%lu, stream starts +%u, rereads +%u, refused %u, silent %u, skipped %u, original start count %s\n",
       mean,dense,cap.bytes-bytes,mail->wire.starts-streams,retries,mail->refused,l->silent,l->skipped,
       mail->wire.starts==streams+1u?"PASS":"FAIL");
    fflush(stdout);
"""
if sys.argv[2]=='compact':
    check=check.replace('streams + 1u','streams + 1u + retries')
    check+="""
    CHECK(retries==(dense?2u:0u) && !mail->declined && !mail->refused && !l->silent && !l->skipped);
    CHECK(cap.bytes-bytes>=81920u);
    cd_counts();"""
start=text.index('CHECK(cap.bytes > bytes && cap.begun == 2u && stream_on()')
end=text.index('\n',start)
(Path(sys.argv[1])/'test_toy_cdda_card.inc').write_text(text[:start]+probe+'    '+check+text[end:])
PYTHON
make --no-print-directory -s -f "$W/host.mk" \
  $(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt) \
  TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 \
  TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 \
  TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 \
  TOY_CDDA_WAIT_ALL=1 TOY_GAME_STACK=1 TOY_TMU2_RESET=1 \
  TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 \
  TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1 \
  TOY_ZERO_TAIL_CACHED=1 TOY_ROUTE_BIND_CACHED=1 TOY_EARLY_P2_FORM3=1 TOY_DIRECT_TAIL=1 \
  TOY_CART_LEASE=$compact TOY_EXP_LEASE=$compact BUILD_ID=1ad3ccc4bb61 BUILD="$W" \
  HOST_CC="cc $extra -DKUI_TOY_CDDA_PAGE=1 -DKUI_TOY_CDDA_SLIM=1 -DKUI_TOY_CDDA_SHARE=1 -DKUI_NATIVE_BACKGROUND_MAP160=1" \
  toy-cdda-drive-host-test toy-cdda-window-host-test toy-cdda-card-host-test
