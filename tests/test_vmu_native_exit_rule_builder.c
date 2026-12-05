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
#define kui_vmu_native_heap_discover fake_heap
#define kui_vmu_native_heap_call_discover fake_call
#define kui_vmu_native_heap_fixed_plan fake_fixed
#define kui_vmu_native_heap_arena_plan fake_arena
#define kui_vmu_native_heap_metadata_valid fake_metadata
#define kui_vmu_native_early_p2_calls_valid fake_p2
#define kui_vmu_native_exit_literal_pool_valid fake_pool
#define kui_vmu_native_exit_discover_guarded fake_first
#define kui_vmu_native_exit_discover_rules fake_second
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
} io;
static const uint32_t submit=UINT32_C(0x8c010100),initializer=UINT32_C(0x8c010200),release_at=UINT32_C(0x8c010300);
bool fake_layout(const void *image,size_t n,uint32_t address,struct kui_vmu_native_discovery *d,
    struct kui_vmu_native_layout *l,const struct kui_sha256_prefix *source) {
    (void)source;
    *d=(struct kui_vmu_native_discovery){.version=KUI_VMU_NATIVE_DISCOVERY_VERSION,.bytes=sizeof(*d),
        .family=io.deferred?KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1:KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,
        .image_bytes=(uint32_t)n,.load_address=address,.requirements=KUI_VMU_NATIVE_REQUIREMENTS,
        .submit=submit,.gate_register=12u};
    hash(image,n,d->image_sha256);
    *l=(struct kui_vmu_native_layout){.version=KUI_VMU_NATIVE_LAYOUT_VERSION,.bytes=sizeof(*l),
        .rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48,.inputs=1u,.initializer_call=address+0x80u+(io.deferred?44u:26u)};
    return true;
}
enum kui_vmu_native_heap_result fake_heap(const void *image,size_t n,uint32_t address,
    struct kui_vmu_native_heap *h) {
    (void)image;
    if(io.heap!=KUI_VMU_NATIVE_HEAP_FOUND)return io.heap;
    *h=(struct kui_vmu_native_heap){.version=KUI_VMU_NATIVE_HEAP_VERSION,.bytes=sizeof(*h),
        .family=KUI_VMU_NATIVE_HEAP_TAIL32,.layout=KUI_VMU_NATIVE_HEAP_DISPATCH2,.image_bytes=(uint32_t)n,
        .load=address,.initializer=initializer,.initializer_slot=address+0x40u,.release=release_at};
    return KUI_VMU_NATIVE_HEAP_FOUND;
}
bool fake_call(const void *image,size_t n,const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *c) {
    (void)image;(void)n;(void)h;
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
bool fake_metadata(const struct kui_vmu_native_heap *h) {(void)h;return false;}
bool fake_p2(const void *image,size_t n,const struct kui_vmu_native_discovery *d,uint32_t call,uint32_t maple) {
    (void)image;(void)n;(void)d;(void)call;(void)maple;return true;
}
bool fake_pool(const void *image,size_t n,const struct kui_vmu_native_exit *e) {(void)image;(void)n;(void)e;return false;}
static void exits(struct kui_vmu_native_exit *out,size_t n,uint32_t family) {
    *out=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(*out),.family=family,
        .load=load,.image_bytes=(uint32_t)n,.count=3u,
        .entries={load+0x400u,load+0x400u+(family==12u?54u:48u),load+0x500u,0u},.exec_thunk=load+0x500u+106u};
    if(family==12u) {out->count=2u;out->entries[2]=out->exec_thunk=0u;}
}
static void windows_checked(const struct kui_vmu_native_patch_window *w,size_t count) {
    if(count==1u) {CHECK(w[0].begin==submit && w[0].bytes==12u);return;}
    CHECK(count==3u && w[0].begin==submit && w[0].bytes==12u && w[1].begin==initializer && w[1].bytes==12u &&
        w[2].begin==release_at && w[2].bytes==20u);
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
static uint8_t image[1024],wire[1024];
static void program(void) {
    for(unsigned i=0;i<sizeof(image);i++)image[i]=(uint8_t)(i*17u+1u);
    /* The allocator's release window, as release_window() reads it. */
    static const uint16_t ops[10]={0x0002,0x9300|7u,0x4009,0x4009,0xc90f,0x6703,0x0002,0x2039,0xcbf0,0x400e};
    uint8_t *p=image+(release_at-load);
    for(unsigned i=0;i<10u;i++) {p[2u*i]=(uint8_t)ops[i];p[2u*i+1u]=(uint8_t)(ops[i]>>8);}
    p[6u+2u*7u]=0x0fu;p[6u+2u*7u+1u]=0xffu;
}
static bool run(uint32_t rules,struct kui_vmu_native_resolution *out) {
    io.first_calls=io.second_calls=io.first_windows=io.second_windows=0u;io.second_rules=0u;
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,sizeof(image),whole);
    memset(wire,0xa5,sizeof(wire));
    bool result=kui_vmu_native_resolution_cache_build_rules(image,sizeof(image),load,wire,sizeof(wire),out,&marks,rules);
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
    printf("Exit rule builder: %u checks passed; second pass only after a failed first, with the given bits, "
        "never for the deferred start-up, a program without an SDK allocator or the strict path\n",checks);
    return 0;
}
