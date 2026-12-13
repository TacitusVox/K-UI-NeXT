/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-early-sdk-spec.md 3.3: family 4's discovery on an authored
 * image built from its own tables, with the record's fields, and the
 * refusals the spec names. The whole discovery on the owner's programs is
 * the round's check 2 (its evidence). */
#if !KUI_NATIVE_EARLY_SDK_DISCOVERY
#error "This test is for K-UI's build with family 4's discovery"
#endif
#include "../src/core/vmu_native_discovery_pd109.c"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"pd 1.09 discovery failed at line %u\n",__LINE__);exit(1);}} while(0)
#define BASE UINT32_C(0x8c010000)
enum {BYTES=0x8000u,SITE=0x2002u,SERVER_ENTRY=0x0400u,LOCK=0x6000u};
static uint8_t image[BYTES];
static void put16(size_t at,uint16_t v) {image[at]=(uint8_t)v;image[at+1u]=(uint8_t)(v>>8);}
static void put32(size_t at,uint32_t v) {put16(at,(uint16_t)v);put16(at+2u,(uint16_t)(v>>16));}
static void table(size_t at,const uint16_t *w,size_t count) {for(size_t i=0;i<count;i++) put16(at+2u*i,w[i]);}
/* The literal of the MOV.L at `at`, wherever its displacement puts it. */
static size_t slot_of(size_t at) {return (size_t)(((BASE+at+4u)&~3u)+4u*(u16(image+at)&255u)-BASE);}
static void literal(size_t at,uint32_t v) {put32(slot_of(at),v);}
static const uint32_t cell=UINT32_C(0x8c748df4),lock=BASE+LOCK;
static void build(void) {
    memset(image,0,sizeof(image));
    table(SITE-PD109_BEFORE,pd109_block,PD109_BLOCK/2u);
    literal(SITE-0x88u,cell);literal(SITE-0x62u,lock);
    literal(SITE+0x8au,cell);literal(SITE+0xf4u,cell);literal(SITE+0x10au,cell);
    literal(SITE+0x76u,lock);literal(SITE+0xd6u,lock);literal(SITE+0x100u,lock);
    const size_t entry=SITE-PD109_ENTRY_AT;
    table(entry,pd109_entry_head,16u);
    literal(entry+2u,cell);literal(entry+4u,cell-0x10f4u);
    put16(entry+10u+2u*(u16(image+entry+6u)&255u),0x0fbcu);
    put32(LOCK,lock+4u);
    table(SERVER_ENTRY,pd109_server,PD109_SERVER/2u);
    const size_t call=SERVER_ENTRY+PD109_SERVER_CALL,slot=slot_of(call-2u);
    put32(slot,BASE+SITE+0x10au);put32(slot-12u,BASE+SITE+0x8au);put32(slot+16u,BASE+SITE+0xf4u);
    /* The literals never land on a witnessed word. */
    for(size_t i=0;i<PD109_BLOCK/2u;i++)
        if(2u*i<PD109_HOLE_FIRST || 2u*i>=PD109_HOLE_END) CHECK(u16(image+SITE-PD109_BEFORE+2u*i)==pd109_block[i]);
    for(size_t i=0;i<PD109_SERVER/2u;i++) CHECK(u16(image+SERVER_ENTRY+2u*i)==pd109_server[i]);
}
static enum kui_vmu_native_discovery_result run(struct kui_vmu_native_discovery *d) {
    return kui_vmu_native_discover_pd109(image,sizeof(image),BASE,d,NULL);
}
static void accepted(void) {
    build();
    struct kui_vmu_native_discovery d;
    CHECK(run(&d)==KUI_VMU_NATIVE_RESOLVED);
    const size_t call=SERVER_ENTRY+PD109_SERVER_CALL;
    CHECK(d.version==KUI_VMU_NATIVE_DISCOVERY_VERSION && d.bytes==sizeof(d) &&
        d.family==KUI_VMU_NATIVE_FAMILY_PD109_V1 && kui_vmu_native_family_valid(d.family) &&
        d.image_bytes==BYTES && d.load_address==BASE && d.requirements==KUI_VMU_NATIVE_REQUIREMENTS);
    CHECK(d.submit==BASE+SITE && (d.submit&3u)==2u && d.resume==d.submit+12u);
    CHECK(d.initializer==d.submit-0x3d2u && d.manager_cell==cell && d.manager_initial==cell-0x10f4u);
    CHECK(d.lock_cell==lock && kui_vmu_native_lock_pointer(&d)==lock+4u);
    CHECK(d.completion_call==BASE+call && d.completion_slot==BASE+slot_of(call-2u));
    CHECK(d.consumer==d.submit+0x10au && d.gate==d.submit+0x8au && d.ready==d.submit+0xf4u);
    CHECK(d.gate_register==12u && kui_vmu_native_server_span(d.family)==0x38u);
    CHECK(d.completion_call-kui_vmu_native_server_span(d.family)==BASE+SERVER_ENTRY);
    uint8_t digest[32];struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,image,sizeof(image));
    kui_sha256_digest(&h,digest);CHECK(!memcmp(digest,d.image_sha256,32u));
    /* Today's discovery finds no driver of its families here. */
    struct kui_vmu_native_discovery today;
    CHECK(kui_vmu_native_discover(image,sizeof(image),BASE,&today)!=KUI_VMU_NATIVE_RESOLVED);
}
static void refused(void) {
    struct kui_vmu_native_discovery d;
    /* One window word changed: no window, no record. */
    build();put16(SITE+6u,0x12c6u);CHECK(run(&d)==KUI_VMU_NATIVE_NOT_FOUND);
    /* The 0x10ec literal changed. */
    build();put16(SITE+0xa0u,0x10f4u);CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* A second server. */
    build();table(0x0800u,pd109_server,PD109_SERVER/2u);CHECK(run(&d)==KUI_VMU_NATIVE_AMBIGUOUS);
    /* The consumer's address in a second word. */
    build();put32(0x7000u,BASE+SITE+0x10au);CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* A second window. */
    build();table(0x7800u,pd109_window,6u);CHECK(run(&d)==KUI_VMU_NATIVE_AMBIGUOUS);
    /* The window at 0 mod 4. */
    build();memmove(image+SITE-PD109_BEFORE+2u,image+SITE-PD109_BEFORE,PD109_BLOCK);
    CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* The gate's or the ready's slot names another place. */
    build();put32(slot_of(SERVER_ENTRY+PD109_SERVER_CALL-2u)-12u,BASE+SITE+0x8cu);
    CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    build();put32(slot_of(SERVER_ENTRY+PD109_SERVER_CALL-2u)+16u,BASE+SITE+0xf6u);
    CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* A consumer, gate or ready load of another manager cell. */
    build();literal(SITE+0x10au,cell+4u);CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* A lock load of another cell. */
    build();literal(SITE+0xd6u,lock+8u);CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* The lock cell not holding lock + 4. */
    build();put32(LOCK,lock);CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* A store through a load of the lock cell: MOV.L @(disp,PC),R5 then
     * MOV.L R0,@R5 within five instructions. */
    build();put32(0x7400u,lock);put16(0x7300u,(uint16_t)(0xd500u|(0x7400u-0x7304u)/4u));
    CHECK(slot_of(0x7300u)==0x7400u);put16(0x7308u,0x2502u);CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* The same load without the store is no change. */
    build();put32(0x7400u,lock);put16(0x7300u,(uint16_t)(0xd500u|(0x7400u-0x7304u)/4u));
    CHECK(run(&d)==KUI_VMU_NATIVE_RESOLVED);
    /* The driver entry with another static manager. */
    build();literal(SITE-PD109_ENTRY_AT+4u,cell-0x10fcu);CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    /* The consumer's slot loaded a second time. */
    {
        build();const size_t slot=slot_of(SERVER_ENTRY+PD109_SERVER_CALL-2u);
        put16(slot-0x40u,(uint16_t)(0xd100u|((slot-((slot-0x40u+4u)&~(size_t)3u))/4u)));
        CHECK(slot_of(slot-0x40u)==slot);CHECK(run(&d)!=KUI_VMU_NATIVE_RESOLVED);
    }
    /* Every literal pool hole may hold anything. */
    build();for(size_t at=PD109_HOLE_FIRST;at<PD109_HOLE_END;at+=2u)
        if(slot_of(SITE-0x88u)!=SITE-PD109_BEFORE+at && slot_of(SITE-0x62u)!=SITE-PD109_BEFORE+at &&
           slot_of(SITE-0x88u)+2u!=SITE-PD109_BEFORE+at && slot_of(SITE-0x62u)+2u!=SITE-PD109_BEFORE+at)
            put16(SITE-PD109_BEFORE+at,0xffffu);
    CHECK(run(&d)==KUI_VMU_NATIVE_RESOLVED);
}
int main(void) {
    accepted();
    refused();
    printf("pd 1.09 discovery: %u checks passed\n",checks);
    return 0;
}
