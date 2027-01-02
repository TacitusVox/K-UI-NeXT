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
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
/* Rule D19's root (docs/cdda-speed-devils-online-study.md, 9.3): D2's place
 * with the three literal loads in the other order: TX in R6, RX in R5, the
 * upper wrapper in the target register. Root at 0x40, or at `at`. */
static void d19_root(size_t at,unsigned target_reg,uint16_t delay,uint16_t mode,uint32_t rx,uint32_t tx) {
    op(at-10u,0x410bu);op(at-8u,delay);
    load(at-6u,6u,at+0x20u);load(at-4u,5u,at+0x24u);load(at-2u,target_reg,at+0x28u);
    op(at,(uint16_t)(0x400bu|target_reg<<8));op(at+2u,mode);
    word(at+0x20u,tx);word(at+0x24u,rx);word(at+0x28u,UPPER);
}
static void d19_image(unsigned target_reg,uint16_t delay,uint16_t mode) {
    memset(code,0,sizeof(code));d19_root(ROOT,target_reg,delay,mode,RX,TX);
}
static bool d19(void) {
    uint32_t rx_slot=0,rx=0,tx_slot=0,tx=0;
    const bool found=uniform_swapped_root(code,sizeof(code),BASE,ROOT,UPPER,&rx_slot,&rx,&tx_slot,&tx);
    if(found) CHECK(rx==RX && tx==TX && rx_slot==BASE+ROOT+0x24u && tx_slot==BASE+ROOT+0x20u);
    return found;
}
static unsigned d19_roots(struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    memset(r,0,sizeof(*r));*rx=*tx=0;
    return uniform_swapped_roots(code,sizeof(code),BASE,UPPER,r,rx,tx);
}
/* Refused at the call and by the pass. */
static bool d19_refused(void) {
    struct kui_vmu_native_layout r;uint32_t rx,tx;
    return !d19() && d19_roots(&r,&rx,&tx)==0u && !r.initializer_call;
}
static void d19_tests(void) {
    struct kui_vmu_native_layout r;uint32_t rx,tx;
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D19==15u);
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
    CHECK(raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D19)==4u);
#endif
    /* Found through R0 to R3, after a store of any register through any:
     * one root in the pass, and no other pass finds it. */
    for(unsigned t=0;t<4u;t++) for(unsigned n=0;n<16u;n++) for(unsigned m=0;m<16u;m++) {
        d19_image(t,(uint16_t)(0x2002u|n<<8|m<<4),0xe400u);
        CHECK(d19() && !reviewed_passes() && !d2(true));
        CHECK(d19_roots(&r,&rx,&tx)==1u && r.initializer_call==BASE+ROOT && rx==RX && tx==TX &&
            r.input_array==BASE+ROOT+0x24u && r.index_array==BASE+ROOT+0x20u);
    }
    /* Any register for the earlier JSR. */
    for(unsigned reg=0;reg<16u;reg++) {
        d19_image(3u,0x2122u,0xe400u);op(ROOT-10u,(uint16_t)(0x400bu|reg<<8));CHECK(d19());
    }
    /* Refused: another order of the loads. D2's own (target, RX, TX) is
     * D2's alone, and neither rule takes the other four. */
    const unsigned orders[5][3]={{0u,1u,2u},{0u,2u,1u},{1u,0u,2u},{1u,2u,0u},{2u,0u,1u}};
    for(unsigned i=0;i<5u;i++) {
        const unsigned regs[3]={3u,5u,6u};const size_t slots[3]={ROOT+0x28u,ROOT+0x24u,ROOT+0x20u};
        d19_image(3u,0x2122u,0xe400u);
        for(unsigned k=0;k<3u;k++) load(ROOT-6u+2u*k,regs[orders[i][k]],slots[orders[i][k]]);
        CHECK(d19_refused());
        uint32_t a,b,c,e;
        CHECK(uniform_store_root(code,sizeof(code),BASE,ROOT,UPPER,&a,&b,&c,&e)==(i==0u));
    }
    /* Refused: no store before the loads, or another kind of store. */
    const uint16_t stores[]={0x0009u,0x2126u,0x2136u,0x1121u,0x2120u,0x2121u,0x0126u,0x8111u,0x6122u,0x6523u,
        0x6623u,0x7501u,0xe6ffu};
    for(unsigned i=0;i<sizeof(stores)/sizeof(stores[0]);i++) {d19_image(3u,stores[i],0xe400u);CHECK(d19_refused());}
    /* Refused: no JSR before the store (a jump, a BSR, a no-op). */
    const uint16_t calls[]={0x412bu,0xb000u,0x0009u,0x000bu};
    for(unsigned i=0;i<sizeof(calls)/sizeof(calls[0]);i++) {
        d19_image(3u,0x2122u,0xe400u);op(ROOT-10u,calls[i]);CHECK(d19_refused());
    }
    /* Refused: the wrong register, for the target (R4 to R15), for each
     * load alone, and for the call alone. */
    for(unsigned t=4u;t<16u;t++) {d19_image(t,0x2122u,0xe400u);CHECK(d19_refused());}
    d19_image(3u,0x2122u,0xe400u);load(ROOT-6u,5u,ROOT+0x20u);CHECK(d19_refused());
    d19_image(3u,0x2122u,0xe400u);load(ROOT-4u,6u,ROOT+0x24u);CHECK(d19_refused());
    d19_image(3u,0x2122u,0xe400u);load(ROOT-2u,2u,ROOT+0x28u);CHECK(d19_refused());
    d19_image(3u,0x2122u,0xe400u);op(ROOT,0x420bu);CHECK(d19_refused());
    /* Refused: a jump in place of the call; another target. */
    d19_image(3u,0x2122u,0xe400u);op(ROOT,0x432bu);CHECK(d19_refused());
    d19_image(3u,0x2122u,0xe400u);word(ROOT+0x28u,UPPER+4u);CHECK(d19_refused());
    /* Refused: a mode other than zero, or none set in R4. */
    for(unsigned mode=1u;mode<256u;mode++) {d19_image(3u,0x2122u,(uint16_t)(0xe400u|mode));CHECK(d19_refused());}
    d19_image(3u,0x2122u,0x0009u);CHECK(d19_refused());
    d19_image(3u,0x2122u,0xe500u);CHECK(d19_refused());
    /* Two such roots: the pass counts both, also where they name the same
     * buffers, and its caller refuses more than one. */
    for(unsigned same=0;same<2u;same++) {
        d19_image(3u,0x2122u,0xe400u);
        d19_root(0xa0u,2u,0x2132u,0xe400u,same?RX:RX+0x20000u,same?TX:TX+0x20000u);
        CHECK(d19_roots(&r,&rx,&tx)==2u);
    }
    /* The window at the image's start is refused, not read before it. */
    d19_image(3u,0x2122u,0xe400u);
    uint32_t a,b,c,e;
    CHECK(!uniform_swapped_root(code,sizeof(code),BASE,8u,UPPER,&a,&b,&c,&e) &&
        !uniform_swapped_root(code,sizeof(code),BASE,sizeof(code)-2u,UPPER,&a,&b,&c,&e) &&
        !uniform_swapped_root(code,sizeof(code),BASE,sizeof(code)+2u,UPPER,&a,&b,&c,&e));
    CHECK(d19());
    puts("Layout rules: D19's root, D2's with its loads in the other order, through R0 to R3 only, found by its own "
        "pass alone; refused for another load order, no store before it, a wrong register, another target, a mode "
        "other than 0, two roots");
}
#endif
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
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
/* Rule D9 (docs/cdda-group-e-round-1-spec.md 3.2, 4 item 1): the uniform
 * root as a function's whole entry. An authored image: the function at
 * ENTRY (push R14, R5 from RX's literal, the target register from the upper
 * wrapper's, push PR, R6 from TX's, mode zero, JSR, MOV R15,R14), named by
 * one word and called by one MOV.L/JSR/no-op caller at CALLER. */
