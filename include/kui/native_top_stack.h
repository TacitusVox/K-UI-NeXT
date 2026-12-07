/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_TOP_STACK_H
#define KUI_NATIVE_TOP_STACK_H
#include <stdbool.h>
#include <stdint.h>
#include "kui/vmu_native_startup_stack.h"
/* docs/cdda-unreal-stack.md. The CD music reader's stage (KUI_NATIVE_TOP_STACK)
 * admits the caller's stack at the first heap call in the IP window, as every
 * reader does, or in the top window (Unreal Tournament moves its whole stack
 * below 8D000000 first). The top window needs the game's pool to end at or
 * below the relay stack's top, so the pool, the lease, the stage and the low
 * reader all lie below the game's stack. Shared with the host test
 * (tests/test_native_top_stack.py). Physical addresses; sp in any alias. */
#define KUI_NATIVE_TOP_STACK_POOL_END (KUI_RETAIL_STAGE_STACK & 0x1fffffffu)

static inline bool kui_native_stack_in(uint32_t sp,uint32_t low,uint32_t high) {
    uint32_t p=sp&UINT32_C(0x1fffffff);
    return !(sp&3u) && p>=low && p<=high;
}
/* The installers' check: begin and bytes are the pool (or arena) as the
 * game's call names it. */
static inline bool kui_native_owner_stack_ok(uint32_t sp,uint32_t begin,uint32_t bytes) {
    if(kui_native_stack_in(sp,KUI_VMU_NATIVE_OWNER_STACK_LOW,KUI_VMU_NATIVE_OWNER_STACK_HIGH))
        return true;
    uint32_t b=begin&UINT32_C(0x1fffffff);
    return kui_native_stack_in(sp,KUI_VMU_NATIVE_TOP_STACK_LOW,KUI_VMU_NATIVE_TOP_STACK_HIGH) &&
        b<=KUI_NATIVE_TOP_STACK_POOL_END && bytes<=KUI_NATIVE_TOP_STACK_POOL_END-b;
}
/* The put-back's window: the top window when it holds sp, otherwise the IP
 * window, whose own check then decides (include/kui/stage_hook_putback.h). */
struct kui_native_stack_window {uint32_t low,high;};
static inline struct kui_native_stack_window kui_native_putback_window(uint32_t sp) {
    if(kui_native_stack_in(sp,KUI_VMU_NATIVE_TOP_STACK_LOW,KUI_VMU_NATIVE_TOP_STACK_HIGH))
        return (struct kui_native_stack_window){KUI_VMU_NATIVE_TOP_STACK_LOW,KUI_VMU_NATIVE_TOP_STACK_HIGH};
    return (struct kui_native_stack_window){KUI_VMU_NATIVE_OWNER_STACK_LOW,KUI_VMU_NATIVE_OWNER_STACK_HIGH};
}
#endif
