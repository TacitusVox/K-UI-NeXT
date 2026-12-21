#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Regenerates this folder's outputs from a tree that has sketch.patch applied
# and committed (the tool takes the driver, the recipe and the gate from a
# commit, and names the module after it).
#
#   usage: docs/evidence/sci4-off-delivered-spec/collect.sh <output folder> [faults]
#
# Run it from the top of that tree, with the SH toolchain on PATH and KOS's
# environ.sh sourced, as Makefile.dc needs them. The scripts are taken from
# the folder this file is in. With "faults" it also plants the nine faults
# against the tool (about a minute and a half). Everything here is a host
# run: nothing in this folder ran on a Dreamcast.
set -u
here=$(cd "$(dirname "$0")" && pwd)
out=$1; mkdir -p "$out"
work="$out/.work"; rm -rf "$work"; mkdir -p "$work"
recipe=Makefile.retail-physical-sci4-test
status=0
note() { printf '%s\n' "$*"; }
sha() { sha256sum "$1" | cut -d' ' -f1; }
tree="HEAD $(git rev-parse --short=12 HEAD)$(git diff --quiet HEAD -- . ':!docs' || echo ' with local changes')"

# 1. The tool, twice, and the account's own test on the first output.
{
    note "# tools/build_sci4_physical.py, run twice from one tree ($tree)"
    note ""
    for run in a b; do
        python3 tools/build_sci4_physical.py "$work/$run" > "$work/$run.log" 2>&1
        code=$?
        note "run $run: exit $code"
        [ $code -eq 0 ] || { status=1; tail -5 "$work/$run.log"; }
    done
    note ""
    python3 "$here/summary.py" "$work/a" "$work/b" || status=1
} > "$out/tool.txt" 2>&1
cp "$work/a/account.txt" "$out/account.txt" || status=1
cp "$work/a/qualification.json" "$out/qualification.json" || status=1
{
    note "# python3 tests/test_sci4_physical_account.py <the first output> ($tree)"
    python3 tests/test_sci4_physical_account.py "$work/a" 2>&1 || status=1
} > "$out/account-test.txt"

