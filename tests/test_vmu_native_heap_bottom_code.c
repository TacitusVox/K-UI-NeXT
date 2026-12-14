/* SPDX-License-Identifier: GPL-3.0-only */
/* Full original allocator/release code-family contract. Retail inputs are
 * optional external files, never embedded here. The authored fixture checks
 * every instruction bit, exact decoded owner literal roles, callback read
 * bounds, and preservation of harmless, unreferenced literal-pool padding. */
#include "../src/core/vmu_native_heap.c"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned checks,mutants,real_inputs;
#define CHECK(x) do {++checks;assert(x);} while(0)
struct source {uint8_t *data;size_t bytes;uint32_t load;unsigned reads,fail_at;};
static bool source_read(void *context,uint32_t address,uint32_t *value) {
    struct source *s=context;unsigned call=++s->reads;
    CHECK(!(address&3u));CHECK(span(address,4u));
    uint32_t at=phys(address),base=phys(s->load);
    CHECK(at>=base && at-base<=s->bytes && 4u<=s->bytes-(at-base));
    if(s->fail_at && call==s->fail_at)return false;
    *value=h32(s->data+(at-base));return true;
}
static void put16(struct source *s,uint32_t address,uint16_t value) {
    size_t at=phys(address)-phys(s->load);CHECK(at+2u<=s->bytes);
    s->data[at]=(uint8_t)value;s->data[at+1u]=(uint8_t)(value>>8);
}
static void put32(struct source *s,uint32_t address,uint32_t value) {
    put16(s,address,(uint16_t)value);put16(s,address+2u,(uint16_t)(value>>16));
}
static uint16_t get16(struct source *s,uint32_t address) {
    return h16(s->data+phys(address)-phys(s->load));
}
static struct kui_vmu_native_heap fixture(struct source *s,uint32_t alias,uint16_t padding) {
    memset(s->data,0,s->bytes);s->load=alias|UINT32_C(0x0c010000);s->reads=s->fail_at=0u;
    struct kui_vmu_native_heap h={
        .version=1u,.bytes=sizeof(h),.family=KUI_VMU_NATIVE_HEAP_TAIL32,
        .layout=KUI_VMU_NATIVE_HEAP_DISPATCH2,.image_bytes=(uint32_t)s->bytes,.load=s->load,
        .initializer=s->load+0x100u,.initializer_slot=s->load+0x80u,.initializer_target=s->load+0x100u,
        .allocate=s->load+0x1e2u,.release=s->load+0x2b0u,
        .dispatch_cell=alias|UINT32_C(0x0c6ffffc),.dispatch_table=s->load+0x700u,
        .sentinel=alias|UINT32_C(0x0c700000),.cursor_cell=alias|UINT32_C(0x0c700020),
        .begin_cell=alias|UINT32_C(0x0c700024),.bytes_cell=alias|UINT32_C(0x0c700028),
        .begin_copy_cell=alias|UINT32_C(0x0c70002c)};
    for(unsigned i=0;i<sizeof(heap_bottom_allocate_words)/sizeof(heap_bottom_allocate_words[0]);i++)
        put16(s,h.allocate+2u*i,heap_bottom_allocate_words[i]);
    for(unsigned i=0;i<sizeof(heap_bottom_release_words)/sizeof(heap_bottom_release_words[0]);i++)
        put16(s,h.release+2u*i,heap_bottom_release_words[i]);
    const uint32_t roles[7]={h.begin_cell,h.begin_copy_cell,h.bytes_cell,h.sentinel,
        h.cursor_cell,h.dispatch_cell,h.dispatch_table};
    put16(s,h.allocate+0x44u,padding);
    for(unsigned i=0;i<7u;i++)put32(s,h.allocate+0x46u+4u*i,roles[i]);
    put16(s,h.release+0xaeu,0xff0fu);put32(s,h.release+0xb0u,h.dispatch_cell);
    put32(s,h.release+0xb4u,h.cursor_cell);
    return h;
}
static void mutation16(struct source *s,const struct kui_vmu_native_heap *h,uint32_t address) {
    uint16_t saved=get16(s,address);
    for(unsigned bit=0;bit<16u;bit++) {
        put16(s,address,(uint16_t)(saved^(1u<<bit)));
        CHECK(!kui_vmu_native_heap_bottom_code_valid(h,source_read,s));++mutants;
    }
    put16(s,address,saved);
}
static void authored(void) {
    uint8_t data[0x1000];struct source s={data,sizeof(data),0u,0u,0u};
    const uint32_t aliases[3]={0u,UINT32_C(0x80000000),UINT32_C(0xa0000000)};
    const uint16_t paddings[2]={0u,UINT16_MAX};
    for(unsigned a=0;a<3u;a++)for(unsigned pad=0;pad<2u;pad++) {
        struct kui_vmu_native_heap h=fixture(&s,aliases[a],paddings[pad]);
        CHECK(kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));
        /* Literal role words are mutated too; only the documented unused
         * padding halfword has no source consumer and carries no authority. */
        for(unsigned off=0u;off<0xceu;off+=2u)
            if(off!=0x44u)mutation16(&s,&h,h.allocate+off);
        for(unsigned off=0u;off<0x9au;off+=2u)mutation16(&s,&h,h.release+off);
        mutation16(&s,&h,h.release+0xaeu);
        for(unsigned off=0xb0u;off<0xb8u;off+=2u)mutation16(&s,&h,h.release+off);
        /* Every failed observation refuses, including late pointer words. */
        s.reads=0u;CHECK(kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));
        unsigned reads=s.reads;
        for(unsigned fail=1u;fail<=reads;fail++) {
            s.reads=0u;s.fail_at=fail;
            CHECK(!kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));
        }
        s.fail_at=0u;
        /* Generic metadata and bounded image extent cannot be replaced by
         * matching bytes at an unowned address or by another alias role. */
        struct kui_vmu_native_heap bad=h;bad.image_bytes=phys(h.release)-phys(h.load)+0xb7u;
        s.reads=0u;CHECK(!kui_vmu_native_heap_bottom_code_valid(&bad,source_read,&s));CHECK(!s.reads);
        bad=h;bad.family=0u;s.reads=0u;CHECK(!kui_vmu_native_heap_bottom_code_valid(&bad,source_read,&s));CHECK(!s.reads);
        bad=h;bad.initializer+=2u;bad.allocate+=2u;bad.release+=2u;bad.initializer_target+=2u;
        s.reads=0u;CHECK(!kui_vmu_native_heap_bottom_code_valid(&bad,source_read,&s));CHECK(!s.reads);
        CHECK(!kui_vmu_native_heap_bottom_code_valid(NULL,source_read,&s));
        CHECK(!kui_vmu_native_heap_bottom_code_valid(&h,NULL,&s));
    }
}
#if KUI_NATIVE_HEAP_V201
/* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 5, checks 2 and 5): the
 * record row and the code tables on an authored module built from the
 * canonical words. Targeted refusals only, no bit mutants (the owner, 8 Dec). */
