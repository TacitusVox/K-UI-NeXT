#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Regenerates this folder's outputs from a tree that has sketch.patch applied.
#
#   usage: docs/evidence/sci4-off-spec/collect.sh <output folder> [faults]
#
# Run it from the top of that tree, with the SH toolchain on PATH and KOS's
# environ.sh sourced, as Makefile.dc needs them. The scripts are taken from
# the folder this file is in. With "faults" it also runs the deliberate
# faults (about ten minutes). Everything here is a host run: nothing in this
# folder ran on a Dreamcast.
set -u
here=$(cd "$(dirname "$0")" && pwd)
out=$1; mkdir -p "$out"
recipe=Makefile.retail-physical-sci4-test
status=0
note() { printf '%s\n' "$*"; }
# Whether the tree holds changes beyond its commit (the sketch did; a commit does not).
tree="HEAD $(git rev-parse --short=8 HEAD)$(git diff --quiet HEAD -- . ':!docs' || echo ' with local changes')"
sha() { sha256sum "$1" | cut -d' ' -f1; }

# 1. Four changes planted against the layout gate (leaves no good module).
"$here/gate_faults.sh" . > "$out/gate-faults.txt" 2>&1 || status=1

# 2. The three test modules, the ordinary module before and after them, and
#    the package audit of each test module right after its build.
{
    note "# The Virtual VMU Off module, built four ways from one tree ($tree)"
    make -f Makefile.dc retail-physical > "$out/.log" 2>&1 || { note "ordinary build failed"; status=1; }
    before=$(sha build/retail-physical/retail-physical.kui)
    note ""
    note "## make -f Makefile.dc retail-physical (the ordinary build, before the test builds)"
    note "module sha256 $before"
    for driver in control sci3 sci4; do
        case $driver in control) arguments="KUI_SCI3=0";; sci3) arguments="KUI_SCI4=0";; sci4) arguments="";; esac
        directory=build/retail-physical-$driver-test
        note ""
        note "## make -f $recipe $arguments"
        make -f $recipe $arguments > "$out/.log" 2>&1 || { note "BUILD FAILED"; status=1; }
        note "compiler and linker commands run: $(grep -c '^sh-elf-gcc' "$out/.log")"
        grep -h '^PASS retail linked instruction audit' "$out/.log"
        note "layout gate (tools/check_retail_loader_layout.py $directory):"
        grep -h '^{"entry"' "$out/.log"
        note "package: $(python3 tools/runtime_package.py verify $directory/retail-physical.kui | tr -d '\n ' )"
        note "module sha256 $(sha $directory/retail-physical.kui) ($(wc -c < $directory/retail-physical.kui) bytes)"
        note "resident-sci.bin sha256 $(sha $directory/resident-sci.bin) ($(wc -c < $directory/resident-sci.bin) bytes)"
        note "resident-sci.elf sha256 $(sha $directory/resident-sci.elf)"
        note "driver symbols: $(sh-elf-nm $directory/resident-sci.elf | awk '$3 ~ /^(__kui_sci3_resident|__kui_sci4_resident|__kui_sci4_credit_max_polls|__kui_native_vmu_sci_rx_paced_bus|_kui_loader_sd_stream_next|_capture|_ask|_kui_sci_sd_acquire)$/ {printf "%s ", $3}')"
        {
            note "## $directory"
            note "### python3 tools/check_retail_physical.py --allow-dirty $directory"
            python3 tools/check_retail_physical.py --allow-dirty $directory 2>&1 | tail -1
            note "### python3 docs/evidence/sci4-off-spec/physical_aside.py . $directory"
            python3 "$here/physical_aside.py" . $directory 2>&1 || status=1
            note ""
        } >> "$out/.audit"
    done
    make -f Makefile.dc retail-physical > "$out/.log" 2>&1 || { note "ordinary build failed"; status=1; }
    after=$(sha build/retail-physical/retail-physical.kui)
    note ""
    note "## make -f Makefile.dc retail-physical (the ordinary build, right after the three test builds)"
    note "module sha256 $after"
    note ""
    note "## Byte comparisons (cmp)"
    for pair in "build/retail-physical/retail-physical.kui build/retail-physical-control-test/retail-physical.kui" \
                "build/retail-physical/resident-sci.elf build/retail-physical-control-test/resident-sci.elf" \
                "build/retail-physical/stage.bin build/retail-physical-control-test/stage.bin"; do
        set -- $pair
        if cmp -s "$1" "$2"; then note "identical: $1 = $2"; else note "DIFFERENT: $1, $2"; status=1; fi
    done
    [ "$before" = "$after" ] && note "identical: the ordinary module before and after the test builds" || { note "DIFFERENT: the ordinary module before and after"; status=1; }
    for name in scif ide scia; do
        if cmp -s build/retail-physical-control-test/resident-$name.bin build/retail-physical-sci4-test/resident-$name.bin &&
           cmp -s build/retail-physical-control-test/resident-$name.bin build/retail-physical-sci3-test/resident-$name.bin; then
            note "identical in the three test modules: resident-$name.bin"
        else note "DIFFERENT between test modules: resident-$name.bin"; status=1; fi
    done
} > "$out/modules.txt" 2>&1
mv "$out/.audit" "$out/package-audit.txt"

