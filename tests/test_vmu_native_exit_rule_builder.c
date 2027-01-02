/* SPDX-License-Identifier: GPL-3.0-only */
/* The record builder's two passes of the exit check (K-UI's build:
 * KUI_NATIVE_EXIT_RULES). The SDK discoveries and both exit entry points are
 * authored stand-ins, so that only the builder's own decisions are under
 * test: which pass is called, with which rule bits and windows, and where no
 * second pass is allowed. The rules themselves are tested on authored
 * programs in test_vmu_native_exit.c and on the owner's programs in place.
 * docs/cdda-group-b-exit-study.md, "K-UI's check", items 2, 3 and 6. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#if !KUI_NATIVE_EXIT_RULES
#error "This test is for the build with the exit rules"
#endif
#define kui_vmu_native_discover_layout_prefixed fake_layout
#if KUI_NATIVE_LAYOUT_RULES
#define kui_vmu_native_discover_layout_rules fake_layout_rules
#endif
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY
#define kui_vmu_native_discover_layout_pd109 fake_layout_pd109
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
#define kui_vmu_native_discover_layout_pd107 fake_layout_pd107
#define kui_vmu_native_heap_discover_v101 fake_v101
#endif
#if defined(KUI_NATIVE_PD202_DISCOVERY) && KUI_NATIVE_PD202_DISCOVERY
#define kui_vmu_native_discover_layout_pd202 fake_layout_pd202
#endif
#define kui_vmu_native_heap_discover fake_heap
#define kui_vmu_native_heap_call_discover fake_call
#define kui_vmu_native_heap_reviewed_reinit fake_reviewed
#define kui_vmu_native_heap_start_row fake_start_row
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
#define kui_vmu_native_heap_restart_routine fake_routine
#endif
#define kui_vmu_native_heap_fixed_plan fake_fixed
#define kui_vmu_native_heap_arena_plan fake_arena
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
#define kui_vmu_native_heap_b1_arena_plan fake_b1_arena
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
#define kui_vmu_native_exit_discover_rally fake_rally
#define kui_vmu_native_exit_discover_mk_gold fake_mk_gold
#define kui_vmu_native_exit_discover_half fake_half
#endif
#endif
#if defined(KUI_NATIVE_EXIT_LEFTOVER) && KUI_NATIVE_EXIT_LEFTOVER
#define kui_vmu_native_exit_discover_leftover fake_leftover
#endif
#define kui_vmu_native_heap_metadata_valid fake_metadata
#define kui_vmu_native_early_p2_calls_valid fake_p2
#define kui_vmu_native_exit_literal_pool_valid fake_pool
#define kui_vmu_native_exit_discover_guarded fake_first
#define kui_vmu_native_exit_discover_rules fake_second
#define kui_vmu_native_exit_discover_proof fake_third
#define kui_vmu_native_heap_discover_v201 fake_v201
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
#define kui_vmu_native_early_p2_form2_call fake_form2
#endif
#include "../src/core/vmu_native_resolution_cache.c"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"exit rule builder failed at line %u\n",__LINE__);exit(1);}} while(0)
static const uint32_t load=UINT32_C(0x8c010000);
static struct {
    enum kui_vmu_native_heap_result heap;
    bool first_passes,deferred;
    uint32_t second_family; /* 0: the second pass refuses */
    unsigned first_calls,second_calls,first_windows,second_windows;
    uint32_t second_rules;
    /* The data-word proof pass: the family each of its two calls gives (0:
     * it refuses), and the bits each call was handed. */
    uint32_t third_family_plain,third_family_rules;
    unsigned third_calls,third_windows;
    uint32_t third_rules[2];
    /* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 3.3): what its scan
     * answers, how often it was called, and whether the record's metadata
     * check passes (it is false for every other test here). */
    enum kui_vmu_native_heap_result v201;unsigned v201_calls;bool metadata;
    /* The reviewed start-up pool rows (docs/cdda-f1-pool-table.md, 7.6
     * check 3): whether the ordinary call proof fails, the heap has no
     * slot, the reviewed second heap start gives the call, and the row
     * stand-in gives one; how often the row was asked. */
    bool call_fails,no_slot,reviewed_gives,row_gives;unsigned row_calls;
    /* The second start-up form (docs/cdda-f1-later-round-1b-spec.md 3.3):
     * an early P2 driver whose closed form holds (unless refused), and the
     * closed form's output that differs from the record (1 to 6: none). */
    bool form2,form2_refuses;unsigned form2_wrong;
    /* Roadsters' routine rows (docs/cdda-f1-later-round-2b-spec.md 3.3):
     * whether the stand-in gives the call, and how often it was asked. */
    bool routine_gives;unsigned routine_calls;
} io;
static const uint32_t submit=UINT32_C(0x8c010100),initializer=UINT32_C(0x8c010200),release_at=UINT32_C(0x8c010300);
bool fake_layout(const void *image,size_t n,uint32_t address,struct kui_vmu_native_discovery *d,
    struct kui_vmu_native_layout *l,const struct kui_sha256_prefix *source) {
    (void)source;
    *d=(struct kui_vmu_native_discovery){.version=KUI_VMU_NATIVE_DISCOVERY_VERSION,.bytes=sizeof(*d),
        .family=io.deferred||io.form2?KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1:KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,
        .image_bytes=(uint32_t)n,.load_address=address,.requirements=KUI_VMU_NATIVE_REQUIREMENTS,
        .submit=submit,.gate_register=12u};
    hash(image,n,d->image_sha256);
    *l=(struct kui_vmu_native_layout){.version=KUI_VMU_NATIVE_LAYOUT_VERSION,.bytes=sizeof(*l),
        .rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48,.inputs=1u,.initializer_call=address+0x80u+(io.deferred?44u:26u)};
    /* The second form's Maple call: 0x28 bytes after the row's call. */
    if(io.form2)l->initializer_call=address+0x90u+0x28u;
    return true;
}
#if KUI_NATIVE_LAYOUT_RULES
/* The layout rules (docs/cdda-groups-c-d-study.md, Round D-1): how often
 * they were asked for, and the rule the stand-in reports when they are. */
static unsigned layout_calls,layout_asked;
static uint32_t layout_gives,layout_passes;
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY
/* pd 1.09 (docs/cdda-early-sdk-spec.md 3.4): whether the layout proof
 * finds nothing, how often pd 1.09's discovery was called, and whether it
 * finds the driver. */
static bool layout_finds_none,pd109_finds;static unsigned pd109_calls;
#endif
bool fake_layout_rules(const void *image,size_t n,uint32_t address,struct kui_vmu_native_discovery *d,
    struct kui_vmu_native_layout *l,const struct kui_sha256_prefix *source,uint32_t rules,uint32_t *rule) {
    ++layout_calls;if(rules)++layout_asked;layout_passes=rules;
    if(rule)*rule=rules?layout_gives:0u;
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY
    if(layout_finds_none) {if(rule)*rule=0u;return false;}
#endif
    return fake_layout(image,n,address,d,l,source);
}
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY
bool fake_layout_pd109(const void *image,size_t n,uint32_t address,struct kui_vmu_native_discovery *d,
    struct kui_vmu_native_layout *l,const struct kui_sha256_prefix *source) {
    ++pd109_calls;
    if(!pd109_finds || !fake_layout(image,n,address,d,l,source))return false;
    d->family=KUI_VMU_NATIVE_FAMILY_PD109_V1;return true;
}
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
/* pd 1.07 (docs/cdda-early-sdk-pd107-spec.md 3.6): how often its discovery
 * was called, and whether it finds the driver. */
static bool pd107_finds;static unsigned pd107_calls;
bool fake_layout_pd107(const void *image,size_t n,uint32_t address,struct kui_vmu_native_discovery *d,
    struct kui_vmu_native_layout *l,const struct kui_sha256_prefix *source,uint32_t rules,uint32_t *rule) {
    /* Round 4's layout rule D2 for family 5 (its spec 3.5): the arguments
     * taken, never a rule applied here. */
    (void)rules;(void)rule;
    ++pd107_calls;
    if(!pd107_finds || !fake_layout(image,n,address,d,l,source))return false;
    d->family=KUI_VMU_NATIVE_FAMILY_PD107_V1;return true;
}
#endif
#endif
#if defined(KUI_NATIVE_PD202_DISCOVERY) && KUI_NATIVE_PD202_DISCOVERY
/* pd 2.02 (docs/cdda-cleopatra-study.md 4.4): how often its discovery was
 * called, and whether it finds the driver, whose submit is at 2 mod 4. */
