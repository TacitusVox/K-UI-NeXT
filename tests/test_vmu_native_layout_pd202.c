/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-cleopatra-study.md 4.4, commit 5: family 6's layout on an
 * authored image built from its own tables with invented addresses. The
 * driver record is authored too; pd202_from_bound() is called with it. */
#if !KUI_NATIVE_PD202_DISCOVERY
#error "This test is for K-UI's build with family 6's discovery"
#endif
#include "../src/core/vmu_native_layout.c"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"pd 2.02 layout failed at line %u\n",__LINE__);exit(1);}} while(0)
#define BASE UINT32_C(0x8c010000)
enum {BYTES=0x8000u,INIT=0x1000u,CTOR=0x1400u,WRAP=0x2004u,API=0x2204u,TIMER=0x2400u,SERVER=0x3000u,ROOT=0x4000u,
      CALL=ROOT+0x40u,LOCK=0x6000u};
static uint8_t image[BYTES];
static const uint32_t cell=UINT32_C(0x8c1000fc),lock=BASE+LOCK,manager=UINT32_C(0x8c0ff000),gun_cell=UINT32_C(0x8c100200),
    timer1=UINT32_C(0x8c100210),timer2=UINT32_C(0x8c100218),rx=UINT32_C(0x8c12001f),tx=UINT32_C(0x8c12c03f);
