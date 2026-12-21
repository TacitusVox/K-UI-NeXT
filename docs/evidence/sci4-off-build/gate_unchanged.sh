#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The layout gate before and after build commit 1 (04778281) on the four
# module directories Makefile.dc runs it on (a host check, not a console
# result). Run from the top of a tree at commit 1 or later in which
#   make -f Makefile.dc build/retail/entry.elf build/retail-bench/entry.elf \
#       build/retail-ce/entry.elf retail-physical
# has run, with the SH toolchain on PATH and KOS's environ.sh sourced.
set -u
old=$(mktemp -d)
trap 'rm -rf "$old"' EXIT
git show 04778281~1:tools/check_retail_loader_layout.py > "$old/check_retail_loader_layout.py"
status=0
for target in "build/retail" "build/retail-bench" "--ce build/retail-ce" "build/retail-physical"; do
    new_answer=$(python3 tools/check_retail_loader_layout.py $target 2>&1)
    old_answer=$(PYTHONPATH="$PWD/tools" python3 "$old/check_retail_loader_layout.py" $target 2>&1)
    digest=$(printf '%s' "$new_answer" | sha256sum | cut -c1-16)
    if [ "$new_answer" = "$old_answer" ]; then
        printf 'identical  %-24s answer sha256 %s…, no "sci3" key: %s\n' "$target" "$digest" \
            "$(printf '%s' "$new_answer" | grep -c '"sci3"' | sed 's/^0$/yes/;s/^[1-9].*/NO/')"
    else
        printf 'DIFFERENT  %s\n' "$target"; status=1
    fi
done
exit $status
