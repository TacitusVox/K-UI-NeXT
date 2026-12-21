#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Four changes planted in SCI4's unpaced capture, one at a time, and built by
# the test recipe: each must stop the build at the layout gate
# (tools/check_retail_loader_layout.py). The source is restored after each.
# usage: gate_faults.sh <tree with the sketch applied and the toolchain on PATH>
tree=$1
cd "$tree" || exit 1
file=src/experimental/sci3/sci3.c
keep=$(mktemp)
cp "$file" "$keep"
failed=0
plant() { # name, what, old text, new text, the gate's expected words
    python3 - "$file" "$3" "$4" <<'PY'
import sys
path, old, new = sys.argv[1:]
text = open(path).read()
assert text.count(old) == 1, (text.count(old), old)
open(path, 'w').write(text.replace(old, new))
PY
    [ $? -eq 0 ] || { echo "NOT PLANTED $1"; failed=1; cp "$keep" "$file"; return; }
    log=$(mktemp)
    make -f Makefile.retail-physical-sci4-test > "$log" 2>&1; code=$?
    said=$(grep -h "Retail loader layout check failed" "$log" | tail -1)
    if [ $code -ne 0 ] && printf '%s' "$said" | grep -q "$5"; then verdict=refused; else verdict="NOT REFUSED"; failed=1; fi
    printf '%-12s %-22s %s\n             make exit %s: %s\n' "$verdict" "$1" "$2" "$code" "${said:-no layout refusal in the log}"
    cp "$keep" "$file"; rm -f "$log"
}
plant cached-alias "the check reads the block through the cached address" \
    '(const volatile alias_word *)(address | UINT32_C(0xa0000000));' \
    '(const volatile alias_word *)(address | UINT32_C(0x80000000));' "uncached alias"
plant through-pointer "the check reads the block through the caller's pointer" \
    '(const volatile alias_word *)(address | UINT32_C(0xa0000000));' \
    '(const volatile alias_word *)p;' "uncached alias"
plant helpers-not-forced "the flag wait and the CRC step are left to the compiler's choice" \
    '#define BETWEEN_CLOCKS __attribute__((always_inline))' \
    '#define BETWEEN_CLOCKS' "call between two clocks"
plant capture-not-kept "the capture is not kept as one function" \
    '__attribute__((noinline, noclone))
#endif
static int capture(' \
    '#endif
static int capture(' "exactly one function _capture"
cmp -s "$keep" "$file" || { echo "RESTORE FAILED"; failed=1; }
rm -f "$keep"
[ $failed -eq 0 ] && echo "4 of 4 planted changes refused by the layout gate" || echo "SOMETHING WAS NOT REFUSED"
exit $failed
