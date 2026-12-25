#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Deep Fighter GD STOP study: the source lines the diagnosis cites, from
# commit bcbd183b. The fix A build compiled these C files unchanged (its
# replay record: ../cdda-deep-fighter-fix-a-build/h4/replay-tree.diff).
# The last four excerpts come from the Standard route's sources: Main
# 5032d31d211d, and e79da8cee44d, which
# ../native-shared-f8807cb/delivery.json records as the public commit
# equivalent to f8807cb's source.
#
# usage: sh source_refs.sh <repo>
set -eu
REPO=$1
C=bcbd183be2f94b56ae257b0b2b3e0175cc39a9c2
show() { # file first last title
    printf '\n## %s:%s-%s  %s\n' "$1" "$2" "$3" "$4"
    git -C "$REPO" show "$C:$1" | awk -v a="$2" -v b="$3" 'NR>=a && NR<=b {printf "%5d  %s\n", NR, $0}'
}
show_at() { # commit file first last title
    printf '\n## %s %s:%s-%s  %s\n' "$1" "$2" "$3" "$4" "$5"
    git -C "$REPO" show "$1:$2" | awk -v a="$3" -v b="$4" 'NR>=a && NR<=b {printf "%5d  %s\n", NR, $0}'
}
printf '# commit %s\n' "$C"
show Makefile.native-standalone-doa2 8 22 "the standalone flags (the general recipe includes these)"
show Makefile.native-standalone-general 7 15 "the general recipe: structural, 128-slot map"
show src/loader/retail_resident.c 820 845 "the stop page: two rows from service.diag"
show src/loader/retail_resident.c 846 867 "report_fault in the standalone reader: GD STOP"
show src/loader/retail_resident.c 958 959 "the reason string is dropped in this reader"
show src/loader/retail_resident.c 1694 1694 "before-work"
show src/loader/retail_resident.c 1708 1708 "the dispatch"
show src/loader/retail_resident.c 1721 1721 "after-work"
show src/loader/retail_resident.c 1738 1760 "the three stop checks after every GD call"
show src/core/retail_gd.c 34 38 "REJECT_REQUEST: without rejection details it returns 0"
show src/core/retail_gd.c 1052 1053 "the FN and CMD rows: every call, every REQUEST"
show src/core/retail_gd.c 245 253 "request(): an owned command is refused before anything is recorded"
show src/core/retail_gd.c 314 362 "request(): a read's checks, in order"
show src/core/retail_gd.c 93 98 "guest(): areas 0C, 8C and AC, taken as P1, inside the guest bounds"
show src/loader/retail_resident.c 1402 1403 "the guest bounds"
show include/kui/retail_loader_layout.h 27 27 "lower bound"
show include/kui/retail_loader_layout.h 188 188 "upper bound"
show src/loader/retail_resident.c 485 493 "the image check a request runs (ops.check)"
show src/core/retail_image.c 104 117 "range check: a sector before a track's start is a gap"
show src/core/retail_image.c 198 214 "map validation: every data track's file is covered exactly"
show src/core/retail_cursor.c 6 33 "locate: RANGE only where no extent covers the block"
show src/core/retail_cursor.c 34 54 "the header check: sync, mode byte, Mode 2 subheader"
show src/core/retail_cursor.c 62 80 "feed: a header that fails is MODE"
show src/loader/retail_async.c 96 115 "constants: the SCI level field in IPRB, the token wait, RETRIES, PIO from the third try"
show src/loader/retail_async.c 314 328 "hook(): the stream's SCI level is written into IPRB"
show src/loader/retail_async.c 397 414 "open_bus: once, then kept"
show src/loader/retail_async.c 441 458 "failure(): RESET ends the read at once; else the ninth failure"
show src/loader/retail_async.c 567 568 "outside Windows CE: PIO once a block has failed POLLED times"
show src/loader/sci_stream.h 77 85 "stream results: deliver counts a failure for those above BUSY"
show src/loader/retail_async.c 752 756 "deliver: a PIO block ends the visit before it is taken"
show src/loader/retail_async.c 780 794 "deliver: a transfer in flight ends a visit that waits for none; a failed poll counts a failure"
show src/loader/retail_async.c 832 840 "deliver: take a block, then feed it; a block that fails the cursor ends the read"
show src/loader/retail_async.c 864 881 "deliver: a CRC error is retried; a start that fails counts a failure and the visit tries again"
show src/loader/sci_stream.c 1183 1189 "take, after the two ready areas: the last block taken is kept; otherwise PENDING"
show src/loader/retail_async.c 1016 1025 "start(): a new read clears the old failure"
show src/loader/retail_async.c 1066 1080 "start(): bus open and cursor begin"
show src/loader/retail_async.c 1402 1403 "before-work: while a read is active, every GD call sets the SCI level again"
show src/loader/retail_async.c 1426 1433 "before-work of every call: deliver, then report"
show src/loader/retail_async.c 1600 1622 "after-work of an accepted read request"
show src/loader/retail_async.c 1690 1708 "the interrupt path: no report() in this build"
show src/loader/sci_stream.c 282 283 "healthy; channel 1 idle needs DMAOR & 7 == 1"
show src/loader/sci_stream.c 514 557 "stream RESET conditions after a reception"
show src/loader/sci_sd_bus.c 245 257 "a flag wait that sees an SCI error or times out latches the bus fault"
show src/loader/sci_sd_bus.c 701 701 "the bus is healthy only while acquired and not faulted"
show include/kui/retail_gd.h 135 142 "rejection details: only in the standard native reader"
show include/kui/retail_gd.h 182 192 "service.diag: the rows the page shows"
show src/core/retail_gd.c 547 568 "execute(): with the background stream EXEC returns; without it (the standard reader) EXEC reads from the card"
show src/loader/retail_resident.c 766 779 "the stream totals rows (KUI_NATIVE_STREAM_REPORT), for fix direction A"
show Makefile.native-standalone-stream-report 1 6 "the stream report recipe: the general recipe plus the totals rows"
S=5032d31d211d56389ed2c845f7a8663cf79aae63
show_at $S src/core/retail_gd.c 375 381 "Main 5032d31d211d (the installed physical collection's build): the same image check refuses the request"
show_at $S src/core/retail_image.c 110 113 "Main 5032d31d211d: the same gap rule"
P=e79da8cee44d95cda518721df7a97a83965ee2c3
show_at $P src/core/retail_gd.c 356 361 "the public commit recorded as equivalent to f8807cb's source (the standard native reader F8807CB16561): the same image check"
show_at $P src/core/retail_image.c 107 109 "the same commit: the same gap rule"
