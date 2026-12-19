/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-early-sdk-leftovers-spec.md 4, the host test of the twin
 * start-up row (KUI_NATIVE_TWIN_START, K-UI's record builder only).
 *   3.2 on an authored program: two copies of a DIRECT32 start-up call
 *       built from the reviewed allocator tables, under authored rows (their
 *       digests are test identities supplied as the caller's SHA-256, as the
 *       record builder supplies the image's own). It passes with the kept
 *       slot and the call's values; one refusal for each line of 3.2.
 *   3.4 and the original, where KUI_TEST_TWIN_1146 names the owner's
 *       Shutokou Battle (J, trial, 6107134) 1ST_READ.BIN: the row passes and
 *       the heap and layout equal the spec's 2.1. The layout's refusals run on
 *       edited copies of that program in memory (the twin call at another
 *       address, other buffers, a third call); without it they are skipped and
 *       the test says so. No program bytes are stored or printed.
 * The record digest on the production switches is the build's check 4. The
 * file is built twice: with KUI_TWIN_TEST_LAYOUT, an object holding the pd 1.09
 * layout's static root search; without, the test with the heap source. */
#if !KUI_NATIVE_TWIN_START
#error "This test is for K-UI's build with the twin start-up rows"
#endif
#if defined(KUI_TWIN_TEST_LAYOUT) && KUI_TWIN_TEST_LAYOUT
#include "../src/core/vmu_native_layout.c"
bool twin_test_pd109_from_bound(const void *image,size_t n,const struct kui_vmu_native_discovery *d,
    struct kui_vmu_native_layout *out);
bool twin_test_pd109_from_bound(const void *image,size_t n,const struct kui_vmu_native_discovery *d,
    struct kui_vmu_native_layout *out) {
    return pd109_from_bound(image,n,d,out);
}
#else
#define AUTHORED_BYTES 0x4000u
#define SHUTOKOU_BYTES 1089504u
#define TAG(t) {t,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32}
#define A(x) (UINT32_C(0x8c010000)+(x))
#define POOL UINT32_C(0x8c100000)
#define POOL_BYTES UINT32_C(0x00200000)
/* The authored rows (tags 0x41 to 0x46), then rows on Shutokou Battle's
 * size for the layout's refusals (tags 0x61 and 0x62). */
#define KUI_VMU_NATIVE_TWIN_START_TEST_ROWS \
    {AUTHORED_BYTES,TAG(0x41),A(0x214),A(0x206),A(0x414),A(0x406),POOL,POOL_BYTES,0u,0u}, \
    {AUTHORED_BYTES,TAG(0x42),A(0x218),A(0x206),A(0x414),A(0x406),POOL,POOL_BYTES,0u,0u}, \
    {AUTHORED_BYTES,TAG(0x43),A(0x214),A(0x206),A(0x418),A(0x406),POOL,POOL_BYTES,0u,0u}, \
    {AUTHORED_BYTES,TAG(0x44),A(0x214),A(0x208),A(0x414),A(0x406),POOL,POOL_BYTES,0u,0u}, \
    {AUTHORED_BYTES,TAG(0x45),A(0x214),A(0x206),A(0x414),A(0x408),POOL,POOL_BYTES,0u,0u}, \
    {AUTHORED_BYTES,TAG(0x46),A(0x214),A(0x206),A(0x414),A(0x406),POOL+0x20u,POOL_BYTES,0u,0u}, \
    {SHUTOKOU_BYTES,TAG(0x61),UINT32_C(0x8c010278),UINT32_C(0x8c0101e8),UINT32_C(0x8c010418), \
     UINT32_C(0x8c010388),UINT32_C(0x8c42caa0),UINT32_C(0x00bd3560),UINT32_C(0x8c01020a),UINT32_C(0x8c0103ac)}, \
    {SHUTOKOU_BYTES,TAG(0x62),UINT32_C(0x8c010278),UINT32_C(0x8c0101e8),UINT32_C(0x8c010418), \
     UINT32_C(0x8c010388),UINT32_C(0x8c42caa0),UINT32_C(0x00bd3560),UINT32_C(0x8c01020c),UINT32_C(0x8c0103aa)}
#include "../src/core/vmu_native_heap.c"
#include "kui/hash.h"
#include "kui/vmu_native_layout.h"
#include <stdio.h>
#include <stdlib.h>
bool twin_test_pd109_from_bound(const void *image,size_t n,const struct kui_vmu_native_discovery *d,
    struct kui_vmu_native_layout *out);
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"twin start-up test failed at line %u\n",__LINE__);exit(1);}} while(0)

/* The authored program: base 8C010000, the DIRECT32 initializer at +0x1000,
 * copy A's call at +0x200 (slot +0x214) and copy B's at +0x400 (slot +0x414). */
