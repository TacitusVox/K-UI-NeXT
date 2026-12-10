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
/* Rule D1's root: an earlier JSR with a no-op in its delay slot, then R6,
 * the count in R3, R5, the upper wrapper in R2 and R7 from literals, the
 * count pushed, JSR @R2 and mode zero in its delay slot. Root at 0x40. */
#define INDEX UINT32_C(0x8c240000)
static void d1_root(uint16_t delay,uint16_t mode) {
    memset(code,0,sizeof(code));
    op(ROOT-16u,0x410bu);op(ROOT-14u,delay);
    load(ROOT-12u,6u,0x60u);op(ROOT-10u,0xe30cu);load(ROOT-8u,5u,0x64u);
    load(ROOT-6u,2u,0x68u);load(ROOT-4u,7u,0x6cu);op(ROOT-2u,0x2f36u);
    op(ROOT,0x420bu);op(ROOT+2u,mode);
    word(0x60u,RX);word(0x64u,INDEX);word(0x68u,UPPER);word(0x6cu,TX);
}
static bool d1(uint32_t *count) {
    uint32_t input=0,index=0,tx=0;
    bool found=variable_after_call_root(code,sizeof(code),BASE,ROOT,UPPER,&input,&index,&tx,count);
    if(found) CHECK(input==RX && index==INDEX && tx==TX);
    return found;
}
/* The reviewed variable roots' first words, as variable_from_bound reads
 * them: the standard root forwards R10 in its delay slot (0x64a3), and the
 * zero fallback calls through R3 (0x430b) with its count in R2. */
static bool reviewed_variable_words(void) {
    return u16(code+ROOT+2u)==0x64a3u || u16(code+ROOT)==0x430bu;
}
static void d1_tests(void) {
    uint32_t count=0;
    /* An earlier JSR through any register; the root's count is the
     * immediate, which the variable proof then requires to be 12. */
    for(unsigned reg=0;reg<16u;reg++) {
        d1_root(0x0009u,0xe400u);op(ROOT-16u,(uint16_t)(0x400bu|reg<<8));
        CHECK(d1(&count) && count==12u);CHECK(!reviewed_variable_words());
    }
    for(unsigned k=0;k<256u;k+=5u) {
        d1_root(0x0009u,0xe400u);op(ROOT-10u,(uint16_t)(0xe300u|k));CHECK(d1(&count) && count==k);
    }
    /* Refused: an earlier delay slot that is not a no-op, whatever it
     * writes (R5, R6, R7, the target R2, the count R3, or memory). */
    const uint16_t delays[]={0x6523u,0x6623u,0x6723u,0x6223u,0x6323u,0xe5ffu,0xe6ffu,0xe2ffu,0xe3ffu,
        0x2122u,0x2126u,0x1121u,0x54f1u,0x7501u,0x000bu,0x0008u,0x0019u};
    for(unsigned i=0;i<sizeof(delays)/sizeof(delays[0]);i++) {
        d1_root(delays[i],0xe400u);CHECK(!d1(&count));
    }
    /* Refused: a mode other than zero, or the standard root's forwarded
     * R10, in the root's delay slot. */
    for(unsigned mode=1;mode<256u;mode+=13u) {
        d1_root(0x0009u,(uint16_t)(0xe400u|mode));CHECK(!d1(&count));
    }
    d1_root(0x0009u,0x64a3u);CHECK(!d1(&count));
    d1_root(0x0009u,0x0009u);CHECK(!d1(&count));
    /* Refused: no earlier JSR (a JMP, a BSR, RTS or a no-op). */
    const uint16_t calls[]={0x412bu,0xb000u,0x000bu,0x0009u,0x4122u};
    for(unsigned i=0;i<sizeof(calls)/sizeof(calls[0]);i++) {
        d1_root(0x0009u,0xe400u);op(ROOT-16u,calls[i]);CHECK(!d1(&count));
    }
    /* Refused: the zero fallback's registers (call through R3, count in R2
     * pushed), a call through R3 alone, and a count pushed from another
     * register or not pushed. */
    d1_root(0x0009u,0xe400u);load(ROOT-6u,3u,0x68u);op(ROOT-10u,0xe20cu);op(ROOT-2u,0x2f26u);op(ROOT,0x430bu);
    CHECK(!d1(&count));
    d1_root(0x0009u,0xe400u);load(ROOT-6u,3u,0x68u);op(ROOT,0x430bu);CHECK(!d1(&count));
    d1_root(0x0009u,0xe400u);op(ROOT-2u,0x2f26u);CHECK(!d1(&count));
    d1_root(0x0009u,0xe400u);op(ROOT-2u,0x0009u);CHECK(!d1(&count));
    d1_root(0x0009u,0xe400u);op(ROOT-10u,0xe20cu);CHECK(!d1(&count));
    /* Refused: the target literal not the upper wrapper, and any load in
     * another register. */
    d1_root(0x0009u,0xe400u);word(0x68u,UPPER+4u);CHECK(!d1(&count));
    d1_root(0x0009u,0xe400u);load(ROOT-12u,5u,0x60u);CHECK(!d1(&count));
    d1_root(0x0009u,0xe400u);load(ROOT-8u,6u,0x64u);CHECK(!d1(&count));
    d1_root(0x0009u,0xe400u);load(ROOT-4u,4u,0x6cu);CHECK(!d1(&count));
    /* The window at the image's start is refused, not read before it. */
    CHECK(!variable_after_call_root(code,sizeof(code),BASE,14u,UPPER,&count,&count,&count,&count));
}
/* Rule D3 (docs/cdda-groups-b-d-after-e1-study.md, commit 8) is the
 * reviewed uniform roots with raw buffers of any alignment: only the final
 * check's alignment changes, from 4 to 1. Its spans stay 0xc020 and 0x6020
 * bytes of RAM, and the bases stay the SDK's rounding up to 32 bytes. The
 * whole pass on the owner's programs is the round's corpus check. */
