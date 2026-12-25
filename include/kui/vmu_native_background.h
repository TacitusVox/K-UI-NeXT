/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_BACKGROUND_H
#define KUI_VMU_NATIVE_BACKGROUND_H
#include <stdbool.h>
#include <stdint.h>
#include "kui/native_readahead_layout.h"
#include "kui/native_dual_reader.h"

/* The ordinary native allocation owns 192 KiB. Its relocated worker and
 * stack occupy the first 128 KiB; the immutable 64-slot map and native
 * vector/receive/state region use the beginning of the remaining 64 KiB.
 * The General read-ahead profile owns 324 KiB with a 112 KiB worker;
 * compact Background owns 284 KiB with its bounded 72 KiB worker.
 * diagnostic builds retain 340 KiB with their complete 128 KiB worker.
 * The compact Background profile retains the same 192 KiB cache and two
 * private stacks in 284 KiB, using its bounded 72 KiB VMU worker.
 * The Standard-reader VMU isolation keeps that same complete
 * reservation while leaving reader/cache workspace unused. Auxiliary code,
 * stack and cache have disjoint owned spans.
 * Keep the region cache-line aligned. */
#if KUI_NATIVE_VMU_LITE || KUI_NATIVE_BACKGROUND_COMPACT
#if KUI_TOY_CDDA_PAGE
/* Test 103 (PAGE): the worker ends one page lower. The map, which begins
 * where the worker ends, and the shared state behind it move down with it,
 * as they are. */
#if KUI_NATIVE_VMU_LITE || !KUI_NATIVE_BACKGROUND_MAP160
#error "Test 103's page move is the compact Background layout with the enlarged map"
#endif
#if KUI_NATIVE_LONG_MAP
/* Extend the map backwards by 64 slots. Only the worker's unused room
 * shrinks. Its full 0x7c0 stack moves down by the same 24 cache lines. */
#define KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES UINT32_C(0x10d00)
#else
#define KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES UINT32_C(0x11000)
#endif
#define KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET UINT32_C(0x11880)
#else
#define KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES UINT32_C(0x12000)
#if KUI_NATIVE_BACKGROUND_MAP160
#define KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET UINT32_C(0x12880)
#else
#define KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET UINT32_C(0x12400)
#endif
#endif
/* Bounded copies of one admitted Maple chain; a longer chain stops. */
#define KUI_VMU_NATIVE_LITE_CHAIN_BYTES UINT32_C(0x1000)
#elif KUI_NATIVE_GENERAL_LEAN_LAYOUT
#define KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES UINT32_C(0x1c000)
#define KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET UINT32_C(0x1c400)
#else
#define KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES UINT32_C(0x20000)
#define KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET UINT32_C(0x20400)
#endif
#if KUI_NATIVE_PHYSICAL_DISC
#include "kui/disc_vmu_layout.h"
#define KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES KUI_DISC_VMU_LEASE_BYTES
#elif KUI_NATIVE_VMU_ONLY
#define KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES
#elif KUI_NATIVE_READAHEAD || KUI_NATIVE_CURRENT_BOTTOM_HEAP
#define KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES KUI_NATIVE_RA_LEASE_BYTES
#else
#define KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES UINT32_C(0x30000)
#endif
#if KUI_NATIVE_LONG_MAP
#define KUI_VMU_NATIVE_BACKGROUND_MAP_BYTES UINT32_C(2940)
#elif KUI_NATIVE_BACKGROUND_MAP160
#define KUI_VMU_NATIVE_BACKGROUND_MAP_BYTES UINT32_C(2172)
#else
#define KUI_VMU_NATIVE_BACKGROUND_MAP_BYTES UINT32_C(1020)
#endif
#define KUI_VMU_NATIVE_BACKGROUND_REGION_BYTES UINT32_C(0x760)
#if KUI_NATIVE_BACKGROUND_MAP160
#if !KUI_NATIVE_BACKGROUND_COMPACT || !KUI_NATIVE_DUAL_READERS || KUI_NATIVE_SESSION_CONTROLS
#error "The enlarged native map requires the paired compact dual stage and readers"
#endif
#if KUI_TOY_CDDA_PAGE
/* Test 103 (PAGE): the spare line lies before the auxiliary's front page. */
_Static_assert((KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET & 31u) == 0 &&
    KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET ==
        (KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES + KUI_VMU_NATIVE_BACKGROUND_MAP_BYTES + 31u) / 32u * 32u &&
    KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET + KUI_VMU_NATIVE_BACKGROUND_REGION_BYTES + 32u ==
        KUI_NATIVE_RA_AUX_OFFSET - KUI_NATIVE_RA_AUX_FRONT_BYTES,
    "The enlarged map is followed by the cache-line aligned reader region and one spare line before the auxiliary's front page");