static unsigned v201_checks;
static struct kui_vmu_native_heap v201_fixture(struct source *s,uint32_t alias,uint16_t pad) {
    memset(s->data,0,s->bytes);s->load=alias|UINT32_C(0x0c010000);s->reads=s->fail_at=0u;
    struct kui_vmu_native_heap h={
        .version=1u,.bytes=sizeof(h),.family=KUI_VMU_NATIVE_HEAP_V201,
        .layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V201,.image_bytes=(uint32_t)s->bytes,.load=s->load,
        .initializer=s->load+0x100u,.initializer_slot=s->load+0x80u,.initializer_target=s->load+0x100u,
        .allocate=s->load+0x1e4u,.release=s->load+0x2b0u,
        .dispatch_cell=alias|UINT32_C(0x0c6ffffc),.dispatch_table=s->load+0x700u,
        .sentinel=alias|UINT32_C(0x0c700000),.cursor_cell=alias|UINT32_C(0x0c700020),
        .begin_cell=alias|UINT32_C(0x0c700024),.bytes_cell=alias|UINT32_C(0x0c700028),
        .begin_copy_cell=alias|UINT32_C(0x0c70002c)};
    for(unsigned i=0;i<sizeof(heap_v201_allocate_words)/sizeof(heap_v201_allocate_words[0]);i++)
        put16(s,h.allocate+2u*i,heap_v201_allocate_words[i]);
    for(unsigned i=0;i<sizeof(heap_v201_release_words)/sizeof(heap_v201_release_words[0]);i++)
        put16(s,h.release+2u*i,heap_v201_release_words[i]);
    const uint32_t roles[7]={h.begin_cell,h.begin_copy_cell,h.bytes_cell,h.sentinel,
        h.cursor_cell,h.dispatch_cell,h.dispatch_table};
    for(unsigned i=0;i<7u;i++)put32(s,h.allocate+0x44u+4u*i,roles[i]);
    put16(s,h.release+0xb6u,pad);
    put32(s,h.release+0xb8u,h.dispatch_cell);put32(s,h.release+0xbcu,h.cursor_cell);
    return h;
}
static bool v201_refused(struct source *s,const struct kui_vmu_native_heap *h,uint32_t address,uint16_t value) {
    uint16_t saved=get16(s,address);put16(s,address,value);
    bool refused=!kui_vmu_native_heap_bottom_code_valid(h,source_read,s);
    put16(s,address,saved);++v201_checks;return refused;
}
static void v201(void) {
    uint8_t data[0x1000];struct source s={data,sizeof(data),0u,0u,0u};
    const uint32_t aliases[3]={0u,UINT32_C(0x80000000),UINT32_C(0xa0000000)};
    const uint16_t pads[2]={0u,UINT16_MAX};
    CHECK(sizeof(heap_v201_allocate_words)==0xccu && sizeof(heap_v201_release_words)==0xb6u);
    for(unsigned a=0;a<3u;a++)for(unsigned pad=0;pad<2u;pad++) {
        struct kui_vmu_native_heap h=v201_fixture(&s,aliases[a],pads[pad]);
        /* The row admits (5,3); its pad at release+B6 is never read. */
        CHECK(kui_vmu_native_heap_metadata_valid(&h));
        CHECK(kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));
        /* Check 2's four targeted refusals. */
        CHECK(v201_refused(&s,&h,h.allocate+0x1au,0x6544u));
        CHECK(v201_refused(&s,&h,h.release+0x40u,0x3547u));
        CHECK(v201_refused(&s,&h,h.allocate+0x4cu,0x0029u));
        CHECK(v201_refused(&s,&h,h.release+0x0au,0x6703u));
        /* The release literals and the reviewed tables at this module. */
        CHECK(v201_refused(&s,&h,h.release+0xb8u,0u));
        CHECK(v201_refused(&s,&h,h.release+0xbcu,0u));
        struct kui_vmu_native_heap bad=h;bad.family=KUI_VMU_NATIVE_HEAP_TAIL32;
        bad.layout=KUI_VMU_NATIVE_HEAP_DISPATCH2;bad.allocate-=2u;
        CHECK(!kui_vmu_native_heap_bottom_code_valid(&bad,source_read,&s));
        /* Check 5: the row refuses (5,1), (1,3), allocate at +0xE2, an
         * unaligned initializer and a dispatch cell other than sentinel-4. */
        bad=h;bad.layout=KUI_VMU_NATIVE_HEAP_DISPATCH2;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.family=KUI_VMU_NATIVE_HEAP_TAIL32;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.allocate-=2u;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.initializer+=2u;bad.allocate+=2u;bad.release+=2u;bad.initializer_target+=2u;
        CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        s.reads=0u;CHECK(!kui_vmu_native_heap_bottom_code_valid(&bad,source_read,&s));CHECK(!s.reads);
        bad=h;bad.dispatch_cell-=4u;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.image_bytes=phys(h.initializer)-phys(h.load)+0x26fu;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.layout=4u;bad.family=7u;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        /* A failed read refuses. */
        s.reads=0u;CHECK(kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));
        unsigned reads=s.reads;s.reads=0u;s.fail_at=reads;
        CHECK(!kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));s.fail_at=0u;
        CHECK(!kui_vmu_native_heap_bottom_code_valid(&h,NULL,&s));
        ++v201_checks;
    }
}
#endif
#if KUI_NATIVE_PD107
/* syMalloc 1.01 (docs/cdda-early-sdk-pd107-spec.md 3.4): the record row
 * (7,4), the whole-module table with its two pools, and the identity
 * literals at +0x148, on an authored module built from the reviewed words.
 * Named cases only, no bit sweep (the owner's request of 5 December). */
