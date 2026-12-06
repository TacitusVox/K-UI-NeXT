/* SPDX-License-Identifier: GPL-3.0-only */
/* The pool-watch test (docs/cdda-sakatsuku-pool-watch.md), stage side. In
 * the test reader only (TOY_POOL_WATCH), in place of the Evolution fault
 * install, after the SDK hooks are published.
 *
 * Write a 12-byte veneer over the tail32 allocate body's failure tail at
 * +0x94 to the worker's pool-watch gateway, then call the original allocate
 * once with the pool's whole size, which cannot fit. The stage's marks in
 * R8/R9 make the gateway hand the units back in R1 and replay the tail, so
 * allocate returns 0 to this call. Any game's failure later stops on the
 * worker's page. Any mismatch here stops the install with its own page:
 *   9/50 not a tail32 allocator, an arena lease, or IMASK not 15;
 *   9/51 the tail or its mask halfword is not the reviewed bytes;
 *   9/52 the veneer could not be encoded or did not read back;
 *   9/53 allocate returned other than 0;
 *   9/54 the gateway did not hand back the units asked, or a mark changed;
 *   9/55 the lease no longer checks after the call;
 *   9/56 the free list's walk, after the install's last line, stopped short. */
#if KUI_NATIVE_PHYSICAL_DISC || !KUI_VMU_NATIVE_PERSISTENT_PROBE
#error "The pool watch belongs to the native CD music reader's stage only"
#endif
#include "kui/toy_pool_watch.h"
#include "kui/vmu_native_patch.h"
#include <string.h>

extern void kui_native_passive_publish(uint32_t,uint32_t);

static void __attribute__((noipa)) native_pool_watch_install(
    const struct kui_vmu_native_passive_exports *e,const struct kui_vmu_native_heap_lease *lease) {
    /* Words 74-79 of heap_bottom_allocate_words: stc sr,r3; mov r7,r0;
     * mov.w @(0xe0,pc),r2 (release+0xAE); and #15,r0; shll2 r0; and r2,r3. */
    static const uint16_t tail[6]={0x0302u,0x6073u,0x9270u,0xc90fu,0x4008u,0x2329u};
    const uint32_t at=native_heap.allocate+KUI_TOY_POOL_WATCH_TAIL;
    uint16_t patch[6];uint32_t sr;
    __asm__ volatile("stc sr,%0":"=r"(sr)::"memory");
    if(native_arena || native_heap.family!=KUI_VMU_NATIVE_HEAP_TAIL32 || ((sr>>4)&15u)!=15u)
        native_report(9u,0x50u);
    if(memcmp((const void *)(uintptr_t)at,tail,sizeof(tail)) ||
       *(const volatile uint16_t *)(uintptr_t)(native_heap.release+0xaeu)!=UINT16_C(0xff0f))
        native_report(9u,0x51u);
    if(!kui_vmu_native_patch_encode(at,e->allocation_failure_hook,patch)) native_report(9u,0x52u);
    memcpy((void *)(uintptr_t)at,patch,sizeof(patch));
    kui_native_passive_publish(at,at+sizeof(patch));
    if(memcmp((const void *)(uintptr_t)(at|UINT32_C(0x20000000)),patch,sizeof(patch)))
        native_report(9u,0x52u);
    /* The self-test. The body's units: (bytes+31)/32 plus the header. */
    const uint32_t units=(lease->heap_bytes+31u)/32u+1u;
    register uint32_t r0 __asm__("r0");
    register uint32_t r1 __asm__("r1");
    register uint32_t r2 __asm__("r2")=native_heap.allocate;
    register uint32_t r4 __asm__("r4")=lease->heap_bytes;
    register uint32_t r8 __asm__("r8")=KUI_TOY_POOL_WATCH_MARK;
    register uint32_t r9 __asm__("r9")=~(uint32_t)KUI_TOY_POOL_WATCH_MARK;
    __asm__ volatile("jsr @%2\n\tnop"
        :"=r"(r0),"=r"(r1),"+r"(r2),"+r"(r4),"+r"(r8),"+r"(r9)
        ::"r3","r5","r6","r7","pr","t","macl","mach","memory");
    const uint32_t returned=r0,handed=r1,mark=r8,complement=r9;
    if(returned) native_report(9u,0x53u);
    if(handed!=units || mark!=KUI_TOY_POOL_WATCH_MARK ||
       complement!=~(uint32_t)KUI_TOY_POOL_WATCH_MARK) native_report(9u,0x54u);
    if(!kui_vmu_native_heap_lease_valid(lease,native_read,NULL,1u)) native_report(9u,0x55u);
}
/* After the install's last line (COLD 45), when no more stage work runs:
 * walk the free list as the game will find it, then show the READY line. */
static void __attribute__((noipa)) native_pool_watch_ready(const struct kui_vmu_native_heap_lease *lease) {
    const struct kui_toy_pool_watch_free f=kui_toy_pool_watch_walk(native_heap.sentinel,
        lease->begin,lease->heap_bytes,lease->header+lease->units*32u);
    if(f.status) native_report(9u,0x56u);
    retail_display_values("POOL WATCH READY FREE BIG",(uint32_t[2]){f.total,f.largest},2u);
}
