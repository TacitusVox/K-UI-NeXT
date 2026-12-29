/* SPDX-License-Identifier: GPL-3.0-only */
/* South Park Rally (US, Europe)'s controller lock (docs/cdda-south-park-lock.md); tests/test_native_rally_lock.py compiles it
 * with the switches of K-UI's object and of the reader's stage, and runs it.
 *   authored              the row's roles in an authored image of the program's size, each changed alone
 *   gate PROGRAM RECORD   the stage's own installer of the lock gate, on the program as the hook finds it: after the
 *                         five instructions that change the lock, with the stage's hook in the borrowed literal
 * Prints addresses and answers only, never program bytes. */
#define _GNU_SOURCE
#include "../src/core/vmu_native_discovery.c"
#include "kui/vmu_native_passive.h"
#include "kui/vmu_native_resolution_cache.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#define KUI_RETAIL_EXEC_ADDRESS UINT32_C(0x8c010000)
#ifdef RALLY_GATE
#define P2 UINT32_C(0x20000000)
#define NATIVE_LOW_HEAP_HOOK UINT32_C(0x8c004200)
#define DEST UINT32_C(0xacf99000)
#define BYTES UINT32_C(0x4000)
#define KUI_VMU_NATIVE_CACHED_CODE 1
static uint32_t exec_bytes,publishes,slot_seen;
static struct kui_vmu_native_discovery native_driver;
static struct kui_vmu_native_layout passive_layout;
static struct kui_vmu_native_heap native_heap;
static struct kui_vmu_native_heap_call native_call;
static struct kui_vmu_native_exit native_exits;
static uint32_t native_word(uint32_t at) {return *(const uint32_t *)(uintptr_t)at;}
static bool passive_entry(uint32_t at,uint32_t dest,uint32_t bytes) {
    dest-=P2;return !(at&1u) && at>=dest+80u && at<dest+bytes;
}
static void kui_native_passive_publish(uint32_t begin,uint32_t end) {
    assert(end==begin+4u);slot_seen=begin;++publishes;
    memcpy((void *)(uintptr_t)(begin|P2),(void *)(uintptr_t)begin,4u);
}
#include "../src/loader/vmu_native_sdk_coherence_stage.inc"
#endif