static bool pd202_finds;static unsigned pd202_calls;
bool fake_layout_pd202(const void *image,size_t n,uint32_t address,struct kui_vmu_native_discovery *d,
    struct kui_vmu_native_layout *l,const struct kui_sha256_prefix *source) {
    ++pd202_calls;
    if(!pd202_finds || !fake_layout(image,n,address,d,l,source))return false;
    d->family=KUI_VMU_NATIVE_FAMILY_PD202_V1;d->submit=submit+2u;d->gate_register=3u;return true;
}
#define SUBMIT (submit+(pd202_calls && pd202_finds?2u:0u))
#else
#define SUBMIT submit
#endif
static unsigned heap_calls;
enum kui_vmu_native_heap_result fake_heap(const void *image,size_t n,uint32_t address,
    struct kui_vmu_native_heap *h) {
    (void)image;++heap_calls;
    if(io.heap!=KUI_VMU_NATIVE_HEAP_FOUND)return io.heap;
    *h=(struct kui_vmu_native_heap){.version=KUI_VMU_NATIVE_HEAP_VERSION,.bytes=sizeof(*h),
        .family=KUI_VMU_NATIVE_HEAP_TAIL32,.layout=KUI_VMU_NATIVE_HEAP_DISPATCH2,.image_bytes=(uint32_t)n,
        .load=address,.initializer=initializer,.initializer_slot=io.no_slot?0u:address+0x40u,.release=release_at};
    return KUI_VMU_NATIVE_HEAP_FOUND;
}
/* The reviewed second heap start (docs/cdda-unreal-round-1.md) is keyed by
 * an exact image digest; no authored program here carries one, so its
 * stand-in admits none and the builder's decisions stay as they were. */
static unsigned reviewed_calls;
bool fake_reviewed(const void *image,size_t n,uint32_t base,const uint8_t sha256[32],
    struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *c) {
    (void)image;(void)sha256;++reviewed_calls;
    if(!io.reviewed_gives)return false;
    *h=(struct kui_vmu_native_heap){.version=KUI_VMU_NATIVE_HEAP_VERSION,.bytes=sizeof(*h),
        .family=KUI_VMU_NATIVE_HEAP_TAIL32,.layout=KUI_VMU_NATIVE_HEAP_DISPATCH2,.image_bytes=(uint32_t)n,
        .load=base,.initializer=initializer,.initializer_slot=base+0x40u,.release=release_at};
    *c=(struct kui_vmu_native_heap_call){.load=load+0x80u-12u,.call=load+0x80u,.return_pr=load+0x84u,
        .entry_begin=UINT32_C(0x8c800000),.entry_bytes=0x100000u};
    return true;
}
/* The start-up pool row's stand-in: asked only where the ordinary call
 * proof failed, with the program's own image and hash. */
bool fake_start_row(const void *image,size_t n,const uint8_t sha256[32],const struct kui_vmu_native_heap *h,
    struct kui_vmu_native_heap_call *c) {
    ++io.row_calls;
    uint8_t whole[32];hash(image,n,whole);
    CHECK(!memcmp(whole,sha256,32u) && h->initializer_slot);
    if(!io.row_gives)return false;
    *c=(struct kui_vmu_native_heap_call){.load=load+0x90u-(io.form2?2u:12u),.call=load+0x90u,.return_pr=load+0x94u,
        .entry_begin=UINT32_C(0x8c900000),.entry_bytes=0x200000u};
    return true;
}
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* The routine rows' stand-in: asked only where the ordinary call proof and
 * the start row found no call, with the program's own image and hash. */
bool fake_routine(const void *image,size_t n,const uint8_t sha256[32],const struct kui_vmu_native_heap *h,
    struct kui_vmu_native_heap_call *c) {
    ++io.routine_calls;
    uint8_t whole[32];hash(image,n,whole);
    CHECK(!memcmp(whole,sha256,32u) && h->initializer_slot);
    if(!io.routine_gives)return false;
    *c=(struct kui_vmu_native_heap_call){.load=load+0xa0u-12u,.call=load+0xa0u,.return_pr=load+0xa4u,
        .entry_begin=UINT32_C(0x8ca00000),.entry_bytes=0x300000u};
    return true;
}
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* The second form's closed form: the heap stand-in's slot and word, and the
 * row stand-in's call and pool, one of them changed where asked. */
bool fake_form2(const void *image,size_t n,const struct kui_vmu_native_discovery *d,uint32_t out[6]) {
    (void)image;(void)n;
    if(!io.form2 || io.form2_refuses || d->family!=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1)return false;
    const uint32_t f[6]={load+0x40u,0u,load+0x8eu,load+0x90u,UINT32_C(0x8c900000),0x200000u};
    for(unsigned i=0;i<6u;i++)out[i]=f[i]+(io.form2_wrong==i+1u?32u:0u);
    return true;
}
#endif
bool fake_call(const void *image,size_t n,const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *c) {
    (void)image;(void)n;(void)h;
    if(io.call_fails)return false;
    *c=(struct kui_vmu_native_heap_call){.load=load+0x80u-12u,.call=load+0x80u,.return_pr=load+0x84u,
        .entry_begin=UINT32_C(0x8c800000),.entry_bytes=0x100000u};
    return true;
}
bool fake_fixed(const void *image,size_t n,const uint8_t sha[32],const struct kui_vmu_native_heap *h,
    struct kui_vmu_native_heap_call *c,struct kui_vmu_native_heap_fixed_hook *hook) {
    (void)image;(void)n;(void)sha;(void)h;(void)c;(void)hook;return false;
}
bool fake_arena(const void *image,size_t n,const uint8_t sha[32],uint32_t address,struct kui_vmu_native_heap *h,
    struct kui_vmu_native_heap_call *c,struct kui_vmu_native_heap_fixed_hook *hook) {
    (void)image;(void)sha;(void)hook;
    *h=(struct kui_vmu_native_heap){.version=KUI_VMU_NATIVE_HEAP_VERSION,.bytes=sizeof(*h),
        .family=KUI_VMU_NATIVE_HEAP_ARENA,.image_bytes=(uint32_t)n,.load=address,.initializer_slot=address+0x40u};
    *c=(struct kui_vmu_native_heap_call){.load=load+0x80u-12u,.call=load+0x80u,.return_pr=load+0x84u,
        .entry_begin=UINT32_C(0x8c800000),.entry_bytes=0x100000u};
    return true;
}
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
/* Round B1's table (docs/cdda-b1-build-spec.md 4): whether it has a row for
 * the program, and how often it was asked, always before the pool scan. */
static bool b1_row;static unsigned b1_calls;
bool fake_b1_arena(const void *image,size_t n,const uint8_t sha[32],uint32_t address,struct kui_vmu_native_heap *h,
    struct kui_vmu_native_heap_call *c,struct kui_vmu_native_heap_fixed_hook *hook) {
    uint8_t whole[32];hash(image,n,whole);
    CHECK(!memcmp(whole,sha,32u) && !heap_calls);++b1_calls;
    if(!b1_row)return false;
    CHECK(fake_arena(image,n,sha,address,h,c,hook));
    c->entry_begin=UINT32_C(0x8cd59000);c->entry_bytes=0x47000u;return true;
}
#endif
bool fake_metadata(const struct kui_vmu_native_heap *h) {(void)h;return io.metadata;}
#if KUI_NATIVE_HEAP_V201
enum kui_vmu_native_heap_result fake_v201(const void *image,size_t n,uint32_t address,
    struct kui_vmu_native_heap *h) {
    (void)image;++io.v201_calls;
    /* What a refused scan leaves is not the builder's to take. */
    memset(h,0x5a,sizeof(*h));
    if(io.v201!=KUI_VMU_NATIVE_HEAP_FOUND)return io.v201;
    *h=(struct kui_vmu_native_heap){.version=KUI_VMU_NATIVE_HEAP_VERSION,.bytes=sizeof(*h),
        .family=KUI_VMU_NATIVE_HEAP_V201,.layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V201,.image_bytes=(uint32_t)n,
        .load=address,.initializer=initializer,.initializer_slot=address+0x40u,.release=release_at};
    return KUI_VMU_NATIVE_HEAP_FOUND;
}
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
/* syMalloc 1.01's scan: its answer and how often it was called. Its
 * release sits at 2 mod 4. */