static uint8_t entry_code[512];
enum {ENTRY=0x80u,ENTRY_CALL=ENTRY+12u,CALLER=0x10u,NAME_SLOT=0x40u};
static void e_op(size_t at,uint16_t value) {entry_code[at]=(uint8_t)value;entry_code[at+1u]=(uint8_t)(value>>8);}
static void e_word(size_t at,uint32_t value) {for(unsigned i=0;i<4u;i++) entry_code[at+i]=(uint8_t)(value>>(8u*i));}
static void e_load(size_t at,unsigned reg,size_t slot) {
    size_t from=(BASE+at+4u)&~3u;CHECK(slot>=from-BASE && !((slot-(from-BASE))&3u) && (slot-(from-BASE))/4u<=255u);
    e_op(at,(uint16_t)(0xd000u|reg<<8|(unsigned)((slot-(from-BASE))/4u)));
}
/* The entry function at `at` with its literals at `pool`, through Rt. */
static void e_function(size_t at,size_t pool,unsigned t,uint32_t rx,uint32_t tx) {
    e_op(at,0x2fe6u);e_load(at+2u,5u,pool);e_load(at+4u,t,pool+4u);e_op(at+6u,0x4f22u);
    e_load(at+8u,6u,pool+8u);e_op(at+10u,0xe400u);e_op(at+12u,(uint16_t)(0x400bu|t<<8));e_op(at+14u,0x6ef3u);
    e_word(pool,rx);e_word(pool+4u,UPPER);e_word(pool+8u,tx);
}
/* One caller of the function at `function`: MOV.L from `slot`, JSR, no-op. */
static void e_caller(size_t at,unsigned reg,size_t slot,size_t function) {
    e_load(at,reg,slot);e_op(at+2u,(uint16_t)(0x400bu|reg<<8));e_op(at+4u,0x0009u);
    e_word(slot,BASE+(uint32_t)function);
}
static void e_image(unsigned t) {
    memset(entry_code,0,sizeof(entry_code));
    e_function(ENTRY,ENTRY+0x20u,t,RX,TX);e_caller(CALLER,1u,NAME_SLOT,ENTRY);
}
static bool e_root(size_t call,uint32_t *rx,uint32_t *tx) {
    uint32_t rx_slot=0,tx_slot=0;
    return uniform_entry_root(entry_code,sizeof(entry_code),BASE,call,UPPER,&rx_slot,rx,&tx_slot,tx);
}
static unsigned e_roots(struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    memset(r,0,sizeof(*r));*rx=*tx=0;
    return uniform_entry_roots(entry_code,sizeof(entry_code),BASE,UPPER,r,rx,tx);
}
/* No reviewed pass and no other rule finds the entry root at its call. */
static bool e_other_passes(size_t call) {
    uint32_t a,b,c,e;const uint8_t *p=entry_code;const size_t n=sizeof(entry_code);
    return uniform_root(p,n,BASE,call,UPPER,&a,&b,&c,&e) || uniform_r1_root(p,n,BASE,call,UPPER,&a,&b,&c,&e) ||
        uniform_r5_root(p,n,BASE,call,UPPER,&a,&b,&c,&e) || uniform_store_root(p,n,BASE,call,UPPER,&a,&b,&c,&e) ||
        uniform_tail_root(p,n,BASE,call,UPPER,&a,&b,&c,&e);
}
static void d9_tests(void) {
    struct kui_vmu_native_layout r;uint32_t rx,tx;
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D9==5u && KUI_VMU_NATIVE_LAYOUT_RULE_D9!=KUI_VMU_NATIVE_LAYOUT_RULE_D1 &&
        KUI_VMU_NATIVE_LAYOUT_RULE_D9!=KUI_VMU_NATIVE_LAYOUT_RULE_D2 &&
        KUI_VMU_NATIVE_LAYOUT_RULE_D9!=KUI_VMU_NATIVE_LAYOUT_RULE_D3 &&
        KUI_VMU_NATIVE_LAYOUT_RULE_D9!=KUI_VMU_NATIVE_LAYOUT_RULE_D4);
    /* Found through each reviewed target register R0 to R3, by D9 only:
     * the root, its slots and literals, and one root in the pass. */
    for(unsigned t=0;t<4u;t++) {
        e_image(t);uint32_t rx_slot=0,tx_slot=0;
        CHECK(uniform_entry_root(entry_code,sizeof(entry_code),BASE,ENTRY_CALL,UPPER,&rx_slot,&rx,&tx_slot,&tx));
        CHECK(rx==RX && tx==TX && rx_slot==BASE+ENTRY+0x20u && tx_slot==BASE+ENTRY+0x28u);
        CHECK(!e_other_passes(ENTRY_CALL));
        CHECK(e_roots(&r,&rx,&tx)==1u && r.initializer_call==BASE+ENTRY_CALL && rx==RX && tx==TX &&
            r.input_array==BASE+ENTRY+0x20u && r.index_array==BASE+ENTRY+0x28u);
    }
    /* Refused: the target register R4 or above (R15 included). */
    for(unsigned t=4u;t<16u;t++) {e_image(t);CHECK(!e_root(ENTRY_CALL,&rx,&tx) && e_roots(&r,&rx,&tx)==0u);}
    /* Refused: a delay slot that writes R4, R5, R6 or the target, or is not
     * MOV R15,R14; a mode other than zero. */
    const uint16_t delays[]={0x64f3u,0x65f3u,0x66f3u,0x63f3u,0xe400u,0xe500u,0xe600u,0xe300u,0x6403u,0x0009u,0x6ee3u};
    for(unsigned i=0;i<sizeof(delays)/sizeof(delays[0]);i++) {
        e_image(3u);e_op(ENTRY+14u,delays[i]);CHECK(!e_root(ENTRY_CALL,&rx,&tx) && e_roots(&r,&rx,&tx)==0u);
    }
    for(unsigned mode=1u;mode<256u;mode+=15u) {
        e_image(3u);e_op(ENTRY+10u,(uint16_t)(0xe400u|mode));CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    }
    /* Refused: a third push in the window, in place of either push or of
     * any load, or the pushes of other registers. */
    const size_t places[]={0u,2u,4u,6u,8u,10u};
    for(unsigned i=0;i<sizeof(places)/sizeof(places[0]);i++) {
        e_image(3u);e_op(ENTRY+places[i],0x2fd6u);CHECK(!e_root(ENTRY_CALL,&rx,&tx) && e_roots(&r,&rx,&tx)==0u);
    }
    e_image(3u);e_op(ENTRY,0x2f86u);CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    e_image(3u);e_op(ENTRY+6u,0x4f12u);CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    /* Refused: a third push before the window, where the function begins:
     * the image names and calls ENTRY-2, not the root's entry. */
    e_image(3u);e_op(ENTRY-2u,0x2fd6u);e_word(NAME_SLOT,BASE+ENTRY-2u);
    CHECK(!e_root(ENTRY_CALL,&rx,&tx) && e_roots(&r,&rx,&tx)==0u);
    /* Refused: each load in another register, the target not the upper
     * wrapper. */
    e_image(3u);e_load(ENTRY+2u,6u,ENTRY+0x20u);CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    e_image(3u);e_load(ENTRY+8u,5u,ENTRY+0x28u);CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    e_image(3u);e_load(ENTRY+4u,2u,ENTRY+0x24u);CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    e_image(3u);e_word(ENTRY+0x24u,UPPER+4u);CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    /* Refused: a second naming word; a second caller through the same word;
     * a second caller with its own word; no caller (one word, no load). */
    e_image(3u);e_word(NAME_SLOT+4u,BASE+ENTRY);CHECK(!e_root(ENTRY_CALL,&rx,&tx) && e_roots(&r,&rx,&tx)==0u);
    e_image(3u);e_load(CALLER+8u,2u,NAME_SLOT);e_op(CALLER+10u,0x420bu);e_op(CALLER+12u,0x0009u);
    CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    e_image(3u);e_caller(CALLER+8u,2u,NAME_SLOT+8u,ENTRY);CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    e_image(3u);e_op(CALLER,0x0009u);CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    /* Refused: a caller whose delay slot is not a no-op. */
    e_image(3u);e_op(CALLER+4u,0x6ef3u);CHECK(!e_root(ENTRY_CALL,&rx,&tx));
    /* Two such roots, each named and called once: the pass counts both and
     * refuses. */
    e_image(3u);e_function(0x100u,0x120u,2u,RX+0x20000u,TX+0x20000u);e_caller(CALLER+8u,1u,NAME_SLOT+8u,0x100u);
    CHECK(e_root(ENTRY_CALL,&rx,&tx) && e_root(0x10cu,&rx,&tx) && e_roots(&r,&rx,&tx)==2u);
    /* The window at the image's start is refused, not read before it. */
    CHECK(!e_root(10u,&rx,&tx) && !e_root(sizeof(entry_code)-2u,&rx,&tx));
    /* An unaligned buffer: the root is found, but D9's pass keeps the
     * aligned check (alignment 4); only D3 and D4 take alignment 1. */
    CHECK(raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D9)==4u && raw_alignment(0u)==4u &&
        raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D3)==1u && raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D4)==1u &&
        raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D2)==4u && raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D1)==4u);
    for(uint32_t off=1u;off<4u;off++) {
        e_image(3u);e_word(ENTRY+0x20u,RX+off);
        CHECK(e_roots(&r,&rx,&tx)==1u && rx==RX+off);
        CHECK(!ram(rx,0xc020u,raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D9)) && ram(rx,0xc020u,1u));
        e_image(3u);e_word(ENTRY+0x28u,TX+off);
        CHECK(e_roots(&r,&rx,&tx)==1u && tx==TX+off);
        CHECK(!ram(tx,0x6020u,raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D9)) && ram(tx,0x6020u,1u));
    }
    e_image(3u);CHECK(e_roots(&r,&rx,&tx)==1u && ram(rx,0xc020u,4u) && ram(tx,0x6020u,4u));
    puts("Layout rules: D9's entry root through R0 to R3 only, found by its own pass alone; refused for a delay "
        "slot or mode that changes an argument, a third push, a second word or caller, two roots, an unaligned buffer");
}
#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
/* Rule D13 (docs/cdda-looney-tunes-round-a-spec.md 2.2): the uniform root
 * as a hook function's whole entry. An authored image: the function at HOOK
 * (R6 from TX's literal, R5 from RX's, push PR, the target register from the
 * upper wrapper's literal, JSR, MOV #0,R4), named by one word at NAME_SLOT
 * and entered at no other address. */