# 3. Sizes, the capture's disassembly, K-UI's admission, the distributed module.
python3 docs/evidence/sci4-spec/sizes.py today=build/retail-physical-control-test sci3=build/retail-physical-sci3-test \
    sci4=build/retail-physical-sci4-test > "$out/sizes.txt" 2>&1 || status=1
python3 "$here/extents.py" sci3=build/retail-physical-sci3-test sci4=build/retail-physical-sci4-test \
    >> "$out/sizes.txt" 2>&1 || status=1
sh-elf-objdump -d --no-show-raw-insn --disassemble=_capture build/retail-physical-sci4-test/resident-sci.elf |
    sed -n '/<_capture>:/,$p' > "$out/capture.dis" 2>&1 || status=1
{
    for gui in 8132389774cc 90dc5a7618f5; do
        python3 "$here/admission.py" . $gui resources/distribution/apps/games/retail-physical.kui \
            build/retail-physical-control-test/retail-physical.kui build/retail-physical-sci4-test/retail-physical.kui \
            build/retail-physical-sci3-test/retail-physical.kui || status=1
    done
} > "$out/admission.txt" 2>&1
python3 "$here/compare_distributed.py" resources/distribution/apps/games/retail-physical.kui \
    build/retail-physical-control-test > "$out/distributed.txt" 2>&1 || status=1

# 4. What must not change with the sketch in the tree.
{
    note "# With the tree at $tree"
    note ""
    note "## python3 tools/stage_distribution.py --print-reader-inputs"
    python3 tools/stage_distribution.py --print-reader-inputs 2>&1 | tail -1
    note "(recorded: e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273)"
    note ""
    note "## The delivered test modules, rebuilt"
    check() { # label, recorded sha256, file
        got=$(sha "$3")
        if [ "$got" = "$2" ]; then note "identical to the record: $1 $got"; else note "DIFFERENT from the record: $1 $got (recorded $2)"; status=1; fi
    }
    make -f Makefile.vmu-native-vmu-lite-paced-sci4-test BUILD_ID=0f22e1181db5 > "$out/.log" 2>&1 || { note "BUILD FAILED"; status=1; }
    check "Virtual VMU On, SCI4 (Makefile.vmu-native-vmu-lite-paced-sci4-test BUILD_ID=0f22e1181db5)" \
        83784d5f29f27c66ce5485c70e14dc3ecc50fe63eb666e9aacdf0007789264d2 \
        build/native-vmu-lite-paced-sci4-test/sci4-1/retail-native-vmu-lite-paced.kui
    make -f Makefile.vmu-native-vmu-lite-paced-sci4-test KUI_SCI4=0 BUILD_ID=0f22e1181db5 > "$out/.log" 2>&1 || { note "BUILD FAILED"; status=1; }
    check "Virtual VMU On, SCI3 (the same recipe, KUI_SCI4=0)" \
        8a56c4f98e47971d58c3fb9259628f6e3482cf3dd2074ad12e2bbe33fba93dd7 \
        build/native-vmu-lite-paced-sci4-test/sci4-0/retail-native-vmu-lite-paced.kui
    make -f Makefile.native-standalone-sci3-test BUILD_ID=2b6b9115bd54 > "$out/.log" 2>&1 || { note "BUILD FAILED"; status=1; }
    check "stage 1, the stand-alone New reader on SCI3 (Makefile.native-standalone-sci3-test BUILD_ID=2b6b9115bd54)" \
        553b2b0bf64af7cf72cd0b73f7da66810dd25fb301426fe7ee6e2917658407cc \
        build/native-standalone-sci3-test/sci3-1/retail-native-standalone.kui
    note ""
    note "## python3 tests/test_retail_package.py"
    python3 tests/test_retail_package.py 2>&1 | tail -3
} > "$out/unchanged.txt" 2>&1

# 5. The host model.
tests/run_sci3.sh "$out/.host" > "$out/host.txt" 2>&1 || status=1
rm -rf "$out/.host" "$out/.log"
if [ "${2:-}" = faults ]; then
    tests/run_sci3_faults.sh "$out/.faults" 4 > "$out/faults.txt" 2>&1 || status=1
    rm -rf "$out/.faults"
fi
exit $status