static enum kui_vmu_native_heap_result v101_answer;static unsigned v101_calls;
static const uint32_t release_v101=UINT32_C(0x8c010322);
enum kui_vmu_native_heap_result fake_v101(const void *image,size_t n,uint32_t address,
    struct kui_vmu_native_heap *h) {
    (void)image;++v101_calls;
    memset(h,0x5a,sizeof(*h));
    if(v101_answer!=KUI_VMU_NATIVE_HEAP_FOUND)return v101_answer;
    *h=(struct kui_vmu_native_heap){.version=KUI_VMU_NATIVE_HEAP_VERSION,.bytes=sizeof(*h),
        .family=KUI_VMU_NATIVE_HEAP_V101,.layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V101,.image_bytes=(uint32_t)n,
        .load=address,.initializer=initializer,.initializer_slot=address+0x40u,.release=release_v101};
    return KUI_VMU_NATIVE_HEAP_FOUND;
}
#endif
bool fake_p2(const void *image,size_t n,const struct kui_vmu_native_discovery *d,uint32_t call,uint32_t maple) {
    (void)image;(void)n;(void)d;(void)call;(void)maple;return true;
}
bool fake_pool(const void *image,size_t n,const struct kui_vmu_native_exit *e) {(void)image;(void)n;(void)e;return false;}
static void exits(struct kui_vmu_native_exit *out,size_t n,uint32_t family) {
    *out=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(*out),.family=family,
        .load=load,.image_bytes=(uint32_t)n,.count=3u,
        .entries={load+0x400u,load+0x400u+(family==12u?54u:family==26u?58u:48u),load+0x500u,0u},.exec_thunk=load+0x500u+106u};
    if(family==12u || family==26u) {out->count=2u;out->entries[2]=out->exec_thunk=0u;}
}
/* syMalloc 1.01's release (pd 1.07), at 2 mod 4; no other heap has it. */
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
#define RELEASE_V101 release_v101
#else
#define RELEASE_V101 release_at
#endif
static void windows_checked(const struct kui_vmu_native_patch_window *w,size_t count) {
    if(count==1u) {CHECK(w[0].begin==SUBMIT && w[0].bytes==12u);return;}
    CHECK(count==3u && w[0].begin==SUBMIT && w[0].bytes==12u && w[1].begin==initializer && w[1].bytes==12u &&
        (w[2].begin==release_at || w[2].begin==RELEASE_V101) && w[2].bytes==20u);
}
bool fake_first(const void *image,size_t n,uint32_t address,const struct kui_vmu_native_patch_window *w,
    size_t count,struct kui_vmu_native_exit *out) {
    (void)image;CHECK(address==load);windows_checked(w,count);
    ++io.first_calls;io.first_windows=(unsigned)count;
    memset(out,0,sizeof(*out));
    if(!io.first_passes)return false;
    exits(out,n,KUI_VMU_NATIVE_EXIT_FAMILY);return true;
}
bool fake_second(const void *image,size_t n,uint32_t address,const struct kui_vmu_native_patch_window *w,
    size_t count,uint32_t rules,struct kui_vmu_native_exit *out) {
    (void)image;CHECK(address==load);windows_checked(w,count);
    /* Only after the first pass, on the same program. */
    CHECK(io.first_calls==io.second_calls+1u);
    ++io.second_calls;io.second_windows=(unsigned)count;io.second_rules=rules;
    memset(out,0,sizeof(*out));
    if(!io.second_family)return false;
    exits(out,n,io.second_family);return true;
}
bool fake_third(const void *image,size_t n,uint32_t address,const struct kui_vmu_native_patch_window *w,
    size_t count,uint32_t rules,struct kui_vmu_native_exit *out) {
    (void)image;CHECK(address==load);windows_checked(w,count);
    /* Only after both passes refused, on the same program; no rule first. */
    CHECK(io.first_calls==1u && io.second_calls==1u && io.third_calls<2u);
    CHECK(io.third_calls?rules!=0u:rules==0u);
    io.third_rules[io.third_calls++]=rules;io.third_windows=(unsigned)count;
    memset(out,0,sizeof(*out));
    uint32_t family=rules?io.third_family_rules:io.third_family_plain;
    if(!family)return false;
    exits(out,n,family);return true;
}
#if defined(KUI_NATIVE_EXIT_LEFTOVER) && KUI_NATIVE_EXIT_LEFTOVER
/* Sydney 2000 (docs/stragglers-for-3.0-study.md, 3): asked last of all, once. */
static bool leftover_gives;static unsigned leftover_calls;
bool fake_leftover(const void *image,size_t n,uint32_t address,const struct kui_vmu_native_patch_window *w,
    size_t count,struct kui_vmu_native_exit *out) {
    (void)image;CHECK(address==load && count==3u);windows_checked(w,count);
    CHECK(io.first_calls==io.second_calls && io.third_calls%2u==0u);
    ++leftover_calls;memset(out,0,sizeof(*out));
    if(!leftover_gives)return false;
    exits(out,n,KUI_VMU_NATIVE_EXIT_FAMILY);return true;
}
#endif
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA && defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
/* Round B2's row (docs/cdda-b2-build.md): only after today's check refused,
 * before any rule, with the submit window and the program's own digest. */
static bool rally_row;static unsigned rally_calls;
bool fake_rally(const void *image,size_t n,uint32_t address,const struct kui_vmu_native_patch_window *w,
    size_t count,const uint8_t sha[32],struct kui_vmu_native_exit *out) {
    uint8_t whole[32];hash(image,n,whole);
    CHECK(address==load && count==1u && !memcmp(whole,sha,32u));windows_checked(w,count);
    CHECK(io.first_calls==1u && !io.second_calls && !io.third_calls);++rally_calls;
    if(!rally_row)return false;
    exits(out,n,KUI_VMU_NATIVE_EXIT_FAMILY);return true;
}
/* Mortal Kombat Gold's (docs/cdda-mk-gold-study.md): right after it, the same. */
static bool mk_row;static unsigned mk_calls;
bool fake_mk_gold(const void *image,size_t n,uint32_t address,const struct kui_vmu_native_patch_window *w,
    size_t count,const uint8_t sha[32],struct kui_vmu_native_exit *out) {
    uint8_t whole[32];hash(image,n,whole);
    CHECK(address==load && count==1u && !memcmp(whole,sha,32u));windows_checked(w,count);
    CHECK(io.first_calls==1u && rally_calls==1u && !rally_row && !io.second_calls && !io.third_calls);++mk_calls;
    if(!mk_row)return false;
    exits(out,n,KUI_VMU_NATIVE_EXIT_FAMILY);return true;
}
/* Its other exit check: only after the rule pass refused, with that pass's
 * bits, window and digest. */