enum {HOOK=0x80u,HOOK_CALL=HOOK+8u,HOOK_POOL=HOOK+0x20u};
static void h_function(size_t at,size_t pool,unsigned t,uint32_t rx,uint32_t tx) {
    e_load(at,6u,pool+8u);e_load(at+2u,5u,pool);e_op(at+4u,0x4f22u);e_load(at+6u,t,pool+4u);
    e_op(at+8u,(uint16_t)(0x400bu|t<<8));e_op(at+10u,0xe400u);
    /* The function's tail: LDS.L @R15+,PR; RTS; no-op. Not checked. */
    e_op(at+12u,0x4f26u);e_op(at+14u,0x000bu);e_op(at+16u,0x0009u);
    e_word(pool,rx);e_word(pool+4u,UPPER);e_word(pool+8u,tx);
}
static void h_image(unsigned t) {
    memset(entry_code,0,sizeof(entry_code));
    h_function(HOOK,HOOK_POOL,t,RX,TX);e_word(NAME_SLOT,BASE+HOOK);
}
static bool h_root(size_t call,uint32_t *rx,uint32_t *tx) {
    uint32_t rx_slot=0,tx_slot=0;
    return uniform_hook_root(entry_code,sizeof(entry_code),BASE,call,UPPER,&rx_slot,rx,&tx_slot,tx);
}
static unsigned h_roots(struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    memset(r,0,sizeof(*r));*rx=*tx=0;
    return uniform_hook_roots(entry_code,sizeof(entry_code),BASE,UPPER,r,rx,tx);
}
/* Refused at the call and by the pass. */
static bool h_refused(void) {
    struct kui_vmu_native_layout r;uint32_t rx,tx;
    return !h_root(HOOK_CALL,&rx,&tx) && h_roots(&r,&rx,&tx)==0u;
}
/* A branch at 0x10 (opcode with its displacement) to `to`. */
static void h_branch(uint16_t opcode,bool wide,size_t to) {
    const size_t from=0x10u;const uint32_t d=(uint32_t)((to-from-4u)/2u);
    CHECK(to>=from+4u && !((to-from)&1u) && d<=(wide?2047u:127u));
    e_op(from,(uint16_t)(opcode|d));
}
static void d13_tests(void) {
    struct kui_vmu_native_layout r;uint32_t rx,tx;
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D13==9u);
    const uint32_t others[]={KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D1,KUI_VMU_NATIVE_LAYOUT_RULE_D3,
        KUI_VMU_NATIVE_LAYOUT_RULE_D4,KUI_VMU_NATIVE_LAYOUT_RULE_D9
#if KUI_NATIVE_MH2_LAYOUT
        ,KUI_VMU_NATIVE_LAYOUT_RULE_D11
#endif
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
        ,KUI_VMU_NATIVE_LAYOUT_RULE_R14
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
        ,KUI_VMU_NATIVE_LAYOUT_RULE_D10
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
        ,KUI_VMU_NATIVE_LAYOUT_RULE_D17,KUI_VMU_NATIVE_LAYOUT_RULE_D18
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
        ,KUI_VMU_NATIVE_LAYOUT_RULE_D16
#endif
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
        ,KUI_VMU_NATIVE_LAYOUT_RULE_D19
#endif
#if KUI_NATIVE_B2_LAYOUT
        ,KUI_VMU_NATIVE_LAYOUT_RULE_D14,KUI_VMU_NATIVE_LAYOUT_RULE_D20
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
        ,KUI_VMU_NATIVE_LAYOUT_RULE_D15
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
        ,KUI_VMU_NATIVE_LAYOUT_RULE_D21
#endif
        ,6u,7u,8u};
    for(unsigned i=0;i<sizeof(others)/sizeof(others[0]);i++) CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D13!=others[i]);
    /* Nor do two of the named rules share a number. */
    for(unsigned i=0;i<sizeof(others)/sizeof(others[0])-3u;i++)for(unsigned k=0;k<i;k++) CHECK(others[i]!=others[k]);
    /* Found through each target register R0 to R3, by D13 only: the root,
     * its slots and literals, one root in the pass; D9's root and every
     * earlier pass refuse it. Named by one word, then by three. */
    for(unsigned words=1u;words<=3u;words+=2u) for(unsigned t=0;t<4u;t++) {
        h_image(t);
        for(unsigned w=1u;w<words;w++) e_word(NAME_SLOT+4u*w,BASE+HOOK);
        uint32_t rx_slot=0,tx_slot=0;
        CHECK(uniform_hook_root(entry_code,sizeof(entry_code),BASE,HOOK_CALL,UPPER,&rx_slot,&rx,&tx_slot,&tx));
        CHECK(rx==RX && tx==TX && rx_slot==BASE+HOOK_POOL && tx_slot==BASE+HOOK_POOL+8u);
        CHECK(h_roots(&r,&rx,&tx)==1u && r.initializer_call==BASE+HOOK_CALL && rx==RX && tx==TX &&
            r.input_array==BASE+HOOK_POOL && r.index_array==BASE+HOOK_POOL+8u);
        CHECK(!e_other_passes(HOOK_CALL) && !e_root(HOOK_CALL,&rx,&tx) && e_roots(&r,&rx,&tx)==0u);
    }
    /* A word naming the entry through P2, and a branch to the entry itself
     * or past the function's end: still found. */
    h_image(3u);e_word(NAME_SLOT,(BASE+HOOK)|0x20000000u);CHECK(h_root(HOOK_CALL,&rx,&tx));
    h_image(3u);h_branch(0xa000u,true,HOOK);CHECK(h_root(HOOK_CALL,&rx,&tx));
    h_image(3u);h_branch(0x8900u,false,HOOK_CALL+4u);CHECK(h_root(HOOK_CALL,&rx,&tx));
    /* Refused: a word naming an interior address, cached or uncached. */
    for(size_t in=HOOK+2u;in<HOOK_CALL+4u;in+=2u) {
        h_image(3u);e_word(NAME_SLOT+4u,BASE+(uint32_t)in);CHECK(h_refused());
        h_image(3u);e_word(NAME_SLOT+4u,(BASE+(uint32_t)in)|0x20000000u);CHECK(h_refused());
    }
    /* Refused: a BRA, BSR, BT, BF, BT/S or BF/S into the function. */
    const uint16_t branches[]={0xa000u,0xb000u,0x8900u,0x8b00u,0x8d00u,0x8f00u};
    for(unsigned i=0;i<sizeof(branches)/sizeof(branches[0]);i++) for(size_t in=HOOK+2u;in<HOOK_CALL+4u;in+=2u) {
        h_image(3u);h_branch(branches[i],branches[i]>=0xa000u,in);CHECK(h_refused());
    }
    /* Refused: no word naming the entry. */
    h_image(3u);e_word(NAME_SLOT,0u);CHECK(h_refused());
    /* Refused: R5 loaded before R6; either load in another register. */
    h_image(3u);e_load(HOOK,5u,HOOK_POOL);e_load(HOOK+2u,6u,HOOK_POOL+8u);CHECK(h_refused());
    h_image(3u);e_load(HOOK,7u,HOOK_POOL+8u);CHECK(h_refused());
    h_image(3u);e_load(HOOK+2u,4u,HOOK_POOL);CHECK(h_refused());
    /* Refused: no PR push, or another push in its place. */
    const uint16_t pushes[]={0x0009u,0x2fe6u,0x4f12u,0x4f26u};
    for(unsigned i=0;i<sizeof(pushes)/sizeof(pushes[0]);i++) {h_image(3u);e_op(HOOK+4u,pushes[i]);CHECK(h_refused());}
    /* Refused: a delay slot other than MOV #0,R4. */
    const uint16_t delays[]={0xe401u,0xe4ffu,0xe500u,0xe600u,0xe300u,0x0009u,0x6403u,0x64f3u,0x6ef3u};
    for(unsigned i=0;i<sizeof(delays)/sizeof(delays[0]);i++) {h_image(3u);e_op(HOOK+10u,delays[i]);CHECK(h_refused());}
    for(unsigned mode=1u;mode<256u;mode+=15u) {h_image(3u);e_op(HOOK+10u,(uint16_t)(0xe400u|mode));CHECK(h_refused());}
    /* Refused: the target register R4 or above. */
    for(unsigned t=4u;t<16u;t++) {h_image(t);CHECK(h_refused());}
    /* Refused: a JSR target other than the upper wrapper; a JMP. */
    h_image(3u);e_word(HOOK_POOL+4u,UPPER+4u);CHECK(h_refused());
    h_image(3u);e_op(HOOK_CALL,0x432bu);CHECK(h_refused());
    /* Two matching roots, each named by its own word: the pass refuses. */
    h_image(3u);h_function(0x100u,0x120u,2u,RX+0x20000u,TX+0x20000u);e_word(NAME_SLOT+8u,BASE+0x100u);
    CHECK(h_root(HOOK_CALL,&rx,&tx) && h_root(0x108u,&rx,&tx) && h_roots(&r,&rx,&tx)==2u);
    /* The window at the image's start is refused, not read before it. */
    CHECK(!h_root(6u,&rx,&tx) && !h_root(sizeof(entry_code)-2u,&rx,&tx));
    /* Its buffers stay 4-aligned: an unaligned buffer is found, then
     * refused by the aligned check, as D9's. */
    CHECK(raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D13)==4u);
    for(uint32_t off=1u;off<4u;off++) {
        h_image(3u);e_word(HOOK_POOL,RX+off);
        CHECK(h_roots(&r,&rx,&tx)==1u && rx==RX+off && !ram(rx,0xc020u,raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D13)));
        h_image(3u);e_word(HOOK_POOL+8u,TX+off);
        CHECK(h_roots(&r,&rx,&tx)==1u && tx==TX+off && !ram(tx,0x6020u,raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D13)));
    }
    h_image(3u);CHECK(h_roots(&r,&rx,&tx)==1u && ram(rx,0xc020u,4u) && ram(tx,0x6020u,4u));
    puts("Layout rules: D13's hook entry root through R0 to R3 only, found by its own pass alone, named by one or "
        "three words; refused for an interior word or branch, no naming word, R5 before R6, no PR push, another "
        "delay slot, R4 or above, another target, two roots; buffers 4-aligned");
}
#endif
#if KUI_NATIVE_B2_LAYOUT
/* Round B2's rules (docs/cdda-b2-build.md). D14's root: D13's authored
 * function with its instructions in another order: push PR, the target
 * register from the upper wrapper's literal, R5 from RX's, R6 from TX's,
 * JSR, MOV #0,R4. */