static uint8_t *image;
static void put32(uint32_t at,uint32_t v) {for(unsigned i=0;i<4u;i++) image[at-KUI_RETAIL_EXEC_ADDRESS+i]=(uint8_t)(v>>(8u*i));}
static void put16(uint32_t at,uint32_t v) {for(unsigned i=0;i<2u;i++) image[at-KUI_RETAIL_EXEC_ADDRESS+i]=(uint8_t)(v>>(8u*i));}
/* The bytes that the row reads: the cell, the store, both literals, the borrowed literal, the two calls. */
static const struct {uint32_t bytes,at[7][2];uint8_t sha[32];} programs[]={
    {1182628u,{{0x8c012124u,4u},{0x8c0b528cu,2u},{0x8c0b52d8u,4u},{0x8c0b52dcu,4u},{0x8c0b52e0u,4u},
        {0x8c0b5298u,2u},{0x8c0abc96u,2u}},{
        0xe0,0x65,0xc0,0xd3,0x70,0x54,0x05,0xc7,0x3a,0xf6,0x08,0xeb,0xa6,0x54,0xa5,0x8c,
        0x25,0xe5,0xa8,0x78,0x08,0x8c,0x0d,0xa4,0x44,0x2c,0x71,0xc5,0x2e,0xc6,0xcc,0x77}},
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    {1184772u,{{0x8c012124u,4u},{0x8c0b5a0cu,2u},{0x8c0b5a58u,4u},{0x8c0b5a5cu,4u},{0x8c0b5a60u,4u},
        {0x8c0b5a18u,2u},{0x8c0ac416u,2u}},{
        0xe3,0xdb,0x6d,0x0a,0xa0,0xcb,0x10,0xc9,0x6d,0x0e,0xa6,0x2f,0x82,0xa9,0x12,0xd1,
        0xdd,0x61,0x84,0x7d,0xac,0x49,0x7f,0x3c,0x3f,0x2a,0xc3,0xad,0x74,0x31,0xce,0x4e}},
#endif
};
enum {PROGRAMS=sizeof(programs)/sizeof(programs[0])};
static unsigned authored(unsigned k) {
    const uint8_t *const sha=programs[k].sha;const uint32_t (*const at)[2]=programs[k].at;
    static const uint32_t value[7]={0x8c012128u,0x2312u,0x8c012124u,0xa0000000u,0x8c014a00u,0x410bu,0x410bu};
    const size_t n=programs[k].bytes;unsigned refused=0u;uint32_t heap,maple;
    image=calloc(1u,n+4u);assert(image);
    for(unsigned i=0;i<7u;i++) if(at[i][1]==4u) put32(at[i][0],value[i]);else put16(at[i][0],value[i]);
    struct kui_vmu_native_discovery good={.version=KUI_VMU_NATIVE_DISCOVERY_VERSION,.bytes=sizeof(good),
        .family=KUI_VMU_NATIVE_FAMILY_EARLY_V1,.image_bytes=(uint32_t)n,.load_address=KUI_RETAIL_EXEC_ADDRESS,
        .submit=0x8c01dac4u,.initializer=0x8c01d588u,.lock_cell=0x8c012124u,
        .requirements=KUI_VMU_NATIVE_REQUIREMENTS},d=good;
    /* Not this program: nothing changes, and no call site is given. */
    assert(!kui_native_rally_start(&d) && split_finish(image,&d) && d.family==KUI_VMU_NATIVE_FAMILY_EARLY_V1);
    memcpy(good.image_sha256,sha,32u);d=good;assert(kui_native_rally_start(&d) && split_finish(image,&d));
    assert(d.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && kui_vmu_native_lock_pointer(&d)==0xac012128u);
    const struct kui_vmu_native_discovery full=d;
    assert(early_p2_call_sites(image,n,&full,&heap,&maple) && heap==at[5][0] && maple==at[6][0]);
    assert(kui_vmu_native_early_p2_calls_valid(image,n,&full,heap,maple) &&
        kui_vmu_native_early_p2_layout_call_valid(image,n,&full,maple));
    for(int k=-2;k<=2;k+=2) if(k) assert(!kui_vmu_native_early_p2_calls_valid(image,n,&full,heap+(uint32_t)k,maple) &&
        !kui_vmu_native_early_p2_calls_valid(image,n,&full,heap,maple+(uint32_t)k));
    for(unsigned i=0;i<32u;i++) {
        d=good;d.image_sha256[i]^=1u;assert(!kui_native_rally_start(&d) && split_finish(image,&d) &&
            d.family==KUI_VMU_NATIVE_FAMILY_EARLY_V1);++refused;
    }
    for(unsigned i=0;i<7u;i++) for(uint32_t bit=0;bit<at[i][1]*8u;bit++) {
        uint8_t *b=image+(at[i][0]-KUI_RETAIL_EXEC_ADDRESS)+bit/8u;*b^=(uint8_t)(1u<<(bit&7u));
        d=good;assert(!split_finish(image,&d) && !early_p2_call_sites(image,n,&full,&heap,&maple));
        *b^=(uint8_t)(1u<<(bit&7u));++refused;
    }
#define OTHER(field) do {d=good;d.field^=4u;assert(!split_finish(image,&d));d=full;d.field^=4u; \
        assert(!early_p2_call_sites(image,n,&d,&heap,&maple));++refused;} while(0)
    OTHER(load_address);OTHER(lock_cell);OTHER(initializer);OTHER(submit);
    /* The other program's digest or size: no row. */
    if(PROGRAMS>1u) {
        d=good;memcpy(d.image_sha256,programs[1u-k].sha,32u);assert(!kui_native_rally_start(&d));
        d=good;d.image_bytes=programs[1u-k].bytes;assert(!kui_native_rally_start(&d));
    }
    /* Another library, or a start-up already found: never overridden. */
    d=good;d.family=KUI_VMU_NATIVE_FAMILY_UNIFORM_V1;assert(!split_finish(image,&d));
    d=full;assert(!split_finish(image,&d));
    assert(!early_p2_call_sites(image,n-4u,&full,&heap,&maple));
    free(image);return refused+3u;
}
#ifdef RALLY_GATE
static void map_ram(uint32_t at,uint32_t bytes) {
    assert(mmap((void *)(uintptr_t)at,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0)==
        (void *)(uintptr_t)at);
}
static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
static struct kui_vmu_native_passive_exports exports;
static uint32_t state[12];
static const uint32_t table[10]={UINT32_C(0x4b545231),2u,40u,DEST-P2+0x100u,DEST-P2+0x200u,DEST-P2+0x300u,
    DEST-P2+0x400u,DEST+0x500u,DEST+0x600u,DEST+BYTES};