static bool half_row;static unsigned half_calls;
bool fake_half(const void *image,size_t n,uint32_t address,const struct kui_vmu_native_patch_window *w,
    size_t count,uint32_t rules,const uint8_t sha[32],struct kui_vmu_native_exit *out) {
    uint8_t whole[32];hash(image,n,whole);
    CHECK(address==load && count==1u && !memcmp(whole,sha,32u));windows_checked(w,count);
    CHECK(io.first_calls==1u && rally_calls==1u && io.second_calls==1u && rules==io.second_rules && !io.third_calls);
    ++half_calls;
    if(!half_row)return false;
    exits(out,n,KUI_VMU_NATIVE_EXIT_PAIR_COMPACT);out->exec_thunk=load+0x500u+76u;return true;
}
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
#define RALLY_ROWS 3u
#define MK_ASKED(value) (mk_calls==((value)?1u:0u))
#else
#define RALLY_ROWS 2u
#define MK_ASKED(value) (!mk_calls && !mk_row)
#endif
/* 1: South Park Rally's row; 2: Mortal Kombat Gold's. */
#define RALLY_SET(value) (rally_row=(value)==1u,mk_row=(value)==2u,rally_calls=mk_calls=half_calls=0u)
#define RALLY_CALLS rally_calls
#define HALF_CALLS half_calls
#else
#define RALLY_ROWS 1u
#define RALLY_SET(value) ((void)(value))
#define MK_ASKED(value) true
#define RALLY_CALLS 0u
#define HALF_CALLS 0u
#endif
static uint8_t image[1024],wire[1024];
static void program(void) {
    for(unsigned i=0;i<sizeof(image);i++)image[i]=(uint8_t)(i*17u+1u);
    /* The allocator's release window, as release_window() reads it. */
    static const uint16_t ops[10]={0x0002,0x9300|7u,0x4009,0x4009,0xc90f,0x6703,0x0002,0x2039,0xcbf0,0x400e};
    uint8_t *p=image+(release_at-load);
    for(unsigned i=0;i<10u;i++) {p[2u*i]=(uint8_t)ops[i];p[2u*i+1u]=(uint8_t)(ops[i]>>8);}
    p[6u+2u*7u]=0x0fu;p[6u+2u*7u+1u]=0xffu;
}
static bool proof_out;
static bool run(uint32_t rules,struct kui_vmu_native_resolution *out) {
    io.first_calls=io.second_calls=io.first_windows=io.second_windows=0u;io.second_rules=0u;
    io.third_calls=io.third_windows=0u;io.third_rules[0]=io.third_rules[1]=0u;
#if defined(KUI_NATIVE_EXIT_LEFTOVER) && KUI_NATIVE_EXIT_LEFTOVER
    leftover_calls=0u;
#endif
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
    memset(wire,0xa5,sizeof(wire));
    proof_out=true;
    bool result=(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF)?
        kui_vmu_native_resolution_cache_build_proof(image,sizeof(image),load,wire,sizeof(wire),out,&marks,rules,&proof_out):
        kui_vmu_native_resolution_cache_build_rules(image,sizeof(image),load,wire,sizeof(wire),out,&marks,rules);
    if(!(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF))proof_out=false;
    else if(!result)CHECK(!proof_out);
    kui_sha256_prefix_free(&marks);
    if(!result) for(unsigned i=0;i<sizeof(wire);i++) CHECK(wire[i]==0xa5u);
    return result;
}
int main(void) {
    struct kui_vmu_native_resolution out;
    program();
    /* The first pass succeeds: no second pass, whatever the bits. */
    memset(&io,0,sizeof(io));io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.first_passes=true;io.second_family=12u;
    for(uint32_t rules=0u;rules<64u;rules+=7u) {
        CHECK(run(rules,&out) && io.first_calls==1u && io.first_windows==3u && !io.second_calls);
        CHECK(out.exits.family==KUI_VMU_NATIVE_EXIT_FAMILY && wire[20]==1u);
    }
    /* It fails and there is no bit: today's answer, and no second pass. */
    io.first_passes=false;
    CHECK(!run(0u,&out) && io.first_calls==1u && !io.second_calls);
    /* It fails and there are bits: one second pass, with exactly those bits
     * and the same three windows; its result is a record of kind 6. */
    for(uint32_t rules=1u;rules<64u;rules++) {
        CHECK(run(rules,&out) && io.first_calls==1u && io.second_calls==1u && io.second_windows==3u &&
            io.second_rules==rules);
        CHECK(out.exits.family==12u && wire[20]==6u);
    }
    /* The second pass refuses: no record. */
    io.second_family=0u;
    CHECK(!run(63u,&out) && io.first_calls==1u && io.second_calls==1u);
    /* A second-pass result that is not a rule family's record is no record. */
    io.second_family=18u;
    CHECK(!run(63u,&out) && io.second_calls==1u);
    io.second_family=12u;
    /* The plain build entry points are the build with no bit. */
    io.first_calls=io.second_calls=0u;
    CHECK(!kui_vmu_native_resolution_cache_build(image,sizeof(image),load,wire,sizeof(wire),&out) &&
        io.first_calls==1u && !io.second_calls);
    {
        struct kui_sha256_prefix marks={0};uint8_t whole[32];
        kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);io.first_calls=0u;
        CHECK(!kui_vmu_native_resolution_cache_build_prefixed(image,sizeof(image),load,wire,sizeof(wire),&out,&marks) &&
            io.first_calls==1u && !io.second_calls);
        kui_sha256_prefix_free(&marks);
    }
    /* The deferred controller start-up: no second pass, with every bit. A
     * stage replays such a record by running today's check again. */
    io.deferred=true;
    CHECK(!run(63u,&out) && io.first_calls==1u && !io.second_calls);
    io.first_passes=true;
    CHECK(run(63u,&out) && io.first_calls==1u && !io.second_calls && wire[20]==5u);
    io.deferred=false;io.first_passes=false;
    /* A reviewed program without an SDK allocator keeps today's one-window
     * check and gets no second pass. */
    io.heap=KUI_VMU_NATIVE_HEAP_NONE;
    CHECK(!run(63u,&out) && io.first_calls==1u && io.first_windows==1u && !io.second_calls);
    io.first_passes=true;
    CHECK(run(63u,&out) && io.first_calls==1u && io.first_windows==1u && !io.second_calls && wire[20]==3u);
    /* The strict path for an untrusted record keeps today's check too. */
    io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.first_passes=false;io.second_family=12u;
    CHECK(run(1u,&out) && wire[20]==6u);
    uint8_t record[1024];memcpy(record,wire,sizeof(record));
    io.first_calls=io.second_calls=0u;
    CHECK(!kui_vmu_native_resolution_cache_validate_untrusted(image,sizeof(image),load,record,sizeof(record),&out) &&
        io.first_calls==1u && !io.second_calls);
    /* The data-word proof pass (docs/cdda-data-word-proof.md). */
    const uint32_t P=KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;
    io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.deferred=false;
    /* Today's check or round 1's pass gives the record: no proof pass. */
    io.first_passes=true;io.third_family_plain=io.third_family_rules=KUI_VMU_NATIVE_EXIT_FAMILY;
    CHECK(run(63u|P,&out) && !io.second_calls && !io.third_calls && !proof_out && wire[20]==1u);
    io.first_passes=false;io.second_family=12u;
    CHECK(run(63u|P,&out) && io.second_calls==1u && io.second_rules==63u && !io.third_calls && !proof_out);
    CHECK(out.exits.family==12u);
    /* Both refuse. Without the bit: no proof pass (build_rules drops the
     * bit as well). With it: first with no rule, an ordinary record. */
    io.second_family=0u;
    CHECK(!run(63u,&out) && !io.third_calls);
    {
        struct kui_sha256_prefix marks={0};uint8_t whole[32];
        kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
        io.first_calls=io.second_calls=io.third_calls=0u;
        CHECK(!kui_vmu_native_resolution_cache_build_rules(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,63u|P) &&
            io.second_calls==1u && io.second_rules==63u && !io.third_calls);
        kui_sha256_prefix_free(&marks);
    }
    io.third_family_plain=KUI_VMU_NATIVE_EXIT_FAMILY;io.third_family_rules=0u;
    CHECK(run(63u|P,&out) && io.third_calls==1u && io.third_rules[0]==0u && io.third_windows==3u && proof_out);
    CHECK(out.exits.family==KUI_VMU_NATIVE_EXIT_FAMILY && wire[20]==1u);
    /* The plain one refuses: then with the rules, exactly the rule bits;
     * the result is that rule's family and kind 6. */
    io.third_family_plain=0u;io.third_family_rules=12u;
    for(uint32_t rules=1u;rules<64u;rules+=5u) {
        CHECK(run(rules|P,&out) && io.third_calls==2u && io.third_rules[1]==rules && proof_out);
        CHECK(out.exits.family==12u && wire[20]==6u);
    }
    /* Both refuse: no record, and the output says no proof. */
    io.third_family_rules=0u;
    CHECK(!run(63u|P,&out) && io.third_calls==2u && !proof_out);
    /* A proof-pass result that is not a rule family's record is no record. */
    io.third_family_rules=18u;
    CHECK(!run(63u|P,&out) && io.third_calls==2u && !proof_out);
    /* The bit alone, with no rule bit: nothing past today's check. */
    io.third_family_plain=KUI_VMU_NATIVE_EXIT_FAMILY;
    CHECK(!run(P,&out) && io.first_calls==1u && !io.second_calls && !io.third_calls && !proof_out);
    /* Never for the deferred start-up, nor without an SDK allocator. */
    io.deferred=true;
    CHECK(!run(63u|P,&out) && !io.second_calls && !io.third_calls && !proof_out);
    io.deferred=false;io.heap=KUI_VMU_NATIVE_HEAP_NONE;
    CHECK(!run(63u|P,&out) && io.first_windows==1u && !io.second_calls && !io.third_calls && !proof_out);
    io.heap=KUI_VMU_NATIVE_HEAP_FOUND;
    /* The strict path for an untrusted record has no proof pass: a record
     * through the proof is refused there. */
    io.third_family_plain=KUI_VMU_NATIVE_EXIT_FAMILY;
    CHECK(run(63u|P,&out) && proof_out);
    {
        uint8_t record[1024];memcpy(record,wire,sizeof(record));
        io.first_calls=io.second_calls=io.third_calls=0u;
        CHECK(!kui_vmu_native_resolution_cache_validate_untrusted(image,sizeof(image),load,record,sizeof(record),&out) &&
            io.first_calls==1u && !io.second_calls && !io.third_calls);
    }