static void r_function(size_t at,size_t pool,unsigned t,uint32_t rx,uint32_t tx) {
    e_op(at,0x4f22u);e_load(at+2u,t,pool+4u);e_load(at+4u,5u,pool);e_load(at+6u,6u,pool+8u);
    e_op(at+8u,(uint16_t)(0x400bu|t<<8));e_op(at+10u,0xe400u);
    e_op(at+12u,0x4f26u);e_op(at+14u,0x000bu);e_op(at+16u,0x0009u); /* its tail, not checked */
    e_word(pool,rx);e_word(pool+4u,UPPER);e_word(pool+8u,tx);
}
static void r_image(unsigned t) {
    memset(entry_code,0,sizeof(entry_code));
    r_function(HOOK,HOOK_POOL,t,RX,TX);e_word(NAME_SLOT,BASE+HOOK);
}
static bool r_root(size_t call,uint32_t *rx,uint32_t *tx) {
    uint32_t rx_slot=0,tx_slot=0;
    return uniform_push_root(entry_code,sizeof(entry_code),BASE,call,UPPER,&rx_slot,rx,&tx_slot,tx);
}
static unsigned r_roots(struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    memset(r,0,sizeof(*r));*rx=*tx=0;
    return uniform_push_roots(entry_code,sizeof(entry_code),BASE,UPPER,r,rx,tx);
}
static bool r_refused(void) {
    struct kui_vmu_native_layout r;uint32_t rx,tx;
    return !r_root(HOOK_CALL,&rx,&tx) && r_roots(&r,&rx,&tx)==0u;
}
static void d14_tests(void) {
    struct kui_vmu_native_layout r;uint32_t rx,tx;
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D14==10u && raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D14)==4u);
    /* Found through R0 to R3 by D14 alone; no other pass takes it, and it
     * takes no root of D13's or D9's. */
    for(unsigned t=0;t<4u;t++) {
        r_image(t);uint32_t rx_slot=0,tx_slot=0;
        CHECK(uniform_push_root(entry_code,sizeof(entry_code),BASE,HOOK_CALL,UPPER,&rx_slot,&rx,&tx_slot,&tx));
        CHECK(rx==RX && tx==TX && rx_slot==BASE+HOOK_POOL && tx_slot==BASE+HOOK_POOL+8u);
        CHECK(r_roots(&r,&rx,&tx)==1u && r.initializer_call==BASE+HOOK_CALL && rx==RX && tx==TX &&
            r.input_array==BASE+HOOK_POOL && r.index_array==BASE+HOOK_POOL+8u);
        CHECK(!e_other_passes(HOOK_CALL) && e_roots(&r,&rx,&tx)==0u && h_roots(&r,&rx,&tx)==0u);
        h_image(t);CHECK(r_refused());
        e_image(t);CHECK(!r_root(ENTRY_CALL,&rx,&tx) && r_roots(&r,&rx,&tx)==0u);
    }
    /* Refused: a word or a branch into the function, no word naming it. */
    for(size_t in=HOOK+2u;in<HOOK_CALL+4u;in+=2u) {
        r_image(3u);e_word(NAME_SLOT+4u,BASE+(uint32_t)in);CHECK(r_refused());
        r_image(3u);h_branch(0xa000u,true,in);CHECK(r_refused());
        r_image(3u);h_branch(0x8b00u,false,in);CHECK(r_refused());
    }
    r_image(3u);e_word(NAME_SLOT,0u);CHECK(r_refused());
    /* Refused: each instruction of the entry changed alone. */
    const struct {size_t at;uint16_t value;} words[]={{HOOK,0x0009u},{HOOK,0x2fe6u},{HOOK+2u,0x0009u},{HOOK+4u,0x0009u},
        {HOOK+6u,0x0009u},{HOOK_CALL,0x432bu},{HOOK_CALL,0x420bu},{HOOK_CALL+2u,0x0009u},{HOOK_CALL+2u,0xe401u},
        {HOOK_CALL+2u,0xe500u}};
    for(unsigned i=0;i<sizeof(words)/sizeof(words[0]);i++) {r_image(3u);e_op(words[i].at,words[i].value);CHECK(r_refused());}
    /* Refused: the loads in another order or register, another target, the
     * target register R4 or above. */
    r_image(3u);e_load(HOOK+4u,6u,HOOK_POOL+8u);e_load(HOOK+6u,5u,HOOK_POOL);CHECK(r_refused());
    r_image(3u);e_load(HOOK+4u,4u,HOOK_POOL);CHECK(r_refused());
    r_image(3u);e_load(HOOK+6u,7u,HOOK_POOL+8u);CHECK(r_refused());
    r_image(3u);e_word(HOOK_POOL+4u,UPPER+4u);CHECK(r_refused());
    for(unsigned t=4u;t<16u;t++) {r_image(t);CHECK(r_refused());}
    /* Two such roots; the window at the image's start and end. */
    r_image(3u);r_function(0x100u,0x120u,2u,RX+0x20000u,TX+0x20000u);e_word(NAME_SLOT+8u,BASE+0x100u);
    CHECK(r_root(HOOK_CALL,&rx,&tx) && r_root(0x108u,&rx,&tx) && r_roots(&r,&rx,&tx)==2u);
    r_image(3u);CHECK(!r_root(6u,&rx,&tx) && !r_root(sizeof(entry_code)-2u,&rx,&tx) && r_roots(&r,&rx,&tx)==1u);
    puts("Layout rules: D14's function entry, D13's in another order, through R0 to R3 only, found by its own pass "
        "alone; refused for each instruction changed, another load order, an interior word or branch, two roots");
}
/* D20's root: South Park Rally's routine on an authored image, the two heap
 * blocks stored in their cells and passed on, at the program's own places. */
static const struct {uint32_t bytes,at,cell,call,rx,tx;} rally_programs[]={
    {1182628u,0x9bc56u,0x8c0ddcacu,0x8c0abc96u,0x8c19d6c0u,0x8c1a9700u},
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    {1184772u,0x9c3d6u,0x8c0de4acu,0x8c0ac416u,0x8c19df00u,0x8c1a9f40u}, /* Europe */
#endif
};
static unsigned rally_at;
#define RALLY ((size_t)rally_programs[rally_at].at)
#define RALLY_CALL (RALLY+64u)
#define RALLY_POOL (RALLY_CALL+0x4eu)
#define RALLY_BYTES ((size_t)rally_programs[rally_at].bytes)
#define RALLY_CELL (rally_programs[rally_at].cell)
static uint8_t *rally;
static void s_op(size_t at,uint16_t value) {rally[at]=(uint8_t)value;rally[at+1u]=(uint8_t)(value>>8);}
static void s_word(size_t at,uint32_t value) {s_op(at,(uint16_t)value);s_op(at+2u,(uint16_t)(value>>16));}
static void s_load(size_t at,unsigned reg,size_t slot,uint32_t value) {
    const size_t from=(at+4u)&~(size_t)3u;CHECK(slot>=from && !(slot&3u) && slot-from<=1020u);
    s_op(at,(uint16_t)(0xd000u|reg<<8|((slot-from)/4u)));s_word(slot,value);
}
static bool s_root(size_t n,uint32_t base,struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    memset(r,0,sizeof(*r));*rx=*tx=0;return uniform_rally_root(rally,n,base,UPPER,r,rx,tx);
}
static unsigned d20_program(void) {
    struct kui_vmu_native_layout r;uint32_t rx,tx;unsigned refusals=0;
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D20==16u && raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D20)==4u);
    rally=calloc(RALLY_BYTES,1u);CHECK(rally);
    /* The routine from its first cell load to the call's delay slot. */
    static const uint16_t code_[34]={0,0x2008,0x2b02,0x8930,0x6493,0xe520,0x4a0b,0x0009,0,0x6303,0x2338,0x2832,0x8927,
        0xd222,0xe100,0x2212,0xd222,0x2212,0x2f12,0x0002,0x4009,0x4009,0xc90f,0x2f02,0x0002,0x9826,0xcbf0,0x400e,
        0,0x65b2,0xe400,0x6633,0x410b,0x0009};
    for(unsigned i=0;i<34u;i++) s_op(RALLY+2u*i,code_[i]);
    s_load(RALLY,11u,RALLY_POOL,RALLY_CELL);s_load(RALLY+16u,8u,RALLY_POOL+4u,RALLY_CELL+4u);
    s_load(RALLY_CALL-8u,1u,RALLY_POOL+8u,UPPER);
    CHECK(s_root(RALLY_BYTES,BASE,&r,&rx,&tx) && r.input_array==RALLY_CELL && r.index_array==RALLY_CELL+4u &&
        r.initializer_call==rally_programs[rally_at].call && rx==rally_programs[rally_at].rx && tx==rally_programs[rally_at].tx);
    /* The two blocks of 0xc020 bytes, each behind a 32-byte header; RAM the
     * driver may use, at the usual alignment. */
    CHECK(tx-rx==0xc020u+32u && ram(rx,0xc020u,32u) && ram(tx,0x6020u,32u));
    /* No other pass finds a root at the call. */
    {
        uint32_t a,b,c,e;const size_t n=RALLY_BYTES;
        CHECK(!uniform_root(rally,n,BASE,RALLY_CALL,UPPER,&a,&b,&c,&e) && !uniform_r1_root(rally,n,BASE,RALLY_CALL,UPPER,&a,&b,&c,&e) &&
            !uniform_r5_root(rally,n,BASE,RALLY_CALL,UPPER,&a,&b,&c,&e) && !uniform_store_root(rally,n,BASE,RALLY_CALL,UPPER,&a,&b,&c,&e) &&
            !uniform_entry_root(rally,n,BASE,RALLY_CALL,UPPER,&a,&b,&c,&e) && !uniform_hook_root(rally,n,BASE,RALLY_CALL,UPPER,&a,&b,&c,&e) &&
            !uniform_push_root(rally,n,BASE,RALLY_CALL,UPPER,&a,&b,&c,&e));
    }
    /* Refused: each instruction that places or passes a buffer, and each
     * literal, changed alone. */
    static const uint16_t places[]={0,4,16,18,22,56,58,60,62,64,66};
    for(unsigned i=0;i<sizeof(places)/sizeof(places[0]);i++) for(unsigned bit=0;bit<16u;bit++) {
        const size_t at_=RALLY+places[i];const uint16_t saved=u16(rally+at_);
        s_op(at_,(uint16_t)(saved^1u<<bit));CHECK(!s_root(RALLY_BYTES,BASE,&r,&rx,&tx) && !r.initializer_call);
        s_op(at_,saved);++refusals;
    }
    for(unsigned k=0;k<3u;k++) {
        const uint32_t saved=u32(rally+RALLY_POOL+4u*k);
        s_word(RALLY_POOL+4u*k,saved+4u);CHECK(!s_root(RALLY_BYTES,BASE,&r,&rx,&tx));s_word(RALLY_POOL+4u*k,saved);++refusals;
    }
    CHECK(!s_root(RALLY_CALL+2u,BASE,&r,&rx,&tx) && !s_root(16u,BASE,&r,&rx,&tx) && !s_root(RALLY_BYTES,BASE+4u,&r,&rx,&tx));
    CHECK(s_root(RALLY_BYTES,BASE,&r,&rx,&tx));
    free(rally);return refusals;
}
static void d20_tests(void) {
    enum {PROGRAMS=sizeof(rally_programs)/sizeof(rally_programs[0])};unsigned refusals=0;
    for(rally_at=0u;rally_at<PROGRAMS;rally_at++) refusals+=d20_program();
    rally_at=0u;
    printf("Layout rules: D20's two heap cells for South Park Rally's %u program(s), found by its own pass alone; %u changes, "
        "each alone, refused\n",(unsigned)PROGRAMS,refusals);
}
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
/* D15's root (docs/cdda-mk-gold-study.md): Mortal Kombat Gold's call in an
 * authored image of each program's size, at the program's own place. */
