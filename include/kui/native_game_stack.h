/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_GAME_STACK_H
#define KUI_NATIVE_GAME_STACK_H
#include <stdbool.h>
#include <stdint.h>
#include "kui/native_top_stack.h"
/* docs/cdda-magforce-stack-spec.md, section 2. The CD music reader's stage
 * (KUI_NATIVE_GAME_STACK) also admits a caller's stack at the first heap call
 * in this launch's game window: from 0x100 above the loaded file's end up to
 * the pool's start or the stage's start, whichever is lower (MagForce Racing
 * moves its stack into an array in its own cleared data). For that one call
 * the stage sets the SCI low hook's two second-window words to the window.
 * Shared with the host test (tests/test_native_game_stack.py), which runs
 * these against the reference model
 * (docs/evidence/cdda-magforce-stack-2026-12-11/window_rule.py). Physical
 * addresses; a stack pointer in any alias. */
#define KUI_NATIVE_GAME_STACK_MARGIN UINT32_C(0x100)
#define KUI_NATIVE_GAME_STACK_NONE_LOW UINT32_C(0xffffffff)
#define KUI_NATIVE_GAME_STACK_NONE_HIGH UINT32_C(0)

/* The window's low end, or 0xffffffff (no stack pointer is above it).
 * clear_begin and clear_end: what this launch's leftover clear recorded (the
 * loaded file's end and the stage's start). */
static inline uint32_t kui_native_game_stack_low(uint32_t clear_begin,uint32_t clear_end) {
    uint32_t c=clear_begin&UINT32_C(0x1fffffff),e=clear_end&UINT32_C(0x1fffffff);
    if(c<=(KUI_RETAIL_EXEC_ADDRESS&UINT32_C(0x1fffffff)) || c>=e ||
       e!=(KUI_RETAIL_STAGE_ADDRESS&UINT32_C(0x1fffffff))) return KUI_NATIVE_GAME_STACK_NONE_LOW;
    return (c+KUI_NATIVE_GAME_STACK_MARGIN+3u)&~UINT32_C(3);
}
/* The window's high end, or 0 (no stack pointer is below it). pool and bytes:
 * the pool as K-UI's record names it, which the hook then requires. */
static inline uint32_t kui_native_game_stack_high(uint32_t clear_end,uint32_t pool,uint32_t bytes) {
    uint32_t e=clear_end&UINT32_C(0x1fffffff),b=pool&UINT32_C(0x1fffffff);
    if(e!=(KUI_RETAIL_STAGE_ADDRESS&UINT32_C(0x1fffffff)) || b<UINT32_C(0x0c000000) ||
       b>=UINT32_C(0x0d000000) || bytes>UINT32_C(0x0d000000)-b) return KUI_NATIVE_GAME_STACK_NONE_HIGH;
    return b<e?b:e;
}
/* This launch's window from its two ends, or none: on the other low reader
 * (sci false: its hook has no second check), for a launch bound to one of the
 * two reviewed plans (plan true: the hooked call is a borrowed start-up call
 * into a reviewed arena), and when the low end is above the high end. */
static inline struct kui_native_stack_window kui_native_game_stack_window(uint32_t low,uint32_t high,
        bool sci,bool plan) {
    if(!sci || plan || low>high)
        return (struct kui_native_stack_window){KUI_NATIVE_GAME_STACK_NONE_LOW,KUI_NATIVE_GAME_STACK_NONE_HIGH};
    return (struct kui_native_stack_window){low,high};
}
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_heap.h"
/* Centipede moves R15 to cleared storage in the prefix before reserving
 * its heap. Only the observed first call gets one physical SP. The
 * original game, IP and top windows remain unchanged for other calls. */
static inline struct kui_native_stack_window kui_native_f3_window(
        struct kui_native_stack_window game,const struct kui_vmu_native_discovery *d,
        const struct kui_vmu_native_heap_call *call,uint32_t clear_begin,uint32_t clear_end,
        bool sci,bool plan) {
    if(!sci || plan || clear_begin!=0x8c33d944u || clear_end!=KUI_RETAIL_STAGE_ADDRESS ||
       d->family!=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 || d->load_address!=0x8c010000u ||
       d->lock_cell!=0x8c021c64u || call->call!=0x8c066c6eu || call->return_pr!=0x8c066c72u ||
       call->entry_begin!=0x8c31d960u || call->entry_bytes!=0xce26a0u || !kui_native_f3_start(d))
        return game;
    return (struct kui_native_stack_window){0x0c29d19cu,0x0c29d19cu};
}
#endif
/* The put-back's window: the game window when it holds sp, otherwise
 * today's choice (kui_native_putback_window). */
static inline struct kui_native_stack_window kui_native_game_putback_window(uint32_t sp,
        struct kui_native_stack_window game) {
    if(kui_native_stack_in(sp,game.low,game.high)) return game;
    return kui_native_putback_window(sp);
}
#endif