#if defined(KUI_NATIVE_EXIT_LEFTOVER) && KUI_NATIVE_EXIT_LEFTOVER
    /* The second start-up routine: an ordinary record, and only where a rule
     * bit stands and every other pass refuses. */
    {
        memset(&io,0,sizeof(io));io.heap=KUI_VMU_NATIVE_HEAP_FOUND;leftover_gives=true;
        CHECK(run(63u|P,&out) && leftover_calls==1u && io.third_calls==2u && !proof_out);
        CHECK(out.exits.family==KUI_VMU_NATIVE_EXIT_FAMILY && wire[20]==1u);
        CHECK(run(63u,&out) && leftover_calls==1u && !io.third_calls && wire[20]==1u);
        {
            uint8_t record[1024];memcpy(record,wire,sizeof(record));io.first_calls=io.second_calls=leftover_calls=0u;
            CHECK(!kui_vmu_native_resolution_cache_validate_untrusted(image,sizeof(image),load,record,sizeof(record),&out) &&
                io.first_calls==1u && !leftover_calls);
        }
        CHECK(!run(0u,&out) && !leftover_calls && !run(P,&out) && !leftover_calls);
        io.deferred=true;CHECK(!run(63u|P,&out) && !leftover_calls);io.deferred=false;
        io.heap=KUI_VMU_NATIVE_HEAP_NONE;CHECK(!run(63u|P,&out) && !leftover_calls);io.heap=KUI_VMU_NATIVE_HEAP_FOUND;
        io.third_family_rules=12u;CHECK(run(63u|P,&out) && !leftover_calls && out.exits.family==12u && proof_out);
        io.third_family_rules=0u;io.third_family_plain=KUI_VMU_NATIVE_EXIT_FAMILY;
        CHECK(run(63u|P,&out) && !leftover_calls && proof_out);
        /* A result of theirs that makes no record is refused, as before. */
        io.third_family_plain=0u;io.third_family_rules=18u;CHECK(!run(63u|P,&out) && !leftover_calls && !proof_out);
        io.third_family_rules=0u;io.second_family=12u;CHECK(run(63u|P,&out) && !leftover_calls);
        io.second_family=0u;io.first_passes=true;CHECK(run(63u|P,&out) && !leftover_calls);
        io.first_passes=false;leftover_gives=false;
        CHECK(!run(63u|P,&out) && leftover_calls==1u && !proof_out);
        puts("Exit rule builder: the second start-up routine last of all, with a rule bit, where every other pass refuses; "
            "never for the deferred start-up; an ordinary record, and none through the strict path");
    }
#endif
    /* The reviewed start-up pool rows (docs/cdda-f1-pool-table.md, 7.3 and
     * 7.6 check 3). The row is asked only with its flag, beside the proof's
     * bit and a rule bit, where the ordinary call proof fails on a heap with
     * a slot, never for the reviewed second heap start or the early P2
     * family; its record counts as one through the proof. */
    {
        const uint32_t S=KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
        memset(&io,0,sizeof(io));io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.first_passes=true;
        io.call_fails=true;io.row_gives=true;
        CHECK(run(63u|P|S,&out) && io.row_calls==1u && proof_out && io.first_calls==1u && !io.second_calls);
        CHECK(out.call.call==load+0x90u && out.call.entry_begin==0x8c900000u && out.call.entry_bytes==0x200000u);
        CHECK(wire[20]==1u);
        /* The row refuses: no record, today's answer. */
        io.row_gives=false;io.row_calls=0u;
        CHECK(!run(63u|P|S,&out) && io.row_calls==1u && !proof_out && !io.first_calls);
        io.row_gives=true;
        /* Not asked: the flag absent, the proof's bit absent, no rule bit. */
        io.row_calls=0u;CHECK(!run(63u|P,&out) && !io.row_calls && !proof_out);
        {
            struct kui_sha256_prefix marks={0};uint8_t whole[32];
            kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
            CHECK(!kui_vmu_native_resolution_cache_build_rules(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
                63u|S) && !io.row_calls);
            kui_sha256_prefix_free(&marks);
        }
        CHECK(!run(P|S,&out) && !io.row_calls);
        /* The ordinary proof succeeds: its call, no row. */
        io.call_fails=false;
        CHECK(run(63u|P|S,&out) && !io.row_calls && !proof_out && out.call.call==load+0x80u);
        io.call_fails=true;
        /* No slot: the fixed plan's answer, no row. */
        io.no_slot=true;CHECK(!run(63u|P|S,&out) && !io.row_calls);io.no_slot=false;
        /* The reviewed second heap start gives the call: no row. */
        io.heap=KUI_VMU_NATIVE_HEAP_AMBIGUOUS;io.reviewed_gives=true;
        CHECK(run(63u|P|S,&out) && !io.row_calls && proof_out && out.call.call==load+0x80u);
        io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.reviewed_gives=false;
        /* The early P2 family: no row. */
        io.deferred=true;CHECK(!run(63u|P|S,&out) && !io.row_calls);io.deferred=false;
        /* The flag is no rule bit: the second pass and the proof pass see
         * the rule bits without it, and with it alone beside the proof's
         * bit no pass past today's runs. */
        io.first_passes=false;io.second_family=12u;io.row_calls=0u;
        CHECK(run(63u|P|S,&out) && io.row_calls==1u && io.second_calls==1u && io.second_rules==63u && proof_out);
        io.second_family=0u;io.third_family_plain=0u;io.third_family_rules=12u;
        CHECK(run(63u|P|S,&out) && io.third_calls==2u && io.third_rules[1]==63u && proof_out);
        io.call_fails=false;
        CHECK(!run(P|S,&out) && !io.second_calls && !io.third_calls);
        CHECK(!run(S,&out) && !io.second_calls && !io.third_calls);
#if KUI_NATIVE_LAYOUT_RULES
        {
            struct kui_sha256_prefix marks={0};uint8_t whole[32];bool proof=true;uint32_t rule=99u;
            kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
            io.first_passes=true;layout_calls=layout_asked=0u;
            CHECK(kui_vmu_native_resolution_cache_build_layout(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
                P|S,&proof,&rule) && layout_calls==1u && !layout_asked && !rule);
            CHECK(kui_vmu_native_resolution_cache_build_layout(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
                63u|P|S,&proof,&rule) && layout_calls==2u && layout_asked==1u &&
                layout_passes==KUI_VMU_NATIVE_LAYOUT_RULES_D12);
            kui_sha256_prefix_free(&marks);
        }
#endif
        /* The strict path for an untrusted record has no row: a record
         * through one is refused there. */
        io.first_passes=true;io.call_fails=true;io.row_gives=true;io.row_calls=0u;
        CHECK(run(63u|P|S,&out) && proof_out && io.row_calls==1u);
        {
            uint8_t record[1024];memcpy(record,wire,sizeof(record));io.row_calls=0u;
            CHECK(!kui_vmu_native_resolution_cache_validate_untrusted(image,sizeof(image),load,record,sizeof(record),&out) &&
                !io.row_calls);
        }
        memset(&io,0,sizeof(io));
        puts("Exit rule builder: the start-up pool row only with its flag beside the proof's bit and a rule bit, where "
            "the ordinary call proof fails on a slot; never for the reviewed second heap start or early P2; "
            "the flag reaches no pass; a row is a proof record");
    }
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    /* Roadsters' routine rows (docs/cdda-f1-later-round-2b-spec.md 3.3):
     * asked after the start row, where the data-word proof may run beside a
     * rule bit (the start rows' flag not needed), only where neither the
     * ordinary call proof nor a start row gives the call; its record counts
     * as one through the proof. */
    {
        const uint32_t S=KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
        memset(&io,0,sizeof(io));io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.first_passes=true;
        io.call_fails=true;io.routine_gives=true;
        CHECK(run(63u|P|S,&out) && io.row_calls==1u && io.routine_calls==1u && proof_out && wire[20]==1u);
        CHECK(out.call.call==load+0xa0u && out.call.entry_begin==0x8ca00000u && out.call.entry_bytes==0x300000u);
        io.row_calls=io.routine_calls=0u;
        CHECK(run(63u|P,&out) && !io.row_calls && io.routine_calls==1u && proof_out);
        /* It refuses: no record. */
        io.routine_gives=false;io.routine_calls=0u;
        CHECK(!run(63u|P|S,&out) && io.routine_calls==1u && !proof_out);
        io.routine_gives=true;
        /* Not asked: the proof's bit absent, or no rule bit beside it. */
        io.routine_calls=0u;
        {
            struct kui_sha256_prefix marks={0};uint8_t whole[32];
            kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
            CHECK(!kui_vmu_native_resolution_cache_build_rules(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
                63u|S) && !io.routine_calls);
            kui_sha256_prefix_free(&marks);
        }
        CHECK(!run(P|S,&out) && !io.routine_calls);
        CHECK(!run(P,&out) && !io.routine_calls);
        /* The start row gives the call, or the ordinary proof does: not
         * asked. */
        io.row_gives=true;io.row_calls=0u;
        CHECK(run(63u|P|S,&out) && io.row_calls==1u && !io.routine_calls && out.call.call==load+0x90u);
        io.row_gives=false;io.call_fails=false;
        CHECK(run(63u|P|S,&out) && !io.routine_calls && !proof_out && out.call.call==load+0x80u);
        io.call_fails=true;
        /* The strict path for an untrusted record has no routine row. */
        CHECK(run(63u|P,&out) && proof_out && io.routine_calls==1u);
        {
            uint8_t record[1024];memcpy(record,wire,sizeof(record));io.routine_calls=0u;
            CHECK(!kui_vmu_native_resolution_cache_validate_untrusted(image,sizeof(image),load,record,sizeof(record),&out) &&
                !io.routine_calls);
        }
        memset(&io,0,sizeof(io));
        puts("Exit rule builder: Roadsters' routine row only beside the proof's bit and a rule bit, after the start "
            "row, where neither the ordinary call proof nor a start row gives the call; a routine row is a proof record");
    }
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    /* The second start-up form (docs/cdda-f1-later-round-1b-spec.md 3.3,
     * 3.4): for an early P2 driver whose call holds in closed form the row
     * is asked; the record's slot, slot word, load, call and pool must be
     * the closed form's, or the cache's discovery refuses. */
    {
        const uint32_t S=KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
        memset(&io,0,sizeof(io));io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.first_passes=true;
        io.call_fails=true;io.row_gives=true;io.form2=true;
        CHECK(run(63u|P|S,&out) && io.row_calls==1u && proof_out && wire[20]==1u);
        CHECK(out.driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && out.call.load==load+0x8eu &&
            out.call.call==load+0x90u && out.layout.initializer_call==load+0xb8u);
        for(unsigned wrong=1u;wrong<=6u;wrong++) {
            io.form2_wrong=wrong;io.row_calls=0u;
            CHECK(!run(63u|P|S,&out) && io.row_calls==1u);
        }
        io.form2_wrong=0u;
        /* Its closed form refused: early P2 as today, no row. */
        io.form2_refuses=true;io.row_calls=0u;
        CHECK(!run(63u|P|S,&out) && !io.row_calls);
        memset(&io,0,sizeof(io));
        puts("Exit rule builder: the second start-up form's row is asked where its closed form holds, and its "
            "record must be the closed form's");
    }