enum {INIT=0x1000u,COPY_A=0x200u,COPY_B=0x400u};
#define SENTINEL UINT32_C(0x8c300000)
static uint8_t image[AUTHORED_BYTES];
static void put16(size_t at,uint16_t v) {image[at]=(uint8_t)v;image[at+1u]=(uint8_t)(v>>8);}
static void put32(size_t at,uint32_t v) {put16(at,(uint16_t)v);put16(at+2u,(uint16_t)(v>>16));}
/* syMalloc 1.35 as direct_candidate() and the bottom code contract read it. */
static void allocator(size_t init) {
    for(unsigned i=0;i<sizeof(direct_words)/sizeof(direct_words[0]);i++)
        put16(init+direct_words[i].offset,direct_words[i].value);
    /* The five cell loads, each MOV.L @(disp,PC) into its literal at +0x40. */
    put16(init+0x02u,0xd30fu);put16(init+0x06u,0xd70fu);put16(init+0x0au,0xd20fu);
    put16(init+0x14u,0xd40du);put16(init+0x16u,0xd30eu);
    put32(init+0x40u,SENTINEL+0x2cu);put32(init+0x44u,SENTINEL+0x24u);put32(init+0x48u,SENTINEL+0x28u);
    put32(init+0x4cu,SENTINEL);put32(init+0x50u,SENTINEL+0x20u);
    const size_t allocate=init+0xaeu,release=init+0x160u;
    for(unsigned i=0;i<77u;i++) {
        uint16_t w=heap_bottom_allocate_words[i<33u?i:i+16u];
        switch(2u*i) {
        case 0x06u:w=0x9348u;break;case 0x18u:w=0xde25u;break;case 0x34u:w=0x8b1cu;break;
        case 0x3au:w=0x8b02u;break;case 0x3eu:w=0xa008u;break;case 0x54u:w=0x9321u;break;
        case 0x78u:w=0x920fu;break;case 0x90u:w=0xafceu;break;default:break;
        }
        put16(allocate+2u*i,w);
    }
    put16(allocate+0x9au,0xff0fu);
    const uint32_t roles[5]={SENTINEL+0x24u,SENTINEL+0x2cu,SENTINEL+0x28u,SENTINEL,SENTINEL+0x20u};
    for(unsigned i=0;i<5u;i++) put32(allocate+0x9eu+4u*i,roles[i]);
    for(unsigned i=0;i<sizeof(heap_bottom_release_words)/sizeof(heap_bottom_release_words[0]);i++) {
        uint16_t w=heap_bottom_release_words[i];
        switch(2u*i) {
        case 0x02u:w=0x937eu;break;case 0x18u:w=0xd33au;break;
        case 0x80u:w=0xd220u;break;case 0x88u:w=0x923bu;break;default:break;
        }
        put16(release+2u*i,w);
    }
    put16(release+0x102u,0xff0fu);put32(release+0x104u,SENTINEL+0x20u);
}
/* One start-up copy: R4 = the pool, R5 = its size, R1 = the slot, JSR @R1. */
static void startup(size_t at,uint32_t pool,uint32_t bytes) {
    put16(at,0xd402u);put16(at+2u,0xd503u);put16(at+4u,0xd103u);put16(at+6u,0x410bu);put16(at+8u,0x0009u);
    put32(at+0xcu,pool);put32(at+0x10u,bytes);put32(at+0x14u,A(INIT));
}
static void build(void) {
    memset(image,0,sizeof(image));
    allocator(INIT);startup(COPY_A,POOL,POOL_BYTES);startup(COPY_B,POOL,POOL_BYTES);
}
static void tag(uint8_t t,uint8_t out[32]) {for(unsigned i=0;i<32u;i++) out[i]=(uint8_t)(i+1u);out[0]=t;}
static bool twin(uint8_t t,struct kui_vmu_native_heap *h) {
    uint8_t sha[32];tag(t,sha);
    struct kui_vmu_native_heap before;memset(h,0xa5,sizeof(*h));before=*h;
    bool result=kui_vmu_native_heap_twin_start(image,sizeof(image),A(0),sha,h);
    if(!result) CHECK(!memcmp(h,&before,sizeof(before)));
    return result;
}
static void authored(void) {
    struct kui_vmu_native_heap h,plain;struct kui_vmu_native_heap_call call;uint8_t sha[32];
    /* Passes, with the kept slot; the ordinary call proof on it gives A's call. */
    build();
    CHECK(kui_vmu_native_heap_discover(image,sizeof(image),A(0),&plain)==KUI_VMU_NATIVE_HEAP_AMBIGUOUS);
    tag(0x41,sha);CHECK(kui_vmu_native_twin_start_row(sha,AUTHORED_BYTES) &&
        kui_vmu_native_twin_start_row(sha,AUTHORED_BYTES)->slot==A(0x214));
    CHECK(twin(0x41,&h));
    CHECK(h.family==KUI_VMU_NATIVE_HEAP_DIRECT32 && h.layout==KUI_VMU_NATIVE_HEAP_DIRECT &&
        h.initializer==A(INIT) && h.initializer_slot==A(0x214) && h.initializer_target==A(INIT) &&
        h.allocate==A(INIT+0xaeu) && h.release==A(INIT+0x160u) && h.sentinel==SENTINEL &&
        kui_vmu_native_heap_metadata_valid(&h));
    CHECK(kui_vmu_native_heap_call_discover(image,sizeof(image),&h,&call));
    CHECK(call.load==A(0x204) && call.call==A(0x206) && call.return_pr==A(0x20a) &&
        call.entry_begin==POOL && call.entry_bytes==POOL_BYTES);
    /* Not listed: another identity, or the listed one at another size. */
    CHECK(!twin(0x40,&h));CHECK(!twin(0x47,&h));
    tag(0x41,sha);CHECK(!kui_vmu_native_twin_start_row(sha,AUTHORED_BYTES-4u));
    CHECK(!kui_vmu_native_twin_start_row(NULL,AUTHORED_BYTES));
    /* The ordinary discovery is not AMBIGUOUS: copy B's call gone (one call
     * proved), or copy B's slot gone (one pointer copy). */
    build();put16(COPY_B+6u,0x0009u);
    CHECK(kui_vmu_native_heap_discover(image,sizeof(image),A(0),&plain)==KUI_VMU_NATIVE_HEAP_FOUND);
    CHECK(!twin(0x41,&h));
    build();put32(COPY_B+0x14u,0u);
    CHECK(kui_vmu_native_heap_discover(image,sizeof(image),A(0),&plain)==KUI_VMU_NATIVE_HEAP_FOUND);
    CHECK(!twin(0x41,&h));
    /* A second allocator. */
    build();allocator(0x2000u);
    CHECK(kui_vmu_native_heap_discover(image,sizeof(image),A(0),&plain)==KUI_VMU_NATIVE_HEAP_AMBIGUOUS);
    CHECK(!twin(0x41,&h));
    /* A third pointer copy (discovery stays AMBIGUOUS: two calls). */
    build();put32(0x600u,A(INIT));
    CHECK(kui_vmu_native_heap_discover(image,sizeof(image),A(0),&plain)==KUI_VMU_NATIVE_HEAP_AMBIGUOUS);
    CHECK(!twin(0x41,&h));
    /* A moved slot: the row's kept slot, or its twin slot, elsewhere. */
    build();CHECK(!twin(0x42,&h));CHECK(!twin(0x43,&h));
    /* A call at another address: the kept call, or the twin's. */
    CHECK(!twin(0x44,&h));CHECK(!twin(0x45,&h));
    /* Another pool: in the row, or in copy B's own call, or in copy A's. */
    CHECK(!twin(0x46,&h));
    build();put32(COPY_B+0x10u,POOL_BYTES-0x20u);
    CHECK(kui_vmu_native_heap_discover(image,sizeof(image),A(0),&plain)==KUI_VMU_NATIVE_HEAP_AMBIGUOUS);
    CHECK(!twin(0x41,&h));
    build();put32(COPY_A+0xcu,POOL+0x20u);CHECK(!twin(0x41,&h));
    /* The unchanged image still passes after every edit above. */
    build();CHECK(twin(0x41,&h));
}

