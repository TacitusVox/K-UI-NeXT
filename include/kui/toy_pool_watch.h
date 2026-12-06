/* SPDX-License-Identifier: GPL-3.0-only */
/* The pool-watch test (docs/cdda-sakatsuku-pool-watch.md): one walk of the
 * tail32 allocator's free list, shared by the stage's self-test line and the
 * worker's stop page. It only reads. The caller holds IMASK15, as the
 * allocator itself does, so the list is coherent.
 *
 * The list starts at the sentinel's next pointer. Each block holds its next
 * pointer, then its size in 32-byte units, in rising address order back to
 * the sentinel (kui_vmu_native_heap_lease_valid_with_release walks the same
 * list). The walk stops, never follows, at a block that is unaligned, out of
 * the pool, not rising or sized past the pool's end. */
#ifndef KUI_TOY_POOL_WATCH_H
#define KUI_TOY_POOL_WATCH_H

/* The self-test's call marks: R8 holds this and R9 its complement. The
 * allocate body never writes R8 or R9, so the gateway sees the stage's
 * call and no game's. Plain, so the gateway's assembly can use it too. */
#define KUI_TOY_POOL_WATCH_MARK 0x4b505754
#ifndef __ASSEMBLER__
#include <stdint.h>

#define KUI_TOY_POOL_WATCH_BLOCKS 1024u
/* The allocate body's failure tail, words 74-86 of the reviewed body
 * (heap_bottom_allocate_words): restore the caller's mask, return 0. */
#define KUI_TOY_POOL_WATCH_TAIL 0x94u

/* status: 0 the walk reached the sentinel; 1 more than 1,024 blocks; 2 a
 * null next pointer;
 * otherwise the block where it stopped. after: the free block that starts
 * right where the lease's chunk ends, the one its bytes would join. */
struct kui_toy_pool_watch_free {uint32_t total,largest,after,blocks,status;};

/* A host test defines KUI_TOY_POOL_WATCH_HOST_TEST and its own reader. */
#ifndef KUI_TOY_POOL_WATCH_HOST_TEST
static inline uint32_t kui_toy_pool_watch_word(uint32_t address) {
    return *(const volatile uint32_t *)(uintptr_t)address;
}
#endif
static inline struct kui_toy_pool_watch_free kui_toy_pool_watch_walk(uint32_t sentinel,
    uint32_t heap_begin,uint32_t heap_bytes,uint32_t lease_end) {
    struct kui_toy_pool_watch_free f={0u,0u,0u,0u,0u};
    const uint32_t begin=heap_begin&UINT32_C(0x1fffffff);
    uint32_t node=kui_toy_pool_watch_word(sentinel),previous_end=0u;
    lease_end&=UINT32_C(0x1fffffff);
    for(uint32_t i=0u;;i++) {
        if(node==sentinel) return f;
        if(i==KUI_TOY_POOL_WATCH_BLOCKS) {f.status=1u;return f;}
        uint32_t at=node&UINT32_C(0x1fffffff);
        if((node&31u) || at<begin ||
           at-begin>=heap_bytes || at<previous_end) {f.status=node?node:2u;return f;}
        uint32_t units=kui_toy_pool_watch_word(node+4u);
        if(!units || units>(heap_bytes-(at-begin))/32u) {f.status=node?node:2u;return f;}
        uint32_t bytes=units*32u;
        f.total+=bytes;++f.blocks;
        if(bytes>f.largest) f.largest=bytes;
        if(at==lease_end) f.after=bytes;
        previous_end=at+bytes;
        node=kui_toy_pool_watch_word(node);
    }
}
#endif
#endif
