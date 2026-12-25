/* SPDX-License-Identifier: GPL-3.0-only */
/* Relocated observer. The read-only bridge also returns to the original
 * consumer after validated synthetic replies have been published. */
#define JOIN_I(a,b) a##b
#define JOIN(a,b) JOIN_I(a,b)
#define C(name) JOIN(__USER_LABEL_PREFIX__,name)
#if KUI_TOY_POOL_WATCH
#include "kui/toy_pool_watch.h"
#endif
#if KUI_VMU_NATIVE_CACHED_CODE
/* The reservation/export symbols retain P2. Every runtime C entry shares
 * one P1 stack alias, including failure-only entries: stale dirty P1 frames
 * must never be allowed to overwrite a later live P2 diagnostic frame. */
#define RUNTIME_STACK_TOP (__vmu_native_worker_stack_top-0x20000000)
#else
#define RUNTIME_STACK_TOP __vmu_native_worker_stack_top
#endif
    .text
    .align 2
    .global C(kui_vmu_native_passive_submit_hook)
    .type C(kui_vmu_native_passive_submit_hook),@function
C(kui_vmu_native_passive_submit_hook):
    /* R0 is dead at the exact admitted SDK patch site. */
    mov.l r1,@-r15
    stc sr,r1
    mov.l r1,@-r15
    mov r1,r0
    or #0xf0,r0
    ldc r0,sr
    mov.l r2,@-r15
    mov.l r3,@-r15
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    mov.l r8,@-r15
    mov.l r9,@-r15
    mov.l r10,@-r15
    mov.l r11,@-r15
    mov.l r12,@-r15
    mov.l r13,@-r15
    mov.l r14,@-r15
    sts.l pr,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    stc.l gbr,@-r15
    mov r15,r4
    mov.l .Lsubmit_stack,r15
    mov.l r4,@-r15
#if KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION
    /* A completed Maple DMA remains masked during the original SDK tail
     * only for the admitted inherited IMASK6/15 contract. Refuse before
     * starting hardware, while the complete first frame is still live. */
    mov r4,r0
    add #68,r0
    mov.l @r0,r0
    and #0xf0,r0
    cmp/eq #0x60,r0
    bt .Lsubmit_post_start_mask_ok
    xor #0xf0,r0
    tst r0,r0
    bt .Lsubmit_post_start_mask_ok
    mov.l .Lsubmit_post_start_refused,r0
    jmp @r0
    nop
.Lsubmit_post_start_mask_ok:
#endif
    /* Retain the original unused target literal in the delay control so
     * linking does not discard the bypassed C body or its private state. */
#if KUI_NATIVE_MAPLE_DELAY_ISOLATION && !KUI_NATIVE_MAPLE_DELAY_COMPLETE_ONLY_ISOLATION && !KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION
    mov.l .Lsubmit_delay_visit,r0
    jsr @r0
#else
    mov.l .Lsubmit_visit,r0
#if KUI_NATIVE_MAPLE_BYPASS_ISOLATION
    nop
#else
    jsr @r0
#endif
#endif
    nop
    mov.l @r15,r15
    ldc.l @r15+,gbr
    lds.l @r15+,macl
    lds.l @r15+,mach
    lds.l @r15+,pr
    mov.l @r15+,r14
    mov.l @r15+,r13
    mov.l @r15+,r12
    mov.l @r15+,r11
    mov.l @r15+,r10
    mov.l @r15+,r9
    mov.l @r15+,r8
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    mov.l @r15+,r3
    mov.l @r15+,r2
#if KUI_NATIVE_EARLY_SDK
#if KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION
#error "pd 1.09's submit tail has no post-start isolation block"
#endif
    /* docs/cdda-early-sdk-spec.md 3.7: R0 and R1 are still free here and
     * the SR restore below puts T back. Arm sets the word for pd 1.09. */
    mov.l .Lsubmit_pd109,r0
    mov.l @r0,r0
    tst r0,r0
    bf .Lsubmit_pd109_tail
#endif
    mov.l @r15+,r0
    mov.l @r15+,r1
    /* Every frame word has been consumed before inherited IRQ admission. */
    ldc r0,sr
    nop
    nop
    nop
    nop
    /* Replay all six overwritten instructions, exactly one MDST store. */
    mov.l .Lregister_offset,r0
    mov.l @r14,r3
    mov.l @(r0,r3),r2
    mov.l r12,@(24,r2)
