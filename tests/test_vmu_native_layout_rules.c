/* SPDX-License-Identifier: GPL-3.0-only */
/* The layout rules (docs/cdda-groups-c-d-study.md, Round D-1): K-UI's
 * build only (KUI_NATIVE_LAYOUT_RULES). Each rule's root shape on authored
 * code, with the reviewed passes before it refusing that shape, and the
 * mutations the spec lists refused by the rule itself. The whole proof on
 * the owner's programs is the round's corpus check (its evidence). */
#if !KUI_NATIVE_LAYOUT_RULES
#error "This test is for K-UI's build with the layout rules"
#endif
#include "../src/core/vmu_native_layout.c"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)) {fprintf(stderr,"layout rules failed at line %u\n",__LINE__);exit(1);}} while(0)
#define BASE UINT32_C(0x8c010000)
#define UPPER UINT32_C(0x8c018000)
#define RX UINT32_C(0x8c200000)
#define TX UINT32_C(0x8c300000)
static uint8_t code[256];
static void op(size_t at,uint16_t value) {code[at]=(uint8_t)value;code[at+1u]=(uint8_t)(value>>8);}
static void word(size_t at,uint32_t value) {for(unsigned i=0;i<4u;i++) code[at+i]=(uint8_t)(value>>(8u*i));}
/* MOV.L @(disp,PC),Rn at `at` loading the word at `slot`. */
static void load(size_t at,unsigned reg,size_t slot) {
    size_t from=(BASE+at+4u)&~3u;CHECK(slot>=from-BASE && !((slot-(from-BASE))&3u));
    op(at,(uint16_t)(0xd000u|reg<<8|(unsigned)((slot-(from-BASE))/4u)));
}

/* Rule D2's root: an earlier JSR whose delay slot is MOV.L Rm,@Rn, then the
 * three literal loads (the upper wrapper's target in R3, RX in R5, TX in R6),
 * the root's JSR @R3 and mode zero in its delay slot. Root at 0x40. */
enum {ROOT=0x40u};
static void d2_root(uint16_t delay,uint16_t mode) {
    memset(code,0,sizeof(code));
    op(ROOT-10u,0x410bu);op(ROOT-8u,delay);
    load(ROOT-6u,3u,0x60u);load(ROOT-4u,5u,0x64u);load(ROOT-2u,6u,0x68u);
    op(ROOT,0x430bu);op(ROOT+2u,mode);
    word(0x60u,UPPER);word(0x64u,RX);word(0x68u,TX);
}
static bool d2(bool rule) {
    uint32_t rx_slot=0,rx=0,tx_slot=0,tx=0;
    bool found=rule?uniform_store_root(code,sizeof(code),BASE,ROOT,UPPER,&rx_slot,&rx,&tx_slot,&tx):
        uniform_root(code,sizeof(code),BASE,ROOT,UPPER,&rx_slot,&rx,&tx_slot,&tx);
    if(found) CHECK(rx==RX && tx==TX && rx_slot==BASE+0x64u && tx_slot==BASE+0x68u);
    return found;
}
static bool reviewed_passes(void) {
    uint32_t a,b,c,e;
    return uniform_root(code,sizeof(code),BASE,ROOT,UPPER,&a,&b,&c,&e) ||
        uniform_r1_root(code,sizeof(code),BASE,ROOT,UPPER,&a,&b,&c,&e) ||
        uniform_r5_root(code,sizeof(code),BASE,ROOT,UPPER,&a,&b,&c,&e);
}
static void d2_tests(void) {
    /* Every plain register-indirect store of a register is the rule's. */
    for(unsigned n=0;n<16u;n++) for(unsigned m=0;m<16u;m++) {
        d2_root((uint16_t)(0x2002u|n<<8|m<<4),0xe400u);
        CHECK(d2(true));CHECK(!reviewed_passes());
    }
    /* Today's continuation still passes the rule's pass too: the pass runs
     * only where no earlier pass found a root, so this changes nothing. */
    d2_root(0x54f1u,0xe400u);CHECK(d2(false) && d2(true));
    /* Refused: a delay slot that writes R5, R6 or the target, a
     * pre-decrement store, a displacement store, any other store width or
     * form, and a mode other than zero. */
    const uint16_t refused[]={0x6523u,0x6623u,0x6323u,0xe6ffu,0xe3ffu,0x2126u,0x2136u,
        0x1121u,0x1120u,0x2120u,0x2121u,0x0126u,0x8111u,0x4122u,0x7501u,0x7601u,0x7301u};
    for(unsigned i=0;i<sizeof(refused)/sizeof(refused[0]);i++) {
        d2_root(refused[i],0xe400u);CHECK(!d2(true));CHECK(!reviewed_passes());
    }
    /* An immediate into R5 is the reviewed R5 pass's shape, not the rule's. */
    d2_root(0xe5ffu,0xe400u);CHECK(!d2(true));CHECK(reviewed_passes());
    for(unsigned mode=1;mode<256u;mode+=17u) {
        d2_root(0x2122u,(uint16_t)(0xe400u|mode));CHECK(!d2(true));
    }
    d2_root(0x2122u,0x0009u);CHECK(!d2(true));
    /* The earlier JSR must be a JSR: a JMP, a BSR or a no-op before the
     * store is not the rule's continuation. */
    const uint16_t calls[]={0x412bu,0xb000u,0x0009u,0x4122u};
    for(unsigned i=0;i<sizeof(calls)/sizeof(calls[0]);i++) {
        d2_root(0x2122u,0xe400u);op(ROOT-10u,calls[i]);CHECK(!d2(true));
    }
    /* The target load must name the upper wrapper, and each load its own
     * register. */
    d2_root(0x2122u,0xe400u);word(0x60u,UPPER+4u);CHECK(!d2(true));
    d2_root(0x2122u,0xe400u);load(ROOT-4u,6u,0x64u);CHECK(!d2(true));
    d2_root(0x2122u,0xe400u);load(ROOT-2u,5u,0x68u);CHECK(!d2(true));
    /* The root's call goes through a reviewed target register: R15 and R1
     * are not the rule's (R1 is the reviewed R1 pass's alone). */
    for(unsigned reg=0;reg<16u;reg++) {
        d2_root(0x2122u,0xe400u);
        if(reg==3u) {CHECK(d2(true));continue;}
        load(ROOT-6u,reg,0x60u);op(ROOT,(uint16_t)(0x400bu|reg<<8));
        CHECK(d2(true)==(reg==0u || reg==2u));
    }
}
int main(void) {
    d2_tests();
    printf("Layout rules: %u checks passed\n",checks);
    return 0;
}