static unsigned v101_checks;
static struct kui_vmu_native_heap v101_fixture(struct source *s,uint32_t alias,uint16_t pad) {
    memset(s->data,0,s->bytes);s->load=alias|UINT32_C(0x0c010000);s->reads=s->fail_at=0u;
    struct kui_vmu_native_heap h={
        .version=1u,.bytes=sizeof(h),.family=KUI_VMU_NATIVE_HEAP_V101,
        .layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V101,.image_bytes=0x1000u,.load=s->load,
        .initializer=s->load+0x100u,.initializer_slot=s->load+0x80u,.initializer_target=s->load+0x100u,
        .allocate=s->load+0x1aau,.release=s->load+0x266u,
        .sentinel=s->load+0x8000u,.cursor_cell=s->load+0x8020u,
        .begin_cell=s->load+0x8024u,.bytes_cell=s->load+0x8028u,.begin_copy_cell=s->load+0x802cu};
    for(unsigned i=0;i<sizeof(heap_v101_module_words)/sizeof(heap_v101_module_words[0]);i++)
        put16(s,h.initializer+2u*i,heap_v101_module_words[i]);
    put16(s,h.initializer+0x144u,0xff0fu);put16(s,h.initializer+0x146u,pad);
    put32(s,h.initializer+0x148u,h.begin_cell);put32(s,h.initializer+0x14cu,h.begin_copy_cell);
    put32(s,h.initializer+0x150u,h.bytes_cell);put32(s,h.initializer+0x154u,h.sentinel);
    put32(s,h.initializer+0x158u,h.cursor_cell);
    put16(s,h.initializer+0x260u,0xff0fu);put16(s,h.initializer+0x262u,pad);
    put32(s,h.initializer+0x264u,h.cursor_cell);
    return h;
}
static bool v101_refused(struct source *s,const struct kui_vmu_native_heap *h,uint32_t address,uint16_t value) {
    uint16_t saved=get16(s,address);put16(s,address,value);
    bool refused=!kui_vmu_native_heap_bottom_code_valid(h,source_read,s);
    put16(s,address,saved);++v101_checks;return refused;
}
/* The state 1.01's initializer leaves for begin and bytes (its own stores,
 * then its release of the whole block), and the three identity literals. */