#if KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION
    /* The original MDST store above has already launched the unchanged
     * chain. Save a fresh submit frame before the timer call. R0 is dead:
     * the original pending-offset load below overwrites it immediately. */
    mov.l r1,@-r15
    stc sr,r1
    mov.l r1,@-r15
    mov r1,r0
    or #0xf0,r0
    ldc r0,sr
    mov.l r2,@-r15
    mov.l r3,@-r15
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    mov.l r8,@-r15
    mov.l r9,@-r15
    mov.l r10,@-r15
    mov.l r11,@-r15
    mov.l r12,@-r15
    mov.l r13,@-r15
    mov.l r14,@-r15
    sts.l pr,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    stc.l gbr,@-r15
    mov r15,r4
    mov.l .Lsubmit_stack,r15
    mov.l r4,@-r15
    mov.l .Lsubmit_delay_visit,r0
    jsr @r0
    nop
    mov.l @r15,r15
    ldc.l @r15+,gbr
    lds.l @r15+,macl
    lds.l @r15+,mach
    lds.l @r15+,pr
    mov.l @r15+,r14
    mov.l @r15+,r13
    mov.l @r15+,r12
    mov.l @r15+,r11
    mov.l @r15+,r10
    mov.l @r15+,r9
    mov.l @r15+,r8
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    mov.l @r15+,r3
    mov.l @r15+,r2
    mov.l @r15+,r0
    mov.l @r15+,r1
    ldc r0,sr
    nop
    nop
    nop
    nop
#endif
    mov.l .Lpending_offset,r0
    mov.l @r14,r3
    mov.l r2,@-r15
    mov.l .Lresume_cell,r2
    mov.l @r2,r2
    jmp @r2
    mov.l @r15+,r2
    .align 2
.Lsubmit_stack: .long RUNTIME_STACK_TOP
#if KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION
.Lsubmit_visit: .long C(kui_vmu_native_passive_split_submit)
#else
.Lsubmit_visit: .long C(kui_vmu_native_passive_submit)
#endif
#if KUI_NATIVE_MAPLE_DELAY_ISOLATION && !KUI_NATIVE_MAPLE_DELAY_COMPLETE_ONLY_ISOLATION
.Lsubmit_delay_visit: .long C(kui_vmu_native_maple_delay_submit)
#endif
#if KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION
.Lsubmit_post_start_refused: .long C(kui_vmu_native_maple_post_start_refused)
#endif
.Lregister_offset: .long 0x10f4
.Lpending_offset: .long 0x0fd8
.Lresume_cell: .long C(kui_vmu_native_passive_resume)
#if KUI_NATIVE_EARLY_SDK
.Lsubmit_pd109: .long C(kui_vmu_native_passive_submit_pd109)
    /* pd 1.09's tail: replay its own six instructions at S (2 mod 4),
     * 904E 63E2 023E 12D6 904F E500, with exactly one MDST store. */
.Lsubmit_pd109_tail:
#if KUI_NATIVE_PD202
    /* Neither 0 nor 1: pd 2.02, and the word is its manager cell. */
    cmp/eq #1,r0
    bf .Lsubmit_pd202_tail
#endif
    mov.l @r15+,r0
    mov.l @r15+,r1
    ldc r0,sr
    nop
    nop
    nop
    nop
    mov.l .Lpd109_register_offset,r0
    mov.l @r14,r3
    mov.l @(r0,r3),r2
    mov.l r13,@(24,r2)
    mov.l .Lpd109_pending_offset,r0
    mov #0,r5
    mov.l r2,@-r15
    mov.l .Lpd109_resume_cell,r2
    mov.l @r2,r2
    jmp @r2
    mov.l @r15+,r2
    .align 2
.Lpd109_register_offset: .long 0x10ec
.Lpd109_pending_offset: .long 0x0fd0
.Lpd109_resume_cell: .long C(kui_vmu_native_passive_resume)
#endif
#if KUI_NATIVE_PD202
    /* pd 2.02's tail (docs/cdda-cleopatra-study.md 4.3): replay its own six
     * instructions at S (2 mod 4), D223 6322 9037 013E E301 1136, with
     * exactly one MDST store. R0 to R3 end as the window leaves them. */
