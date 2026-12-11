#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# SCI route re-bind spec: the short excerpts of Monaco Grand Prix (US) that
# the spec's finding rests on, by the Monaco music study's excerpt.sh
# (instructions only, no raw bytes). The PAL program holds the same
# routines 0xE0 higher (same-routines-752-950.txt).
# usage: excerpts.sh REPO PROGRAM_752
set -e
X="$1/docs/evidence/cdda-monaco-music-2026-12-11/excerpt.sh"; U=$2
part() { sh "$X" "$U" "$1" "$2" | sed 1d; }
echo "Short excerpts of program 752, Monaco Grand Prix (US), by"
echo "docs/evidence/cdda-monaco-music-2026-12-11/excerpt.sh. Addresses are P1 at"
echo "8C010000."
echo
echo "== A. The set-up 8C0CB8A0: only while the first-time flag 8C10AE48 is set, it"
echo "== calls 8C139978, which hands a stack (8C42C178, 0x800 words) to 8C127AAC"
part 8c0cb8ca 8c0cb8d6
part 8c139978 8c139980
echo
echo "== B. 8C127AAC: the only writer of the two words syHwInit passes to the vector"
echo "== installer: 80000000 into 8C151CAC, the stack's top into 8C154FA8"
part 8c127abc 8c127acc
echo
echo "== C. sbInitSystem: syHwInit is called on every run; the heap initializer"
echo "== 8C1150A4 only while the first-time flag (r10 = 8C10AE48) is set"
part 8c0cd77a 8c0cd786
part 8c0cd79a 8c0cd7a6
echo
echo "== D. syHwInit: it first calls the routine at 8C1282FC, which clears ICR, IPRA"
echo "== and IPRB (IPRC follows); then the installer, with the two words of B in r4, r5"
part 8c12825c 8c12826e
part 8c1282fe 8c12830a
echo
echo "== E. The installer's choice of handler: with r4 = 80000000 the nesting handler"
echo "== 8C13CEE8 goes into both stub templates (8C13CD64, 8C13CD98); else 8C13CD9C"
part 8c13cbb8 8c13cbcc
part 8c13cbd6 8c13cbd8
echo
echo "== F. The installer's fill: the default 8C13D07C into VBR+0x1C8 to VBR+0x2C0,"
echo "== one slot for each 0x20 of event code"
part 8c13ccee 8c13cd0c
echo
echo "== G. The only other load of the default: the routine that takes a handler off"
echo "== an event's chain writes it into that event's slot when the chain is empty"
part 8c1280ec 8c1280fc
echo
echo "== H. The installer's head: it raises the interrupt mask to 15 (r3 = FF0F), and"
echo "== sets bit 0x800 of the cache control register FF00001C, before it writes"
part 8c13cba4 8c13cbb8
