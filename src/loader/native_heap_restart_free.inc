/* SPDX-License-Identifier: GPL-3.0-only */
/* Included by native_heap_restart_worker.inc, and by the host differential
 * tests/native_heap_restart/free_differential.c. */
#include <stdbool.h>
#include <stdint.h>
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_lifetime.h"
/* docs/cdda-unreal-round-3.md 2.2 and 2.5: the free check for UT's rows.
 * A copy of kui_vmu_native_lifetime_release_prepared_inline
 * (include/kui/vmu_native_lifetime.h) with a walk flag: with the flag it is
 * that body, word for word; without it, it stops before the free-list walk.
 * The canonical body and its other callers are untouched. Section 3 of the
 * spec says why, for UT, the freed block's own checks keep the lease off
 * the free list: tests/native_heap_restart/free_differential.c holds this copy to the
 * canonical body. */
static inline __attribute__((always_inline)) bool heap_restart_free_body(
    const struct kui_vmu_native_lifetime_plan *p,kui_vmu_native_heap_read read,
    void *context,uint32_t initializations,uint32_t payload,bool walk) {
    if(!kui_vmu_native_lifetime_identity_prepared_inline(p,read,context,initializations)) return false;
    const uint32_t alias=p->alias,begin=p->begin,end=p->end;
    const uint32_t guard=p->lease_begin,guard_end=p->lease_end,sentinel=p->sentinel;
    uint32_t release_begin=0u,release_end=0u;
    if(payload) {
        uint32_t at=payload&UINT32_C(0x1fffffff),units;
        if((payload&UINT32_C(0xe0000000))!=alias || (at&31u) ||
           at<begin+32u || KUI_VMU_NATIVE_HEAP_RELEASE_PAST_RAM(at) at>end) return false;
        release_begin=at-32u;
        if((at>=guard && at<guard_end) ||
           !read(context,(release_begin|alias)+4u,&units) || !units ||
           units>(end-release_begin)/32u) return false;
        release_end=release_begin+units*32u;
        if(release_begin<guard_end && guard<release_end) return false;
        for(unsigned i=0;i<p->count;i++)
            if(release_begin<p->ranges[i].end && p->ranges[i].begin<release_end) return false;
    }
    if(!walk) return true;
    uint32_t node,cursor,previous_end=0u;
    if(!read(context,sentinel,&node) || !read(context,p->cursor,&cursor)) return false;
    bool cursor_seen=cursor==sentinel;
    for(unsigned i=0;i<KUI_VMU_NATIVE_HEAP_FREE_LIMIT;i++) {
        if(node==sentinel) return cursor_seen;
        uint32_t at=node&UINT32_C(0x1fffffff),area=node&UINT32_C(0xe0000000),units,next;
        if((payload?(area!=alias):(area!=0u && area!=UINT32_C(0x80000000) &&
           area!=UINT32_C(0xa0000000))) || (node&31u) || at<begin ||
           KUI_VMU_NATIVE_HEAP_NODE_PAST_RAM(at) at>=end ||
           (previous_end && at<previous_end) || !read(context,node+4u,&units) ||
           !units || units>(end-at)/32u) return false;
        uint32_t node_end=at+units*32u;
        if((at<guard_end && guard<node_end) ||
           (payload && at<release_end && release_begin<node_end) ||
           !read(context,node,&next)) return false;
        if(node==cursor) cursor_seen=true;
        previous_end=node_end;node=next;
    }
    return false;
}