static uint8_t *mk;
static void m_op(size_t at,uint16_t value) {mk[at]=(uint8_t)value;mk[at+1u]=(uint8_t)(value>>8);}
static void m_word(size_t at,uint32_t value) {m_op(at,(uint16_t)value);m_op(at+2u,(uint16_t)(value>>16));}
static void d15_tests(void) {
    static const struct {uint32_t bytes,call;} programs[]={{6326337u,0x4d72cu},{6290273u,0x4d00cu},
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
        {6327873u,0x4d72cu},
#endif
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
        {11634177u,0x484a2u},{11683073u,0x484a2u},
#endif
    };
    enum {PROGRAMS=sizeof(programs)/sizeof(programs[0])};
    static const uint16_t code_[7]={0x410b,0xe808,0,0,0,0x410b,0xe400};
    unsigned refusals=0u;
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D15==11u && raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D15)==4u);
    for(unsigned i=0;i<PROGRAMS;i++) {
        const size_t n=programs[i].bytes,other=programs[i==1u?0u:1u].bytes,call=programs[i].call,s=call-10u,pool=(call&~(size_t)3u)+0x9cu;
        struct kui_vmu_native_layout r;uint32_t rx,tx;
        mk=calloc(n+4u,1u);CHECK(mk);
        for(unsigned k=0;k<7u;k++) m_op(s+2u*k,code_[k]);
        const struct {size_t at;unsigned reg;uint32_t value;} loads[3]={{call-6u,1u,UPPER},{call-4u,5u,RX},{call-2u,6u,TX}};
        for(unsigned k=0;k<3u;k++) {
            const size_t slot=pool+4u*k,from=(loads[k].at+4u)&~(size_t)3u;
            m_op(loads[k].at,(uint16_t)(0xd000u|loads[k].reg<<8|((slot-from)/4u)));m_word(slot,loads[k].value);
        }
#define M(size_,base_) (memset(&r,0,sizeof(r)),rx=tx=0u,uniform_mk_gold_root(mk,(size_),(base_),UPPER,&r,&rx,&tx))
        CHECK(M(n,BASE) && rx==RX && tx==TX && r.initializer_call==BASE+call && r.input_array==BASE+pool+4u &&
            r.index_array==BASE+pool+8u && ram(rx,0xc020u,4u) && ram(tx,0x6020u,4u));
        /* Its own size and load address alone. */
        CHECK(!M(n-1u,BASE) && !M(n+1u,BASE) && !M(other<n?other:n-4u,BASE) &&
            !M(n,BASE+0x20000000u) && !M(n,BASE+4u));
        /* Every bit of the seven instructions. A load's distance names
         * another word: refused for the wrapper; for a buffer the address
         * that word holds comes out, never this one. */
        for(size_t at=s;at<call+4u;at+=2u) for(unsigned bit=0;bit<16u;bit++) {
            const uint16_t was=u16(mk+at);m_op(at,(uint16_t)(was^1u<<bit));
            if(M(n,BASE)) CHECK((at==call-4u || at==call-2u) && bit<8u && (rx!=RX || tx!=TX));else ++refusals;
            m_op(at,was);
        }
        /* The wrapper alone may be called. */
        m_word(pool,UPPER+4u);CHECK(!M(n,BASE));m_word(pool,UPPER);
        CHECK(M(n,BASE) && !uniform_push_root(mk,n,BASE,call,UPPER,&r.input_array,&rx,&r.index_array,&tx) &&
            !uniform_root(mk,n,BASE,call,UPPER,&r.input_array,&rx,&r.index_array,&tx) &&
            !uniform_hook_root(mk,n,BASE,call,UPPER,&r.input_array,&rx,&r.index_array,&tx));
#undef M
        free(mk);
    }
    printf("Layout rules: D15's call at its place in each of %u programs' sizes, no other pass's; %u changed bits refused\n",(unsigned)PROGRAMS,refusals);
}
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
/* D21's root (docs/stragglers-for-3.0-study.md 5.2): each program's call in
 * an authored image of its size, and the pin of its identity. */
static void d21_tests(void) {
    static const struct {uint32_t bytes,family,hold,root,call,r14,tx,add,rx_at,tx_at;uint8_t first;} programs[3]={
        {1089680u,KUI_VMU_NATIVE_FAMILY_EARLY_V1,0x71d9au,0x71e7cu,0x71e84u,0x8c11e1b8u,0xc020u,0u,0x8c081e04u,0x8c081fb0u,0xf9},
        {1089744u,KUI_VMU_NATIVE_FAMILY_EARLY_V1,0x71d9au,0x71e7cu,0x71e84u,0x8c11e1f8u,0xc020u,0u,0x8c081e04u,0x8c081fb0u,0x83},
        {1386340u,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,0x7a3a6u,0x7a4c8u,0x7a4d2u,0x8c166b40u,0xc040u,32u,0x8c08a408u,0x8c08a5fcu,0x56}};
    static const char *const shas[3]={"f9e288aec707e73ced550dce89a6388b45f586b4fcbe2684fff2d2864fce0e20",
        "83d27bd0d0aa3557af70ebdd5b92465887b55efb504c2671bff7ecc612b62cfa",
        "5677accc75e2f899714bae30b14e27914c746d2eb199cbd5067f72d1fc936e62"};
    unsigned refusals=0u;
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D21==17u && raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D21)==4u);
    for(unsigned i=0;i<3u;i++) {
        const size_t n=programs[i].bytes,s=programs[i].root,hold=programs[i].hold,end=programs[i].call+4u;
        struct kui_vmu_native_discovery good={0},d;const struct register_root *g;
        good.family=programs[i].family;good.load_address=BASE;good.image_bytes=(uint32_t)n;
        for(unsigned k=0;k<32u;k++) {unsigned v;CHECK(sscanf(shas[i]+2u*k,"%2x",&v)==1);good.image_sha256[k]=(uint8_t)v;}
        g=register_root_image(&good);CHECK(g && good.image_sha256[0]==programs[i].first);
        CHECK(g->bytes==n && g->hold==hold && g->root==s && register_root_call(g)==programs[i].call);
        d=good;d.image_bytes-=4u;CHECK(!register_root_image(&d));
        d=good;d.load_address+=0x20000000u;CHECK(!register_root_image(&d));
        for(uint32_t family=0u;family<8u;family++) {d=good;d.family=family;CHECK((register_root_image(&d)!=NULL)==(family==good.family));}
        for(unsigned k=0;k<32u;k++) {d=good;d.image_sha256[k]^=1u;CHECK(!register_root_image(&d));}
        for(uint32_t rule=0u;rule<32u;rule++) CHECK(!b2_layout_image(&good,rule));
        struct kui_vmu_native_layout r;uint32_t rx,tx;size_t at=s;
        mk=calloc(n+4u,1u);CHECK(mk);
        const size_t hold_word=((hold+4u)&~(size_t)3u)+0x40u,tx_word=((s+4u)&~(size_t)3u)+0x100u,upper_word=((s+8u)&~(size_t)3u)+0x140u;
        m_op(hold,(uint16_t)(0xde00u|0x10u));m_word(hold_word,programs[i].r14);
        m_op(at,(uint16_t)(0xd600u|0x40u));m_word(tx_word,programs[i].tx);at+=2u;
        m_op(at,0x65e3u);at+=2u;m_op(at,(uint16_t)(0xd200u|0x50u));m_word(upper_word,UPPER);at+=2u;
        if(programs[i].add) {m_op(at,(uint16_t)(0x7500u|programs[i].add));at+=2u;}
        m_op(at,0x36ecu);m_op(at+2u,0x420bu);m_op(at+4u,0xe400u);CHECK(at+6u==end);
#define R(size_,base_) (memset(&r,0,sizeof(r)),rx=tx=0u,uniform_register_root(mk,(size_),(base_),UPPER,g,&r,&rx,&tx))
        CHECK(R(n,BASE) && rx==programs[i].r14+programs[i].add && tx==programs[i].r14+programs[i].tx &&
            r.initializer_call==BASE+programs[i].call && r.input_array==programs[i].rx_at && r.index_array==programs[i].tx_at &&
            ram(rx,0xc020u,4u) && ram(tx,0x6020u,4u));
        CHECK(!R(n-1u,BASE) && !R(n+1u,BASE) && !R(n,BASE+0x20000000u) && !R(n,BASE+4u));
        /* Every bit of every instruction, and of the three words. */
        for(size_t w=s;w<=end;w+=2u) for(unsigned bit=0;bit<16u;bit++) {
            const size_t x=w==end?hold:w;const uint16_t was=u16(mk+x);
            m_op(x,(uint16_t)(was^1u<<bit));CHECK(!R(n,BASE));++refusals;m_op(x,was);
        }
        const size_t words[3]={hold_word,tx_word,upper_word};
        for(unsigned k=0;k<3u;k++) for(unsigned bit=0;bit<32u;bit++) {
            const uint32_t was=u32(mk+words[k]);m_word(words[k],was^UINT32_C(1)<<bit);
            /* A wrapper named by another RAM window is the same address. */
            if(R(n,BASE)) CHECK(k==2u && phys(was)==phys(was^UINT32_C(1)<<bit));else ++refusals;
            m_word(words[k],was);
        }
        CHECK(R(n,BASE));
#undef R
        free(mk);
    }
    printf("Layout rules: D21's register root in each of three programs' sizes, each by its own identity; %u changed bits refused\n",refusals);
}
#endif
/* The pin: a rule asks for its own program's size, load address, driver
 * family and every byte of the SHA-256. */
