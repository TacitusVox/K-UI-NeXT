/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-unreal-round-2.md 5.5-5.7: the worker's side of Unreal
 * Tournament's second heap start. The handler (vmu_native_passive_hooks.S)
 * calls kui_native_heap_restart_step on this worker's stack between its game
 * calls; the release check takes the one-shot exception (step 3a). Every stop
 * names the first word that differed: AT, VALUE, EXPECT. AT is an address,
 * or for a register 0 (R0), 4 (R4), 5 (R5) or 15 (SP); 0x10 the armed word,
 * 0x11 the installed hooks, 0x12 the lease, 0x13 the worker's stack, 0x14
 * the release's caller, 0x15 the block's family word
 * (docs/cdda-f1-later-round-2b-spec.md 3.5). The stage fills the block
 * before arming. */
#include "kui/native_heap_restart.h"
#include "kui/native_top_stack.h"
struct kui_native_heap_restart_block kui_native_heap_restart_block;
/* The handler's return point after its initializer call (step 3); a host
 * test supplies its own. */
#ifndef HEAP_RESTART_RETURN
extern const char kui_native_heap_restart_return[];
#define HEAP_RESTART_RETURN ((uint32_t)(uintptr_t)kui_native_heap_restart_return)
#endif
#if KUI_NATIVE_HEAP_RESTART_DIRECT
/* The DIRECT32 replay's return point (docs/cdda-f1-later-round-2b-spec.md
 * 3.5); a host test supplies its own. */
#ifndef HEAP_RESTART_DIRECT_RETURN
extern const char kui_native_heap_restart_direct_return[];
#define HEAP_RESTART_DIRECT_RETURN ((uint32_t)(uintptr_t)kui_native_heap_restart_direct_return)
#endif
#endif
/* A word of the handler's frame (step 2); a host test reads its model's. */
#ifndef HEAP_RESTART_FRAME_WORD
#define HEAP_RESTART_FRAME_WORD(frame,index) (((const uint32_t *)(uintptr_t)(frame))[index])
#endif
static void __attribute__((noreturn,noinline)) heap_restart_stop(uint32_t at,uint32_t value,
    uint32_t expected,uint32_t code) {
    state.fault_at=at;state.fault_value=value;state.fault_expect=expected;fail(code);
}
static void heap_restart_same(uint32_t at,uint32_t value,uint32_t expected,uint32_t code) {
    if(value!=expected) heap_restart_stop(at,value,expected,code);
}
/* The words each step checks, as one byte per word: the high nibble picks
 * the address and the low nibble the word it must hold, both from the
 * values below; the first byte is the count. An unreadable word reads as
 * FFFFFFFF. S sentinel, H the lease's header, R the block above the lease,
 * C the cursor cell, N the whole pool's units, U the lease's, M the rest. */
