/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-cleopatra-study.md 4.4, commit 5: family 6's discovery on an
 * authored image built from its own tables with invented addresses: the
 * record's fields, and each named condition broken alone refuses. Its
 * answers on the owner's programs are the round's check 5. */
#if !KUI_NATIVE_PD202_DISCOVERY
#error "This test is for K-UI's build with family 6's discovery"
#endif
#include "../src/core/vmu_native_discovery_pd202.c"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"pd 2.02 discovery failed at line %u\n",__LINE__);exit(1);}} while(0)
#define BASE UINT32_C(0x8c010000)
enum {BYTES=0x8000u,SITE=0x2002u,START=SITE-PD202_BEFORE,INIT=START-PD202_INITIALIZER,SERVER_ENTRY=0x0400u,LOCK=0x6000u};
static uint8_t image[BYTES];
static const uint32_t cell=UINT32_C(0x8c748dfc),lock=BASE+LOCK;
static void put16(size_t at,uint16_t v) {image[at]=(uint8_t)v;image[at+1u]=(uint8_t)(v>>8);}
static void put32(size_t at,uint32_t v) {put16(at,(uint16_t)v);put16(at+2u,(uint16_t)(v>>16));}
static void table(size_t at,const uint16_t *w,size_t count) {for(size_t i=0;i<count;i++) put16(at+2u*i,w[i]);}
static void build(void) {
    memset(image,0,sizeof(image));
    table(START,pd202_block_words,sizeof(pd202_block_words)/2u);
    for(unsigned i=0;i<5u;i++) put32(START+(const uint16_t[]){0xe4,0x208,0x28c,0x2f8,0x34c}[i],cell);
    for(unsigned i=0;i<4u;i++) put32(START+(const uint16_t[]){0xe8,0x290,0x2fc,0x350}[i],lock);
    table(INIT,pd202_initializer,6u);
    put16(INIT+0xcu,0xd300u|(0x94u-0x10u)/4u);put16(INIT+0xeu,0xd200u|(0x98u-0x10u)/4u);
    put32(INIT+0x94u,cell-0x10fcu);put32(INIT+0x98u,cell);
    put32(LOCK,lock+4u);
    table(SERVER_ENTRY,pd202_server_words,sizeof(pd202_server_words)/2u);
    put32(SERVER_ENTRY+0x50u,BASE+SITE+PD202_GATE);put32(SERVER_ENTRY+PD202_SERVER_SLOT,BASE+SITE+PD202_CONSUMER);
    put32(SERVER_ENTRY+0x134u,BASE+SITE+PD202_READY);
    put32(SERVER_ENTRY+0x54u,cell);put32(SERVER_ENTRY+0x144u,cell);put32(SERVER_ENTRY+0x1e0u,cell);
}
static enum kui_vmu_native_discovery_result run(struct kui_vmu_native_discovery *d) {
    return kui_vmu_native_discover_pd202(image,sizeof(image),BASE,d,NULL);
}
static void accepted(void) {
    struct kui_vmu_native_discovery d,other;build();
    CHECK(run(&d)==KUI_VMU_NATIVE_RESOLVED);
    CHECK(d.version==KUI_VMU_NATIVE_DISCOVERY_VERSION && d.bytes==sizeof(d) && d.family==KUI_VMU_NATIVE_FAMILY_PD202_V1 &&
        kui_vmu_native_family_valid(d.family) && kui_vmu_native_pd202(d.family) && !kui_vmu_native_pd109(d.family) &&
        d.image_bytes==BYTES && d.load_address==BASE && d.requirements==KUI_VMU_NATIVE_REQUIREMENTS);
    CHECK(d.submit==BASE+SITE && (d.submit&3u)==kui_vmu_native_submit_phase(d.family) && d.resume==d.submit+12u);
    CHECK(d.initializer==BASE+INIT && d.manager_cell==cell && d.manager_initial==cell-0x10fcu && d.lock_cell==lock);
    CHECK(d.completion_call==BASE+SERVER_ENTRY+0x64u && d.completion_slot==BASE+SERVER_ENTRY+0x11cu);
    CHECK(kui_vmu_native_server_span(d.family)==0x64u && d.gate_register==3u);
    CHECK(d.consumer==d.submit+0x1a6u && d.gate==d.submit+0x11au && d.ready==d.submit+0x18au);
    uint8_t digest[32];struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,image,sizeof(image));
    kui_sha256_digest(&h,digest);CHECK(!memcmp(digest,d.image_sha256,32u));
    /* No other family's discovery finds a driver here. */
    CHECK(kui_vmu_native_discover(image,sizeof(image),BASE,&other)!=KUI_VMU_NATIVE_RESOLVED);
    CHECK(kui_vmu_native_discover_pd109(image,sizeof(image),BASE,&other,NULL)!=KUI_VMU_NATIVE_RESOLVED);
    CHECK(kui_vmu_native_discover_pd107(image,sizeof(image),BASE,&other,NULL)!=KUI_VMU_NATIVE_RESOLVED);
}
/* Every halfword of a table, but its holes, changed alone. */
static void words(size_t at,size_t bytes,const struct hole *holes,size_t count) {
    struct kui_vmu_native_discovery d;build();
    for(size_t w=0,k=0;w<bytes;w+=2u) {
        while(k<count && w>=holes[k].end) ++k;
        if(k<count && w>=holes[k].first) continue;
        image[at+w]^=1u;CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);image[at+w]^=1u;
    }
    CHECK(run(&d)==KUI_VMU_NATIVE_RESOLVED);
}
static void refused(void) {
    struct kui_vmu_native_discovery d;
    words(START,sizeof(pd202_block_words),pd202_block_holes,5u);
    words(SERVER_ENTRY,sizeof(pd202_server_words),pd202_server_holes,7u);
    words(INIT,16u,NULL,0u);
    /* Every literal the record needs, changed alone. */
    const size_t cells[]={START+0xe4u,START+0x208u,START+0x28cu,START+0x2f8u,START+0x34cu,START+0xe8u,START+0x290u,START+0x2fcu,
        START+0x350u,INIT+0x94u,INIT+0x98u,LOCK,SERVER_ENTRY+0x50u,SERVER_ENTRY+0x54u,SERVER_ENTRY+0x11cu,SERVER_ENTRY+0x134u,
        SERVER_ENTRY+0x144u,SERVER_ENTRY+0x1e0u};
    for(unsigned i=0;i<sizeof(cells)/sizeof(cells[0]);i++) {
        build();image[cells[i]]^=4u;CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    }
    /* The window alone, or at a second place; no window. */
    build();table(0x7802u,pd202_block_words+PD202_BEFORE/2u,6u);CHECK(run(&d)==KUI_VMU_NATIVE_AMBIGUOUS);
    build();put16(SITE+6u,0x023eu);CHECK(run(&d)==KUI_VMU_NATIVE_NOT_FOUND);
    /* The whole driver two bytes on: the window at 0 mod 4. */
    build();memmove(image+INIT+2u,image+INIT,PD202_INITIALIZER+sizeof(pd202_block_words));CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* The consumer's address in a second word, and its literal's second load. */
    build();put32(0x7000u,BASE+SITE+PD202_CONSUMER);CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    build();put16(SERVER_ENTRY-0x20u,(uint16_t)(0xd100u|(0x11cu+0x20u-4u)/4u));CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* No output, or one inside the image. */
    build();CHECK(kui_vmu_native_discover_pd202(image,sizeof(image),BASE,NULL,NULL)==KUI_VMU_NATIVE_INVALID);
    CHECK(kui_vmu_native_discover_pd202(image,sizeof(image),BASE,(struct kui_vmu_native_discovery *)(void *)image,NULL)==
        KUI_VMU_NATIVE_INVALID);
}
int main(void) {
    accepted();refused();
    printf("pd 2.02 discovery: %u checks passed\n",checks);
    return 0;
}