static void v101_pool(struct source *s,const struct kui_vmu_native_heap *h,uint32_t begin,uint32_t bytes) {
    put32(s,h->begin_cell,begin);put32(s,h->begin_copy_cell,begin);put32(s,h->bytes_cell,bytes);
    put32(s,h->sentinel,begin);put32(s,h->sentinel+4u,0u);put32(s,h->cursor_cell,h->sentinel);
    put32(s,begin,h->sentinel);put32(s,begin+4u,bytes/32u);
}
static void v101(void) {
    static uint8_t data[0x20000];struct source s={data,sizeof(data),0u,0u,0u};
    const uint32_t aliases[3]={0u,UINT32_C(0x80000000),UINT32_C(0xa0000000)};
    const uint16_t pads[2]={0u,UINT16_MAX};
    CHECK(sizeof(heap_v101_module_words)==0x268u);
    for(unsigned a=0;a<3u;a++)for(unsigned pad=0;pad<2u;pad++) {
        struct kui_vmu_native_heap h=v101_fixture(&s,aliases[a],pads[pad]);
        /* The row admits (7,4); its pads at +0x146 and +0x262 are never read. */
        CHECK(kui_vmu_native_heap_metadata_valid(&h));
        CHECK(kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));
        /* One word in each routine: the initializer's add #32 (1.35's add
         * #31), allocate's head, release's save (2.01's R7 form), the
         * initializer's BRA into release, and realloc's last words. */
        CHECK(v101_refused(&s,&h,h.initializer+0x2u,0x741fu));
        CHECK(v101_refused(&s,&h,h.allocate+0x2u,0x9348u));
        CHECK(v101_refused(&s,&h,h.release+0xau,0x6703u));
        CHECK(v101_refused(&s,&h,h.initializer+0x30u,0xa098u));
        CHECK(v101_refused(&s,&h,h.initializer+0x25eu,0x0009u));
        /* The pools' roles: both masks, each cell literal, the cursor twice. */
        CHECK(v101_refused(&s,&h,h.initializer+0x144u,0xff0eu));
        CHECK(v101_refused(&s,&h,h.initializer+0x260u,0xff0eu));
        for(uint32_t at=0x148u;at<0x15cu;at+=4u)CHECK(v101_refused(&s,&h,h.initializer+at,0u));
        CHECK(v101_refused(&s,&h,h.initializer+0x264u,0u));
        /* The row refuses mixed pairs, 1.35's offsets, an unaligned
         * initializer, a dispatch cell or table, and a short image. */
        struct kui_vmu_native_heap bad=h;bad.layout=KUI_VMU_NATIVE_HEAP_DIRECT;
        CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.family=KUI_VMU_NATIVE_HEAP_DIRECT32;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.allocate+=4u;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.release-=6u;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.initializer+=2u;bad.allocate+=2u;bad.release+=2u;bad.initializer_target+=2u;
        CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        s.reads=0u;CHECK(!kui_vmu_native_heap_bottom_code_valid(&bad,source_read,&s));CHECK(!s.reads);
        bad=h;bad.dispatch_cell=h.sentinel-4u;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.dispatch_table=h.load+0x700u;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        bad=h;bad.image_bytes=phys(h.initializer)-phys(h.load)+0x267u;CHECK(!kui_vmu_native_heap_metadata_valid(&bad));
        /* A failed read refuses. */
        s.reads=0u;CHECK(kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));
        unsigned reads=s.reads;s.reads=0u;s.fail_at=reads;
        CHECK(!kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));s.fail_at=0u;
        CHECK(!kui_vmu_native_heap_bottom_code_valid(&h,NULL,&s));
        /* The pool 1.01 makes from R4 and the identity at +0x148. */
        const uint32_t r4=s.load+0xfff0u-0x10u,bytes=0x8000u;
        const uint32_t begin=KUI_VMU_NATIVE_HEAP_POOL_BEGIN(h.family,r4);
        CHECK(begin==r4+32u && KUI_VMU_NATIVE_HEAP_POOL_BEGIN(KUI_VMU_NATIVE_HEAP_DIRECT32,r4)==r4);
        CHECK(KUI_VMU_NATIVE_HEAP_RELEASE_PHASE(h.family)==2u && (h.release&3u)==2u);
        CHECK(KUI_VMU_NATIVE_HEAP_RELEASE_PHASE(KUI_VMU_NATIVE_HEAP_DIRECT32)==0u);
        v101_pool(&s,&h,begin,bytes);
        struct kui_vmu_native_heap_lease lease;
        CHECK(kui_vmu_native_heap_fresh(&h,source_read,&s,begin,bytes,1u,0x1000u,&lease));
        CHECK(kui_vmu_native_heap_bottom_fresh(&h,source_read,&s,begin,bytes,1u,0x1000u,&lease));
        /* 1.35's identity offsets (+0x14C) do not stand for 1.01's. */
        put32(&s,h.initializer+0x148u,h.begin_copy_cell);
        CHECK(!kui_vmu_native_heap_fresh(&h,source_read,&s,begin,bytes,1u,0x1000u,&lease));
        put32(&s,h.initializer+0x148u,h.begin_cell);
        /* The call's own R4 is not the pool. */
        v101_pool(&s,&h,r4,bytes);
        CHECK(!kui_vmu_native_heap_fresh(&h,source_read,&s,begin,bytes,1u,0x1000u,&lease));
        ++v101_checks;
    }
}
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY && KUI_VMU_NATIVE_HEAP_REVIEWED
/* K-UI's syMalloc 1.01 scan and its NEG start-up (pd 1.07 spec 3.4) on the
 * authored module: found once with its cells, release at 2 mod 4, the one
 * slot; a second copy is ambiguous; a changed word or no module is none.
 * The call computes R5 by NEG, which the proof follows for family 7. */
