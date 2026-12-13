/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-unreal-round-3.md section 7, the differential: the worker's copy
 * of the prepared free check (src/loader/native_heap_restart_free.inc).
 *
 * 1. With the walk, the copy replaces kui_vmu_native_lifetime_release_prepared
 *    in every fixture of tests/test_vmu_native_lifetime_prepared.c. Those
 *    fixtures hold it to the unchanged generic proof: the same answer, the
 *    same reads in the same order, and a refusal at each read fault.
 * 2. Generated lists of 0 to 1,100 free blocks, with frees that are well
 *    formed, freed twice, overlapping a free block, inside the lease,
 *    misaligned and outside the pool: the same comparison.
 * 3. Without the walk, the copy accepts exactly when the canonical body
 *    accepts the same free with the free list emptied. */
#include <stdbool.h>
#include <stdint.h>
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_lifetime.h"
bool heap_restart_free_walk(const struct kui_vmu_native_lifetime_plan *,kui_vmu_native_heap_read,
    void *,uint32_t,uint32_t);
#define kui_vmu_native_lifetime_release_prepared heap_restart_free_walk
#define LIFETIME_PREPARED_FIXTURES_ONLY 1
#include "../test_vmu_native_lifetime_prepared.c"
#undef kui_vmu_native_lifetime_release_prepared
#include "../../src/loader/native_heap_restart_free.inc"

static unsigned copy_calls;
bool heap_restart_free_walk(const struct kui_vmu_native_lifetime_plan *p,kui_vmu_native_heap_read read,
    void *context,uint32_t initializations,uint32_t payload) {
    copy_calls++;
    return heap_restart_free_body(p,read,context,initializations,payload,true);
}
static unsigned no_walk_accepted,no_walk_refused;
/* 3: the copy without the walk against the canonical body on an empty list. */
static void no_walk(uint32_t payload) {
    snapshot_bus();reads=fail_read=trace_count=0u;
    bool copy=heap_restart_free_body(&plan,traced,NULL,1u,payload,false);
    uint32_t first=0u,cursor=0u;
    CHECK(read_word(NULL,lease.owner.sentinel,&first) && read_word(NULL,lease.owner.cursor_cell,&cursor));
    put(lease.owner.sentinel,lease.owner.sentinel);put(lease.owner.cursor_cell,lease.owner.sentinel);
    snapshot_bus();reads=trace_count=0u;
    bool canonical=kui_vmu_native_lifetime_release_prepared_inline(&plan,traced,NULL,1u,payload);
    put(lease.owner.sentinel,first);put(lease.owner.cursor_cell,cursor);snapshot_bus();
    CHECK(copy==canonical);
    if(copy) no_walk_accepted++; else no_walk_refused++;
}
/* 2: a free list of `nodes` blocks below the candidate, each one 32 bytes
 * at begin+64*i, with an allocated 32-byte block after each. The plan is
 * prepared on a short list first: preparation itself walks the list and
 * refuses 1,024 blocks or more, as arming does. */
static void long_lists(void) {
    static const uint32_t aliases[]={0u,UINT32_C(0x80000000),UINT32_C(0xa0000000)};
    static const unsigned nodes[]={0u,1u,2u,10u,500u,1000u,1022u,1023u,1024u,1025u,1100u};
    for(unsigned a=0;a<3u;a++) for(unsigned n=0;n<sizeof(nodes)/sizeof(nodes[0]);n++) {
        const unsigned count=nodes[n];
        fragmented(1u,aliases[a]);prepare(NULL,0u);
        fragmented(count,aliases[a]);
        for(unsigned i=0;i<count;i++) put(lease.begin+i*64u+36u,1u);   /* the allocated blocks */
        const uint32_t middle=lease.begin+(count/2u)*64u;
        if(count>1u) put(middle-28u,2u);           /* an allocated block over the next free one */
        const uint32_t payloads[]={
            candidate,                              /* well formed */
            count?middle+64u:candidate,             /* an allocated block between free ones */
            count?middle+32u:candidate,             /* a free block freed again */
            count>1u?middle:candidate,              /* over a free block */
            lease.payload,lease.payload+64u,        /* inside the lease */
            candidate+4u,candidate+16u,             /* misaligned */
            lease.begin,lease.begin+lease.heap_bytes+32u,  /* outside the pool */
            (lease.begin&UINT32_C(0x1fffffff))|(aliases[(a+1u)%3u])};  /* another alias */
        for(unsigned i=0;i<sizeof(payloads)/sizeof(payloads[0]);i++) {
            const bool walk_faults=count<=10u;
            compare(payloads[i],NULL,0u,walk_faults);
            reads=fail_read=trace_count=0u;
            const bool walked=prepared(payloads[i]);
            if(count>=1024u) CHECK(!walked);   /* the walk's limit */
            no_walk(payloads[i]);
        }
        if(count) {                                 /* the cursor in the middle */
            put(lease.owner.cursor_cell,middle);compare(candidate,NULL,0u,false);no_walk(candidate);
        }
    }
}
/* 3 again on the prepared test's own fixtures: identity words, spans and
 * malformed lists. A damaged list changes only the walk's answer. */