.Lsubmit_pd202_tail:
    mov.l @r15+,r0
    mov.l @r15+,r1
    ldc r0,sr
    nop
    nop
    nop
    nop
    mov.l .Lpd202_manager_word,r2
    mov.l @r2,r2
    mov.l @r2,r3
    mov.l .Lpd202_register_offset,r0
    mov.l @(r0,r3),r1
    mov #1,r3
    mov.l r3,@(24,r1)
    mov.l r2,@-r15
    mov.l .Lpd202_resume_cell,r2
    mov.l @r2,r2
    jmp @r2
    mov.l @r15+,r2
    .align 2
.Lpd202_manager_word: .long C(kui_vmu_native_passive_submit_pd109)
.Lpd202_register_offset: .long 0x10f4
.Lpd202_resume_cell: .long C(kui_vmu_native_passive_resume)
#endif
    .size C(kui_vmu_native_passive_submit_hook),.-C(kui_vmu_native_passive_submit_hook)

    .align 2
    .global C(kui_vmu_native_passive_complete_hook)
    .type C(kui_vmu_native_passive_complete_hook),@function
C(kui_vmu_native_passive_complete_hook):
    /* Extra R0 at frame+76 does not change the shared frame member offsets. */
    mov.l r0,@-r15
    mov.l r1,@-r15
    stc sr,r1
    mov.l r1,@-r15
    mov r1,r0
    or #0xf0,r0
    ldc r0,sr
    mov.l r2,@-r15
    mov.l r3,@-r15
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    mov.l r8,@-r15
    mov.l r9,@-r15
    mov.l r10,@-r15
    mov.l r11,@-r15
    mov.l r12,@-r15
    mov.l r13,@-r15
    mov.l r14,@-r15
    sts.l pr,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    stc.l gbr,@-r15
    mov r15,r4
    mov.l .Lcomplete_stack,r15
#if KUI_VMU_NATIVE_READONLY_PROBE
    mov.l r4,@-r15
#endif
#if KUI_NATIVE_MAPLE_DELAY_ISOLATION && !KUI_NATIVE_MAPLE_DELAY_SUBMIT_ONLY_ISOLATION
    mov.l .Lcomplete_delay_visit,r0
    jsr @r0
#else
    mov.l .Lcomplete_visit,r0
#if KUI_NATIVE_MAPLE_BYPASS_ISOLATION
    nop
#else
    jsr @r0
#endif
#endif
    nop
#if KUI_VMU_NATIVE_READONLY_PROBE
    mov.l @r15,r15
    ldc.l @r15+,gbr
    lds.l @r15+,macl
    lds.l @r15+,mach
    lds.l @r15+,pr
    mov.l @r15+,r14
    mov.l @r15+,r13
    mov.l @r15+,r12
    mov.l @r15+,r11
    mov.l @r15+,r10
    mov.l @r15+,r9
    mov.l @r15+,r8
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    mov.l @r15+,r3
    mov.l @r15+,r2
    /* R3 becomes the original SDK consumer target below. Keep inherited
     * SR there while consuming R1/R0 and the final owner-stack words. */
    mov.l @r15+,r3
    mov.l @r15+,r1
    mov.l @r15+,r0
    ldc r3,sr
    nop
    nop
    nop
    nop
    mov.l .Lcomplete_consumer_cell,r3
    mov.l @r3,r3
    jmp @r3
    nop
#else
    /* A returned diagnostic callback cannot accidentally consume replies. */
    mov.l .Lcomplete_terminal,r0
    jmp @r0
    nop
#endif
    .align 2
.Lcomplete_stack: .long RUNTIME_STACK_TOP
.Lcomplete_visit: .long C(kui_vmu_native_passive_complete)
#if KUI_NATIVE_MAPLE_DELAY_ISOLATION && !KUI_NATIVE_MAPLE_DELAY_SUBMIT_ONLY_ISOLATION
.Lcomplete_delay_visit: .long C(kui_vmu_native_maple_delay_complete)
#endif
#if KUI_VMU_NATIVE_READONLY_PROBE
.Lcomplete_consumer_cell: .long C(kui_vmu_native_passive_consumer)
#else
.Lcomplete_terminal: .long C(kui_vmu_native_passive_terminal)
#endif
    .size C(kui_vmu_native_passive_complete_hook),.-C(kui_vmu_native_passive_complete_hook)