#endif
#if KUI_NATIVE_LAYOUT_RULES
    /* The layout rules are asked for only with the proof's bit beside a rule
     * bit; the rule a pass applied comes out with the record, and none comes
     * out of a build that gives no record or of any other entry point. */
    io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.deferred=false;io.first_passes=true;
    layout_gives=KUI_VMU_NATIVE_LAYOUT_RULE_D2;
    for(uint32_t rules=0u;rules<64u;rules++) for(unsigned with=0;with<2u;with++) {
        const uint32_t bits=rules|(with?P:0u);
        struct kui_sha256_prefix marks={0};uint8_t whole[32];bool proof=true;uint32_t rule=99u;
        kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
        layout_calls=layout_asked=0u;io.first_calls=io.second_calls=io.third_calls=0u;
        CHECK(kui_vmu_native_resolution_cache_build_layout(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
            bits,&proof,&rule));
        const bool asked=with && rules;
        CHECK(layout_calls==1u && layout_asked==(asked?1u:0u) && rule==(asked?layout_gives:0u) && !proof);
        CHECK(layout_passes==(asked?KUI_VMU_NATIVE_LAYOUT_RULES_D12:0u));
        /* Round 3, commit 8: D3's flag adds D3's pass where the rules are
         * asked for, and nowhere else. It is no rule bit: the exit passes
         * see the same bits with it as without it. */
        const uint32_t U=KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED;
        io.first_passes=false;io.second_family=12u;
        layout_calls=layout_asked=0u;io.first_calls=io.second_calls=io.third_calls=0u;io.second_rules=99u;
        bool built=kui_vmu_native_resolution_cache_build_layout(image,sizeof(image),load,wire,sizeof(wire),&out,
            &marks,bits|U,&proof,&rule);
        CHECK(built==(rules!=0u) && layout_calls==1u && layout_asked==(asked?1u:0u));
        CHECK(layout_passes==(asked?KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED:0u));
        CHECK(io.second_calls==(rules?1u:0u) && (!rules || io.second_rules==rules));
        CHECK(rule==(built && asked?layout_gives:0u));
        io.first_passes=true;
        kui_sha256_prefix_free(&marks);
    }
    {
        struct kui_sha256_prefix marks={0};uint8_t whole[32];uint32_t rule=99u;bool proof=true;
        kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
        /* A layout the rule gave, then no exit: no record and no rule. */
        io.first_passes=false;io.second_family=0u;io.third_family_plain=io.third_family_rules=0u;
        layout_calls=layout_asked=0u;io.first_calls=io.second_calls=io.third_calls=0u;
        CHECK(!kui_vmu_native_resolution_cache_build_layout(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
            63u|P,&proof,&rule) && layout_asked==1u && !rule && !proof);
        /* The other entry points, which are not told a rule, never ask for
         * the rules. */
        io.first_passes=true;layout_calls=layout_asked=0u;io.first_calls=io.second_calls=io.third_calls=0u;
        CHECK(kui_vmu_native_resolution_cache_build_proof(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
            63u|P,&proof) && layout_calls==1u && !layout_asked);
        layout_calls=layout_asked=0u;
        CHECK(kui_vmu_native_resolution_cache_build_rules(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
            63u|P) && layout_calls==1u && !layout_asked);
        CHECK(kui_vmu_native_resolution_cache_build(image,sizeof(image),load,wire,sizeof(wire),&out) && !layout_asked);
        uint8_t record[1024];memcpy(record,wire,sizeof(record));
        CHECK(kui_vmu_native_resolution_cache_validate_untrusted(image,sizeof(image),load,record,sizeof(record),&out) &&
            !layout_asked);
        kui_sha256_prefix_free(&marks);
    }
    puts("Exit rule builder: the layout rules only with the proof's bit beside a rule bit, the applied rule only with a record");
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY
    /* pd 1.09: its discovery runs only with its flag and only where the
     * layout proof finds nothing; the flag is no rule bit, so the exit
     * passes see the same bits with it as without it. */
    {
        const uint32_t E=KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK;
        struct kui_sha256_prefix marks={0};uint8_t whole[32];
        kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
        io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.deferred=false;
        for(unsigned c=0;c<16u;c++) {
            const bool flag=c&1u,none=(c>>1)&1u,finds=(c>>2)&1u,first=(c>>3)&1u;
            layout_finds_none=none;pd109_finds=finds;pd109_calls=0u;
            io.first_passes=first;io.second_family=12u;
            io.first_calls=io.second_calls=io.third_calls=0u;io.second_rules=99u;
            uint32_t rule=99u;bool proof=true;
            const bool built=kui_vmu_native_resolution_cache_build_layout(image,sizeof(image),load,wire,sizeof(wire),
                &out,&marks,5u|(flag?E:0u),&proof,&rule);
            CHECK(pd109_calls==(flag && none?1u:0u));
            const bool found=!none || (flag && finds);
            CHECK(built==found);
            if(found) {
                CHECK(out.driver.family==(none?KUI_VMU_NATIVE_FAMILY_PD109_V1:KUI_VMU_NATIVE_FAMILY_UNIFORM_V1));
                CHECK(first?!io.second_calls:(io.second_calls==1u && io.second_rules==5u));
            } else CHECK(!io.first_calls && !io.second_calls);
        }
        layout_finds_none=pd109_finds=false;io.first_passes=true;
        kui_sha256_prefix_free(&marks);
    }
    puts("Exit rule builder: pd 1.09's discovery only with its flag where the layout proof finds nothing; "
        "the flag reaches no pass");