enum {RS,RH,RH4,RR,RR4,RC,RN,RU,RM};
#define P(a,v) (uint8_t)((a)<<4|(v))
static const uint8_t heap_restart_one_block[]={4,P(RS,RH),P(RH,RS),P(RH4,RN),P(RC,RS)};
static const uint8_t heap_restart_placeholder[]={5,P(RH4,RU),P(RR4,RM),P(RS,RH),P(RH,RS),P(RC,RS)};
static const uint8_t heap_restart_leased[]={3,P(RS,RS),P(RC,RS),P(RH4,RU)};
static const uint8_t heap_restart_installed[]={6,P(RS,RR),P(RR,RS),P(RR4,RM),P(RC,RS),P(RH,RS),P(RH4,RU)};
static const uint8_t heap_restart_initialized[]={3,P(RH4,RN),P(RS,RS),P(RC,RS)};
#undef P
static void __attribute__((noinline)) heap_restart_words(const uint8_t *p,uint32_t code) {
    const struct kui_vmu_native_heap_lease *l=&config.lease;
    const uint32_t h=l->header,r=h+32u*l->units;
    const uint32_t v[]={l->owner.sentinel,h,h+4u,r,r+4u,l->owner.cursor_cell,
        l->heap_bytes/32u,l->units,l->remaining};
    for(unsigned n=*p++;n;n--,p++) {
        uint32_t value=UINT32_MAX,at=v[*p>>4];
        if(!read_heap_proved(NULL,at,&value)) value=UINT32_MAX;
        heap_restart_same(at,value,v[*p&15u],code);
    }
}
uint32_t kui_native_heap_restart_step(uint32_t step,uint32_t a,uint32_t b,uint32_t c) {
    struct kui_native_heap_restart_block *k=&kui_native_heap_restart_block;
    const struct kui_vmu_native_heap_lease *l=&config.lease;
    const uint32_t placeholder=l->header+32u*l->units+32u;
    if(step==2u) {
        /* The call: from the row's return address, with the record's pool,
         * on a stack the first call would admit; the worker armed, its
         * hooks (the second slot's included) and its lease intact. */
        const uint32_t pr=HEAP_RESTART_FRAME_WORD(c,4),sp=c+48u;
#if KUI_NATIVE_HEAP_RESTART_CALLERS
        /* docs/cdda-hidden-start-study.md: any of five returns; a stop still
         * names the first. */
        uint32_t got=(pr&1u)|physical(pr);
        if(got==physical(k->pr2) || got==physical(k->pr3) || got==physical(k->pr4) ||
           got==physical(k->pr5)) got=physical(k->pr);
        heap_restart_same(c+16u,got,physical(k->pr),0x31u);
#elif KUI_NATIVE_HEAP_RESTART_DIRECT
        /* docs/cdda-f1-later-round-2b-spec.md 3.5: any of three returns; a
         * stop still names the first. */
        const uint32_t got=(pr&1u)|physical(pr);
        heap_restart_same(c+16u,got==physical(k->pr2) || got==physical(k->pr3)?physical(k->pr):got,
            physical(k->pr),0x31u);
#elif KUI_NATIVE_HEAP_RESTART_ROUTINE
        /* docs/cdda-d1-spec-s-h1.md 3.4 (fix H1): either return; a stop
         * still names the first. */
        const uint32_t got=(pr&1u)|physical(pr);
        heap_restart_same(c+16u,got==physical(k->pr2)?physical(k->pr):got,physical(k->pr),0x31u);
#else
        heap_restart_same(c+16u,(pr&1u)|physical(pr),physical(k->pr),0x31u);
#endif
        heap_restart_same(4u,a,l->begin,0x31u);
        heap_restart_same(5u,b,l->heap_bytes,0x31u);
        if(!kui_native_owner_stack_ok(sp,a,b)) heap_restart_stop(15u,sp,KUI_VMU_NATIVE_TOP_STACK_LOW,0x31u);
        heap_restart_same(0x10u,state.armed|state.error<<1,1u,0x31u);
        heap_restart_same(0x11u,installed_hooks_valid(),1u,0x31u);
        heap_restart_same(0x12u,lease_valid(),1u,0x31u);
        heap_restart_same(0x13u,stack_valid(),1u,0x31u);
#if KUI_NATIVE_HEAP_RESTART_DIRECT
        /* The family word, before any game code: the worker's own record's
         * bytes cell for a DIRECT32 record, else 0. */
        heap_restart_same(0x15u,k->bytes_cell,
            l->owner.family==KUI_VMU_NATIVE_HEAP_DIRECT32?l->owner.bytes_cell:0u,0x31u);
#endif
        k->armed=l->payload;return 0u;
    }
    if(step==4u) {
        /* The exception was used, and the pool is one free block. */
        heap_restart_same((uint32_t)(uintptr_t)&k->armed,k->armed,0u,0x33u);
        heap_restart_words(heap_restart_one_block,0x33u);
        return l->heap_bytes-l->lease_bytes-64u;
    }
    if(step==5u) {
        /* The temporary block is the stage's placeholder, above the lease. */
        heap_restart_same(0u,a,placeholder,0x34u);
        heap_restart_words(heap_restart_placeholder,0x34u);
        return l->lease_bytes;
    }
    if(step==6u) {
        /* The lease is the first install's, and no block is free. */
        heap_restart_same(0u,a,l->payload,0x35u);
        heap_restart_words(heap_restart_leased,0x35u);
        return placeholder;
    }
    /* Step 8: the heap is as the first install left it. */
    heap_restart_same(0x12u,lease_valid(),1u,0x36u);
    heap_restart_words(heap_restart_installed,0x36u);
    k->count++;return 0u;
}
/* Step 3a: while armed, exactly the initializer's own free of the whole
 * pool, from the handler, before any block is in the list. It disarms. */
static bool __attribute__((noinline)) heap_restart_release(const struct kui_vmu_native_passive_frame *f) {
    struct kui_native_heap_restart_block *k=&kui_native_heap_restart_block;
    if(!k->armed) return false;
    const uint32_t payload=config.lease.payload;
    heap_restart_same(0x10u,k->armed,payload,0x32u);
    heap_restart_same(4u,f->r4,payload,0x32u);
#if KUI_NATIVE_HEAP_RESTART_DIRECT
    /* The replay that ran: the family word picks its return. */
    heap_restart_same(0x14u,physical(f->pr),
        physical(k->bytes_cell?HEAP_RESTART_DIRECT_RETURN:HEAP_RESTART_RETURN),0x32u);
#else
    heap_restart_same(0x14u,physical(f->pr),
        physical(HEAP_RESTART_RETURN),0x32u);
#endif
    heap_restart_same(0x11u,installed_hooks_valid(),1u,0x32u);
    heap_restart_same(0x13u,stack_valid(),1u,0x32u);
    for(unsigned i=0;i<7u;i++) {
        uint32_t value=UINT32_MAX;const uint32_t at=lifetime_plan.identity[i].address;
        if(!read_heap_proved(NULL,at,&value)) value=UINT32_MAX;
        heap_restart_same(at,value,lifetime_plan.identity[i].value,0x32u);
    }
    heap_restart_words(heap_restart_initialized,0x32u);
    k->armed=0u;return true;
}
#include "native_heap_restart_free.inc"
/* The release check's ordinary admission (vmu_native_passive.c), in its
 * order. For UT's rows (the stage filled the block's slot) neither the hook
 * scan nor the walk runs: the maple polls and a level change's step 2 still
 * scan the hooks. Every other game keeps both. */
static inline __attribute__((always_inline)) bool heap_restart_free_admitted(
    const struct kui_vmu_native_passive_frame *f) {
    const bool walk=!kui_native_heap_restart_block.slot;
    return state.armed && f && stack_valid() &&
        config.lease.owner.family!=KUI_VMU_NATIVE_HEAP_ARENA &&
        kui_vmu_native_readonly_release_resume==config.lease.owner.release+20u &&
        (!walk || installed_hooks_valid()) &&
        heap_restart_free_body(&lifetime_plan,read_heap_proved,NULL,1u,f->r4,walk);
}