#if KUI_VMU_NATIVE_READONLY_PROBE
    /* The allocator's release entry writes R0 immediately. Inspect its
     * original R4 argument before replaying any allocator instructions. */
    .align 2
    .global C(kui_vmu_native_readonly_release_hook)
    .type C(kui_vmu_native_readonly_release_hook),@function
C(kui_vmu_native_readonly_release_hook):
    mov.l r1,@-r15
    stc sr,r1
    mov.l r1,@-r15
    mov r1,r0
    or #0xf0,r0
    ldc r0,sr
    mov.l r2,@-r15
    mov.l r3,@-r15
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    mov.l r8,@-r15
    mov.l r9,@-r15
    mov.l r10,@-r15
    mov.l r11,@-r15
    mov.l r12,@-r15
    mov.l r13,@-r15
    mov.l r14,@-r15
    sts.l pr,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    stc.l gbr,@-r15
    mov r15,r4
    mov.l .Lrelease_stack,r15
    mov.l r4,@-r15
    mov.l .Lrelease_check,r0
    jsr @r0
    nop
    mov.l @r15,r15
    ldc.l @r15+,gbr
    lds.l @r15+,macl
    lds.l @r15+,mach
    lds.l @r15+,pr
    mov.l @r15+,r14
    mov.l @r15+,r13
    mov.l @r15+,r12
    mov.l @r15+,r11
    mov.l @r15+,r10
    mov.l @r15+,r9
    mov.l @r15+,r8
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    mov.l @r15+,r3
    mov.l @r15+,r2
    mov.l @r15+,r0
    mov.l @r15+,r1
    /* Keep IRQ exclusion uninterrupted across validation and the original
     * allocator's mask establishment. R7 is overwritten by the reviewed
     * build's prologue (R5 by syMalloc2.01's, which saves its mask there);
     * temporarily preserve inherited SR in R7 to recover its old IMASK. */
    mov r0,r7
    or #0xf0,r0
    ldc r0,sr
    nop
    nop
    nop
    nop
    /* Replay the first six ops with their original input SR, without
     * unmasking: MOV R7,R0 supplies the value original STC would see. */
    mov r7,r0
    mov.l .Lrelease_mask,r3
    shlr2 r0
    shlr2 r0
    and #15,r0
    mov r0,r7
#if KUI_NATIVE_HEAP_V201
    /* syMalloc2.01 resumes with the saved mask in R5 (its release+0A is
     * mov r0,r5); each build reads only its own register from release+20.
     * It fills the pad before the literals, so the hook keeps its size. */
    mov r0,r5
#endif
    /* Witnessed original release+12..+19 establishes IMASK15. Include it
     * here and resume at+20, with exactly its original register state. */
    stc sr,r0
    and r3,r0
    or #0xf0,r0
    ldc r0,sr
    nop
    nop
    nop
    nop
    mov.l r2,@-r15
    mov.l .Lrelease_resume_cell,r2
    mov.l @r2,r2
    jmp @r2
    mov.l @r15+,r2
    .align 2
.Lrelease_stack: .long RUNTIME_STACK_TOP
.Lrelease_check: .long C(kui_vmu_native_readonly_release_check)
.Lrelease_mask: .long 0xffffff0f
.Lrelease_resume_cell: .long C(kui_vmu_native_readonly_release_resume)
    .size C(kui_vmu_native_readonly_release_hook),.-C(kui_vmu_native_readonly_release_hook)
#endif

#if KUI_NATIVE_HEAP_RESTART
#include "kui/native_heap_restart.h"
    /* docs/cdda-unreal-round-2.md 5.5: Unreal Tournament's second heap
     * start calls here through its second slot, on the game's stack. The
     * game's own code (its initializer, allocator and release) runs on that
     * stack; the checks run at this worker's stack top, only between those
     * calls, so they never meet the release hook's frames there. IMASK 15
     * is held from step 1 to step 9. R8 is this frame, R9/R10 the call's
     * R4/R5. The caller does not use R0. */
    .align 2
    .global C(kui_native_heap_restart_entry)
    .type C(kui_native_heap_restart_entry),@function
