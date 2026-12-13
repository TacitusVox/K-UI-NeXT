/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_STAGE_WINDOW_H
#define KUI_VMU_NATIVE_STAGE_WINDOW_H
#include <stdbool.h>
#include <stdint.h>
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_resolution_cache.h"

/* docs/cdda-sakatsuku-diagnosis.md, option A2. Every combined module's stage
 * is linked at 8CE00000 and each stage build is held to end below 8CF00000.
 * The stage still runs when it takes its lease (with its header and the
 * placeholder's) from the bottom of the game's SDK pool, or the whole arena
 * for an arena lease, so that memory must lie outside this window; the
 * stage's own placement check refuses it otherwise and stops after the
 * bootstrap. The launcher does not know each stage's exact end and assumes
 * the whole window, a superset of every stage. Physical addresses; the
 * caller has already refused a pool outside main RAM or over the program. */
#define KUI_VMU_NATIVE_STAGE_WINDOW_BEGIN UINT32_C(0x0ce00000)
#define KUI_VMU_NATIVE_STAGE_WINDOW_END UINT32_C(0x0cf00000)
static inline bool kui_vmu_native_pool_meets_stage(uint32_t lease,const struct kui_vmu_native_resolution *r) {
    const uint32_t begin=kui_vmu_native_pool_first(r)&UINT32_C(0x1fffffff);
    const uint64_t bytes=r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA?(uint64_t)r->call.entry_bytes:
        (uint64_t)lease+64u;
    return begin<KUI_VMU_NATIVE_STAGE_WINDOW_END && (uint64_t)begin+bytes>KUI_VMU_NATIVE_STAGE_WINDOW_BEGIN;
}
#endif