static void no_walk_fixtures(void) {
    static const uint32_t aliases[]={0u,UINT32_C(0x80000000),UINT32_C(0xa0000000)};
    for(unsigned a=0;a<3u;a++) for(unsigned corruption=0u;corruption<6u;corruption++) {
        fragmented(8u,aliases[a]);prepare(NULL,0u);uint32_t at=lease.begin;
        switch(corruption) {
        case 0u:break;
        case 1u:put(at+4u,0u);break;                               /* a malformed block */
        case 2u:put(lease.owner.sentinel+4u,1u);break;             /* identity: the sentinel's size */
        case 3u:put(lease.owner.dispatch_table+4u,lease.owner.release+2u);break;  /* identity: release */
        case 4u:put(lease.header+4u,lease.units+1u);break;         /* identity: the lease header */
        case 5u:put(lease.owner.cursor_cell,at+32u);break;         /* the cursor off the list */
        default:CHECK(false);
        }
        no_walk(candidate);no_walk(0u);no_walk(lease.payload);
    }
    for(unsigned a=0;a<3u;a++) {                                   /* the pool's first word */
        fragmented(8u,aliases[a]);prepare(NULL,0u);
        put(lease.begin-28u,1u);put(lease.begin+4u+32u,1u);
        compare(lease.begin,NULL,0u,true);no_walk(lease.begin);
        compare(lease.begin+32u,NULL,0u,true);no_walk(lease.begin+32u);
    }
    for(unsigned a=0;a<3u;a++) {                                   /* protected spans */
        fragmented(8u,aliases[a]);
        const struct kui_vmu_native_lifetime_range spans[]={
            {aliases[a]|UINT32_C(0x0c680000),0x40u},{aliases[a]|UINT32_C(0x0c690000),0x100u}};
        CHECK(kui_vmu_native_lifetime_prepare(&plan,&lease,read_word,NULL,1u,spans,2u));
        no_walk(candidate);
        put((aliases[a]|UINT32_C(0x0c690000))-28u,1u);   /* ends where a span begins */
        compare(aliases[a]|UINT32_C(0x0c690000),spans,2u,true);no_walk(aliases[a]|UINT32_C(0x0c690000));
        put((aliases[a]|UINT32_C(0x0c690100))-28u,1u);
        compare(aliases[a]|UINT32_C(0x0c690100),spans,2u,true);no_walk(aliases[a]|UINT32_C(0x0c690100));
        put((aliases[a]|UINT32_C(0x0c6a0020))-28u,1u);
        compare(aliases[a]|UINT32_C(0x0c6a0020),spans,2u,true);no_walk(aliases[a]|UINT32_C(0x0c6a0020));
    }
}
int main(void) {
    valid_lists();malformed_lists();intervals();preparation_errors();identity_cases();direct_identity();
    evolution(0u);evolution(UINT32_C(0x80000000));evolution(UINT32_C(0xa0000000));
#if KUI_NATIVE_PD107
    ram_end_cases();   /* pd 1.07 round 3: with KUI_NATIVE_PD107_RAM_END on and off */
#endif
    const unsigned fixture_calls=copy_calls;
    long_lists();no_walk_fixtures();
    CHECK(fixture_calls>0u && no_walk_accepted>0u && no_walk_refused>0u);
    printf("Heap restart free check copy: %u checks; the prepared fixtures (%u copy calls), lists of 0 to 1,100 blocks,"
           " and without the walk %u accepted and %u refused as the canonical body on an empty list\n",
           checks,fixture_calls,no_walk_accepted,no_walk_refused);
    return 0;
}