# 2. What must not change: the digest, the driver, the three modules the
#    console ran on 20 December (built here with the changed recipe), and
#    the seven distributed SD readers.
{
    note "# With the tree at $tree"
    note ""
    note "## python3 tools/stage_distribution.py --print-reader-inputs"
    python3 tools/stage_distribution.py --print-reader-inputs 2>&1 | tail -1
    note "(recorded: e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273)"
    note ""
    note "## git diff --stat ed076f3b HEAD -- src/experimental/sci3/sci3.c"
    if git diff --quiet ed076f3b HEAD -- src/experimental/sci3/sci3.c; then
        note "no difference: the driver is the file the console ran on 20 December"
    else note "DIFFERENT"; status=1; fi
    note ""
    note "## The three test modules of 20 December, rebuilt by the changed recipe without KUI_SCI_BUILD_ID"
    check() { # label, recorded sha256, file
        got=$(sha "$3")
        if [ "$got" = "$2" ]; then note "identical to the record: $1 $got"; else note "DIFFERENT from the record: $1 $got (recorded $2)"; status=1; fi
    }
    for driver in control sci3 sci4; do
        case $driver in
            control) arguments="KUI_SCI3=0"; recorded=cf4cdcea2ab9d16bc23c974919669d57c25ced88af6ba79e5fb47bf00e0b5cb1;;
            sci3) arguments="KUI_SCI4=0"; recorded=c198ebc35e878b87b080eaf1960cc24a00db1837e3cdf487d0c635e8d153831e;;
            sci4) arguments=""; recorded=906a8351ccb6c1806626b77e488adf4f70b0760afb3a7e8b154b275cd29176f3;;
        esac
        make -j4 -f $recipe BUILD_ID=ed076f3bb0fb $arguments > "$work/make.log" 2>&1 || { note "BUILD FAILED: $driver"; status=1; }
        check "$driver (make -f $recipe BUILD_ID=ed076f3bb0fb $arguments)" $recorded build/retail-physical-$driver-test/retail-physical.kui
    done
    note ""
    note "## python3 tools/build_vga_sd.py <new folder> --revision 5032d31d211d: the seven distributed SD readers"
    if python3 tools/build_vga_sd.py "$work/vga" --revision 5032d31d211d > "$work/vga.log" 2>&1; then
        for module in "$work"/vga/release/*.kui; do
            name=$(basename "$module")
            if cmp -s "$module" resources/distribution/apps/games/$name; then
                note "identical to resources/distribution: $name $(sha "$module")"
            else note "DIFFERENT from resources/distribution: $name"; status=1; fi
        done
    else note "REPLAY FAILED"; tail -3 "$work/vga.log"; status=1; fi
} > "$out/unchanged.txt" 2>&1

# 3. Sizes, the console-tested module against the new one, K-UI's admission.
tested=build/retail-physical
{
    note "# The SCI resident in the parent, in the new module and in the builds the console ran on 20 December ($tree)"
    note "# (docs/evidence/sci4-spec/sizes.py: counts from the linked files)"
    note ""
    python3 docs/evidence/sci4-spec/sizes.py "tested control (ed076f3b)=$tested-control-test" \
        "parent (fa0ef218, old driver)=$work/a/parent" "new module (SCI4 exchanged)=$work/a/sci4" || status=1
    note ""
    python3 docs/evidence/sci4-spec/sizes.py "tested SCI3 (ed076f3b)=$tested-sci3-test" \
        "tested SCI4 (ed076f3b)=$tested-sci4-test" "new module (SCI4 exchanged)=$work/a/sci4" || status=1
} > "$out/sizes.txt" 2>&1
{
    note "# The new module (\"distributed\" below) against the four residents of the build whose module the"
    note "# console ran on 20 December (906a8351; \"today\" below), by"
    note "# docs/evidence/sci4-off-spec/compare_distributed.py ($tree)"
    note ""
    python3 docs/evidence/sci4-off-spec/compare_distributed.py "$work/a/release/retail-physical.kui" $tested-sci4-test || status=1
} > "$out/tested.txt" 2>&1
{
    for gui in 8132389774cc 90dc5a7618f5; do
        python3 docs/evidence/sci4-off-spec/admission.py . $gui resources/distribution/apps/games/retail-physical.kui \
            "$work/a/release/retail-physical.kui" || status=1
    done
} 2>&1 | sed "s|$work/a/||" > "$out/admission.txt"

# 4. The stage's objects, as compiled: the parent's tree against the exchanged
#    tree, and against the tree whose module the console ran.
{
    note "# The stage's objects as compiled ($tree)"
    python3 "$here/replay_tree.py" . "$work/parent-tree" parent > "$work/trees.log" 2>&1 || { note "PARENT TREE FAILED"; status=1; }
    python3 "$here/replay_tree.py" . "$work/exchanged-tree" exchanged >> "$work/trees.log" 2>&1 || { note "EXCHANGED TREE FAILED"; status=1; }
    note ""
    note "## A: the parent's tree (the recorded source with Main's VGA stage). B: the same tree after the exchange."
    python3 "$here/stage_objects.py" "$work/parent-tree" build/retail-physical "$work/exchanged-tree" build/retail-physical-sci4-test || status=1
    note ""
    note "## A: the parent's tree. B: this tree, whose SCI4 module (906a8351) the console ran on 20 December."
    python3 "$here/stage_objects.py" "$work/parent-tree" build/retail-physical . build/retail-physical-sci4-test || status=1
    git worktree remove --force "$work/parent-tree" 2>/dev/null
    git worktree remove --force "$work/exchanged-tree" 2>/dev/null
} > "$out/stage-objects.txt" 2>&1

# 5. Deliberate faults against the tool.
if [ "${2:-}" = faults ]; then
    {
        note "# docs/evidence/sci4-off-delivered-spec/tool_faults.py ($tree)"
        python3 "$here/tool_faults.py" . "$work/faults" 2>&1 | grep -v '^Context reduced' || status=1
    } > "$out/tool-faults.txt"
    grep -q 'deliberate faults caught by their own check' "$out/tool-faults.txt" || status=1
fi
rm -rf "$work"
exit $status
