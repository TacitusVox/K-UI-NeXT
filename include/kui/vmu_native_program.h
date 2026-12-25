/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_PROGRAM_H
#define KUI_VMU_NATIVE_PROGRAM_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Select the immutable executable extent after the caller has verified the
 * entire source file. Ordinary images retain source_bytes. A trailing 32 KiB
 * IP bootstrap is excluded only when its canonical linked domain, absence of
 * prefix references into it, and the unique supported dispatch or direct
 * startup allocator prove
 * that the prefix boundary is reclaimed as heap before gameplay. This never
 * alters source bytes, loads another image, or grants live memory ownership.
 * Recognizable but malformed/truncated bootstrap tails and contradictory
 * allocator/caller/control-flow evidence refuse. Output is unchanged on any
 * failure, including overlap. A shortened result must remain bound to the
 * verified full source independently of any cache of the effective prefix.
 *
 * An ordinary image also drops a final tail of at most eight bytes past a
 * 32-byte boundary when the unique dispatch-table allocator begins its arena
 * exactly at the boundary: its initializer writes the first free block's two
 * header words over the tail before any allocation. The prefix must not
 * reference the tail, and allocator, call and exit discovery must be
 * identical without it; otherwise the whole file is kept, never refused. */
bool kui_vmu_native_program_extent(const void *image,size_t source_bytes,
    uint32_t load,size_t *program_bytes);
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
/* The zero tail (docs/cdda-f1-later-round-1-spec.md 3.3): whether the bytes
 * from prefix to the end of the file are the start-up stack's empty memory.
 * The file ends in the word 0xDEADDEAD, every byte between prefix and that
 * word is zero, exactly one word of the prefix names the word's address and
 * the program loads it only into R15 (the first stack pointer), nothing in
 * the prefix reaches the tail by a PC-relative branch or load, and no other
 * P1 or P2 word of the prefix names the tail. It gives no extent by itself:
 * K-UI takes a prefix only from a reviewed start-up row, and a reader only
 * from K-UI's record. */
bool kui_vmu_native_program_zero_tail(const void *image,size_t source_bytes,
    uint32_t load,size_t prefix);
#endif
#endif