C(kui_native_heap_restart_entry):
    mov.l r8,@-r15
    mov.l r9,@-r15
    mov.l r10,@-r15
    mov.l r11,@-r15
    mov.l r12,@-r15
    mov.l r13,@-r15
    mov.l r14,@-r15
    sts.l pr,@-r15
    stc.l gbr,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    stc.l sr,@-r15
    stc sr,r0
    or #0xf0,r0
    ldc r0,sr
    mov r15,r8
    mov r4,r9
    mov r5,r10
    /* Step 2: the call (R4, R5, this frame's PR and the game's SP). */
    mov r4,r5
    mov r10,r6
    mov r8,r7
    bsr .Lrestart_check
    mov #2,r4
    /* Step 3: the six instructions under the initializer's patch, then
     * the rest of it. Its tail-called release reaches the release hook
     * (the exception, step 3a) and returns here. */
    mov.l .Lrestart_block,r1
    mov r9,r4
#if KUI_NATIVE_HEAP_RESTART_DIRECT
    /* docs/cdda-f1-later-round-2b-spec.md 3.5: the block's family word
     * (the record's bytes cell for DIRECT32, else 0; step 2 checked it
     * against the worker's record) picks the replay. */
    mov.l @(KUI_NATIVE_HEAP_RESTART_BYTES_CELL,r1),r2
    tst r2,r2
    bf .Lrestart_direct
#endif
    mov.l r14,@-r15
    mov r10,r14
    add #31,r4
    mov.l @(KUI_NATIVE_HEAP_RESTART_COPY_CELL,r1),r2
    mov.l @(KUI_NATIVE_HEAP_RESTART_BEGIN_CELL,r1),r3
    mov.l @(KUI_NATIVE_HEAP_RESTART_RESUME,r1),r1
    jsr @r1
    mov #-32,r5
    .global C(kui_native_heap_restart_return)
C(kui_native_heap_restart_return):
    /* Step 4 checks the pool and gives the temporary request; steps 5 and
     * 6 allocate it and the lease with the game's allocator, each checked
     * (5a, 6a); step 7 frees the temporary block through the release entry,
     * an ordinary free; step 8 checks the heap is as the first install
     * left it. */
    bsr .Lrestart_check
    mov #4,r4
    mov.l .Lrestart_block,r1
    mov.l @(KUI_NATIVE_HEAP_RESTART_ALLOCATE,r1),r1
    jsr @r1
    mov r0,r4
    mov r0,r5
    bsr .Lrestart_check
    mov #5,r4
    mov.l .Lrestart_block,r1
    mov.l @(KUI_NATIVE_HEAP_RESTART_ALLOCATE,r1),r1
    jsr @r1
    mov r0,r4
    mov r0,r5
    bsr .Lrestart_check
    mov #6,r4
    mov.l .Lrestart_block,r1
    mov.l @(KUI_NATIVE_HEAP_RESTART_RELEASE,r1),r1
    jsr @r1
    mov r0,r4
    bsr .Lrestart_check
    mov #8,r4
    /* Step 9: restore and return; SR last. */
    mov.l @r15+,r1
    lds.l @r15+,macl
    lds.l @r15+,mach
    ldc.l @r15+,gbr
    lds.l @r15+,pr
    mov.l @r15+,r14
    mov.l @r15+,r13
    mov.l @r15+,r12
    mov.l @r15+,r11
    mov.l @r15+,r10
    mov.l @r15+,r9
    mov.l @r15+,r8
    ldc r1,sr
    rts
    nop
    /* R4 the step, R5-R7 its words; R0 its answer. A failed check stops
     * on the worker's page and never returns. */
.Lrestart_check:
    sts pr,r11
    mov.l .Lrestart_stack,r15
    mov.l .Lrestart_step,r0
    jsr @r0
    nop
    mov r8,r15
    lds r11,pr
    rts
    nop
#if KUI_NATIVE_HEAP_RESTART_DIRECT
    /* Step 3, DIRECT32 (docs/cdda-f1-later-round-2b-spec.md 3.5): the six
     * instructions under the initializer's patch (R2 already holds the
     * bytes cell), then the rest of it from +0x0C with the call's R5. It
     * pushes R14 itself. Its tail-called release keeps PR, so the release
     * hook sees this return (step 3a) and comes back here. */
.Lrestart_direct:
    add #31,r4
    mov.l @(KUI_NATIVE_HEAP_RESTART_COPY_CELL,r1),r3
    mov #-32,r6
    mov.l @(KUI_NATIVE_HEAP_RESTART_BEGIN_CELL,r1),r7
    and r6,r4
    mov.l @(KUI_NATIVE_HEAP_RESTART_RESUME,r1),r1
    jsr @r1
    mov r10,r5
    .global C(kui_native_heap_restart_direct_return)
