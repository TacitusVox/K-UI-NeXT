#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The room a stop page has in reader 8f3c7caca525, read from the link maps of
# the round's local build (bytes equal to the delivered module), and the page's
# line budget from the display code.
# usage: room.sh <build/cart-new> <repo>
B=${1:?}; R=${2:?}
hex() { printf '%d' "0x$1"; }
w=$B/native-worker.map
# The padding just before the BSS end starts where the last object ends.
lastend=$(grep -B2 '__vmu_native_worker_bss_end = ' $w | grep -oE '\*fill\* +0x[0-9a-f]+' | grep -oE '0x[0-9a-f]+')
bssend=$(grep -oE '0x[0-9a-f]+ +__vmu_native_worker_bss_end' $w | cut -d' ' -f1)
limit=$(grep -oE '0x[0-9a-f]+ +__vmu_native_worker_stack_bottom' $w | cut -d' ' -f1)
stack=$(grep -E '^\.stack ' $w | awk '{print $3}')
report=$(grep -E '^ \.text\.report ' $w | awk '{print $2, $3}')
echo "== worker (native-worker.map)"
printf 'last object ends %x, bss end (ALIGN 0x20) %x, stack limit %x, stack %d bytes\n' $lastend $bssend $limit $stack
printf 'free to the stack: %d bytes from the last object, %d from the aligned end\n' $(( limit - lastend )) $(( limit - bssend ))
echo "report() at ${report% *}, ${report#* } bytes; native-worker.bin $(stat -c %s $B/native-worker.bin) bytes"
grep -E 'reader_capture_region$|^ \.text\.reader_capture_region' -A1 $w | grep -oE '0x8c1[0-9a-f]+ +0x[0-9a-f]+' | head -1 |
  sed 's/^/reader_capture_region() present at /'
echo "== low resident (resident-sci.map)"
grep -E '__retail_resident_binary_end|__retail_resident_bss_begin|__retail_resident_bss_end' $B/resident-sci.map | awk '{print $1, $2}'
echo "image end to the BSS: $(( 0x8c007e00 - 0x8c007dfc )) bytes"
echo "== stage (stage.map)"
grep -E '_native_worker_blob_begin|_native_worker_reloc_begin|_native_worker_reloc_end|__retail_stage_binary_end =|__retail_stage_live_end =' $B/stage.map | awk '{print $1, $2}'
grep -c '__retail_stage_live_limit =' $B/stage.map | sed 's/^/definitions of __retail_stage_live_limit: /'
grep -oE 'ASSERT \(\(\. <= 0x[0-9a-f]+\), retail stage (binary too large|overlaps high stack)' $B/stage.map
echo "== stop page line budget (src/loader/retail_display.c)"
grep -nE 'define RETAIL_LINE_PITCH 22u|if\(row>444\) row=124|^    row=108;' $R/src/loader/retail_display.c
echo "content rows per page: 108, 130, ... 438 = $(( (438 - 108) / 22 + 1 )) lines before the wrap"