static const struct {uint32_t rule,family,bytes;uint8_t sha256[32];} b2_rows[]={
    {KUI_VMU_NATIVE_LAYOUT_RULE_D14,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,1819524u,{
        0x0c,0x42,0x4d,0x3c,0x10,0x9a,0xd1,0xda,0x6f,0xf3,0xc4,0xf8,0xd0,0x78,0xa6,0xce,
        0xa0,0x5e,0x97,0xb3,0x63,0x87,0x81,0xdd,0x2c,0x82,0xbe,0x70,0x33,0x53,0xa0,0x52}},
#if defined(KUI_NATIVE_FISHEYES) && KUI_NATIVE_FISHEYES
    {KUI_VMU_NATIVE_LAYOUT_RULE_D14,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,1816900u,{
        0x5e,0x43,0x0c,0x6a,0x65,0x63,0x15,0x5a,0x9a,0xb7,0xeb,0x41,0x4d,0xf2,0x6e,0x4e,
        0x27,0x78,0x22,0x4a,0x3e,0xde,0x39,0x74,0x18,0xf8,0xa8,0xc7,0x97,0xd6,0x37,0xd2}},
#endif
    {KUI_VMU_NATIVE_LAYOUT_RULE_D20,KUI_VMU_NATIVE_FAMILY_EARLY_V1,1182628u,{
        0xe0,0x65,0xc0,0xd3,0x70,0x54,0x05,0xc7,0x3a,0xf6,0x08,0xeb,0xa6,0x54,0xa5,0x8c,
        0x25,0xe5,0xa8,0x78,0x08,0x8c,0x0d,0xa4,0x44,0x2c,0x71,0xc5,0x2e,0xc6,0xcc,0x77}},
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    {KUI_VMU_NATIVE_LAYOUT_RULE_D20,KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1,1184772u,{
        0xe3,0xdb,0x6d,0x0a,0xa0,0xcb,0x10,0xc9,0x6d,0x0e,0xa6,0x2f,0x82,0xa9,0x12,0xd1,
        0xdd,0x61,0x84,0x7d,0xac,0x49,0x7f,0x3c,0x3f,0x2a,0xc3,0xad,0x74,0x31,0xce,0x4e}},
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
    {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_EARLY_V1,6326337u,{
        0x05,0x18,0x52,0x48,0x20,0xd8,0xa2,0x4d,0x69,0x78,0xb4,0x94,0xcf,0x71,0xa3,0x19,
        0x63,0x5b,0xbe,0x6f,0x8a,0xd2,0xc8,0x94,0x1c,0xf8,0x5b,0xfa,0x41,0xd1,0xe3,0x7a}},
    {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_EARLY_V1,6290273u,{
        0xe2,0x42,0x1e,0xa4,0xc5,0x02,0xa5,0x93,0x80,0xe0,0xff,0x7b,0x93,0x35,0xaa,0x84,
        0x87,0x81,0x61,0x06,0x14,0x71,0xd8,0x50,0x5b,0x0c,0x81,0xed,0x36,0x2a,0x99,0x8c}},
#endif
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
    {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_EARLY_V1,6327873u,{
        0x7a,0x7d,0x07,0xf5,0x6d,0xd5,0xd7,0xa5,0x6e,0xc6,0x0a,0x8f,0x37,0x01,0x68,0xb3,
        0x3e,0xef,0xda,0x74,0xbf,0xfd,0xcc,0x17,0x3f,0x38,0xf2,0x7a,0x97,0xfb,0x34,0x4e}},
#endif
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
    {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,11634177u,{
        0x00,0xd5,0x48,0x03,0xd7,0x8b,0x18,0xe4,0xd5,0x1b,0x80,0xa0,0x0e,0x25,0xd8,0xcc,
        0x50,0x6d,0xeb,0x80,0x2f,0x2d,0x7b,0x7b,0xe5,0xfd,0xb5,0x88,0x9a,0x8b,0xea,0x3f}},
    {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,11683073u,{
        0xd9,0xe0,0x62,0x0c,0x55,0x16,0x6d,0x75,0xe1,0x23,0xab,0x02,0x94,0x78,0x18,0xcc,
        0x2d,0xeb,0x9d,0x0b,0x1c,0x9e,0x95,0xf0,0x52,0x3a,0xfd,0xac,0x90,0x88,0xf7,0x83}},
#endif
};
static void b2_pin_tests(void) {
    for(unsigned i=0;i<sizeof(b2_rows)/sizeof(b2_rows[0]);i++) {
        const uint32_t rule=b2_rows[i].rule;
        struct kui_vmu_native_discovery good={0},d;
        good.family=b2_rows[i].family;good.load_address=BASE;good.image_bytes=b2_rows[i].bytes;
        memcpy(good.image_sha256,b2_rows[i].sha256,32u);
        for(uint32_t other=0u;other<32u;other++) CHECK(b2_layout_image(&good,other)==(other==rule));
        d=good;d.image_bytes-=4u;CHECK(!b2_layout_image(&d,rule));
        d=good;d.load_address+=0x20000000u;CHECK(!b2_layout_image(&d,rule));
        for(uint32_t family=0u;family<8u;family++) {
            d=good;d.family=family;CHECK(b2_layout_image(&d,rule)==(family==b2_rows[i].family));
        }
        for(unsigned at=0;at<32u;at++) {d=good;d.image_sha256[at]^=1u;CHECK(!b2_layout_image(&d,rule));}
    }
    puts("Layout rules: each of round B2's rules asks for its own program");
}
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
/* Rule D16 (docs/cdda-4-wheel-thunder-study.md 2.2 and 5): 4 Wheel Thunder's
 * two programs, whose controller buffers come from the game's own heap. An
 * authored image of each listed size with the row's digest in the driver
 * record: at the row's call, R3 from the upper wrapper's literal, R2 and R1
 * from the two cells' addresses, the two buffers read into R6 and R5, JSR
 * @R3 and mode zero in its delay slot. */
static const struct {uint32_t bytes,call,cell,rx,tx;} d16_values[2]={
    {3629280u,0x8c01b1b4u,0x8c186108u,0x8ce486a0u,0x8ce3c680u},
    {3629088u,0x8c01b19cu,0x8c186048u,0x8ce486a0u,0x8ce3c680u}};