C(kui_native_heap_restart_direct_return):
    bra C(kui_native_heap_restart_return)
    nop
#endif
    .align 2
.Lrestart_block: .long C(kui_native_heap_restart_block)
.Lrestart_stack: .long RUNTIME_STACK_TOP
.Lrestart_step: .long C(kui_native_heap_restart_step)
    .size C(kui_native_heap_restart_entry),.-C(kui_native_heap_restart_entry)
#endif

    .align 2
    .global C(kui_vmu_native_passive_terminal)
    .type C(kui_vmu_native_passive_terminal),@function
C(kui_vmu_native_passive_terminal):
    stc sr,r0
    or #0xf0,r0
    ldc r0,sr
#if KUI_TOY_EXIT_STACK
    /* Diagnostic: keep the exit's return address and the game's stack
     * pointer for the page. The game never comes back here, so r1 is free. */
    mov.l .Lterminal_witness,r0
    sts pr,r1
    mov.l r1,@r0
    mov.l r15,@(4,r0)
#endif
    mov.l .Lterminal_stack,r15
    mov.l .Lterminal_report,r0
    jmp @r0
    nop
    .align 2
#if KUI_TOY_EXIT_STACK
.Lterminal_witness: .long C(kui_toy_exit_witness)
#endif
.Lterminal_stack: .long RUNTIME_STACK_TOP
.Lterminal_report: .long C(kui_vmu_native_passive_report)
    .size C(kui_vmu_native_passive_terminal),.-C(kui_vmu_native_passive_terminal)

#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    /* Failure-only ABI: R4 kind, R5 value, R6/R7 context. No owner stack
     * write or return path exists. All diagnostics run on private storage. */
    .align 2
    .global C(kui_vmu_native_runtime_fault_hook)
    .type C(kui_vmu_native_runtime_fault_hook),@function
C(kui_vmu_native_runtime_fault_hook):
    stc sr,r0
    or #0xf0,r0
    ldc r0,sr
    mov.l .Lruntime_fault_stack,r15
    mov.l .Lruntime_fault_report,r0
    jmp @r0
    nop
    .align 2
.Lruntime_fault_stack: .long RUNTIME_STACK_TOP
.Lruntime_fault_report: .long C(kui_vmu_native_runtime_fault)
    .size C(kui_vmu_native_runtime_fault_hook),.-C(kui_vmu_native_runtime_fault_hook)

#if KUI_TOY_POOL_WATCH
    /* The pool-watch test (docs/cdda-sakatsuku-pool-watch.md). The stage's
     * veneer at the tail32 allocate body's +0x94 reaches this entry, with
     * only R0 changed, when a search has found no block. There R5 holds the
     * units asked, R7 the caller's saved mask and PR the caller; IMASK is 15.
     * With the stage's marks in R8/R9 (its self-test), hand the units back
     * in R1 and replay the original tail: restore the caller's mask, return
     * 0. The tail's mask is a mov.w of release+0xAE, which the stage checks
     * reads 0xFF0F; here it is a long, the same value. Any other caller is a
     * game: stop on the worker's stack with the units, PR and SP. */
    .align 2
    .global C(kui_toy_pool_watch_hook)
    .type C(kui_toy_pool_watch_hook),@function
C(kui_toy_pool_watch_hook):
    mov.l .Lpool_watch_mark,r0
    cmp/eq r0,r8
    bf .Lpool_watch_stop
    not r0,r0
    cmp/eq r0,r9
    bf .Lpool_watch_stop
    mov r5,r1
    stc sr,r3
    mov r7,r0
    mov.l .Lpool_watch_mask,r2
    and #15,r0
    shll2 r0
    and r2,r3
    shll2 r0
    or r3,r0
    ldc r0,sr
    mov #0,r0
    add #4,r15
    rts
    mov.l @r15+,r14
.Lpool_watch_stop:
    mov r5,r4
    sts pr,r5
    mov r15,r6
    mov.l .Lpool_watch_stack,r15
    mov.l .Lpool_watch_fault,r0
    jmp @r0
    nop
    .align 2
