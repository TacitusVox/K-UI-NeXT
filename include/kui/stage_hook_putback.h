/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_STAGE_HOOK_PUTBACK_H
#define KUI_STAGE_HOOK_PUTBACK_H
#include <stdbool.h>
#include <stdint.h>
/* docs/cdda-hook-putback.md. At the end of the relay the stage copies the
 * low area 8C004000..8C007E8F (the selected low reader, its variables as
 * armed, and the four guard words). The game's call into the hooked slot
 * reaches a stage entry first, which puts back what was changed and then
 * enters the reader's own heap hook. These are its rules, shared with the
 * host test (tests/test_stage_hook_putback.py):
 *  - a second entry: nothing;
 *  - the caller's stack pointer outside the reader's hook window: nothing;
 *  - the copy fails its checksum: nothing;
 *  - code, constants, padding and the guard: every word differing in RAM
 *    or in the CPU's view is written back;
 *  - the variables (their start up to the guard): only when a word of the
 *    armed control block or of the heap original's first four words (the
 *    layout's original_bytes; words 4-7 are Time Stalkers' deferred clear,
 *    written before the hook) differs; then every differing
 *    variable word. Otherwise disc calls before the hook may legitimately
 *    have changed some of them, and they are left as they are. */
#define KUI_PUTBACK_BASE UINT32_C(0x8c004000)
#define KUI_PUTBACK_GUARD UINT32_C(0x8c007e80)
#define KUI_PUTBACK_END UINT32_C(0x8c007e90)
#define KUI_PUTBACK_BYTES (KUI_PUTBACK_END-KUI_PUTBACK_BASE)
#define KUI_PUTBACK_WORDS (KUI_PUTBACK_BYTES/4u)
enum {
    KUI_PUTBACK_NOT_RUN=0,KUI_PUTBACK_INTACT=1,KUI_PUTBACK_RESTORED=2,
    KUI_PUTBACK_STACK=3,KUI_PUTBACK_COPY=4,KUI_PUTBACK_AGAIN=5
};
/* Addresses in the low area: the selected reader's variables' start, its
 * control block and its heap original (each with its byte count). */
struct kui_putback_layout {uint32_t variables,control,control_bytes,original,original_bytes;};
/* words: written in all; variables: of them, variable words; armed: the
 * armed words differed (the variables were put back); first and last:
 * the lowest and highest address written. */
struct kui_putback_result {uint32_t outcome,words,variables,armed,first,last;};

static inline bool kui_putback_layout_valid(const struct kui_putback_layout *l) {
    return !(l->variables&3u) && l->variables>KUI_PUTBACK_BASE && l->variables<KUI_PUTBACK_GUARD &&
        !(l->control&3u) && !(l->control_bytes&3u) && l->control_bytes &&
        l->control>=l->variables && l->control_bytes<=KUI_PUTBACK_GUARD-l->control &&
        !(l->original&3u) && !(l->original_bytes&3u) && l->original_bytes &&
        l->original>=l->variables && l->original_bytes<=KUI_PUTBACK_GUARD-l->original;
}
static inline bool kui_putback_stack_ok(uint32_t sp,uint32_t low,uint32_t high) {
    uint32_t p=sp&UINT32_C(0x1fffffff);
    return !(sp&3u) && p>=low && p<=high;
}
/* RAM first, then the CPU's view. */
static inline bool kui_putback_differs(const volatile uint32_t *cpu,const volatile uint32_t *ram,
        const volatile uint32_t *copy,uint32_t i) {
    uint32_t r=ram[i],c=cpu[i],want=copy[i];
    return r!=want || c!=want;
}
static inline bool kui_putback_range_differs(const volatile uint32_t *cpu,const volatile uint32_t *ram,
        const volatile uint32_t *copy,uint32_t address,uint32_t bytes) {
    for(uint32_t i=(address-KUI_PUTBACK_BASE)/4u,n=i+bytes/4u;i<n;++i)
        if(kui_putback_differs(cpu,ram,copy,i))return true;
    return false;
}
/* The words still differing in the regions the put-back covers. */
static inline uint32_t kui_putback_left(const volatile uint32_t *cpu,const volatile uint32_t *ram,
        const volatile uint32_t *copy,const struct kui_putback_layout *l,bool variables) {
    uint32_t left=0,vars=(l->variables-KUI_PUTBACK_BASE)/4u,guard=(KUI_PUTBACK_GUARD-KUI_PUTBACK_BASE)/4u;
    for(uint32_t i=0;i<KUI_PUTBACK_WORDS;++i) {
        if(!variables && i>=vars && i<guard)continue;
        if(kui_putback_differs(cpu,ram,copy,i))++left;
    }
    return left;
}
/* cpu: the low area as the CPU sees it (written through); ram: what RAM
 * holds; copy: the stage's copy. copy_ok is asked only when the window
 * holds. Nothing is written for any outcome but RESTORED. */
static inline void kui_putback_run(volatile uint32_t *cpu,const volatile uint32_t *ram,
        const volatile uint32_t *copy,const struct kui_putback_layout *l,
        uint32_t sp,uint32_t stack_low,uint32_t stack_high,bool again,
        bool (*copy_ok)(const volatile uint32_t *),struct kui_putback_result *r) {
    r->outcome=KUI_PUTBACK_INTACT;r->words=r->variables=r->armed=r->first=r->last=0;
    if(again) {r->outcome=KUI_PUTBACK_AGAIN;return;}
    if(!kui_putback_stack_ok(sp,stack_low,stack_high)) {r->outcome=KUI_PUTBACK_STACK;return;}
    if(!kui_putback_layout_valid(l) || !copy_ok(copy)) {r->outcome=KUI_PUTBACK_COPY;return;}
    bool armed=kui_putback_range_differs(cpu,ram,copy,l->control,l->control_bytes) ||
        kui_putback_range_differs(cpu,ram,copy,l->original,l->original_bytes);
    uint32_t vars=(l->variables-KUI_PUTBACK_BASE)/4u,guard=(KUI_PUTBACK_GUARD-KUI_PUTBACK_BASE)/4u;
    for(uint32_t i=0;i<KUI_PUTBACK_WORDS;++i) {
        bool variable=i>=vars && i<guard;
        if(variable && !armed)continue;
        if(!kui_putback_differs(cpu,ram,copy,i))continue;
        cpu[i]=copy[i];
        uint32_t at=KUI_PUTBACK_BASE+i*4u;
        if(!r->words)r->first=at;
        r->last=at;++r->words;
        if(variable)++r->variables;
    }
    r->armed=armed?1u:0u;
    if(r->words)r->outcome=KUI_PUTBACK_RESTORED;
}
#endif