static const uint8_t d16_sha[2][32]={KUI_POOL_BUFFERS_EU_SHA,KUI_POOL_BUFFERS_US_SHA};
static void d16_put(uint8_t *f,size_t at,uint16_t v) {f[at]=(uint8_t)v;f[at+1u]=(uint8_t)(v>>8);}
static void d16_word(uint8_t *f,size_t at,uint32_t v) {d16_put(f,at,(uint16_t)v);d16_put(f,at+2u,(uint16_t)(v>>16));}
static void d16_load(uint8_t *f,size_t at,unsigned reg,size_t slot) {
    const size_t pc=(at+4u)&~(size_t)3u;CHECK(slot>=pc && !(slot&3u) && slot-pc<=1020u);
    d16_put(f,at,(uint16_t)(0xd000u|reg<<8|((slot-pc)/4u)));
}
static void d16_tests(void) {
    CHECK(KUI_VMU_NATIVE_LAYOUT_RULE_D16==12u && raw_alignment(KUI_VMU_NATIVE_LAYOUT_RULE_D16)==4u);
    CHECK(!memcmp(d16_sha[0],(const uint8_t[4]){0xfd,0xde,0x61,0x98},4u) &&
        !memcmp(d16_sha[1],(const uint8_t[4]){0x0f,0x51,0x36,0xa1},4u));
    unsigned refusals=0u;
    for(unsigned i=0;i<2u;i++) {
        const size_t n=d16_values[i].bytes,call=d16_values[i].call-BASE,pool=(call+0x40u)&~(size_t)3u;
        const uint32_t cell=d16_values[i].cell;
        uint8_t *f=calloc(n,1u);CHECK(f!=NULL);
        d16_load(f,call-14u,3u,pool);d16_load(f,call-12u,2u,pool+4u);d16_load(f,call-10u,1u,pool+8u);
        d16_put(f,call-8u,0x6622u);d16_put(f,call-6u,0x6512u);
        d16_put(f,call-4u,0x0009u);d16_put(f,call-2u,0x0009u);
        d16_put(f,call,0x430bu);d16_put(f,call+2u,0xe400u);
        d16_word(f,pool,UPPER);d16_word(f,pool+4u,cell+4u);d16_word(f,pool+8u,cell);
        struct kui_vmu_native_discovery d={.version=1u,.bytes=sizeof(d),.family=KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,
            .image_bytes=(uint32_t)n,.load_address=BASE};
        memcpy(d.image_sha256,d16_sha[i],32u);
        struct kui_vmu_native_layout r;uint32_t rx,tx;
#define D16(size_,base_,driver_) (memset(&r,0,sizeof(r)),rx=tx=0u, \
        uniform_pool_root(f,(size_),(base_),(driver_),UPPER,&r,&rx,&tx))
#define D16_OUT (r.input_array==cell && r.index_array==cell+4u && r.initializer_call==d16_values[i].call && \
        rx==d16_values[i].rx && tx==d16_values[i].tx)
        CHECK(D16(n,BASE,&d)==1u && D16_OUT);
        CHECK(ram(rx,0xc020u,4u) && ram(tx,0x6020u,4u));
        /* No other pass finds a root at this call. */
        {
            uint32_t a,b,c,e;
            CHECK(!uniform_root(f,n,BASE,call,UPPER,&a,&b,&c,&e) && !uniform_r1_root(f,n,BASE,call,UPPER,&a,&b,&c,&e) &&
                !uniform_r5_root(f,n,BASE,call,UPPER,&a,&b,&c,&e) &&
                !uniform_store_root(f,n,BASE,call,UPPER,&a,&b,&c,&e) &&
                !uniform_entry_root(f,n,BASE,call,UPPER,&a,&b,&c,&e));
        }
        /* One halfword changed at a time; each alone refuses. */
        const struct {size_t at;uint16_t value;} words[]={
            {call+2u,0xe401u},{call+2u,0x0009u},{call+2u,0xe500u}, /* the mode in R4 not zero, not set */
            {call,0x420bu},{call,0x410bu},{call,0x432bu},{call,0x0009u}, /* another register; a jump; no call */
            {call-14u,(uint16_t)(u16(f+call-14u)^0x0100u)},        /* the upper wrapper in another register */
            {call-14u,0x0009u},{call-12u,0x0009u},{call-10u,0x0009u}}; /* each load missing */
        for(size_t k=0;k<sizeof(words)/sizeof(words[0]);k++) {
            const uint16_t saved=u16(f+words[k].at);CHECK(saved!=words[k].value);
            d16_put(f,words[k].at,words[k].value);CHECK(!D16(n,BASE,&d) && !r.initializer_call && !rx && !tx);
            ++refusals;d16_put(f,words[k].at,saved);
        }
        /* The upper wrapper's literal another routine; a cell that no load
         * names, each of the two. */
        for(unsigned k=0;k<3u;k++) {
            const uint32_t saved=u32(f+pool+4u*k);
            d16_word(f,pool+4u*k,saved+8u);CHECK(!D16(n,BASE,&d));++refusals;d16_word(f,pool+4u*k,saved);
        }
        /* A load of a cell more than 16 bytes before the call. */
        d16_put(f,call-10u,0x0009u);d16_load(f,call-18u,1u,pool+8u);CHECK(!D16(n,BASE,&d));++refusals;
        d16_put(f,call-18u,0u);d16_load(f,call-10u,1u,pool+8u);
        /* Another program: its digest, its size, its load address; the other
         * disc's digest on this size. */
        struct kui_vmu_native_discovery other=d;other.image_sha256[31]^=1u;CHECK(!D16(n,BASE,&other));
        other=d;memcpy(other.image_sha256,d16_sha[1u-i],32u);CHECK(!D16(n,BASE,&other));
        other=d;other.image_bytes-=4u;CHECK(!D16(n,BASE,&other) && !D16(n-4u,BASE,&d) && !D16(n-4u,BASE,&other));
        CHECK(!D16(n,BASE+0x10000u,&d));refusals+=6u;
        CHECK(D16(n,BASE,&d)==1u && D16_OUT);
        free(f);
#undef D16
#undef D16_OUT
    }
    printf("Layout rules: D16's two heap cells for 4 Wheel Thunder's two programs only, found by its own pass alone; "
        "%u changes, each alone, refused\n",refusals);
}
#endif
#endif
#if KUI_NATIVE_PD107_DISCOVERY
/* Layout rule D2 for the pd 1.07 layout (family 5,
 * docs/cdda-early-sdk-pd107-round-4-spec.md 3.5): an authored image built
 * from the layout's own tables (entry, constructor, wrapper A, API), today's
 * two timer dispatchers and their setters, and the roots placed per case.
 * The driver record is authored too; pd107_from_bound() is called with it. */
enum {PD107_BYTES=0x2000u,PD107_ENTRY=0x400u,PD107_CONSTRUCTOR=0x600u,PD107_WRAPPER=0x800u,PD107_API=0xa00u};
static uint8_t pd107_image[PD107_BYTES];
static void p16(size_t at_,uint16_t v) {CHECK(at_+2u<=PD107_BYTES);pd107_image[at_]=(uint8_t)v;pd107_image[at_+1u]=(uint8_t)(v>>8);}
static void p32(size_t at_,uint32_t v) {p16(at_,(uint16_t)v);p16(at_+2u,(uint16_t)(v>>16));}
static void p_table(size_t at_,const uint16_t *w,size_t bytes) {for(size_t i=0;i<bytes/2u;i++) p16(at_+2u*i,w[i]);}
/* The literal of the table's own MOV.L at `at_`, wherever it points. */
static void p_literal(size_t at_,uint32_t v) {
    const uint16_t op=u16(pd107_image+at_);CHECK((op&0xf000u)==0xd000u);
    p32((size_t)((((BASE+at_+4u)&~3u)+4u*(op&255u))-BASE),v);
}
static void p_long(size_t pc,unsigned reg,size_t slot,uint32_t value) {
    size_t origin=(pc+4u)&~3u;CHECK(slot>=origin && !((slot-origin)&3u) && (slot-origin)/4u<=255u);
    p16(pc,(uint16_t)(0xd000u|(reg<<8)|((slot-origin)/4u)));p32(slot,value);
}
static void p_short(size_t pc,unsigned reg,size_t slot,uint16_t value) {
    CHECK(slot>=pc+4u && !((slot-pc-4u)&1u) && (slot-pc-4u)/2u<=255u);
    p16(pc,(uint16_t)(0x9000u|(reg<<8)|((slot-pc-4u)/2u)));p16(slot,value);
}
/* Today's timer dispatcher and its setter (tests/test_vmu_native_timer_registration.c). */
static void p_timer(size_t s,size_t pool,unsigned timer,uint32_t callback) {
    static const uint16_t w[18]={0,0x6030,0,0x2300,0,0xe3df,0x6241,0x2239,0x2421,
        0,0x6141,0x2129,0x2411,0,0,0x6012,0x402b,0x6432};
    for(unsigned i=0;i<18u;i++) p16(s+2u*i,w[i]);
    p16(s+4u,timer?0xc9fbu:0xc9fdu);
    p_long(s,3u,pool,0xffd80004u);p_long(s+8u,4u,pool+4u,timer?0xffd80028u:0xffd8001cu);
    p_short(s+18u,2u,pool+16u,0xfeffu);
    p_long(s+26u,1u,pool+8u,callback);p_long(s+28u,3u,pool+12u,callback+4u);
    const size_t r=timer?s+0x52u:s-0xaeu;
    p_short(r+2u,0u,pool+18u,timer?0x248u:0x244u);
    p_long(r+4u,timer?3u:2u,pool+20u,BASE+(uint32_t)s);
    if(!timer) {
        p16(r,0x0122u);p16(r+8u,0x0126u);p16(r+12u,0x2352u);p16(r+14u,0x2262u);
        p_long(r+6u,3u,pool+24u,callback);p_long(r+10u,2u,pool+28u,callback+4u);
    } else {
        p16(r,0x0222u);p16(r+6u,0x0236u);p16(r+12u,0x2242u);p16(r+14u,0x2352u);
        p_long(r+8u,3u,pool+28u,callback+4u);p_long(r+10u,2u,pool+24u,callback);
    }
}
#define PD107_RX UINT32_C(0x8c200000)
static struct kui_vmu_native_discovery pd107_build(void) {
    memset(pd107_image,0,sizeof(pd107_image));
    struct kui_vmu_native_discovery d={.version=1u,.bytes=sizeof(d),.family=KUI_VMU_NATIVE_FAMILY_PD107_V1,
        .image_bytes=PD107_BYTES,.load_address=BASE,.initializer=BASE+PD107_ENTRY,
        .manager_cell=UINT32_C(0x8c701200),.manager_initial=UINT32_C(0x8c700000)};
    p_table(PD107_ENTRY,pd107_entry_words,sizeof(pd107_entry_words));
    p_literal(PD107_ENTRY+4u,d.manager_initial);p_literal(PD107_ENTRY+0x16u,d.manager_cell);
    p_literal(PD107_ENTRY+0x58u,0xa0000000u);p_literal(PD107_ENTRY+0x6eu,BASE+PD107_CONSTRUCTOR);
    p_table(PD107_CONSTRUCTOR,pd107_constructor_words,sizeof(pd107_constructor_words));
    p_literal(PD107_CONSTRUCTOR+8u,d.manager_cell);
    p_table(PD107_WRAPPER,pd107_wrapperA_words,sizeof(pd107_wrapperA_words));
    p_literal(PD107_WRAPPER+0x80u,d.initializer);
    p_table(PD107_API,pd107_api_words,sizeof(pd107_api_words));
    p_literal(PD107_API+0x88u,BASE+PD107_WRAPPER);
    /* The literals land in the tables' holes only. */
    CHECK(PD107_WORDS(pd107_image,PD107_BYTES,PD107_ENTRY,pd107_entry_words,pd107_entry_holes) &&
        PD107_WORDS(pd107_image,PD107_BYTES,PD107_CONSTRUCTOR,pd107_constructor_words,pd107_constructor_holes) &&
        PD107_WORDS(pd107_image,PD107_BYTES,PD107_WRAPPER,pd107_wrapperA_words,pd107_wrapperA_holes) &&
        PD107_WORDS(pd107_image,PD107_BYTES,PD107_API,pd107_api_words,pd107_api_holes));
    p_timer(0x1000u,0x1100u,0u,UINT32_C(0x8c090000));p_timer(0x1400u,0x1580u,1u,UINT32_C(0x8c090008));
    return d;
}
/* A root at `at_` (4-aligned): an earlier JSR, `delay` in its slot, the
 * API's address in R3, RX in R5, TX in R6, JSR @R3, mode zero. */