.Lpool_watch_mark: .long KUI_TOY_POOL_WATCH_MARK
.Lpool_watch_mask: .long 0xffffff0f
.Lpool_watch_stack: .long RUNTIME_STACK_TOP
.Lpool_watch_fault: .long C(kui_toy_pool_watch_fault)
    .size C(kui_toy_pool_watch_hook),.-C(kui_toy_pool_watch_hook)
#else
    /* The exact Evolution malloc-failure block has the rounded request in
     * R14 and the saved owner caller at SP+4. The reviewed stage veneer
     * reaches this entry without modifying those inputs or SP. */
    .align 2
    .global C(kui_vmu_native_allocation_failure_hook)
    .type C(kui_vmu_native_allocation_failure_hook),@function
C(kui_vmu_native_allocation_failure_hook):
    mov r14,r5
    mov.l @(4,r15),r6
    mov r15,r7
    mov #1,r4
    mov.l .Lallocation_runtime_fault,r0
    jmp @r0
    nop
    .align 2
.Lallocation_runtime_fault: .long C(kui_vmu_native_runtime_fault_hook)
    .size C(kui_vmu_native_allocation_failure_hook),.-C(kui_vmu_native_allocation_failure_hook)
#endif
#endif

#if KUI_SMASH_NATIVE_MENU
    /* A low handoff caller owns its own stack, not this worker's guard span.
     * Preserve its C ABI before running the retirement proof on our existing
     * stack. No SR write, bank switch, FPU instruction or hardware access. */
    .text
    .align 2
    .global C(kui_smash_native_return_entry)
    .type C(kui_smash_native_return_entry),@function
C(kui_smash_native_return_entry):
    mov.l r8,@-r15
    sts.l pr,@-r15
    mov r15,r8
    /* Phase zero cannot overwrite a suspended transaction's worker frames.
     * Masking was done by the low caller; no producer may intervene between
     * this pure preflight and the full proof's repeated guard. */
    mov.l .Lsmash_return_preflight,r0
    jsr @r0
    nop
    cmp/eq #1,r0
    bf .Lsmash_return_restore
    mov.l .Lsmash_return_stack,r15
    mov.l .Lsmash_return_body,r0
    jsr @r0
    nop
.Lsmash_return_restore:
    mov r8,r15
    lds.l @r15+,pr
    mov.l @r15+,r8
    rts
    nop
    .align 2
.Lsmash_return_preflight: .long C(kui_smash_native_return_preflight)
.Lsmash_return_stack: .long RUNTIME_STACK_TOP-16
.Lsmash_return_body: .long C(kui_smash_native_return_retire)
    .size C(kui_smash_native_return_entry),.-C(kui_smash_native_return_entry)
    .pushsection .rodata.smash_native_return,"a"
    .align 2
    .global C(kui_smash_native_return_exports)
    .type C(kui_smash_native_return_exports),@object
C(kui_smash_native_return_exports):
    .long 0x4b535254,1,16,C(kui_smash_native_return_entry)
    .size C(kui_smash_native_return_exports),.-C(kui_smash_native_return_exports)
    .popsection
#endif

    .data
    .align 2
    .global C(kui_vmu_native_passive_resume)
    .type C(kui_vmu_native_passive_resume),@object
C(kui_vmu_native_passive_resume): .long 0
    .size C(kui_vmu_native_passive_resume),4
    .global C(kui_vmu_native_passive_consumer)
    .type C(kui_vmu_native_passive_consumer),@object
C(kui_vmu_native_passive_consumer): .long 0
    .size C(kui_vmu_native_passive_consumer),4
#if KUI_NATIVE_EARLY_SDK
    /* Nonzero for a pd 1.09 driver: the submit hook takes its own tail.
     * With KUI_NATIVE_PD202: 1 for that, or pd 2.02's manager cell. */
    .global C(kui_vmu_native_passive_submit_pd109)
    .type C(kui_vmu_native_passive_submit_pd109),@object
C(kui_vmu_native_passive_submit_pd109): .long 0
    .size C(kui_vmu_native_passive_submit_pd109),4
#endif
#if KUI_VMU_NATIVE_READONLY_PROBE
    .global C(kui_vmu_native_readonly_release_resume)
    .type C(kui_vmu_native_readonly_release_resume),@object
C(kui_vmu_native_readonly_release_resume): .long 0
    .size C(kui_vmu_native_readonly_release_resume),4
#endif
