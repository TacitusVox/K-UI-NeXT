#!/bin/bash
# Room round 2 (study): rebuild the CD music reader to measure its layout. Not a delivery:
# nothing here is packaged, and no source file is changed.
# usage: build.sh TREE OUTDIR LABEL [make variables ...]
#   TREE: an export of the source (git archive HEAD | tar -x), with .deps linked in.
#         Its build inputs must equal 116aa235's (git diff --stat 116aa235 HEAD -- include src
#         Makefile* tools is empty at 0f1b986c).
#   The study's run: build.sh TREE lk 116aa23527c4 TOY_LOW_KEEP=1
#   gave 43bc1b89ed6928e9..., the delivered low-keep reader, byte for byte.
# An export has no .git, and tools/record_build.py asks git for HEAD and status. Put
# git-shim.sh first on PATH under the name git, with KUI_SHIM_REV set to the exported
# revision; it answers only those two questions.
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
T=${1:?tree}; OUT=${2:?outdir name}; LABEL=${3:?label}; shift 3
cd "$T"
SW="$(cat docs/evidence/cdda-edc-study-2026-12-05/switches.txt)"
# E1's recipe (docs/evidence/cdda-e1-round/build.sh: H2A plus TOY_HEAP_V201=1).
CDDA="make -f Makefile.vmu-native-toy-suite $SW TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 TOY_TOP_STACK=1 TOY_HEAP_RESTART=1"
E1="$CDDA TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 TOY_HEAP_V201=1"
$E1 "$@" BUILD_ID=$LABEL BUILD=build/$OUT build/$OUT/retail-toy-test-105.kui