static void v101_scan(void) {
    static uint8_t data[0x20000];struct source s={data,sizeof(data),0u,0u,0u};
    struct kui_vmu_native_heap h=v101_fixture(&s,UINT32_C(0x80000000),0u),got;
    const size_t n=0x1000u;
    put32(&s,h.initializer_slot,h.initializer);
    /* The start-up: R4 the pool, R1 minus its size, NEG R1,R5, the slot's
     * load into R3, JSR @R3, NOP. */
    put16(&s,s.load+0x40u,0xd407u);put32(&s,s.load+0x60u,UINT32_C(0x8c400000));
    put16(&s,s.load+0x42u,0xd108u);put32(&s,s.load+0x64u,UINT32_C(0xfff00000));
    put16(&s,s.load+0x44u,0x651bu);
    put16(&s,s.load+0x46u,0xd30eu);put16(&s,s.load+0x48u,0x430bu);put16(&s,s.load+0x4au,0x0009u);
    CHECK(kui_vmu_native_heap_discover_v101(data,n,s.load,&got)==KUI_VMU_NATIVE_HEAP_FOUND);
    CHECK(got.family==KUI_VMU_NATIVE_HEAP_V101 && got.layout==KUI_VMU_NATIVE_HEAP_LAYOUT_V101 &&
        got.initializer==h.initializer && got.allocate==h.allocate && got.release==h.release &&
        (got.release&3u)==2u && got.sentinel==h.sentinel && got.cursor_cell==h.cursor_cell &&
        got.begin_cell==h.begin_cell && got.bytes_cell==h.bytes_cell && got.begin_copy_cell==h.begin_copy_cell &&
        !got.dispatch_cell && !got.dispatch_table && got.image_bytes==n && got.load==s.load &&
        got.initializer_slot==h.initializer_slot && got.initializer_target==h.initializer);
    ++v101_checks;
    /* The call, with R5 from NEG. */
    struct kui_vmu_native_heap_call call;
    CHECK(kui_vmu_native_heap_call_discover(data,n,&got,&call) && call.load==s.load+0x46u &&
        call.call==s.load+0x48u && call.return_pr==s.load+0x4cu &&
        call.entry_begin==UINT32_C(0x8c400000) && call.entry_bytes==0x100000u);
    ++v101_checks;
    /* MOV R1,R5 in its place: no call (the size is not RAM). */
    put16(&s,s.load+0x44u,0x6513u);CHECK(!kui_vmu_native_heap_call_discover(data,n,&got,&call));
    put16(&s,s.load+0x44u,0x651bu);++v101_checks;
    /* NEG of an unknown register: no call. */
    put16(&s,s.load+0x44u,0x652bu);CHECK(!kui_vmu_native_heap_call_discover(data,n,&got,&call));
    put16(&s,s.load+0x44u,0x651bu);++v101_checks;
    /* A second copy of the module: ambiguous. */
    memcpy(data+0x800u,data+0x100u,0x268u);
    CHECK(kui_vmu_native_heap_discover_v101(data,n,s.load,&got)==KUI_VMU_NATIVE_HEAP_AMBIGUOUS);
    memset(data+0x800u,0,0x268u);++v101_checks;
    /* One module word changed, or no module: none. */
    put16(&s,h.initializer+0x30u,0xa098u);
    CHECK(kui_vmu_native_heap_discover_v101(data,n,s.load,&got)==KUI_VMU_NATIVE_HEAP_NONE);
    put16(&s,h.initializer+0x30u,heap_v101_module_words[0x18]);++v101_checks;
    CHECK(kui_vmu_native_heap_discover_v101(data,n,s.load,&got)==KUI_VMU_NATIVE_HEAP_FOUND);
    put16(&s,h.initializer,0x2fe7u);
    CHECK(kui_vmu_native_heap_discover_v101(data,n,s.load,&got)==KUI_VMU_NATIVE_HEAP_NONE);
    put16(&s,h.initializer,0x2fe6u);++v101_checks;
    /* The initializer at 2 mod 4 is never a candidate. */
    memmove(data+0x102u,data+0x100u,0x268u);
    CHECK(kui_vmu_native_heap_discover_v101(data,n,s.load,&got)==KUI_VMU_NATIVE_HEAP_NONE);
    ++v101_checks;
    /* Today's scan finds none of it: 1.01 is K-UI's own scan. */
    h=v101_fixture(&s,UINT32_C(0x80000000),0u);
    CHECK(kui_vmu_native_heap_discover(data,n,s.load,&got)!=KUI_VMU_NATIVE_HEAP_FOUND);
    ++v101_checks;
    /* A direct call is not the wrapper form. */
    CHECK(!kui_vmu_native_heap_call_is_wrapper(&h,&call));++v101_checks;
}
/* The wrapper form (docs/cdda-early-sdk-pd107-round-4-spec.md 3.3) on an
 * authored caller and wrapper beside the authored module: the caller loads
 * the wrapper's address into R2 and calls it, R4's ADD #32 in the delay
 * slot; the wrapper stores five words, clears its table and tail-jumps
 * through the slot. Each condition broken alone refuses. */