static void ready(void) {
    memcpy((void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,image,exec_bytes);
    memcpy((void *)(uintptr_t)(KUI_RETAIL_EXEC_ADDRESS|P2),image,exec_bytes);
    *(uint32_t *)(uintptr_t)native_driver.lock_cell|=UINT32_C(0xa0000000);
    *(uint32_t *)(uintptr_t)native_heap.initializer_slot=NATIVE_LOW_HEAP_HOOK;
    memcpy((void *)(uintptr_t)(DEST+0x80u),table,sizeof(table));memcpy((void *)(uintptr_t)(DEST+BYTES),state,sizeof(state));
    exports=(struct kui_vmu_native_passive_exports){.trace_exports=DEST+0x80u,.bss_begin=DEST+BYTES,
        .bss_end=DEST+BYTES+0x100u,.stack_bottom=DEST+0x1f000u};
    publishes=0u;
}
static unsigned gate(const char *program,const char *record) {
    FILE *f=fopen(program,"rb");assert(f);image=calloc(1u,0x200000u);assert(image);
    exec_bytes=(uint32_t)fread(image,1u,0x200000u,f);assert(!fclose(f));
    f=fopen(record,"rb");assert(f && fread(wire,1u,sizeof(wire),f)==sizeof(wire));fclose(f);
    uint8_t digest[32];struct kui_vmu_native_resolution r;
    assert(kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest) &&
        kui_vmu_native_resolution_cache_replay(image,exec_bytes,KUI_RETAIL_EXEC_ADDRESS,wire,sizeof(wire),digest,&r));
    native_driver=r.driver;passive_layout=r.layout;native_heap=r.heap;native_call=r.call;native_exits=r.exits;
    assert(native_driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && native_heap.family==KUI_VMU_NATIVE_HEAP_ARENA);
    map_ram(KUI_RETAIL_EXEC_ADDRESS,0x200000u);map_ram(KUI_RETAIL_EXEC_ADDRESS|P2,0x200000u);map_ram(DEST,0x20000u);
    const uint32_t lock=native_driver.lock_cell,init=passive_layout.initializer;
    const uint32_t s[12]={lock,native_driver.manager_cell,native_driver.manager_initial,init+12u,0u,0u,0u,
        UINT32_C(0x4e434f31),(lock+4u)|UINT32_C(0xa0000000),0u,init,0u};
    memcpy(state,s,sizeof(state));
    /* Before the game runs, as the stage admits it. */
    memcpy((void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,image,exec_bytes);
    uint32_t slot;assert(native_sdk_coherence_cached_admit() && native_sdk_coherence_slot(&slot));
    ready();assert(native_word(lock)==kui_vmu_native_lock_pointer(&native_driver));
    assert(native_sdk_coherence_install(&exports,DEST,BYTES)==1 && publishes==1u && slot_seen==slot &&
        native_word(slot)==table[7]);
    printf("  the lock at %08X holds %08X after the start-up, as the reader now asks; its gate goes into the literal at "
        "%08X\n",(unsigned)lock,(unsigned)native_word(lock),(unsigned)slot);
    unsigned refused=0u;
#define REFUSED() do {assert(native_sdk_coherence_install(&exports,DEST,BYTES)==-1 && !publishes && \
        native_word(slot)!=table[7]);++refused;} while(0)
    ready();*(uint32_t *)(uintptr_t)native_heap.initializer_slot=0x8c014a00u;REFUSED();
    for(uint32_t b=0;b<96u;b++) {ready();*(uint8_t *)(uintptr_t)(init+b/8u)^=(uint8_t)(1u<<(b&7u));REFUSED();}
    /* The wrapper: every bit but the distances of its loads and its BSR. */
    static const uint16_t fixed[22]={0xffff,0xffff,0xffff,0xff00,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,0xffff,
        0xffff,0xffff,0xf000,0xffff,0xff00,0xff00,0xffff,0xffff,0xffff,0xffff};
    for(unsigned i=0;i<22u;i++) for(unsigned b=0;b<16u;b++) if(fixed[i]>>b&1u) {
        ready();*(uint16_t *)(uintptr_t)(passive_layout.initializer_wrapper+2u*i)^=(uint16_t)(1u<<b);REFUSED();
    }
    for(unsigned i=0;i<12u;i++) {ready();((uint32_t *)(uintptr_t)(DEST+BYTES))[i]^=1u;REFUSED();}
    return refused;
}
#endif
int main(int argc,char **argv) {
    if(argc==2 && !strcmp(argv[1],"authored"))
    {
        unsigned refused=0u;
        for(unsigned k=0;k<PROGRAMS;k++) refused+=authored(k);
        printf("PASS the row's roles in an authored image of %u program(s): the family, the two call sites; %u changes, each "
            "alone, refused\n",(unsigned)PROGRAMS,refused);
    }
#ifdef RALLY_GATE
    else if(argc==4 && !strcmp(argv[1],"gate"))
        printf("PASS the lock gate goes into the real program; %u changes, each alone, refused\n",gate(argv[2],argv[3]));
#endif
    else return 2;
    return 0;
}