#endif
#endif
#if KUI_NATIVE_HEAP_V201
    /* syMalloc2.01: the scan runs only when asked and the plain scan found no
     * allocator; only its FOUND is taken, and then the release window needs
     * the family's save, 6503. Any other answer leaves the arena plan. */
    {
        static const enum kui_vmu_native_heap_result answers[3]={
            KUI_VMU_NATIVE_HEAP_NONE,KUI_VMU_NATIVE_HEAP_AMBIGUOUS,KUI_VMU_NATIVE_HEAP_FOUND};
        uint8_t *save=image+(release_at-load)+10u;
        io.deferred=false;io.first_passes=true;io.metadata=true;
        for(unsigned plain=0;plain<3u;plain++) for(unsigned asked=0;asked<2u;asked++)
        for(unsigned scan=0;scan<3u;scan++) for(unsigned word=0;word<2u;word++) {
            io.heap=answers[plain];io.v201=answers[scan];io.v201_calls=0u;
            save[0]=0x03u;save[1]=word?0x65u:0x67u;
            struct kui_sha256_prefix marks={0};uint8_t whole[32];bool proof=true;uint32_t rule=99u;
            kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
            memset(wire,0xa5,sizeof(wire));
            const bool built=kui_vmu_native_resolution_cache_build_heap(image,sizeof(image),load,wire,sizeof(wire),
                &out,&marks,63u|P,&proof,&rule,asked!=0u);
            const bool ran=answers[plain]==KUI_VMU_NATIVE_HEAP_NONE && asked;
            const bool taken=ran && answers[scan]==KUI_VMU_NATIVE_HEAP_FOUND;
            CHECK(io.v201_calls==(ran?1u:0u));
            if(taken) {
                CHECK(built==(word!=0u));
                if(built)CHECK(out.heap.family==KUI_VMU_NATIVE_HEAP_V201 &&
                    out.heap.layout==KUI_VMU_NATIVE_HEAP_LAYOUT_V201 && !proof);
            } else if(answers[plain]==KUI_VMU_NATIVE_HEAP_NONE) {
                CHECK(built && out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA);
            } else if(answers[plain]==KUI_VMU_NATIVE_HEAP_FOUND) {
                CHECK(built==(word==0u));
                if(built)CHECK(out.heap.family==KUI_VMU_NATIVE_HEAP_TAIL32);
            } else CHECK(!built);
            if(!built) for(unsigned i=0;i<sizeof(wire);i++) CHECK(wire[i]==0xa5u);
            kui_sha256_prefix_free(&marks);
        }
        /* The other entry points are never told to scan. */
        save[0]=0x03u;save[1]=0x67u;
        io.heap=KUI_VMU_NATIVE_HEAP_NONE;io.v201=KUI_VMU_NATIVE_HEAP_FOUND;io.v201_calls=0u;
        struct kui_sha256_prefix marks={0};uint8_t whole[32];bool proof=true;uint32_t rule=99u;
        kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
        CHECK(kui_vmu_native_resolution_cache_build_layout(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
            63u|P,&proof,&rule) && out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA);
        CHECK(kui_vmu_native_resolution_cache_build_proof(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
            63u|P,&proof) && out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA);
        CHECK(kui_vmu_native_resolution_cache_build_rules(image,sizeof(image),load,wire,sizeof(wire),&out,&marks,
            63u|P) && out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA);
        CHECK(kui_vmu_native_resolution_cache_build(image,sizeof(image),load,wire,sizeof(wire),&out));
        uint8_t record[1024];memcpy(record,wire,sizeof(record));
        (void)kui_vmu_native_resolution_cache_validate_untrusted(image,sizeof(image),load,record,sizeof(record),&out);
        CHECK(!io.v201_calls);
        kui_sha256_prefix_free(&marks);
        io.metadata=false;
    }
    puts("Exit rule builder: the syMalloc 2.01 scan only when asked and no allocator was found, only its FOUND taken, "
        "with release's save 6503; no other entry point scans");
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
    /* pd 1.07's driver: its discovery runs only with its flag and only
     * where the layout proof and pd 1.09's (when asked) find nothing; the
     * flag is no rule bit, so the exit passes see the same bits with it. */
    {
        const uint32_t E=KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK,F=KUI_VMU_NATIVE_RESOLUTION_PD107;
        struct kui_sha256_prefix marks={0};uint8_t whole[32];
        kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
        io.heap=KUI_VMU_NATIVE_HEAP_FOUND;io.deferred=false;
        for(unsigned c=0;c<64u;c++) {
            const bool flag=c&1u,none=(c>>1)&1u,early=(c>>2)&1u,finds109=(c>>3)&1u,finds=(c>>4)&1u,
                first=(c>>5)&1u;
            layout_finds_none=none;pd109_finds=finds109;pd109_calls=0u;pd107_finds=finds;pd107_calls=0u;
            v101_calls=0u;
            io.first_passes=first;io.second_family=12u;
            io.first_calls=io.second_calls=io.third_calls=0u;io.second_rules=99u;
            uint32_t rule=99u;bool proof=true;
            const bool built=kui_vmu_native_resolution_cache_build_layout(image,sizeof(image),load,wire,sizeof(wire),
                &out,&marks,5u|(early?E:0u)|(flag?F:0u),&proof,&rule);
            const bool by109=none && early && finds109;
            CHECK(pd107_calls==(flag && none && !by109?1u:0u));
            /* The plain scan found an allocator: syMalloc 1.01's never runs. */
            CHECK(!v101_calls);
            const bool found=!none || by109 || (flag && finds);
            CHECK(built==found);
            if(found) {
                CHECK(out.driver.family==(!none?KUI_VMU_NATIVE_FAMILY_UNIFORM_V1:
                    by109?KUI_VMU_NATIVE_FAMILY_PD109_V1:KUI_VMU_NATIVE_FAMILY_PD107_V1));
                CHECK(first?!io.second_calls:(io.second_calls==1u && io.second_rules==5u));
            } else CHECK(!io.first_calls && !io.second_calls);
        }
        layout_finds_none=pd109_finds=pd107_finds=false;io.first_passes=true;
        kui_sha256_prefix_free(&marks);
    }
    puts("Exit rule builder: pd 1.07's discovery only with its flag where the layout proof and pd 1.09's find "
        "nothing; the flag reaches no pass");
    /* syMalloc 1.01: its scan runs only with the flag and where the plain
     * and 2.01 scans found no allocator; only its FOUND is taken, and then
     * its release (2 mod 4) needs the save 6503. */
    {
        static const enum kui_vmu_native_heap_result answers[3]={
            KUI_VMU_NATIVE_HEAP_NONE,KUI_VMU_NATIVE_HEAP_AMBIGUOUS,KUI_VMU_NATIVE_HEAP_FOUND};
        static const uint16_t ops[10]={0x0002,0x9300|7u,0x4009,0x4009,0xc90f,0x6503,0x0002,0x2039,0xcbf0,0x400e};
        uint8_t *p=image+(release_v101-load);
        io.deferred=false;io.first_passes=true;io.metadata=true;
        const uint32_t F=KUI_VMU_NATIVE_RESOLUTION_PD107,P=KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;
        for(unsigned plain=0;plain<3u;plain++) for(unsigned v201=0;v201<3u;v201++)
        for(unsigned flag=0;flag<2u;flag++) for(unsigned scan=0;scan<3u;scan++) for(unsigned word=0;word<2u;word++) {
            program();
            for(unsigned i=0;i<10u;i++) {p[2u*i]=(uint8_t)ops[i];p[2u*i+1u]=(uint8_t)(ops[i]>>8);}
            p[6u+2u*7u]=0x0fu;p[6u+2u*7u+1u]=0xffu;
            if(!word)p[10u]=0x03u,p[11u]=0x67u;
            io.heap=answers[plain];io.v201=answers[v201];io.v201_calls=0u;
            v101_answer=answers[scan];v101_calls=0u;
            struct kui_sha256_prefix marks={0};uint8_t whole[32];bool proof=true;uint32_t rule=99u;
            kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
            memset(wire,0xa5,sizeof(wire));
            const bool built=kui_vmu_native_resolution_cache_build_heap(image,sizeof(image),load,wire,sizeof(wire),
                &out,&marks,63u|P|(flag?F:0u),&proof,&rule,true);
            const bool none=answers[plain]==KUI_VMU_NATIVE_HEAP_NONE &&
                answers[v201]!=KUI_VMU_NATIVE_HEAP_FOUND;
            const bool ran=none && flag,taken=ran && answers[scan]==KUI_VMU_NATIVE_HEAP_FOUND;
            CHECK(v101_calls==(ran?1u:0u));
            if(taken) {
                CHECK(built==(word!=0u));
                if(built)CHECK(out.heap.family==KUI_VMU_NATIVE_HEAP_V101 &&
                    out.heap.layout==KUI_VMU_NATIVE_HEAP_LAYOUT_V101 && out.heap.release==release_v101 && !proof);
            } else if(none) CHECK(built && out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA);
            if(!built) for(unsigned i=0;i<sizeof(wire);i++) CHECK(wire[i]==0xa5u);
            kui_sha256_prefix_free(&marks);
        }
        program();io.metadata=false;v101_answer=KUI_VMU_NATIVE_HEAP_NONE;
    }
    puts("Exit rule builder: the syMalloc 1.01 scan only with the pd 1.07 flag and no allocator found, only its "
        "FOUND taken, with release's save 6503 at 2 mod 4");
