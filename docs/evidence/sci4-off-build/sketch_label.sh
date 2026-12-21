#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The three test modules of the build, made at the sketch's build label,
# against the sketch's modules (docs/evidence/sci4-off-spec/modules.txt). A
# host check, not a console result. Run from the top of a tree at build
# commit 2 or later, with the SH toolchain on PATH and KOS's environ.sh
# sourced. It leaves the modules at the sketch's label in the build
# directories: build again before packaging.
set -u
label=5a18ab4374a3
status=0
for driver in control sci3 sci4; do
    case $driver in control) arguments="KUI_SCI3=0";; sci3) arguments="KUI_SCI4=0";; sci4) arguments="";; esac
    make -f Makefile.retail-physical-sci4-test $arguments BUILD_ID=$label > /dev/null 2>&1 || { echo "BUILD FAILED: $driver"; status=1; continue; }
    got=$(sha256sum build/retail-physical-$driver-test/retail-physical.kui | cut -d' ' -f1)
    if grep -q "module sha256 $got " docs/evidence/sci4-off-spec/modules.txt; then
        echo "identical to the sketch's module at build $label: $driver $got"
    else
        echo "DIFFERENT from the sketch's modules: $driver $got"; status=1
    fi
done
exit $status