static struct kui_vmu_native_discovery driver;
static void put16(size_t s,uint16_t v) {image[s]=(uint8_t)v;image[s+1u]=(uint8_t)(v>>8);}
static void put32(size_t s,uint32_t v) {put16(s,(uint16_t)v);put16(s+2u,(uint16_t)(v>>16));}
static void table(size_t s,const uint16_t *w,size_t bytes) {for(size_t i=0;i<bytes/2u;i++) put16(s+2u*i,w[i]);}
static void load(size_t s,unsigned reg,size_t slot,uint32_t v) {
    put16(s,(uint16_t)(0xd000u|reg<<8|(slot-((s+4u)&~(size_t)3u))/4u));put32(slot,v);
}
static void build(void) {
    memset(image,0,sizeof(image));
    table(INIT,pd202_init_words,sizeof(pd202_init_words));
    put32(INIT+0x94u,manager);put32(INIT+0x98u,cell);put32(INIT+0xa0u,BASE+CTOR);put32(INIT+0x148u,cell);
    table(CTOR,pd202_ctor_words,sizeof(pd202_ctor_words));
    for(unsigned i=0;i<4u;i++) put32(CTOR+(const uint16_t[]){0xd8,0x15c,0x1a0,0x2dc}[i],cell);
    table(WRAP,pd202_wrapper_words,sizeof(pd202_wrapper_words));
    put32(WRAP+0x78u,lock);put32(WRAP+0x84u,BASE+INIT);
    table(API,pd202_api_words,sizeof(pd202_api_words));put32(API+0x70u,BASE+WRAP);
    table(TIMER,pd202_timer_words,sizeof(pd202_timer_words));
    put32(TIMER+0xc0u,BASE+TIMER+0xd8u);put32(TIMER+0x200u,BASE+TIMER+0x104u);
    put32(TIMER+0xc4u,timer1);put32(TIMER+0xc8u,timer1+4u);put32(TIMER+0x1e8u,timer1);put32(TIMER+0x1ecu,timer1+4u);
    put32(TIMER+0x1f4u,timer2);put32(TIMER+0x1f8u,timer2+4u);
    put32(SERVER+0x140u,gun_cell);
    put16(ROOT,0xeee0u);
    load(CALL-10u,5u,ROOT+0x80u,rx);load(CALL-8u,6u,ROOT+0x84u,tx);load(CALL-6u,2u,ROOT+0x88u,BASE+API);
    put16(CALL-4u,0x25e9u);put16(CALL-2u,0x26e9u);put16(CALL,0x420bu);put16(CALL+2u,0xe400u);
    driver=(struct kui_vmu_native_discovery){.version=KUI_VMU_NATIVE_DISCOVERY_VERSION,.bytes=sizeof(driver),
        .family=KUI_VMU_NATIVE_FAMILY_PD202_V1,.image_bytes=BYTES,.load_address=BASE,.submit=BASE+0x5002u,.resume=BASE+0x500eu,
        .initializer=BASE+INIT,.manager_cell=cell,.manager_initial=manager,.lock_cell=lock,
        .completion_call=BASE+SERVER+0x64u,.completion_slot=BASE+SERVER+0x11cu,.consumer=BASE+0x5100u,.gate=BASE+0x5200u,
        .ready=BASE+0x5300u,.gate_register=3u,.requirements=KUI_VMU_NATIVE_REQUIREMENTS};
}
static bool run(struct kui_vmu_native_layout *l) {
    return pd202_from_bound(image,sizeof(image),&driver,l);
}
static void change(size_t s,uint8_t bits) {
    struct kui_vmu_native_layout l;image[s]^=bits;CHECK(!run(&l));image[s]^=bits;
}
static void every(size_t s,size_t bytes,const struct pd107_hole *holes,size_t count) {
    for(size_t w=0,k=0;w<bytes;w+=2u) {
        while(k<count && w>=holes[k].end) ++k;
        if(k<count && w>=holes[k].first) continue;
        change(s+w,1u);
    }
}
int main(void) {
    struct kui_vmu_native_layout l;build();
    CHECK(run(&l));
    CHECK(l.version==KUI_VMU_NATIVE_LAYOUT_VERSION && l.bytes==sizeof(l) && l.initializer==BASE+INIT &&
        l.initializer_wrapper==BASE+WRAP && l.initializer_call==BASE+CALL && l.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48 && l.inputs==1u);
    /* Both buffers are rounded down, and each names its literal. */
    CHECK(l.rx_base==0xac120000u && l.tx_base==0xac12c020u && l.input_values[0]==rx && l.indices[0]==tx &&
        l.input_array==BASE+ROOT+0x80u && l.index_array==BASE+ROOT+0x84u);
    for(unsigned i=0;i<48u;i++) CHECK(l.rx_slots[i]==l.rx_base+1024u*i);
    CHECK(l.gun_flag==gun_cell && l.timer1_callback==timer1 && l.timer2_callback==timer2);
    /* Every witnessed halfword changed alone. */
    every(INIT,sizeof(pd202_init_words),pd202_init_holes,3u);every(CTOR,sizeof(pd202_ctor_words),pd202_ctor_holes,4u);
    every(WRAP,sizeof(pd202_wrapper_words),pd202_wrapper_holes,2u);every(API,sizeof(pd202_api_words),pd202_api_holes,1u);
    every(TIMER,sizeof(pd202_timer_words),pd202_timer_holes,6u);every(CALL-10u,14u,NULL,0u);
    /* Every literal the layout reads. */
    const size_t literals[]={INIT+0x94u,INIT+0x98u,INIT+0xa0u,INIT+0x148u,CTOR+0xd8u,CTOR+0x15cu,CTOR+0x1a0u,CTOR+0x2dcu,
        WRAP+0x78u,WRAP+0x84u,API+0x70u,TIMER+0xc0u,TIMER+0xc4u,TIMER+0xc8u,TIMER+0x1e8u,TIMER+0x1ecu,TIMER+0x1f4u,
        TIMER+0x1f8u,TIMER+0x200u,ROOT+0x80u,ROOT+0x84u,ROOT+0x88u};
    for(unsigned i=0;i<sizeof(literals)/sizeof(literals[0]);i++) change(literals[i],4u);
    change(SERVER+0x140u,1u);
    /* R14: another mask, a write or the end of a routine between, no mask. */
    change(ROOT,0x20u);
    for(unsigned i=0;i<6u;i++) {
        static const uint16_t op[]={0x6e33u,0xd603u,0x7e01u,0x64e6u,0x000bu,0xee00u};
        build();put16(ROOT+0x10u,op[i]);CHECK(run(&l)==(op[i]==0xd603u));
    }
    build();put16(ROOT,0u);CHECK(!run(&l));
    /* A second wrapper, API, timer block or root call. */
    build();table(0x7000u,pd202_wrapper_words,sizeof(pd202_wrapper_words));put32(0x7078u,lock);put32(0x7084u,BASE+INIT);CHECK(!run(&l));
    build();table(0x7000u,pd202_api_words,sizeof(pd202_api_words));put32(0x7070u,BASE+WRAP);CHECK(!run(&l));
    build();table(0x7000u,pd202_timer_words,sizeof(pd202_timer_words));CHECK(!run(&l));
    build();put16(0x7000u,0xeee0u);load(0x7006u,5u,0x7080u,rx);load(0x7008u,6u,0x7084u,tx);load(0x700au,2u,0x7088u,BASE+API);
    put16(0x700cu,0x25e9u);put16(0x700eu,0x26e9u);put16(0x7010u,0x420bu);put16(0x7012u,0xe400u);CHECK(!run(&l));
    /* The buffers over the manager, or a driver of another family. */
    build();put32(ROOT+0x80u,0x8c0ff01fu);put32(ROOT+0x84u,0x8c10b03fu);CHECK(!run(&l));
    build();driver.family=1u;CHECK(!run(&l));
    build();CHECK(run(&l));
    printf("pd 2.02 layout: %u checks passed\n",checks);
    return 0;
}