#endif
#if defined(KUI_NATIVE_PD202_DISCOVERY) && KUI_NATIVE_PD202_DISCOVERY
    /* pd 2.02's driver: its discovery runs only with its flag and only where
     * the layout proof and the older drivers' (when asked) find nothing. The
     * flag is no rule bit. Its record needs its own exit pair, family 26. */
    {
        const uint32_t E=KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK,F=KUI_VMU_NATIVE_RESOLUTION_PD107,
            G=KUI_VMU_NATIVE_RESOLUTION_PD202;
        struct kui_sha256_prefix marks={0};uint8_t whole[32];
        kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
        memset(&io,0,sizeof(io));io.heap=KUI_VMU_NATIVE_HEAP_FOUND;
        for(unsigned c=0;c<256u;c++) {
            const bool flag=c&1u,none=(c>>1)&1u,older=(c>>2)&1u,finds109=(c>>3)&1u,finds107=(c>>4)&1u,finds=(c>>5)&1u,
                pair=(c>>6)&1u,rules=(c>>7)&1u;
            layout_finds_none=none;pd109_finds=finds109;pd107_finds=finds107;pd202_finds=finds;
            pd109_calls=pd107_calls=pd202_calls=0u;
            io.first_passes=false;io.second_family=pair?26u:12u;
            io.first_calls=io.second_calls=io.third_calls=0u;io.second_rules=99u;
            uint32_t rule=99u;bool proof=true;
            const bool built=kui_vmu_native_resolution_cache_build_layout(image,sizeof(image),load,wire,sizeof(wire),
                &out,&marks,(rules?5u:0u)|(older?E|F:0u)|(flag?G:0u),&proof,&rule);
            const bool before=!none || (older && (finds109 || finds107));
            CHECK(pd202_calls==(flag && !before?1u:0u));
            const bool ours=flag && !before && finds,found=before || ours;
            /* The pair and the driver come together or not at all. */
            CHECK(built==(found && rules && ours==pair));
            CHECK(io.first_calls==(found?1u:0u) && io.second_calls==(found && rules?1u:0u));
            /* Rule 26's bit goes with that driver alone, beside the caller's. */
            if(io.second_calls)CHECK(io.second_rules==(ours?5u|KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PD202_PAIR):5u));
            if(built)CHECK((out.driver.family==KUI_VMU_NATIVE_FAMILY_PD202_V1)==ours && out.exits.family==(ours?26u:12u));
        }
        layout_finds_none=pd109_finds=pd107_finds=pd202_finds=false;pd202_calls=0u;memset(&io,0,sizeof(io));
        kui_sha256_prefix_free(&marks);
    }
    puts("Exit rule builder: pd 2.02's discovery only with its flag where every older driver's finds nothing; its record "
        "only with exit family 26, and that family only with it");
#endif
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
    /* Round B1 (docs/cdda-b1-build-spec.md 4): flag off, the table is never
     * asked; flag on with a row, that arena's record and no pool scan; flag
     * on without a row, the same record and the same passes as without it. */
    {
        const uint32_t B=KUI_VMU_NATIVE_RESOLUTION_B1_ARENA;
        static const enum kui_vmu_native_heap_result scans[3]={
            KUI_VMU_NATIVE_HEAP_NONE,KUI_VMU_NATIVE_HEAP_AMBIGUOUS,KUI_VMU_NATIVE_HEAP_FOUND};
        for(unsigned x=0;x<96u*RALLY_ROWS;x++) {
            const unsigned c=x%96u;const bool rally=x>=96u;RALLY_SET(x/96u);
            const bool first=c&1u,deferred=(c>>1)&1u;const uint32_t rules=(c>>2)&1u?63u|P:(c>>3)&1u?63u:0u;
            const unsigned scan=(c>>4)%3u;const bool row=c>=48u;
            memset(&io,0,sizeof(io));io.heap=scans[scan];io.first_passes=first;io.deferred=deferred;
            io.second_family=12u;io.third_family_plain=KUI_VMU_NATIVE_EXIT_FAMILY;
            b1_row=row;b1_calls=heap_calls=0u;
            struct kui_vmu_native_resolution plain;uint8_t old[sizeof(wire)];
            memset(&plain,0,sizeof(plain));
            const bool was=run(rules,&plain);const unsigned a=io.first_calls,b=io.second_calls,d=io.third_calls;
            const bool proof=proof_out;const uint32_t bits=io.second_rules;
            memcpy(old,wire,sizeof(wire));
            CHECK(!b1_calls && heap_calls==1u && !RALLY_CALLS);
            heap_calls=0u;memset(&out,0,sizeof(out));
            const bool now=run(rules|B,&out);
            CHECK(b1_calls==1u);
            /* Round B2's row: asked once, where the table has a row, today's
             * check refused and the start-up is not the deferred one. */
            CHECK(RALLY_CALLS==(RALLY_ROWS>=2u && row && !first && !deferred?1u:0u) && !HALF_CALLS);
            CHECK(MK_ASKED(row && !first && !deferred && x/96u!=1u));
            if(!row) {
                CHECK(heap_calls==1u && now==was && !memcmp(old,wire,sizeof(wire)) && proof_out==proof);
                CHECK(io.first_calls==a && io.second_calls==b && io.third_calls==d && io.second_rules==bits);
                CHECK(!was || !memcmp(&out,&plain,sizeof(out)));
            } else {
                CHECK(!heap_calls && io.first_calls==1u && io.first_windows==1u && !io.third_calls && !proof_out);
                CHECK(!io.reviewed_gives && !io.row_calls && !io.routine_calls && !io.v201_calls);
                if(first) CHECK(now && wire[20]==(deferred?5u:3u) && out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA &&
                    out.call.entry_begin==UINT32_C(0x8cd59000) && out.call.entry_bytes==0x47000u);
                else if(rally && !deferred) CHECK(now && !io.second_calls && wire[20]==3u &&
                    out.exits.family==KUI_VMU_NATIVE_EXIT_FAMILY && out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA);
                else if(!rules || deferred) CHECK(!now && !io.second_calls);
                else {
                    /* The rule pass: the submit window alone, the rule bits
                     * alone, and its family's record. */
                    CHECK(io.second_calls==1u && io.second_windows==1u && io.second_rules==63u);
                    CHECK(now && wire[20]==6u && out.exits.family==12u && out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA);
                }
                CHECK(!first || !io.second_calls);
            }
        }
        /* Both passes refuse: no record, and no proof pass. */
        RALLY_SET(0u);
        io.first_passes=io.deferred=false;io.second_family=0u;b1_row=true;heap_calls=0u;
        CHECK(!run(63u|P|B,&out) && io.second_calls==1u && !io.third_calls && !heap_calls && !proof_out);
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
        /* Round B2's second check is asked then, once, and its record is rule
         * g's; not without a rule bit, for the deferred start-up, where the
         * table has no row, or off its route. */
        CHECK(half_calls==1u);half_row=true;
        for(unsigned c=0;c<16u;c++) {
            const uint32_t bits=c&1u?63u:0u;const bool route=c&2u,has=c&4u,late=c&8u;
            memset(&io,0,sizeof(io));io.deferred=late;b1_row=has;heap_calls=0u;RALLY_SET(0u);
            const bool built=run(bits|P|(route?B:0u),&out),asked=bits && route && has && !late;
            CHECK(half_calls==(asked?1u:0u) && built==asked);
            if(built) CHECK(wire[20]==6u && out.exits.family==KUI_VMU_NATIVE_EXIT_PAIR_COMPACT && out.exits.count==3u &&
                out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA && !io.third_calls && !heap_calls && !proof_out);
        }
        half_row=false;
#endif
        b1_row=false;memset(&io,0,sizeof(io));
    }
    puts("Exit rule builder: round B1's table only with its flag and before any allocator scan; without a row, the "
        "same record and passes as without the flag; with one, the rule pass only after today's check, never for the "
        "deferred start-up, and no proof pass");
#endif
    printf("Exit rule builder: %u checks passed; second pass only after a failed first, with the given bits, "
        "never for the deferred start-up, a program without an SDK allocator or the strict path; "
        "the data-word proof pass only after both, only with its bit, no rule first\n",checks);
    return 0;
}