static void d3_tests(void) {
    for(uint32_t r=0;r<4u;r++) {
        const uint32_t rx=UINT32_C(0x8c0f0a04)+r,tx=UINT32_C(0x8c0fca24)+r;
        CHECK(ram(rx,0xc020u,1u) && ram(tx,0x6020u,1u));
        CHECK(ram(rx,0xc020u,4u)==(r==0u) && ram(tx,0x6020u,4u)==(r==0u));
        /* The rounded base skips at most 31 bytes, which the span allows. */
        const uint32_t base=(rx+31u)&~31u;
        CHECK(base>=rx && base-rx<=31u && base+0xc000u<=rx+0xc020u);
    }
    /* Outside RAM, or running past its end, still refused at alignment 1. */
    CHECK(!ram(UINT32_C(0x8c00fffd),0xc020u,1u) && !ram(UINT32_C(0x8cffa003),0x6020u,1u));
    CHECK(!ram(UINT32_C(0x0d000001),0x6020u,1u) && !ram(UINT32_C(0xe00f0a07),0xc020u,1u));
    CHECK(ram(UINT32_C(0x0c0f0a07),0xc020u,1u) && ram(UINT32_C(0xac0f0a07),0xc020u,1u));
    /* The pass flags: D3's is its own, never D2 and D1's. */
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULES_D12!=KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED &&
        !(KUI_VMU_NATIVE_LAYOUT_RULES_D12&KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED));
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D3!=KUI_VMU_NATIVE_LAYOUT_RULE_D2 &&
        KUI_VMU_NATIVE_LAYOUT_RULE_D3!=KUI_VMU_NATIVE_LAYOUT_RULE_D1 && KUI_VMU_NATIVE_LAYOUT_RULE_D3);
}
/* Rule D4 (commit 9): D3's pass, where a later root of the reviewed shape
 * whose two raw buffers equal the first's is not a second root. The roots
 * are the reviewed shape (uniform_root, unchanged); which roots the pass
 * counts is checked on the owner's programs, the round's corpus check. */
static void d4_tests(void) {
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D4!=KUI_VMU_NATIVE_LAYOUT_RULE_D3 &&
        KUI_VMU_NATIVE_LAYOUT_RULE_D4!=KUI_VMU_NATIVE_LAYOUT_RULE_D2 &&
        KUI_VMU_NATIVE_LAYOUT_RULE_D4!=KUI_VMU_NATIVE_LAYOUT_RULE_D1);
}
int main(void) {
    d2_tests();
    d1_tests();
    d3_tests();
    d4_tests();
    printf("Layout rules: %u checks passed\n",checks);
    return 0;
}