#else
_Static_assert((KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET & 31u) == 0 &&
    KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET ==
        (KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES + KUI_VMU_NATIVE_BACKGROUND_MAP_BYTES + 31u) / 32u * 32u &&
    KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET + KUI_VMU_NATIVE_BACKGROUND_REGION_BYTES + 32u ==
        KUI_NATIVE_RA_AUX_OFFSET,
    "The enlarged map is followed by the cache-line aligned reader region and one spare line before the auxiliary");
#endif
#endif
#if KUI_NATIVE_BACKGROUND_COMPACT
#if KUI_NATIVE_LONG_MAP
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==UINT32_C(0x10d00) &&
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x47000) &&
    KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET==UINT32_C(0x11880),
    "No change to the reader lease or shared region");
#if KUI_TOY_WIRE_STREAM
/* Cache lines relative to the arena. The auxiliary's variables end at
 * 0x2000. The stack uses 0x2540..0x2d00, then the map ends at 0x387c,
 * before the shared state at 0x3880 and the stream state and aux stack. */
_Static_assert((KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES-KUI_NATIVE_RA_DATA_OFFSET)%16384u==0x2d00u &&
    (KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET-KUI_NATIVE_RA_DATA_OFFSET)%16384u==0x3880u,
    "Keep the map clear of the hot stream buffers, counters and stacks");
#endif
#elif KUI_TOY_CDDA_PAGE
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==UINT32_C(0x11000) &&
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==(KUI_TOY_CART_LEASE?UINT32_C(0x37000):UINT32_C(0x47000)),
    "Test 103's compact Background keeps a 68 KiB worker inside its complete 284 KiB lease (CART: 220 KiB)");
#if KUI_TOY_WIRE_STREAM
/* The cache (docs/cdda-background-test-103.md, Cache lines): counted from
 * the arena's start, the moved page is the last quarter of the 16 KiB data
 * cache, and the map and the shared state end inside that one page. The
 * arena's start is the stream's own: the low readers, compiled without the
 * stream's switch, see another and are not asked. */
_Static_assert((KUI_NATIVE_RA_DATA_OFFSET - KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES) % UINT32_C(16384) == UINT32_C(4096) &&
    KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET + KUI_VMU_NATIVE_BACKGROUND_REGION_BYTES <=
        KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES + UINT32_C(4096),
    "Test 103's map and shared state lie on the cache lines its spec worked out");
#endif
#else
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES==UINT32_C(0x12000) &&
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x47000),
    "Compact Background retains a 72 KiB worker inside its complete 284 KiB lease");
#endif
#endif
#if KUI_NATIVE_DUAL_READERS
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==KUI_NATIVE_DUAL_LEASE_BYTES,
    "Both dual low engines own the advertised complete lease");
#endif
#if !KUI_NATIVE_VMU_ONLY
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES+KUI_VMU_NATIVE_BACKGROUND_MAP_BYTES<=
    KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET,"Background map excludes its vector region");
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET+KUI_VMU_NATIVE_BACKGROUND_REGION_BYTES<=
    KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,"Background state fits the existing allocation tail");
