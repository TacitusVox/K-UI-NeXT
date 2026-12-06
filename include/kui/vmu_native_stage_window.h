/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_VMU_NATIVE_STAGE_WINDOW_H
#define KUI_VMU_NATIVE_STAGE_WINDOW_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "kui/stage_live_limit.h"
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
/* docs/cdda-sakatsuku-option-b.md, design B1. A module whose stage uses
 * nothing at or above a live limit once the game's heap initializer has run
 * says so in a record at payload 0x140 (include/kui/stage_live_limit.h):
 * "KUISTL01", version 1, the limit. The physical limit, or 0 where the
 * record is missing, of another version, or names no limit above the
 * window's start and at most its end. */
static inline uint32_t kui_vmu_native_stage_live_limit(const void *module,size_t bytes) {
    static const uint8_t head[12]={ 'K','U','I','S','T','L','0','1',
        KUI_STAGE_LIVE_LIMIT_VERSION,0,0,0 };
    if(!module || bytes<KUI_STAGE_LIVE_LIMIT_OFFSET+16u ||
       memcmp((const uint8_t *)module+KUI_STAGE_LIVE_LIMIT_OFFSET,head,sizeof(head)))return 0u;
    const uint8_t *p=(const uint8_t *)module+KUI_STAGE_LIVE_LIMIT_OFFSET+12u;
    const uint32_t limit=((uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24)&
        UINT32_C(0x1fffffff);
    return limit>KUI_VMU_NATIVE_STAGE_WINDOW_BEGIN && limit<=KUI_VMU_NATIVE_STAGE_WINDOW_END?limit:0u;
}
/* The end of the window an SDK pool's lease must stay out of: the module's
 * live limit where it records one, else the whole window. The stage checks
 * an SDK pool's bottom lease against the same limit; an arena lease is
 * checked against its whole BSS, so the whole window stays for it. */
static inline uint32_t kui_vmu_native_stage_window_end(const void *module,size_t bytes,
    const struct kui_vmu_native_resolution *r) {
    const uint32_t limit=r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA?0u:
        kui_vmu_native_stage_live_limit(module,bytes);
    return limit?limit:KUI_VMU_NATIVE_STAGE_WINDOW_END;
}
static inline bool kui_vmu_native_pool_meets_stage_window(uint32_t lease,
    const struct kui_vmu_native_resolution *r,uint32_t window_end) {
    const uint32_t begin=r->call.entry_begin&UINT32_C(0x1fffffff);
    const uint64_t bytes=r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA?(uint64_t)r->call.entry_bytes:
        (uint64_t)lease+64u;
    return begin<window_end && (uint64_t)begin+bytes>KUI_VMU_NATIVE_STAGE_WINDOW_BEGIN;
}
/* The whole window (option A2), as before; the launcher's callers pass the
 * module's window end instead. */
static inline bool kui_vmu_native_pool_meets_stage(uint32_t lease,const struct kui_vmu_native_resolution *r) {
    return kui_vmu_native_pool_meets_stage_window(lease,r,KUI_VMU_NATIVE_STAGE_WINDOW_END);
}
#endif