static void pd107_root(size_t at_,uint16_t delay) {
    p16(at_-10u,0x410bu);p16(at_-8u,delay);
    p_long(at_-6u,3u,at_+0x20u,BASE+PD107_API);p_long(at_-4u,5u,at_+0x24u,PD107_RX);
    p_long(at_-2u,6u,at_+0x28u,PD107_RX+0xc020u);
    p16(at_,0x430bu);p16(at_+2u,0xe400u);
}
static bool pd107_layout(bool asked,uint32_t *rule,struct kui_vmu_native_layout *l,
    const struct kui_vmu_native_discovery *d) {
    *rule=0xffu;memset(l,0,sizeof(*l));
    return pd107_from_bound(pd107_image,PD107_BYTES,d,l,asked,rule);
}
static void pd107_tests(void) {
    struct kui_vmu_native_layout l;uint32_t rule;
    /* The only root has D2's form: found when the rules are asked, with
     * rule D2; refused when they are not. */
    struct kui_vmu_native_discovery d=pd107_build();pd107_root(0x140u,0x2122u);
    CHECK(pd107_layout(true,&rule,&l,&d) && rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2);
    CHECK(l.initializer_call==BASE+0x140u && l.input_values[0]==PD107_RX && l.indices[0]==PD107_RX+0xc020u &&
        l.input_array==BASE+0x164u && l.index_array==BASE+0x168u && l.initializer_wrapper==BASE+PD107_WRAPPER &&
        l.timer1_callback==0x8c090000u && l.timer2_callback==0x8c090008u && !l.gun_flag);
    CHECK(!pd107_layout(false,&rule,&l,&d) && rule==0xffu);
    /* Any register store in the slot is D2's; a pre-decrement store is not. */
    d=pd107_build();pd107_root(0x140u,0x2f72u);CHECK(pd107_layout(true,&rule,&l,&d) && rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2);
    d=pd107_build();pd107_root(0x140u,0x2126u);CHECK(!pd107_layout(true,&rule,&l,&d));
    /* Today's first form alone: found either way, no rule. */
    d=pd107_build();pd107_root(0x1c0u,0x54f1u);
    CHECK(pd107_layout(false,&rule,&l,&d) && rule==0u && l.initializer_call==BASE+0x1c0u);
    CHECK(pd107_layout(true,&rule,&l,&d) && rule==0u && l.initializer_call==BASE+0x1c0u);
    /* A first-form root as well as a D2 root: the first form, and no rule. */
    d=pd107_build();pd107_root(0x140u,0x2122u);pd107_root(0x1c0u,0x54f1u);
    CHECK(pd107_layout(true,&rule,&l,&d) && rule==0u && l.initializer_call==BASE+0x1c0u);
    /* Two D2 roots: refused. */
    d=pd107_build();pd107_root(0x140u,0x2122u);pd107_root(0x1c0u,0x2132u);
    CHECK(!pd107_layout(true,&rule,&l,&d) && !pd107_layout(false,&rule,&l,&d));
    /* The tests after the root stay: TX not 0xc020 bytes after RX. */
    d=pd107_build();pd107_root(0x140u,0x2122u);p32(0x140u+0x28u,PD107_RX+0xc000u);
    CHECK(!pd107_layout(true,&rule,&l,&d));
    puts("Layout rules: D2 for the pd 1.07 layout only when asked and only where the first form finds no root; "
        "the first form first; two D2 roots refused");
}
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
/* The rules of single programs (docs/cdda-hidden-start-study.md): their
 * values are no other rule's, and the pin is the whole of it: size, load
 * address, driver family and every byte of the SHA-256. */
static const struct {uint32_t rule,value,bytes;uint8_t sha256[32];} early_rows[]={
    {KUI_VMU_NATIVE_LAYOUT_RULE_D17,13u,1194948u,{
        0x68,0x80,0x24,0x20,0xf6,0x88,0x81,0xab,0x61,0xc5,0x8e,0xe0,0xed,0x28,0x47,0xaa,
        0xb6,0x1c,0xd2,0x45,0x18,0xd2,0xdc,0x7a,0x34,0xcd,0xdd,0x31,0x4a,0xd6,0xe0,0x02}},
    {KUI_VMU_NATIVE_LAYOUT_RULE_D18,14u,1709892u,{
        0x87,0x6e,0x05,0x89,0x32,0x0d,0xa3,0xde,0x94,0xd6,0xf5,0xe0,0x22,0xe5,0x6a,0xba,
        0xb5,0x13,0x6a,0x5a,0xfb,0x9d,0xf8,0x8c,0x48,0xef,0xd5,0xc2,0x26,0xcf,0xfc,0x26}},
};
enum {EARLY_ROWS=sizeof(early_rows)/sizeof(early_rows[0])};
static void early_row_tests(void) {
    for(unsigned i=0;i<EARLY_ROWS;i++) {
        const uint32_t rule=early_rows[i].rule;
        CHECK(rule==early_rows[i].value && raw_alignment(rule)==4u);
        struct kui_vmu_native_discovery good={0},d;
        good.family=KUI_VMU_NATIVE_FAMILY_EARLY_V1;good.load_address=BASE;good.image_bytes=early_rows[i].bytes;
        memcpy(good.image_sha256,early_rows[i].sha256,32u);
        for(uint32_t other=0u;other<32u;other++) CHECK(early_row_image(&good,other)==(other==rule));
        d=good;d.image_bytes-=4u;CHECK(!early_row_image(&d,rule));
        d=good;d.image_bytes+=4u;CHECK(!early_row_image(&d,rule));
        d=good;d.load_address+=0x20000000u;CHECK(!early_row_image(&d,rule));
        for(uint32_t family=0u;family<8u;family++) {
            d=good;d.family=family;CHECK(early_row_image(&d,rule)==(family==KUI_VMU_NATIVE_FAMILY_EARLY_V1));
        }
        for(unsigned at=0;at<32u;at++) {d=good;d.image_sha256[at]^=1u;CHECK(!early_row_image(&d,rule));}
    }
    puts("Layout rules: each single program's rule asks for its own size, load address, driver family and SHA-256");
}
#endif
/* The owner's programs (KUI_MARIONETTE_STARTUP, then
 * KUI_SEVENTH_CROSS_STARTUP), read in place: found by
 * their own rule and only where the rule passes are asked for; one changed
 * byte or a changed size refuses. Without KUI_NATIVE_EARLY_ROWS they are
 * refused, as before it. */
static void early_program_tests(int count,char **paths) {
    static const struct {uint32_t rule,initializer,wrapper,call;} want[]={
        {13u,UINT32_C(0x8c0d2abc),UINT32_C(0x8c0b1f76),UINT32_C(0x8c015c9c)},
        {14u,UINT32_C(0x8c14bb20),UINT32_C(0x8c1247ac),UINT32_C(0x8c0100e2)},
    };
    CHECK(count<=(int)(sizeof(want)/sizeof(want[0])));
    for(int i=0;i<count;i++) {
        FILE *f=fopen(paths[i],"rb");CHECK(f && !fseek(f,0,SEEK_END));
        const long size=ftell(f);CHECK(size>0x20000);rewind(f);
        const size_t n=(size_t)size;uint8_t *image=malloc(n+4u);
        CHECK(image && fread(image,1u,n,f)==n);fclose(f);memset(image+n,0,4u);
        struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;uint32_t rule=99u;
        const uint32_t all=KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED;
        const bool found=kui_vmu_native_discover_layout_rules(image,n,BASE,&d,&l,NULL,all,&rule);
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
        CHECK(found && rule==want[i].rule && l.initializer==want[i].initializer &&
            l.initializer_wrapper==want[i].wrapper && l.initializer_call==want[i].call);
        CHECK(!kui_vmu_native_discover_layout_rules(image,n,BASE,&d,&l,NULL,0u,&rule) && !rule);
        image[n-1u]^=1u;CHECK(!kui_vmu_native_discover_layout_rules(image,n,BASE,&d,&l,NULL,all,&rule));image[n-1u]^=1u;
        CHECK(!kui_vmu_native_discover_layout_rules(image,n+4u,BASE,&d,&l,NULL,all,&rule));
        CHECK(!kui_vmu_native_discover_layout_rules(image,n-4u,BASE,&d,&l,NULL,all,&rule));
        printf("Layout rules: the program of rule value %u is found by it alone; a changed byte or size refuses\n",(unsigned)want[i].rule);
#else
        CHECK(!found);
        printf("Layout rules: the program of rule value %u is refused in this build\n",(unsigned)want[i].rule);
#endif
        free(image);
    }
}
int main(int argc,char **argv) {
    d2_tests();
    d1_tests();
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
    d19_tests();
#endif
    d3_tests();
    d4_tests();
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
    d9_tests();
#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
    d13_tests();
#endif
#if KUI_NATIVE_B2_LAYOUT
    d14_tests();
    d20_tests();
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
    d15_tests();
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
    d21_tests();
#endif
    b2_pin_tests();
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
    d16_tests();
#endif
#endif
#if KUI_NATIVE_PD107_DISCOVERY
    pd107_tests();
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
    early_row_tests();
#endif
    early_program_tests(argc-1,argv+1);
    printf("Layout rules: %u checks passed\n",checks);
    return 0;
}