#endif
#if KUI_NATIVE_READAHEAD
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET+KUI_VMU_NATIVE_BACKGROUND_REGION_BYTES<=
    KUI_NATIVE_RA_AUX_OFFSET,"Read-ahead auxiliary excludes the retained reader region");
#if KUI_TOY_CDDA_ROOM
/* Test 84 (ROOM): the stack keeps its top and is 1,792 bytes. */
_Static_assert(KUI_NATIVE_RA_AUX_OFFSET+KUI_NATIVE_RA_AUX_SPAN==KUI_NATIVE_RA_STACK_END &&
    KUI_NATIVE_RA_STACK_OFFSET+UINT32_C(0x700)==KUI_NATIVE_RA_STACK_END,
    "Read-ahead auxiliary owns its complete private stack");
#else
_Static_assert(KUI_NATIVE_RA_AUX_OFFSET+KUI_NATIVE_RA_AUX_SPAN==KUI_NATIVE_RA_STACK_END &&
    KUI_NATIVE_RA_STACK_OFFSET+UINT32_C(0x1000)==KUI_NATIVE_RA_STACK_END,
    "Read-ahead auxiliary owns its complete private stack");
#endif
_Static_assert(KUI_NATIVE_RA_STACK_END<=KUI_NATIVE_RA_DATA_OFFSET &&
    KUI_NATIVE_RA_DATA_OFFSET+KUI_NATIVE_RA_DATA_BYTES==KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES &&
    KUI_NATIVE_RA_DATA_BYTES==KUI_NATIVE_RA_BLOCKS*512u,
    "Read-ahead data arena is disjoint and ends at the selected lease boundary");
#endif

/* The installer retains its verified map until the first allocator hook.
 * This is a temporary P1 pointer, never permission to retain stage memory
 * once the worker has been installed. */
static inline bool kui_vmu_native_background_stage_map_address(uint32_t address) {
    return !(address&3u) && address>=UINT32_C(0x8ce00000) &&
        address<=UINT32_C(0x8cfe0000)-KUI_VMU_NATIVE_BACKGROUND_MAP_BYTES;
}
static inline bool kui_vmu_native_background_stage_region_address(uint32_t address) {
    return !(address&31u) && address>=UINT32_C(0x8ce00000) &&
        address<=UINT32_C(0x8cfe0000)-KUI_VMU_NATIVE_BACKGROUND_REGION_BYTES;
}
/* Allocation/lifetime validation remains the installer's responsibility.
 * This pure check admits only the exact P1 map tail of a RAM lease whose
 * complete selected payload is in main RAM. Accept the allocator's U0/P1/P2
 * aliases for the lease, but never a different alias for the retained map. */
static inline bool kui_vmu_native_background_map_address(uint32_t lease,uint32_t address) {
    uint32_t area=lease&UINT32_C(0xe0000000),physical=lease&UINT32_C(0x1fffffff);
    return (area==0u || area==UINT32_C(0x80000000) || area==UINT32_C(0xa0000000)) &&
        !(lease&31u) && physical>=UINT32_C(0x0c010020) &&
        physical<=UINT32_C(0x0d000000)-KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES &&
        address==(physical|UINT32_C(0x80000000))+KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES;
}
static inline bool kui_vmu_native_background_region_address(uint32_t lease,uint32_t address) {
    return kui_vmu_native_background_map_address(lease,
        address-(KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET-KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES));
}

struct kui_retail_manifest;
/* IMASK15 on the installer's stack, after its verified copy into the lease
 * tail. This retires both stage workspaces and rebases their internal pointers;
 * tokens, completed output, idle CMD18 state and bus ownership are preserved. */
int kui_vmu_native_background_manifest_bind(const struct kui_retail_manifest *temporary,
                                          const struct kui_retail_manifest *owned);
#endif