#define W_ENTRY 0x380u
static struct kui_vmu_native_heap wrapper_fixture(struct source *s) {
    struct kui_vmu_native_heap h=v101_fixture(s,UINT32_C(0x80000000),0u);
    static const uint16_t code[27]={
        0xe600,0x2fe6,0xd30c,0x6e63,0x2342,0xd20c,0x2252,0xd10c,0x2162,0xd30c,0x2352,0xd20c,0x2262,
        0x9117,0xd70c,0x7e01,0x6063,0x63ef,0x2762,0x3313,0x8172,0x8173,0x8ff7,0x7708,0xd308,0x432b,0x6ef6};
    for(unsigned i=0;i<27u;i++)put16(s,s->load+W_ENTRY+2u*i,code[i]);
    /* The five words at 8C100000, the count, the table at +20, the slot. */
    for(unsigned i=0;i<5u;i++)put32(s,s->load+0x3b8u+4u*i,UINT32_C(0x8c100000)+4u*i);
    put16(s,s->load+0x3ccu,0x1000u);put32(s,s->load+0x3d0u,UINT32_C(0x8c100014));
    h.initializer_slot=s->load+0x3d4u;put32(s,h.initializer_slot,h.initializer);
    /* The caller: R4 X, R1 minus the size, NEG R1,R5, the wrapper's address
     * into R2 from its word, JSR @R2, ADD #32,R4. */
    put16(s,s->load+0x40u,0xd407u);put32(s,s->load+0x60u,UINT32_C(0x8c3fffe0));
    put16(s,s->load+0x42u,0xd108u);put32(s,s->load+0x64u,UINT32_C(0xfff00000));
    put16(s,s->load+0x44u,0x651bu);
    put16(s,s->load+0x46u,0xd208u);put32(s,s->load+0x68u,s->load+W_ENTRY);
    put16(s,s->load+0x48u,0x420bu);put16(s,s->load+0x4au,0x7420u);
    return h;
}
static bool wrapper_refused(struct source *s,const struct kui_vmu_native_heap *h) {
    struct kui_vmu_native_heap_call call;++v101_checks;
    return !v101_wrapper(s->data,0x1000u,h,W_ENTRY+0x30u,&call);
}
static void v101_wrapper_cases(void) {
    static uint8_t data[0x20000];struct source s={data,sizeof(data),0u,0u,0u};
    const size_t n=0x1000u;
    struct kui_vmu_native_heap h=wrapper_fixture(&s),bad;struct kui_vmu_native_heap_call call;
    const uint32_t slot_load=s.load+W_ENTRY+0x30u;
    /* Proved, with the expected record; the slot's load is the record's. */
    CHECK(wrapper_refused(&s,&h)==false);
    CHECK(kui_vmu_native_heap_call_discover(data,n,&h,&call));
    CHECK(call.load==slot_load && call.call==s.load+0x48u && call.return_pr==s.load+0x4cu &&
        call.entry_begin==UINT32_C(0x8c400000) && call.entry_bytes==0x100000u);
    CHECK(kui_vmu_native_heap_call_is_wrapper(&h,&call));
    /* An RTS and its slot before the entry stand for the padding. */
    put16(&s,s.load+W_ENTRY-4u,0x000bu);put16(&s,s.load+W_ENTRY-2u,0x0009u);
    CHECK(!wrapper_refused(&s,&h));
    /* 2. One halfword of the code (R4 stored where R5 is). */
    h=wrapper_fixture(&s);put16(&s,s.load+W_ENTRY+0x14u,0x2342u);CHECK(wrapper_refused(&s,&h));
    CHECK(!kui_vmu_native_heap_call_discover(data,n,&h,&call));
    /* 3. The padding: an instruction runs into the entry. */
    h=wrapper_fixture(&s);put16(&s,s.load+W_ENTRY-2u,0x0009u);CHECK(wrapper_refused(&s,&h));
    /* 4. The words not consecutive; the table not after them; the count;
     * the table reaching R4; the words inside the image. */
    h=wrapper_fixture(&s);put32(&s,s.load+0x3c0u,UINT32_C(0x8c10000c));CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);put32(&s,s.load+0x3d0u,UINT32_C(0x8c100018));CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);put16(&s,s.load+0x3ccu,0x0fffu);CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);
    for(unsigned i=0;i<5u;i++)put32(&s,s.load+0x3b8u+4u*i,UINT32_C(0x8c3f8000)+4u*i);
    put32(&s,s.load+0x3d0u,UINT32_C(0x8c3f8014));CHECK(wrapper_refused(&s,&h));
    for(unsigned i=0;i<5u;i++)put32(&s,s.load+0x3b8u+4u*i,UINT32_C(0x8c3f7fe0)+4u*i);
    put32(&s,s.load+0x3d0u,UINT32_C(0x8c3f7ff4));CHECK(!wrapper_refused(&s,&h));
    for(unsigned i=0;i<5u;i++)put32(&s,s.load+0x3b8u+4u*i,s.load+0x800u+4u*i);
    put32(&s,s.load+0x3d0u,s.load+0x814u);CHECK(wrapper_refused(&s,&h));
    /* 5. A second word naming the entry, in another alias; its load into R4. */
    h=wrapper_fixture(&s);put32(&s,s.load+0x700u,UINT32_C(0xac010380));CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);put16(&s,s.load+0x46u,0xd408u);put16(&s,s.load+0x48u,0x440bu);CHECK(wrapper_refused(&s,&h));
    /* 6. A word naming the body, or the halfword before the entry; a MOVA
     * into the body; a branch into the body; a MOV.W or a branch reaching
     * the slot. */
    h=wrapper_fixture(&s);put32(&s,s.load+0x700u,s.load+W_ENTRY+0x10u);CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);put32(&s,s.load+0x700u,s.load+W_ENTRY-2u);CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);put16(&s,s.load+0x370u,0xc704u);CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);put16(&s,s.load+0x600u,0xaecdu);CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);put16(&s,s.load+0x370u,0x9130u);CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);put16(&s,s.load+0x370u,0xa030u);CHECK(wrapper_refused(&s,&h));
    /* 7. R5 not a 32-byte multiple; R4 unknown. */
    h=wrapper_fixture(&s);put32(&s,s.load+0x64u,UINT32_C(0xfff00010));CHECK(wrapper_refused(&s,&h));
    h=wrapper_fixture(&s);put16(&s,s.load+0x40u,0x6473u);CHECK(wrapper_refused(&s,&h));
    /* 8. The caller's window loads the allocator's slot (into R7). */
    h=wrapper_fixture(&s);put16(&s,s.load+0x3eu,0xd7e5u);CHECK(wrapper_refused(&s,&h));
    /* 1. The same image with a family-1 allocator: no wrapper. */
    h=wrapper_fixture(&s);bad=h;bad.family=KUI_VMU_NATIVE_HEAP_TAIL32;CHECK(wrapper_refused(&s,&bad));
    CHECK(!kui_vmu_native_heap_call_is_wrapper(&bad,&call));
}
#endif
#endif
static uint8_t *file(const char *path,size_t *bytes) {
    FILE *f=fopen(path,"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));
    long n=ftell(f);CHECK(n>0 && n<=0xc00000);rewind(f);
    uint8_t *p=malloc((size_t)n);CHECK(p);CHECK(fread(p,1u,(size_t)n,f)==(size_t)n);CHECK(!fclose(f));
    *bytes=(size_t)n;return p;
}
static void real(const char *program,const char *record) {
    size_t n,wn;uint8_t *data=file(program,&n),*wire=file(record,&wn);CHECK(wn==1024u);
    struct kui_vmu_native_heap h;uint32_t *fields=(uint32_t *)(void *)&h;
    CHECK(sizeof(h)==72u);
    for(unsigned i=0;i<18u;i++)fields[i]=h32(wire+608u+4u*i);
    CHECK(h.image_bytes<=n);
    struct source s={data,h.image_bytes,h.load,0u,0u};
    CHECK(kui_vmu_native_heap_bottom_code_valid(&h,source_read,&s));
    ++real_inputs;free(wire);free(data);
}
int main(int argc,char **argv) {
    CHECK(!(argc%2==0));authored();
#if KUI_NATIVE_HEAP_V201
    v201();
    printf("syMalloc 2.01: %u targeted cases\n",v201_checks);
#endif
#if KUI_NATIVE_PD107
    v101();
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY && KUI_VMU_NATIVE_HEAP_REVIEWED
    v101_scan();
    v101_wrapper_cases();
#endif
    printf("syMalloc 1.01: %u targeted cases\n",v101_checks);
#endif
    for(int i=1;i+1<argc;i+=2)real(argv[i],argv[i+1]);
    printf("Native bottom allocator code: %u checks, %u bit mutants refused, %u external originals accepted\n",checks,mutants,real_inputs);
    return 0;
}