/* The owner's program, read in place into memory; edits are made in memory. */
static uint8_t *program;static size_t program_bytes;
static bool layout_with(const uint8_t *p,size_t n,const struct kui_vmu_native_discovery *d,uint8_t t,
    struct kui_vmu_native_layout *out) {
    struct kui_vmu_native_discovery v=*d;
    if(t) tag(t,v.image_sha256);
    return twin_test_pd109_from_bound(p,n,&v,out);
}
static uint32_t word(const uint8_t *p,uint32_t address) {return h32(p+(address-UINT32_C(0x8c010000)));}
static void set32(uint8_t *p,uint32_t v) {for(unsigned i=0;i<4u;i++) p[i]=(uint8_t)(v>>(8u*i));}
static void original(const char *path) {
    FILE *f=fopen(path,"rb");CHECK(f && !fseek(f,0,SEEK_END));
    long size=ftell(f);CHECK(size==(long)SHUTOKOU_BYTES && !fseek(f,0,SEEK_SET));
    program_bytes=(size_t)size;program=malloc(program_bytes+0x200u);
    CHECK(program && fread(program,1u,program_bytes,f)==program_bytes && !fclose(f));
    uint8_t sha[32];struct kui_sha256 s;kui_sha256_init(&s);kui_sha256_update(&s,program,program_bytes);
    kui_sha256_digest(&s,sha);
    const struct kui_vmu_native_twin_start *row=kui_vmu_native_twin_start_row(sha,(uint32_t)program_bytes);
    if(!row) {fprintf(stderr,"KUI_TEST_TWIN_1146 is not the listed program\n");exit(1);}
    const uint32_t base=UINT32_C(0x8c010000);
    /* 2.1: the heap. The plain scan is AMBIGUOUS; the row keeps copy A's slot. */
    struct kui_vmu_native_heap plain,h;struct kui_vmu_native_heap_call call;
    CHECK(kui_vmu_native_heap_discover(program,program_bytes,base,&plain)==KUI_VMU_NATIVE_HEAP_AMBIGUOUS);
    CHECK(kui_vmu_native_heap_twin_start(program,program_bytes,base,sha,&h));
    CHECK(h.family==KUI_VMU_NATIVE_HEAP_DIRECT32 && h.initializer==UINT32_C(0x8c0a9784) &&
        h.release==UINT32_C(0x8c0a98e4) && h.initializer_slot==UINT32_C(0x8c010278));
    CHECK(kui_vmu_native_heap_call_discover(program,program_bytes,&h,&call));
    CHECK(call.call==UINT32_C(0x8c0101e8) && call.entry_begin==UINT32_C(0x8c42caa0) &&
        call.entry_bytes==UINT32_C(0x00bd3560));
    /* Another identity for the same bytes is not listed. */
    uint8_t other[32];memcpy(other,sha,32u);other[31]^=1u;
    CHECK(!kui_vmu_native_heap_twin_start(program,program_bytes,base,other,&h));
    /* 2.1: the layout, through the production wrapper. */
    struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;
    CHECK(kui_vmu_native_discover_layout_pd109(program,program_bytes,base,&d,&l,NULL));
    CHECK(d.family==KUI_VMU_NATIVE_FAMILY_PD109_V1 && d.submit==UINT32_C(0x8c048e5a) &&
        !memcmp(d.image_sha256,sha,32u) && d.image_bytes==SHUTOKOU_BYTES);
    CHECK(l.initializer_call==UINT32_C(0x8c01020a) && l.inputs==1u &&
        l.input_values[0]==UINT32_C(0x8c127748) && l.indices[0]==UINT32_C(0x8c133768));
    struct kui_vmu_native_layout again;
    CHECK(layout_with(program,program_bytes,&d,0u,&again) && !memcmp(&again,&l,sizeof(l)));
    /* Without a row the second call refuses, as before the change. */
    CHECK(!layout_with(program,program_bytes,&d,0x60u,&again));
    /* 3.4: the twin call at another address (the row's), or a kept call the
     * row does not name, refuses. */
    CHECK(!layout_with(program,program_bytes,&d,0x61u,&again));
    CHECK(!layout_with(program,program_bytes,&d,0x62u,&again));
    /* Copy B is copy A 0x1A0 bytes on: its RX and TX literals sit there. */
    const uint32_t shift=row->twin_api_call-row->api_call;
    CHECK(shift==0x1a0u && word(program,l.input_array)==l.input_values[0] &&
        word(program,l.input_array+shift)==l.input_values[0] &&
        word(program,l.index_array+shift)==l.indices[0]);
    /* Other buffers in copy B: RX, then TX, 32 bytes on. */
    const uint32_t rx_at=l.input_array+shift-base,tx_at=l.index_array+shift-base;
    set32(program+rx_at,l.input_values[0]+0x20u);
    CHECK(!layout_with(program,program_bytes,&d,0u,&again));
    set32(program+rx_at,l.input_values[0]);
    set32(program+tx_at,l.indices[0]+0x20u);
    CHECK(!layout_with(program,program_bytes,&d,0u,&again));
    set32(program+tx_at,l.indices[0]);
    CHECK(layout_with(program,program_bytes,&d,0u,&again) && !memcmp(&again,&l,sizeof(l)));
    /* A third call: copy B's start-up copied once more past the file's end. */
    /* Copy A at +0x1A0 and copy B at +0x340, each 0x146 bytes, slot at +0xD8. */
    const size_t copy_b=row->twin_slot-0xd8u-base,third=(program_bytes+3u)&~(size_t)3u;
    CHECK(row->slot-0xd8u-base==0x1a0u && copy_b==0x340u);
    memcpy(program+third,program+copy_b,0x146u);
    CHECK(!layout_with(program,third+0x148u,&d,0u,&again));
    free(program);
}
int main(void) {
    authored();
    const char *path=getenv("KUI_TEST_TWIN_1146");
    if(path && *path) original(path);
    else printf("KUI_TEST_TWIN_1146 not set: the original-backed and layout checks are skipped\n");
    printf("twin start-up row: %u checks passed%s\n",checks,path && *path?", original included":"");
    return 0;
}
#endif
