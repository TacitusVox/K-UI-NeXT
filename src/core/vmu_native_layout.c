/* SPDX-License-Identifier: GPL-3.0-only */
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
#include "kui/native_airforce.h"
#endif
#include "kui/vmu_native_layout.h"
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
#include "kui/native_pool_buffers.h"
#endif
#if KUI_NATIVE_MH2_LAYOUT && KUI_NATIVE_MH2_WRAPPER
#include "kui/vmu_native_heap.h"
#endif
#ifndef KUI_NATIVE_TWIN_START
#define KUI_NATIVE_TWIN_START 0
#endif
#if KUI_NATIVE_TWIN_START
#include "kui/vmu_native_heap.h"
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
#include "kui/native_vpoint.h"
#endif
#include "kui/native_lake13.h"
#include "kui/native_ggx6.h"
#include "kui/native_scan_index.h"
#include <string.h>
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
/* Only this image uses two literal inputs to form its raw buffers.
 * The record and both runtime samples retain the two source values. */
static bool uefa_image(const struct kui_vmu_native_discovery *d) {
    static const uint8_t sha[32]={
        0x66,0x8d,0x4f,0x62,0x07,0xd1,0x16,0xb3,0xb3,0xf9,0x28,0x92,0x04,0x05,0xb4,0xfd,
        0x14,0x83,0xdf,0xaf,0x60,0xa3,0xf4,0x73,0xe3,0xfa,0x40,0x53,0x31,0x42,0x33,0x01};
    return d->image_bytes==1670980u && d->load_address==0x8c010000u &&
        d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && !memcmp(d->image_sha256,sha,32u);
}
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
#if !(defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J)
#error "The register roots are bound beside UEFA Dream Soccer's (KUI_NATIVE_EXIT_J)"
#endif
/* Sega Worldwide Soccer 2000 and its Euro Edition (docs/stragglers-for-3.0-
 * study.md 5.2): their buffers hang on R14 too. R14 is loaded at `hold`; the
 * call's loads start at `root`; RX is R14+`add`, TX R14+`tx`. The record
 * keeps the two source values, and the two words `rx_at` and `tx_at`. */
struct register_root {uint32_t bytes,family,hold,root,rx,tx,add,rx_at,tx_at;uint8_t sha256[32];};
static const struct register_root *register_root_image(const struct kui_vmu_native_discovery *d) {
    static const struct register_root rows[]={
        /* Sega Worldwide Soccer 2000, Europe 51031-50 V1.200 */
        {1089680u,KUI_VMU_NATIVE_FAMILY_EARLY_V1,0x71d9au,0x71e7cu,0x8c11e1b8u,0xc020u,0u,0x8c081e04u,0x8c081fb0u,{
            0xf9,0xe2,0x88,0xae,0xc7,0x07,0xe7,0x3c,0xed,0x55,0x0d,0xce,0x89,0xa6,0x38,0x8b,
            0x45,0xf5,0x86,0xb4,0xfc,0xbe,0x26,0x84,0xff,0xf2,0xd2,0x86,0x4f,0xce,0x0e,0x20}},
        /* V1.300 */
        {1089744u,KUI_VMU_NATIVE_FAMILY_EARLY_V1,0x71d9au,0x71e7cu,0x8c11e1f8u,0xc020u,0u,0x8c081e04u,0x8c081fb0u,{
            0x83,0xd2,0x7b,0xd0,0xd0,0xaa,0x35,0x57,0xaf,0x70,0xeb,0xdd,0x5b,0x92,0x46,0x58,
            0x87,0xb5,0x5e,0xfb,0x50,0x4c,0x26,0x71,0xbf,0xf7,0xec,0xc6,0x12,0xb6,0x2c,0xfa}},
        /* Euro Edition, MK51083 50 V1.030 */
        {1386340u,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,0x7a3a6u,0x7a4c8u,0x8c166b40u,0xc040u,32u,0x8c08a408u,0x8c08a5fcu,{
            0x56,0x77,0xac,0xcc,0x75,0xe2,0xf8,0x99,0x71,0x4b,0xae,0x30,0xb1,0x4e,0x27,0x91,
            0x4c,0x74,0x6d,0x2e,0xb1,0x99,0xcb,0xd5,0x06,0x7f,0x72,0xd1,0xfc,0x93,0x6e,0x62}}};
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(d->image_bytes==rows[i].bytes && d->load_address==0x8c010000u && d->family==rows[i].family &&
           !memcmp(d->image_sha256,rows[i].sha256,32u)) return &rows[i];
    return NULL;
}
/* The JSR after the two loads, MOV R14,R5, the wrapper's load, ADD #32,R5
 * (where RX has an offset) and ADD R14,R6. */
static uint32_t register_root_call(const struct register_root *g) {return g->root+(g->add?10u:8u);}
#endif
#if KUI_NATIVE_LAYOUT_RULES
#if KUI_ON_CONSOLE && !KUI_GUI_DIGEST_REUSE
#error "The layout rules are for K-UI's record builder and host tests"
#endif
/* K-UI's builds and host tests carry the rule passes' flags; every other
 * build keeps the original signatures and code. */
#define LAYOUT_RULES_ARG(value) ,value
#else
#define LAYOUT_RULES_ARG(value)
#endif
/* Layout rule D13 (docs/cdda-looney-tunes-round-a-spec.md 2.2) is a pass of
 * the rules' D9 region: K-UI only, never a reader's recipe. */
#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT && \
    !(defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT && KUI_NATIVE_LAYOUT_RULES)
#error "KUI_NATIVE_HOOK_ENTRY_ROOT needs KUI_NATIVE_ENTRY_ROOT and KUI_NATIVE_LAYOUT_RULES"
#endif
/* Layout rule D16 (docs/cdda-4-wheel-thunder-study.md) as well. */
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS && \
    !(defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT && KUI_NATIVE_LAYOUT_RULES)
#error "KUI_NATIVE_POOL_BUFFERS needs KUI_NATIVE_ENTRY_ROOT and KUI_NATIVE_LAYOUT_RULES"
#endif
/* Layout rule D19 (docs/cdda-speed-devils-online-study.md, 9.3): K-UI only. */
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT && !KUI_NATIVE_LAYOUT_RULES
#error "KUI_NATIVE_SWAP_ROOT needs KUI_NATIVE_LAYOUT_RULES"
#endif
#ifndef KUI_NATIVE_EARLY_SDK_DISCOVERY
#define KUI_NATIVE_EARLY_SDK_DISCOVERY 0
#endif
#if KUI_NATIVE_EARLY_SDK_DISCOVERY && !KUI_NATIVE_EARLY_SDK
#error "Family 4's layout needs the family-4 record form (KUI_NATIVE_EARLY_SDK)"
#endif
#ifndef KUI_NATIVE_PD107_DISCOVERY
#define KUI_NATIVE_PD107_DISCOVERY 0
#endif
#if KUI_NATIVE_PD107_DISCOVERY && !KUI_NATIVE_PD107
#error "Family 5's layout needs the family-5 record form (KUI_NATIVE_PD107)"
#endif
#ifndef KUI_NATIVE_PD202_DISCOVERY
#define KUI_NATIVE_PD202_DISCOVERY 0
#endif
#if KUI_NATIVE_PD202_DISCOVERY && (!KUI_NATIVE_PD202 || !KUI_NATIVE_PD107_DISCOVERY)
#error "The pd 2.02 layout needs the family-6 record form and runs beside the pd 1.07 discovery"
#endif

#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
#if !(defined(KUI_NATIVE_LAYOUT_RULES) && KUI_NATIVE_LAYOUT_RULES)
#error "The early rows are layout rules (KUI_NATIVE_LAYOUT_RULES)"
#endif
/* The two programs of rules D17 and D18, by size, load address, driver
 * family and SHA-256. */
static bool early_row_image(const struct kui_vmu_native_discovery *d,uint32_t rule) {
    static const struct {uint32_t rule,bytes;uint8_t sha256[32];} rows[]={
        /* 714-T2201M-MARIONETTE-HANDLER */
        {KUI_VMU_NATIVE_LAYOUT_RULE_D17,1194948u,{
            0x68,0x80,0x24,0x20,0xf6,0x88,0x81,0xab,0x61,0xc5,0x8e,0xe0,0xed,0x28,0x47,0xaa,
            0xb6,0x1c,0xd2,0x45,0x18,0xd2,0xdc,0x7a,0x34,0xcd,0xdd,0x31,0x4a,0xd6,0xe0,0x02}},
        /* 1108-T41301N-SEVENTH-CROSS-EVOLUTION */
        {KUI_VMU_NATIVE_LAYOUT_RULE_D18,1709892u,{
            0x87,0x6e,0x05,0x89,0x32,0x0d,0xa3,0xde,0x94,0xd6,0xf5,0xe0,0x22,0xe5,0x6a,0xba,
            0xb5,0x13,0x6a,0x5a,0xfb,0x9d,0xf8,0x8c,0x48,0xef,0xd5,0xc2,0x26,0xcf,0xfc,0x26}}};
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++) if(rows[i].rule==rule)
        return d->family==KUI_VMU_NATIVE_FAMILY_EARLY_V1 && d->load_address==0x8c010000u &&
            d->image_bytes==rows[i].bytes && !memcmp(d->image_sha256,rows[i].sha256,32u);
    return false;
}
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA && KUI_NATIVE_LAYOUT_RULES
#define KUI_NATIVE_B2_LAYOUT 1 /* K-UI's builder; the reader's stage has the switch for its places alone */
#if !(defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT)
#error "Round B2's layout rules need KUI_NATIVE_HOOK_ENTRY_ROOT"
#endif
/* Round B2's programs with a layout rule of their own (docs/cdda-b2-build.md),
 * by size, load address, driver family and SHA-256. The pin permits the
 * attempt; the rule still proves the code. */
static bool b2_layout_image(const struct kui_vmu_native_discovery *d,uint32_t rule) {
    static const struct {uint32_t rule,family,bytes;uint8_t sha256[32];} rows[]={
        /* 989-T44303N-REELFISHINGWILD */
        {KUI_VMU_NATIVE_LAYOUT_RULE_D14,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,1819524u,{
            0x0c,0x42,0x4d,0x3c,0x10,0x9a,0xd1,0xda,0x6f,0xf3,0xc4,0xf8,0xd0,0x78,0xa6,0xce,
            0xa0,0x5e,0x97,0xb3,0x63,0x87,0x81,0xdd,0x2c,0x82,0xbe,0x70,0x33,0x53,0xa0,0x52}},
#if defined(KUI_NATIVE_FISHEYES) && KUI_NATIVE_FISHEYES
        /* 454-T9105M-FISHEYESWILD (docs/cdda-fisheyes-wild-build.md) */
        {KUI_VMU_NATIVE_LAYOUT_RULE_D14,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,1816900u,{
            0x5e,0x43,0x0c,0x6a,0x65,0x63,0x15,0x5a,0x9a,0xb7,0xeb,0x41,0x4d,0xf2,0x6e,0x4e,
            0x27,0x78,0x22,0x4a,0x3e,0xde,0x39,0x74,0x18,0xf8,0xa8,0xc7,0x97,0xd6,0x37,0xd2}},
#endif
        /* 1205-T-8116N-SOUTH-PARK-RALLY */
        {KUI_VMU_NATIVE_LAYOUT_RULE_D20,
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK
         KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1, /* docs/cdda-south-park-lock.md */
#else
         KUI_VMU_NATIVE_FAMILY_EARLY_V1,
#endif
         1182628u,{
            0xe0,0x65,0xc0,0xd3,0x70,0x54,0x05,0xc7,0x3a,0xf6,0x08,0xeb,0xa6,0x54,0xa5,0x8c,
            0x25,0xe5,0xa8,0x78,0x08,0x8c,0x0d,0xa4,0x44,0x2c,0x71,0xc5,0x2e,0xc6,0xcc,0x77}},
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
        /* 1204-T-8112D-50-SOUTH-PARK-RALLY, Europe */
        {KUI_VMU_NATIVE_LAYOUT_RULE_D20,KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1,1184772u,{
            0xe3,0xdb,0x6d,0x0a,0xa0,0xcb,0x10,0xc9,0x6d,0x0e,0xa6,0x2f,0x82,0xa9,0x12,0xd1,
            0xdd,0x61,0x84,0x7d,0xac,0x49,0x7f,0x3c,0x3f,0x2a,0xc3,0xad,0x74,0x31,0xce,0x4e}},
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
        /* 758 and 759-T-9701N-MORTAL-KOMBAT-GOLD (docs/cdda-mk-gold-study.md) */
        {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_EARLY_V1,6326337u,{
            0x05,0x18,0x52,0x48,0x20,0xd8,0xa2,0x4d,0x69,0x78,0xb4,0x94,0xcf,0x71,0xa3,0x19,
            0x63,0x5b,0xbe,0x6f,0x8a,0xd2,0xc8,0x94,0x1c,0xf8,0x5b,0xfa,0x41,0xd1,0xe3,0x7a}},
        {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_EARLY_V1,6290273u,{
            0xe2,0x42,0x1e,0xa4,0xc5,0x02,0xa5,0x93,0x80,0xe0,0xff,0x7b,0x93,0x35,0xaa,0x84,
            0x87,0x81,0x61,0x06,0x14,0x71,0xd8,0x50,0x5b,0x0c,0x81,0xed,0x36,0x2a,0x99,0x8c}},
#endif
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
        /* 757-T9701D-MORTAL-KOMBAT-GOLD, Europe */
        {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_EARLY_V1,6327873u,{
            0x7a,0x7d,0x07,0xf5,0x6d,0xd5,0xd7,0xa5,0x6e,0xc6,0x0a,0x8f,0x37,0x01,0x68,0xb3,
            0x3e,0xef,0xda,0x74,0xbf,0xfd,0xcc,0x17,0x3f,0x38,0xf2,0x7a,0x97,0xfb,0x34,0x4e}},
#endif
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
        /* T9709N and T9713D, NBA Hoopz, US and Europe (docs/stragglers-for-3.0-study.md 5.1) */
        {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,11634177u,{
            0x00,0xd5,0x48,0x03,0xd7,0x8b,0x18,0xe4,0xd5,0x1b,0x80,0xa0,0x0e,0x25,0xd8,0xcc,
            0x50,0x6d,0xeb,0x80,0x2f,0x2d,0x7b,0x7b,0xe5,0xfd,0xb5,0x88,0x9a,0x8b,0xea,0x3f}},
        {KUI_VMU_NATIVE_LAYOUT_RULE_D15,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1,11683073u,{
            0xd9,0xe0,0x62,0x0c,0x55,0x16,0x6d,0x75,0xe1,0x23,0xab,0x02,0x94,0x78,0x18,0xcc,
            0x2d,0xeb,0x9d,0x0b,0x1c,0x9e,0x95,0xf0,0x52,0x3a,0xfd,0xac,0x90,0x88,0xf7,0x83}},
#endif
    };
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(rows[i].rule==rule && d->family==rows[i].family && d->load_address==0x8c010000u &&
           d->image_bytes==rows[i].bytes && !memcmp(d->image_sha256,rows[i].sha256,32u)) return true;
    return false;
}
#else
#define KUI_NATIVE_B2_LAYOUT 0
#endif
struct witness {uint16_t at,word;};
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p) {return (uint32_t)u16(p)|(uint32_t)u16(p+2)<<16;}
static uint32_t phys(uint32_t a) {return a&0x1fffffffu;}
static bool ram(uint32_t a,uint32_t bytes,uint32_t alignment) {
    uint32_t area=a&0xe0000000u,p=phys(a);
    return (area==0u || area==0x80000000u || area==0xa0000000u) &&
        bytes && p>=0x0c010000u && p<0x0d000000u && bytes<=0x0d000000u-p && !(p&(alignment-1u));
}
static bool overlaps(uint32_t a,uint32_t an,uint32_t b,uint32_t bn) {
    a=phys(a);b=phys(b);return a<b+bn && b<a+an;
}
static bool at(uint32_t a,uint32_t base,size_t n,size_t bytes,size_t *i) {
    if(!ram(a,(uint32_t)bytes,2u) || phys(a)<phys(base) || phys(a)-phys(base)>n || bytes>n-(phys(a)-phys(base))) return false;
    *i=phys(a)-phys(base);return true;
}
static bool words(const uint8_t *p,size_t n,size_t start,const struct witness *w,size_t count) {
    for(size_t i=0;i<count;i++) if(start>n || w[i].at>n-start || n-start-w[i].at<2u || u16(p+start+w[i].at)!=w[i].word) return false;
    return true;
}
#define WORDS(p,n,s,w) words((p),(n),(s),(w),sizeof(w)/sizeof((w)[0]))
/* Decode literal addresses from actual SH PC-relative instructions, including
 * a load at the halfword rather than longword-aligned instruction position. */
static bool literal(const uint8_t *p,size_t n,uint32_t base,size_t instruction,unsigned reg,uint32_t *value) {
    if(instruction>n || n-instruction<2u) return false;
    uint16_t code=u16(p+instruction);
    if((code&0xff00u)!=(0xd000u|reg<<8)) return false;
    uint32_t address=((base+(uint32_t)instruction+4u)&~3u)+4u*(code&255u);size_t slot;
    if(!at(address,base,n,4u,&slot) || (address&3u)) return false;
    *value=u32(p+slot);return true;
}
static bool word_literal(const uint8_t *p,size_t n,uint32_t base,size_t instruction,unsigned reg,uint16_t value) {
    if(instruction>n || n-instruction<2u) return false;
    uint16_t code=u16(p+instruction);size_t slot;
    uint32_t address=base+(uint32_t)instruction+4u+2u*(code&255u);
    return (code&0xff00u)==(0x9000u|reg<<8) && at(address,base,n,2u,&slot) && u16(p+slot)==value;
}
static bool target(const uint8_t *p,size_t n,uint32_t base,size_t instruction,unsigned reg,uint32_t expected) {
    uint32_t got;return literal(p,n,base,instruction,reg,&got) && phys(got)==phys(expected);
}
static bool exact_literal(const uint8_t *p,size_t n,uint32_t base,size_t instruction,unsigned reg,uint32_t expected) {
    uint32_t got;return literal(p,n,base,instruction,reg,&got) && got==expected;
}
static bool bsr_target(const uint8_t *p,size_t n,uint32_t base,size_t instruction,uint32_t expected) {
    if(instruction>n || n-instruction<2u) return false;
    uint16_t code=u16(p+instruction);int32_t displacement=(int32_t)((code&4095u)^2048u)-2048;
    return (code&0xf000u)==0xb000u && phys(base+(uint32_t)instruction+4u+(uint32_t)(2*displacement))==phys(expected);
}
static bool bsr_code(const uint8_t *p,size_t n,uint32_t base,size_t instruction) {
    if(instruction>n || n-instruction<2u) return false;
    uint16_t code=u16(p+instruction);int32_t displacement=(int32_t)((code&4095u)^2048u)-2048;
    uint32_t destination=base+(uint32_t)instruction+4u+(uint32_t)(2*displacement);size_t offset;
    return (code&0xf000u)==0xb000u && at(destination,base,n,2u,&offset);
}
/* Decode every gap in the upper wrapper's argument-save prefix. These are
 * real instructions: leaving even an otherwise unrelated literal load
 * unconstrained would permit a replacement that corrupts R15 or R5/R6 before
 * their saved arguments are reloaded. Both wrappers use the same context. */
static bool upper_context(const uint8_t *p,size_t n,uint32_t base,size_t s,bool variable) {
    uint32_t mode,flag,base_cell,context,other,clear,again;size_t code;
    return literal(p,n,base,s+18u,3u,&mode) && literal(p,n,base,s+22u,2u,&flag) &&
        literal(p,n,base,s+26u,0u,&base_cell) && literal(p,n,base,s+28u,12u,&context) &&
        literal(p,n,base,s+(variable?44u:38u),3u,&other) &&
        literal(p,n,base,s+(variable?46u:44u),2u,&clear) &&
        literal(p,n,base,s+(variable?68u:66u),2u,&again) &&
        word_literal(p,n,base,s+(variable?36u:42u),6u,0x4e0u) &&
        ram(flag,12u,4u) && ram(base_cell,4u,4u) && ram(context,0x544u,4u) &&
        base_cell==flag-4u && context==flag+8u && other==flag+4u && mode==context+0x540u &&
        again==flag && !(clear&1u) && at(clear,base,n,2u,&code);
}
/* Variable-initializer contract: two input banks selected by immutable
 * indices, each 1 KiB; fc8 remains the aligned pointer-array address. */
static bool variable(const uint8_t *p,size_t n,uint32_t base,size_t s,const struct kui_vmu_native_discovery *d) {
    static const struct witness w[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},{12,0x4f22},{14,0x7ff4},
        {18,0xeb1f},{22,0x6c73},{28,0x1f42},{30,0x2f52},{32,0x2e32},{34,0x0266},{36,0x63e2},{38,0x62f2},
        {42,0x0326},{44,0x70fc},{46,0x63e2},{48,0x023e},{50,0x22b8},{52,0x8d09},{54,0xe9e0},
        {58,0x61e2},{60,0x031e},{62,0x7320},{64,0x0136},{66,0x63e2},{68,0x023e},{70,0x2299},{72,0x0326},
        {76,0x64e2},{78,0x034e},{80,0x23b8},{82,0x8906},{84,0x034e},{86,0x7320},{88,0x0436},
        {90,0x63e2},{92,0x023e},{94,0x2299},{96,0x0326},
        {100,0x63e2},{104,0x023e},{106,0x22ab},{108,0x0326},{110,0x7004},{112,0x63e2},{114,0x023e},{116,0x22ab},{118,0x0326},
        {122,0x430b},{124,0x0009},{126,0xed00},{128,0x64d3},{130,0xe560},
        {134,0x62e2},{136,0x332c},{138,0x334c},{140,0x23d2},{144,0x62e2},{146,0x332c},{148,0x334c},{150,0x7404},{152,0x3452},{154,0x7360},{156,0x8ff2},{158,0x23d2},
        {160,0x53f2},{162,0x4c15},{166,0x1f31},{168,0x8f21},{170,0x65d3},
        {172,0x64f2},{174,0x7404},{176,0x2f42},{178,0x74fc},{180,0x6442},{182,0x6343},{184,0x23b8},{186,0x8901},{188,0x7420},{190,0x2499},
        {192,0x51f1},{194,0x24ab},{198,0x7501},{200,0x7104},{202,0x35c3},{204,0x1f11},{206,0x71fc},{208,0x6112},{210,0x63e2},{212,0x6613},
        {214,0x4608},{216,0x323c},{218,0x326c},{220,0x2242},{222,0x347c},{226,0x63e2},{228,0x323c},{230,0x362c},{232,0x7660},{234,0x8fdf},{236,0x2642},
        {238,0x62e2},{240,0x64d3},{244,0xe518},{246,0x6323},{248,0x013e},{252,0x0216},{254,0x61c3},{256,0x63e2},{258,0x4118},{262,0x4108},
        {264,0x6233},{266,0x022e},{270,0x312c},{272,0x0316}
    };
    uint32_t alias;
    return WORDS(p,n,s,w) && target(p,n,base,s+16u,3u,d->manager_initial) && target(p,n,base,s+20u,14u,d->manager_cell) &&
        word_literal(p,n,base,s+24u,0u,0xfc4u) && word_literal(p,n,base,s+40u,0u,0xfc8u) &&
        word_literal(p,n,base,s+132u,3u,0xfe8u) && word_literal(p,n,base,s+142u,3u,0xfe8u) &&
        word_literal(p,n,base,s+164u,7u,0x400u) && word_literal(p,n,base,s+196u,2u,0xfe8u) &&
        word_literal(p,n,base,s+224u,2u,0xfe8u) && literal(p,n,base,s+102u,10u,&alias) && alias==0xa0000000u;
}
/* Bind a timer dispatcher to the SDK setter which actually installs that
 * as-loaded entry in VBR. Executable files may contain an unrelocated IP.BIN
 * copy with matching dispatcher bytes but a different link address. Such a
 * copy cannot authorize this runtime's callback cells. A second complete
 * self-registered dispatcher remains ambiguous and is still refused. */
static bool timer_registration(const uint8_t *p,size_t n,uint32_t base,size_t handler,
    unsigned timer,uint32_t callback,uint32_t argument) {
    static const struct witness one[]={{0,0x0122},{8,0x0126},{12,0x2352},{14,0x2262}};
    static const struct witness two[]={{0,0x0222},{6,0x0236},{12,0x2242},{14,0x2352}};
    size_t s;uint32_t entry;
    if(timer>1u || handler>n || n-handler<36u) return false;
    if(!timer) {if(handler<0xaeu) return false;s=handler-0xaeu;}
    else {if(n-handler<0x62u) return false;s=handler+0x52u;}
    if(s>n || n-s<16u || !word_literal(p,n,base,s+2u,0u,timer?0x248u:0x244u) ||
       !literal(p,n,base,s+4u,timer?3u:2u,&entry) || !ram(entry,2u,2u) ||
       phys(entry)!=phys(base+(uint32_t)handler)) return false;
    if(!timer) return WORDS(p,n,s,one) &&
        exact_literal(p,n,base,s+6u,3u,callback) && exact_literal(p,n,base,s+10u,2u,argument);
    return WORDS(p,n,s,two) &&
        exact_literal(p,n,base,s+8u,3u,argument) && exact_literal(p,n,base,s+10u,2u,callback);
}
static bool timers(const uint8_t *p,size_t n,uint32_t base,uint32_t *one,uint32_t *two) {
    static const struct witness w[]={{2,0x6030},{6,0x2300},{10,0xe3df},{12,0x6241},{14,0x2239},{16,0x2421},
        {20,0x6141},{22,0x2129},{24,0x2411},{30,0x6012},{32,0x402b},{34,0x6432}};
    unsigned counts[2]={0,0};uint32_t chosen[2]={0,0};
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=36u,2u,KUI_SCAN_D3XX,p,n,(u16(p+s)&0xff00u)==0xd300u) {
        /* Most halfwords are not a dispatch prologue. Avoid entering the
         * bounded witness decoder on every instruction/data halfword while
         * retaining the complete witness and uniqueness checks below. */
        if((u16(p+s)&0xff00u)!=0xd300u || u16(p+s+2u)!=0x6030u) continue;
        if(!WORDS(p,n,s,w)) continue;
        uint32_t tstr,tcr,callback,arg;
        if(!literal(p,n,base,s,3u,&tstr) || tstr!=0xffd80004u || !literal(p,n,base,s+8u,4u,&tcr) ||
           !word_literal(p,n,base,s+18u,2u,0xfeffu) || !literal(p,n,base,s+26u,1u,&callback) ||
           !literal(p,n,base,s+28u,3u,&arg) || !ram(callback,8u,4u) || arg!=callback+4u) continue;
        unsigned i;
        if(u16(p+s+4u)==0xc9fdu && tcr==0xffd8001cu) i=0u;
        else if(u16(p+s+4u)==0xc9fbu && tcr==0xffd80028u) i=1u;
        else continue;
        if(!timer_registration(p,n,base,s,i,callback,arg)) continue;
        chosen[i]=callback;++counts[i];
    }
    if(counts[0]!=1u || counts[1]!=1u || overlaps(chosen[0],8u,chosen[1],8u)) return false;
    *one=chosen[0];*two=chosen[1];return true;
}
static bool gun(const uint8_t *p,size_t n,uint32_t base,const struct kui_vmu_native_discovery *d,uint32_t *out) {
    static const struct witness w[]={{0,0x2fe6},{2,0x2fd6},{4,0x0002},{6,0x2fc6},{10,0x2fb6},{12,0x4f22},
        {16,0xcbf0},{18,0x400e},{26,0x8b19},
        {30,0x6232},{32,0x7201},{34,0x2322},{38,0x0009},{42,0x0009},
        {80,0xe300},{82,0x2432},{86,0x6242},{88,0x7201},{90,0x2422}};
    /* The wrapper calls the Maple server entry, whose distance from the
     * completion call is the driver family's. */
    const uint32_t span=kui_vmu_native_server_span(d->family);
    unsigned count=0;uint32_t chosen=0;
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=92u,2u,KUI_SCAN_2FE6,p,n,u16(p+s)==0x2fe6u) {
        if(u16(p+s)!=0x2fe6u || u16(p+s+2u)!=0x2fd6u || u16(p+s+4u)!=0x0002u) continue;
        if(!WORDS(p,n,s,w)) continue;
        /* Both reviewed IRQ wrappers mask SR and test the same flag. The
         * second compiler shape exchanges R2/R3 and relocates its following
         * direct helper across a small group of extra public thunks. */
        bool old=u16(p+s+14u)==0x2039u && u16(p+s+22u)==0x6242u &&
            u16(p+s+24u)==0x2228u && u16(p+s+40u)==0xb01eu;
        bool alternate=u16(p+s+14u)==0x2029u && u16(p+s+22u)==0x6342u &&
            u16(p+s+24u)==0x2338u && u16(p+s+40u)==0xb03au;
        if((!old && !alternate) || !word_literal(p,n,base,s+8u,old?3u:2u,0xff0fu) ||
           d->completion_call<span || !bsr_target(p,n,base,s+36u,d->completion_call-span)) continue;
        uint32_t flag,cleared;
        if(!literal(p,n,base,s+20u,4u,&flag) || !literal(p,n,base,s+84u,4u,&cleared) || !ram(flag,4u,4u) || flag==cleared) continue;
        chosen=flag;++count;
    }
    if(count!=1u) return false;
    *out=chosen;return true;
}

/* The leaf is reached exactly once: one aligned image word holds its
 * address, one PC-relative load reads it without replacing SP, and the
 * very next instruction calls through that register with a no-op delay
 * slot. A coordinated MOV.L/JSR through R15 would destroy the caller's
 * stack before either reviewed wrapper saves its context. */
static bool called_once(const uint8_t *p,size_t n,uint32_t base,uint32_t function) {
    unsigned words=0,loads=0;bool called=false;
    KUI_SCAN_FOR(size_t,i,0,i<n && n-i>=4u,4u,(phys(function)>=0x0c000000u && phys(function)<0x0d000000u?KUI_SCAN_WORD:0u),p,n,phys(u32(p+i))==phys(function)) if(phys(u32(p+i))==phys(function)) ++words;
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=6u,2u,KUI_SCAN_MOVL,p,n,(u16(p+s)&0xf000u)==0xd000u) {
        uint16_t code=u16(p+s);unsigned reg=(code>>8)&15u;uint32_t value;
        if((code&0xf000u)!=0xd000u || !literal(p,n,base,s,reg,&value) || phys(value)!=phys(function)) continue;
        ++loads;called=reg!=15u && u16(p+s+2u)==(0x400bu|reg<<8) && u16(p+s+4u)==0x0009u;
    }
    return words==1u && loads==1u && called;
}
/* Second reviewed variable root: a leaf the system initializer calls once,
 * with every interrupt masked. It pushes the immediate count, loads the TX
 * storage (R7), raw RX pointer array (R6) and index array (R5), and calls
 * the upper wrapper through R0 with mode zero in the delay slot; the upper
 * wrapper receives exactly the registers the inline root supplies. */
static bool variable_leaf_root(const uint8_t *p,size_t n,uint32_t base,size_t s,uint32_t upper,
    uint32_t *input,uint32_t *index,uint32_t *tx,uint32_t *count) {
    static const struct witness w[]={{0,0x4f22},{4,0x2f06},{14,0x400b},{16,0xe400},
        {18,0x7f04},{20,0x4f26},{22,0x000b},{24,0x0009}};
    uint32_t a,b,c;
    if(s>n || n-s<26u || u16(p+s)!=0x4f22u || !WORDS(p,n,s,w) || (u16(p+s+2u)&0xff00u)!=0xe000u ||
       !literal(p,n,base,s+6u,7u,&c) || !literal(p,n,base,s+8u,6u,&a) || !literal(p,n,base,s+10u,5u,&b) ||
       !target(p,n,base,s+12u,0u,upper) || !called_once(p,n,base,base+(uint32_t)s)) return false;
    *input=a;*index=b;*tx=c;*count=(uint32_t)(int32_t)(int8_t)(u16(p+s+2u)&255u);return true;
}
#if KUI_NATIVE_LAYOUT_RULES
/* Layout rule D1's root (docs/cdda-groups-c-d-study.md, Round D-1): the
 * zero fallback's three literal pointers and pushed immediate count with the
 * standard registers. At s-16 an earlier JSR whose delay slot is a no-op;
 * R6, the count in R3, R5, the upper wrapper in R2 and R7 loaded from
 * literals; the count pushed; JSR @R2 with mode zero in its delay slot. */
static bool variable_after_call_root(const uint8_t *p,size_t n,uint32_t base,size_t s,uint32_t upper,
    uint32_t *input,uint32_t *index,uint32_t *tx,uint32_t *count) {
    uint32_t a,b,c;
    if(s<16u || s>n || n-s<4u || u16(p+s)!=0x420bu || u16(p+s+2u)!=0xe400u || u16(p+s-2u)!=0x2f36u ||
       (u16(p+s-10u)&0xff00u)!=0xe300u || (u16(p+s-16u)&0xf0ffu)!=0x400bu ||
       u16(p+s-14u)!=0x0009u || !target(p,n,base,s-6u,2u,upper) ||
       !literal(p,n,base,s-12u,6u,&a) || !literal(p,n,base,s-8u,5u,&b) ||
       !literal(p,n,base,s-4u,7u,&c)) return false;
    *input=a;*index=b;*tx=c;*count=u16(p+s-10u)&255u;return true;
}
#endif
/* Called only after an exact image-bound driver resolution, either produced
 * immediately by the combined API or replayed by the strict cached API.
 * `leaf` also admits the leaf root; see layout_from_bound. */
static bool variable_from_bound(const void *image,size_t n,
    const struct kui_vmu_native_discovery *d,struct kui_vmu_native_layout *out,bool leaf,bool zero
#if KUI_NATIVE_MH2_LAYOUT || (defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS)
    LAYOUT_RULES_ARG(unsigned after_call)) {
#else
    LAYOUT_RULES_ARG(bool after_call)) {
#endif
    uint32_t base=d->load_address;
    const uint8_t *p=image;size_t init;
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
    /* D17's program is pinned whole: its array initializer and wrapper are
     * pd 1.46's compile, for which there is no table, so they are named by
     * address. Everything after them is proved as for any program. */
    const bool row=after_call==KUI_VMU_NATIVE_LAYOUT_RULE_D17;
#else
    const bool row=false;
#endif
    if(!at(d->initializer+0x11cu,base,n,0x148u,&init) || (!row && !variable(p,n,base,init,d))) return false;
    struct kui_vmu_native_layout r={0};r.version=1u;r.bytes=sizeof(r);r.initializer=base+(uint32_t)init;r.rx_layout=KUI_VMU_NATIVE_RX_EXPLICIT48;
    /* The unique wrapper saves four actual argument registers, masks IRQs,
     * then reloads every argument immediately before its initializer call. */
    static const struct witness wrap[]={{0,0x4f22},{2,0x7fec},{4,0x0002},{8,0x1f43},{10,0x4009},{12,0x1f52},{14,0x4009},
        {16,0x1f61},{18,0xc90f},{20,0x2f72},{22,0x1f04},{24,0x0002},{26,0x2039},{28,0xcbf0},{30,0x400e},
        {36,0x6242},{38,0x223b},{42,0x2422},{44,0x55f2},{48,0x67f2},{50,0x56f1},{52,0x430b},{54,0x54f3}};
    unsigned found=0;size_t wrapper=0;
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=56u,2u,KUI_SCAN_4F22,p,n,u16(p+s)==0x4f22u) if(u16(p+s)==0x4f22u &&
       u16(p+s+2u)==0x7fecu && u16(p+s+4u)==0x0002u && WORDS(p,n,s,wrap) &&
       word_literal(p,n,base,s+6u,3u,0xff0fu) && target(p,n,base,s+32u,4u,d->lock_cell) &&
       exact_literal(p,n,base,s+34u,3u,0xa0000000u) && bsr_code(p,n,base,s+40u) &&
       target(p,n,base,s+46u,3u,r.initializer)) {wrapper=s;++found;}
    if(row) {
        if(found || r.initializer!=0x8c0d2abcu || !at(0x8c0b1f76u,base,n,46u,&wrapper)) return false;
        found=1u;
    }
    if(found!=1u) return false;
    r.initializer_wrapper=base+(uint32_t)wrapper;
    /* Reviewed upper wrapper transports caller R5/R6/R7 and stack argument
     * without synthesizing a receive address or cardinality. */
    static const struct witness upper[]={{0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},{12,0x2f86},{14,0x4f22},{16,0x7ff4},
        {20,0xee00},{24,0xe101},{30,0x1f52},{32,0x65e3},{34,0x2f62},{38,0x1f71},{40,0x2342},{42,0x22e2},
        {48,0x2012},{50,0x23e2},{52,0x420b},{54,0x64c3},{56,0x53f1},{58,0x2338},{60,0x890b},
        {62,0x63f2},{64,0x2338},{66,0x8908},{70,0xe301},{72,0x2232},{74,0x65f2},{78,0x57fb},{80,0x56f1},{82,0x430b},{84,0x54f2}};
    found=0;size_t upper_site=0;
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=86u,2u,KUI_SCAN_2FE6,p,n,u16(p+s)==0x2fe6u) if(u16(p+s)==0x2fe6u &&
       u16(p+s+2u)==0x2fd6u && u16(p+s+4u)==0x2fc6u && WORDS(p,n,s,upper) && upper_context(p,n,base,s,true) &&
       target(p,n,base,s+76u,3u,r.initializer_wrapper)) {upper_site=s;++found;}
    if(found!=1u) return false;
    /* Root's reviewed leaf call supplies three immutable pointers and an
     * immediate count on the stack. Its unrelated first argument is forwarded
     * to the upper wrapper's mode cell, never to the SDK initializer. */
    found=0;uint32_t tx=0,input=0,index=0,count=0;
    KUI_SCAN_FOR(size_t,s,12u,s<n && n-s>=4u,2u,KUI_SCAN_420B,p,n,u16(p+s)==0x420bu) {
        if(u16(p+s)!=0x420bu || u16(p+s+2u)!=0x64a3u || u16(p+s-2u)!=0x2f36u ||
           (u16(p+s-10u)&0xff00u)!=0xe300u || !target(p,n,base,s-6u,2u,base+(uint32_t)upper_site)) continue;
        uint32_t a,b,c;if(!literal(p,n,base,s-12u,6u,&a) || !literal(p,n,base,s-8u,5u,&b) ||
           !literal(p,n,base,s-4u,7u,&c)) continue;
        /* Short startup-family witness. The value forwarded R13 -> R10 ->
         * R4 is deliberately not interpreted as a constant by this adapter. */
        if(s<28u || u16(p+s-20u)!=0x6ad3u || u16(p+s-18u)!=0x2029u ||
           u16(p+s-16u)!=0xcbe0u || u16(p+s-14u)!=0x400eu) continue;
        /* Upper wrapper reloads R5 from its saved caller R6 and R6 from
         * saved caller R7. The SDK stores R5 to fc8 (raw RX pointer array)
         * and R6 to fc4 (TX storage). Keep that transport explicit. */
        input=a;index=b;tx=c;count=u16(p+s-10u)&255u;r.initializer_call=base+(uint32_t)s;++found;
    }
    KUI_SCAN_FOR(size_t,s,0,leaf && !found && s<n && n-s>=26u,2u,KUI_SCAN_4F22,p,n,u16(p+s)==0x4f22u) {
        uint32_t a,b,c,k;
        if(!variable_leaf_root(p,n,base,s,base+(uint32_t)upper_site,&a,&b,&c,&k)) continue;
        input=a;index=b;tx=c;count=k;r.initializer_call=base+(uint32_t)s+14u;++found;
    }
    /* `zero` is the final fallback (see layout_from_bound): the same
     * three literal pointers and pushed immediate count, with R2/R3 swapped,
     * mode zero in the delay slot, straight after a JSR whose delay slot is a
     * NOP. No value is forwarded from the caller. */
    if(zero && !found) KUI_SCAN_FOR(size_t,s,16u,s<n && n-s>=4u,2u,KUI_SCAN_430B,p,n,u16(p+s)==0x430bu) {
        uint32_t a,b,c;
        if(u16(p+s)!=0x430bu || u16(p+s+2u)!=0xe400u || u16(p+s-2u)!=0x2f26u ||
           (u16(p+s-10u)&0xff00u)!=0xe200u || (u16(p+s-16u)&0xf0ffu)!=0x400bu ||
           u16(p+s-14u)!=0x0009u || !target(p,n,base,s-6u,3u,base+(uint32_t)upper_site) ||
           !literal(p,n,base,s-12u,6u,&a) || !literal(p,n,base,s-8u,5u,&b) ||
           !literal(p,n,base,s-4u,7u,&c)) continue;
        input=a;index=b;tx=c;count=u16(p+s-10u)&255u;r.initializer_call=base+(uint32_t)s;++found;
    }
#if KUI_NATIVE_LAYOUT_RULES
    /* Layout rule D1 (docs/cdda-groups-c-d-study.md, Round D-1), a final
     * search after the zero fallback, asked for only by its own pass: the
     * same three literal pointers and pushed immediate count with the
     * standard registers (call through R2, count in R3), mode zero in the
     * delay slot, straight after a call whose delay slot is a no-op. No
     * value is forwarded from the caller. */
    KUI_SCAN_FOR(size_t,s,16u,(after_call==1u || row) && !found && s<n && n-s>=4u,2u,KUI_SCAN_420B,p,n,u16(p+s)==0x420bu) {
        uint32_t a,b,c,k;
        if(!variable_after_call_root(p,n,base,s,base+(uint32_t)upper_site,&a,&b,&c,&k)) continue;
        input=a;index=b;tx=c;count=k;r.initializer_call=base+(uint32_t)s;
        /* One root only. */
        for(size_t t=s+2u;t<n && n-t>=4u;t+=2u)
            if(variable_after_call_root(p,n,base,t,base+(uint32_t)upper_site,&a,&b,&c,&k)) return false;
        ++found;
    }
#if KUI_NATIVE_MH2_LAYOUT
    /* D11 pushes the count before R0 is reused for the upper wrapper.
     * Both direct calls have defined delay slots. Retire one argument. */
    if(after_call==KUI_VMU_NATIVE_LAYOUT_RULE_D11) {
        static const struct witness root[]={{2,0x400b},{4,0x0009},{6,0xe00c},{8,0x2f06},
            {18,0x400b},{20,0xe400},{22,0x7f04}};
        KUI_SCAN_FOR(size_t,s,18u,s<n && n-s>=6u,2u,KUI_SCAN_JSR,p,n,u16(p+s)==0x400bu) {
            uint32_t a,b,c;
            if(u16(p+s)!=0x400bu || !WORDS(p,n,s-18u,root) ||
               !target(p,n,base,s-18u,0u,0x8c15c13eu) ||
               !target(p,n,base,s-2u,0u,base+(uint32_t)upper_site) ||
               !literal(p,n,base,s-8u,7u,&c) || !literal(p,n,base,s-6u,6u,&a) ||
               !literal(p,n,base,s-4u,5u,&b)) continue;
            if(++found!=1u) return false;
            input=a;index=b;tx=c;count=12u;r.initializer_call=base+(uint32_t)s;
        }
    }
#endif
#endif
    /* The variable initializer computes the bank distance as count * 1024. */
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13 && KUI_NATIVE_LAYOUT_RULES
    if(count==13u && (!after_call || !kui_native_lake13_image(d) ||
       r.initializer_call!=0x8c010808u || input!=0x8c067a14u ||
       index!=0x8c064a20u || tx!=0x8c14f1e4u)) return false;
#endif
#if defined(KUI_NATIVE_GGX6) && KUI_NATIVE_GGX6 && KUI_NATIVE_LAYOUT_RULES
    /* Guilty Gear X's six, by rule D1's root. */
    if(count==6u && (!after_call || !kui_native_ggx6_image(d) ||
       r.initializer_call!=0x8c0101f0u || input!=KUI_GGX6_FACT(d,0x8c0b1778u,0x8c09caf0u) ||
       index!=KUI_GGX6_FACT(d,0x8c09cfdcu,0x8c08c38cu) || tx!=KUI_GGX6_FACT(d,0x8c114670u,0x8c102390u))) return false;
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
    if(found!=1u || (count!=12u && count!=13u && count!=6u) || !ram(tx,2u*KUI_NATIVE_TX_STRIDE(count)+32u,4u) ||
#else
    if(found!=1u || (count!=12u && count!=6u) || !ram(tx,2u*KUI_NATIVE_TX_STRIDE(count)+32u,4u) ||
#endif
#elif defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13 && KUI_NATIVE_LAYOUT_RULES
    if(found!=1u || (count!=12u && count!=13u) || !ram(tx,2u*KUI_NATIVE_TX_STRIDE(count)+32u,4u) ||
#else
    if(found!=1u || count!=12u || !ram(tx,0x6020u,4u) ||
#endif
       !ram(input,count*4u,4u) || !ram(index,count*4u,4u)) return false;
    size_t indices,inputs;
    if(!at(index,base,n,count*4u,&indices) || !at(input,base,n,count*4u,&inputs)) return false;
    r.tx_base=((tx+31u)&~31u)|0xa0000000u;r.rx_base=((input+31u)&~31u)|0xa0000000u;
    r.inputs=count;r.input_array=input;r.index_array=index;
    for(unsigned i=0;i<count;i++) {
        uint32_t entry=u32(p+indices+4u*i);if(entry>=24u) return false;
        for(unsigned j=0;j<i;j++) if(entry==r.indices[j]) return false;
        r.indices[i]=entry;
        uint32_t raw=u32(p+inputs+4u*i);
        if(!ram(raw,0x820u,4u)) return false;
        uint32_t buffer=((raw+31u)&~31u)|0xa0000000u;
        r.input_values[i]=raw;r.rx_slots[entry]=buffer;r.rx_slots[entry+24u]=buffer+0x400u;
    }
    if(!gun(p,n,base,d,&r.gun_flag) || !timers(p,n,base,&r.timer1_callback,&r.timer2_callback)) return false;
    *out=r;return true;
}

/* Original SDK initializer: caller R4/R6 become aligned P2 TX/RX bases;
 * its constructor assigns every one of the 48 contiguous 1 KiB RX slots.
 * The optional pointer-array initializer may coexist without being called. */
/* pd 1.46 receive-slot constructor. Its loop is four bytes longer: it reloads
 * the manager each half and reaches the upper 24 slots through a second
 * literal, manager+0x1048 (0xfe8+96), instead of adding 96. Slot k is still
 * the RX base plus k KiB for all 48 slots. The rest is the pd 1.50 code four
 * bytes later, with the same registers live afterwards. */
static bool early_constructor(const uint8_t *p,size_t n,uint32_t base,uint32_t constructor,
    const struct kui_vmu_native_discovery *d) {
    static const struct witness construct[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},{12,0x2f86},{14,0x4f22},{16,0x7ff8},
        {20,0xed00},{24,0x64d3},{26,0x63e2},{28,0xec60},{32,0x67d3},{34,0x03d6},{36,0x7004},
        {38,0x63e2},{42,0x03d6},
        {46,0x60e2},{48,0x6203},{50,0x330c},{54,0x334c},{56,0x012e},{58,0x317c},{60,0x2312},
        {64,0x60e2},{66,0x6203},{68,0x330c},{72,0x334c},{74,0x7404},{76,0x012e},{78,0x34c2},{80,0x316c},{82,0x2312},
        {84,0x365c},{86,0x8fe9},{88,0x375c},{90,0x62e2},{92,0xe608},{96,0xe500},{98,0x6323},
        {100,0x013e},{104,0x0216},{106,0x63e2},{110,0x6233},{114,0x022e},{118,0x321c},{120,0x0326},
        {122,0x70fc},{124,0x63e2},{126,0x6233},{128,0x022e},{132,0x0326}
    };
    size_t c;
    return at(constructor,base,n,134u,&c) && WORDS(p,n,c,construct) &&
        target(p,n,base,c+18u,14u,d->manager_cell) &&
        word_literal(p,n,base,c+22u,0u,0x10b4u) && word_literal(p,n,base,c+30u,6u,0x6000u) &&
        word_literal(p,n,base,c+40u,5u,0x400u) && word_literal(p,n,base,c+44u,3u,0xfe8u) &&
        word_literal(p,n,base,c+52u,0u,0xfc8u) && word_literal(p,n,base,c+62u,3u,0x1048u) &&
        word_literal(p,n,base,c+70u,0u,0xfc8u) && word_literal(p,n,base,c+94u,0u,0xfc4u) &&
        word_literal(p,n,base,c+102u,0u,0x10a8u) && word_literal(p,n,base,c+108u,0u,0xfc4u) &&
        word_literal(p,n,base,c+112u,1u,0x3000u) && word_literal(p,n,base,c+116u,0u,0x10acu) &&
        word_literal(p,n,base,c+130u,0u,0xfccu);
}
static bool uniform_initializer(const uint8_t *p,size_t n,uint32_t base,
    const struct kui_vmu_native_discovery *d) {
    static const struct witness init[]={
        {0,0x2fe6},{8,0x6233},{10,0x2fd6},{12,0x2fc6},{14,0x2fb6},{16,0x2fa6},{18,0x4f22},
        {20,0x2e32},{22,0x0246},{24,0x7004},{26,0x63e2},{28,0x0366},{30,0x70fc},
        {32,0x63e2},{34,0xe61f},{36,0x023e},{38,0x2268},{40,0x8d09},{42,0xe5e0},
        {46,0x61e2},{48,0x031e},{50,0x7320},{52,0x0136},{54,0x63e2},{56,0x023e},{58,0x2259},{60,0x0326},
        {64,0x64e2},{66,0x034e},{68,0x2638},{70,0x8906},{72,0x034e},{74,0x7320},{76,0x0436},
        {78,0x63e2},{80,0x023e},{82,0x2259},{84,0x0326},
        {88,0x63e2},{92,0x023e},{94,0x224b},{96,0x0326},{98,0x7004},{100,0x63e2},{102,0x023e},{104,0x224b},{106,0x0326},
        {110,0x430b},{112,0x0009}
    };
    static const struct witness construct[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},{12,0x2f86},{14,0x4f22},{16,0x7ff8},
        {20,0xed00},{24,0x64d3},{26,0x63e2},{28,0xec60},{32,0x67d3},{34,0x03d6},{36,0x7004},
        {38,0x63e2},{42,0x03d6},{46,0x63e2},{50,0x013e},{52,0x323c},{54,0x317c},{56,0x324c},{58,0x2212},
        {62,0x63e2},{64,0x013e},{66,0x323c},{68,0x324c},{70,0x7404},{72,0x316c},{74,0x34c2},{76,0x7260},{78,0x2212},
        {80,0x365c},{82,0x8feb},{84,0x375c},{86,0x62e2},{88,0xe608},{92,0xe500},{94,0x6323},
        {96,0x013e},{100,0x0216},{102,0x63e2},{106,0x6233},{110,0x022e},{114,0x321c},{116,0x0326},
        {118,0x70fc},{120,0x63e2},{122,0x6233},{124,0x022e},{128,0x0326}
    };
    size_t s,c;uint32_t alias,constructor;
    if(!at(d->initializer,base,n,114u,&s) || !WORDS(p,n,s,init) ||
       !target(p,n,base,s+2u,14u,d->manager_cell) || !target(p,n,base,s+4u,3u,d->manager_initial) ||
       !word_literal(p,n,base,s+6u,0u,0xfc4u) || !word_literal(p,n,base,s+44u,0u,0xfc4u) ||
       !word_literal(p,n,base,s+62u,0u,0xfc8u) || !word_literal(p,n,base,s+86u,0u,0xfc4u) ||
       !literal(p,n,base,s+90u,4u,&alias) || alias!=0xa0000000u ||
       !literal(p,n,base,s+108u,3u,&constructor)) return false;
    if(kui_vmu_native_early_server(d->family)) return early_constructor(p,n,base,constructor,d);
    if(!at(constructor,base,n,130u,&c) || !WORDS(p,n,c,construct)) return false;
    return target(p,n,base,c+18u,14u,d->manager_cell) &&
        word_literal(p,n,base,c+22u,0u,0x10b4u) && word_literal(p,n,base,c+30u,6u,0x6000u) &&
        word_literal(p,n,base,c+40u,5u,0x400u) && word_literal(p,n,base,c+44u,0u,0xfc8u) &&
        word_literal(p,n,base,c+48u,2u,0xfe8u) && word_literal(p,n,base,c+60u,2u,0xfe8u) &&
        word_literal(p,n,base,c+90u,0u,0xfc4u) && word_literal(p,n,base,c+98u,0u,0x10a8u) &&
        word_literal(p,n,base,c+104u,0u,0xfc4u) && word_literal(p,n,base,c+108u,1u,0x3000u) &&
        word_literal(p,n,base,c+112u,0u,0x10acu) && word_literal(p,n,base,c+126u,0u,0xfccu);
}
static bool uniform_root_registers(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx,
    unsigned targets,bool after_r5 LAYOUT_RULES_ARG(bool after_store)) {
    if(call<8u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;
    unsigned target_reg=(u16(p+call)>>8)&15u;
    /* RX/TX/mode remain R5/R6/R4. The caller selects reviewed target
     * allocations; no inherited register or value inferred after the call
     * may authorize its sampled target. In particular R15 is never a target. */
    if(!(targets&(1u<<target_reg))) return false;
    /* Two complete caller continuations supply the sampled target and both
     * buffer arguments in three literal loads, then mode zero in the JSR
     * delay. The first follows an actual prior JSR/R4-stack-reload pair;
     * the second follows the complete R14..R8/PR entry prologue. Their stack
     * value cannot supply a buffer or mode. An unknown preceding branch is
     * deliberately not skipped: it is outside both reviewed continuations.
     * In particular this cannot manufacture a second root after a loop. */
    static const struct witness entry[]={{0,0x2fe6},{2,0x2fd6},{4,0x2fc6},
        {6,0x2fb6},{8,0x2fa6},{10,0x2f96},{12,0x2f86},{14,0x4f22}};
    /* after_r5 also admits a prior JSR whose delay slot only loads an
     * immediate into R5, which this root's own RX literal then replaces. */
    bool after_call=call>=10u && (u16(p+call-10u)&0xf0ffu)==0x400bu &&
        ((u16(p+call-8u)&0xfff0u)==0x54f0u ||
         (after_r5 && (u16(p+call-8u)&0xff00u)==0xe500u)
#if KUI_NATIVE_LAYOUT_RULES
         /* Rule D2, its own final pass only: a delay slot that stores a
          * register to memory (MOV.L Rm,@Rn: no pre-decrement and no
          * displacement), and so writes no register. */
         || (after_store && (u16(p+call-8u)&0xf00fu)==0x2002u)
#endif
        );
    bool after_entry=call>=22u && WORDS(p,n,call-22u,entry);
    if((after_call || after_entry) && u16(p+call+2u)==0xe400u &&
       target(p,n,base,call-6u,target_reg,upper) &&
       literal(p,n,base,call-4u,5u,rx) && literal(p,n,base,call-2u,6u,tx)) {
        *rx_slot=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
        *tx_slot=((base+(uint32_t)call+2u)&~3u)+4u*(u16(p+call-2u)&255u);
        return true;
    }
    unsigned known=0;
    for(size_t s=call-8u;s<=call+2u;s+=2u) {
        /* SH samples the indirect target before executing its delay slot.
         * Argument registers may be prepared there, but the target must name
         * the proved upper wrapper when JSR itself executes. */
        if(s==call) {if(!(known&(1u<<target_reg))) return false;continue;}
        uint16_t op=u16(p+s);
        if(op==0x0009u) continue;
        if(op==0xe400u) {if(known&16u) return false;known|=16u;continue;}
        unsigned reg=(op>>8)&15u;uint32_t value;
        if((op&0xf000u)!=0xd000u || (reg!=target_reg && reg!=5u && reg!=6u) ||
           (known&(1u<<reg)) || !literal(p,n,base,s,reg,&value)) return false;
        known|=1u<<reg;
        if(reg==target_reg) {if(phys(value)!=phys(upper)) return false;}
        else {
            uint32_t slot=((base+(uint32_t)s+4u)&~3u)+4u*(op&255u);
            if(reg==5u) {*rx_slot=slot;*rx=value;} else {*tx_slot=slot;*tx=value;}
        }
    }
    return known==(0x70u|(1u<<target_reg));
}
static bool uniform_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    return uniform_root_registers(p,n,base,call,upper,rx_slot,rx,tx_slot,tx,0xdu,false LAYOUT_RULES_ARG(false));
}
/* Same self-contained argument transport with the independently reviewed R1
 * target allocation. Keep it as a final fallback so previous complete roots
 * retain their exact metadata and ambiguity checks. */
static bool uniform_r1_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    return uniform_root_registers(p,n,base,call,upper,rx_slot,rx,tx_slot,tx,2u,false LAYOUT_RULES_ARG(false));
}
/* Round-toward-zero startups: the reviewed root after a JSR whose delay slot
 * sets R5. Only the final fallback in layout_from_bound tries it. */
static bool uniform_r5_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    return uniform_root_registers(p,n,base,call,upper,rx_slot,rx,tx_slot,tx,0xdu,true LAYOUT_RULES_ARG(false));
}
#if KUI_NATIVE_LAYOUT_RULES
/* Rule D2: the reviewed root after a JSR whose delay slot stores a register
 * to memory. Only its own final pass in layout_from_bound tries it. */
static bool uniform_store_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    return uniform_root_registers(p,n,base,call,upper,rx_slot,rx,tx_slot,tx,0xdu,false,true);
}
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
/* Rule D19 (docs/cdda-speed-devils-online-study.md, 9.3): rule D2's place,
 * a JSR whose delay slot stores a register (MOV.L Rm,@Rn) just before, with
 * the three literal loads in the other order: MOV.L @(d,PC),R6;
 * MOV.L @(d,PC),R5; MOV.L @(d,PC),Rt (the upper wrapper); JSR @Rt;
 * MOV #0,R4. Rt is R0 to R3. */
static bool uniform_swapped_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    if(call<10u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;
    const unsigned t=(u16(p+call)>>8)&15u;
    if(t>3u || u16(p+call+2u)!=0xe400u ||
       (u16(p+call-10u)&0xf0ffu)!=0x400bu || (u16(p+call-8u)&0xf00fu)!=0x2002u ||
       !literal(p,n,base,call-6u,6u,tx) || !literal(p,n,base,call-4u,5u,rx) ||
       !target(p,n,base,call-2u,t,upper)) return false;
    *tx_slot=((base+(uint32_t)call-2u)&~3u)+4u*(u16(p+call-6u)&255u);
    *rx_slot=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
    return true;
}
/* The pass's roots: the number found (0, 1, or 2 for more than one). Its
 * own final pass only (layout_from_bound). */
static unsigned uniform_swapped_roots(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,
    struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    unsigned found=0;
    KUI_SCAN_FOR(size_t,s,10u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu ||
           !uniform_swapped_root(p,n,base,s,upper,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r->input_array=rx_at;*rx=raw_rx;r->index_array=tx_at;*tx=raw_tx;
        r->initializer_call=base+(uint32_t)s;if(++found>1u) return found;
    }
    return found;
}
#endif
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
/* Rule D9 (docs/cdda-group-e-round-1-spec.md 3.2): the root is the whole
 * entry of a function the image names once and calls once (called_once, as
 * the tail and leaf roots). Eight instructions including the delay slot:
 *   MOV.L R14,@-R15; MOV.L @(d,PC),R5; MOV.L @(d,PC),Rt (the upper wrapper);
 *   STS.L PR,@-R15; MOV.L @(d,PC),R6; MOV #0,R4; JSR @Rt; MOV R15,R14.
 * Rt is R0 to R3. The two pushes and the delay slot write only R15, R14 and
 * memory below the stack, never R4, R5, R6 or Rt, so the call receives
 * exactly the three literals and mode zero. A function entry has no earlier
 * instruction to skip, and called_once leaves no second way in. Only its own
 * final pass in layout_from_bound tries it. */
static bool uniform_entry_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    if(call<12u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;
    unsigned t=(u16(p+call)>>8)&15u;
    if(t>3u || u16(p+call-12u)!=0x2fe6u || u16(p+call-6u)!=0x4f22u ||
       u16(p+call-2u)!=0xe400u || u16(p+call+2u)!=0x6ef3u ||
       !literal(p,n,base,call-10u,5u,rx) || !target(p,n,base,call-8u,t,upper) ||
       !literal(p,n,base,call-4u,6u,tx) || !called_once(p,n,base,base+(uint32_t)call-12u)) return false;
    *rx_slot=((base+(uint32_t)call-6u)&~3u)+4u*(u16(p+call-10u)&255u);
    *tx_slot=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
    return true;
}
#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
/* Rule D13: no aligned image word names an address inside [entry+2,end),
 * no PC-relative branch targets one, and at least one word names the entry. */
static bool entered_at_entry(const uint8_t *p,size_t n,uint32_t base,size_t entry,size_t end) {
    uint32_t first=phys(base+(uint32_t)entry),last=phys(base+(uint32_t)end);unsigned named=0;
    for(size_t s=0;s+2u<=n;s+=2u) {
        uint16_t op=u16(p+s);int32_t d=0;bool branch=false;
        if((op&0xe000u)==0xa000u) {d=(int32_t)((op&4095u)^2048u)-2048;branch=true;}
        else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u || (op&0xff00u)==0x8d00u ||
                (op&0xff00u)==0x8f00u) {d=(int32_t)((op&255u)^128u)-128;branch=true;}
        if(branch) {uint32_t t=phys(base+(uint32_t)s+4u+(uint32_t)(2*d));if(t>first && t<last) return false;}
        if(!((base+(uint32_t)s)&3u) && s+4u<=n) {
            uint32_t v=u32(p+s),t=phys(v),area=v&0xe0000000u;
            if(area!=0x80000000u && area!=0xa0000000u) continue;
            if(t==first) ++named; else if(t>first && t<last) return false;
        }
    }
    return named!=0u;
}
/* Rule D13: MOV.L @(d,PC),R6; MOV.L @(d,PC),R5; STS.L PR,@-R15;
 * MOV.L @(d,PC),Rt (the upper wrapper); JSR @Rt; MOV #0,R4. Rt is R0 to R3. */
static bool uniform_hook_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    if(call<8u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;
    unsigned t=(u16(p+call)>>8)&15u;
    if(t>3u || u16(p+call-4u)!=0x4f22u || u16(p+call+2u)!=0xe400u ||
       !literal(p,n,base,call-8u,6u,tx) || !literal(p,n,base,call-6u,5u,rx) ||
       !target(p,n,base,call-2u,t,upper) || !entered_at_entry(p,n,base,call-8u,call+4u)) return false;
    *tx_slot=((base+(uint32_t)call-4u)&~3u)+4u*(u16(p+call-8u)&255u);
    *rx_slot=((base+(uint32_t)call-2u)&~3u)+4u*(u16(p+call-6u)&255u);
    return true;
}
static unsigned uniform_hook_roots(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,
    struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    unsigned found=0;
    KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu || !uniform_hook_root(p,n,base,s,upper,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r->input_array=rx_at;*rx=raw_rx;r->index_array=tx_at;*tx=raw_tx;
        r->initializer_call=base+(uint32_t)s;if(++found>1u) return found;
    }
    return found;
}
#endif
#if KUI_NATIVE_B2_LAYOUT
/* Rule D14 (docs/cdda-b2-build.md): D13's function entry in another order:
 * STS.L PR,@-R15; MOV.L @(d,PC),Rt (the upper wrapper); MOV.L @(d,PC),R5;
 * MOV.L @(d,PC),R6; JSR @Rt; MOV #0,R4. Rt is R0 to R3. */
static bool uniform_push_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    if(call<8u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;
    const unsigned t=(u16(p+call)>>8)&15u;
    if(t>3u || u16(p+call-8u)!=0x4f22u || u16(p+call+2u)!=0xe400u ||
       !target(p,n,base,call-6u,t,upper) || !literal(p,n,base,call-4u,5u,rx) ||
       !literal(p,n,base,call-2u,6u,tx) || !entered_at_entry(p,n,base,call-8u,call+4u)) return false;
    *rx_slot=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
    *tx_slot=((base+(uint32_t)call+2u)&~3u)+4u*(u16(p+call-2u)&255u);
    return true;
}
static unsigned uniform_push_roots(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,
    struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    unsigned found=0;
    KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu || !uniform_push_root(p,n,base,s,upper,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r->input_array=rx_at;*rx=raw_rx;r->index_array=tx_at;*tx=raw_tx;
        r->initializer_call=base+(uint32_t)s;if(++found>1u) return found;
    }
    return found;
}
/* Rule D20 (docs/cdda-b2-build.md): the program takes both controller
 * buffers from its own heap just before this call, so no literal names them.
 * That heap starts at a fixed address and the start-up asks for the same
 * blocks at every start, so the two addresses are listed here. The code
 * proves where they go: R11 names the receive cell and R8 the send cell, each
 * block is stored in its own, R3 keeps the send buffer, and the call takes
 * R5 from the receive cell, R6 from R3 and mode zero. The reader compares
 * the addresses with both cells and with the driver's own records before it
 * uses them. */
static bool uniform_rally_root(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,
    struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    /* The European program's routine lies 0x780 higher and its heap starts
     * 0x860 higher (docs/cdda-south-park-lock.md). */
    const bool europe=n==1184772u;
    const size_t CELLS=europe?0x9c3d6u:0x9bc56u,CALL=CELLS+64u;
#else
    enum {CELLS=0x9bc56,CALL=CELLS+64};
#endif
    static const struct witness root[]={{4,0x2b02},{18,0x6303},{22,0x2832},{58,0x65b2},{60,0xe400},
        {62,0x6633},{64,0x410b},{66,0x0009}};
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    const uint32_t cell=europe?UINT32_C(0x8c0de4ac):UINT32_C(0x8c0ddcac);
#else
    const uint32_t cell=UINT32_C(0x8c0ddcac);
#endif
    if(base!=UINT32_C(0x8c010000) || !WORDS(p,n,CELLS,root) || !target(p,n,base,CELLS,11u,cell) ||
       !target(p,n,base,CELLS+16u,8u,cell+4u) || !target(p,n,base,CALL-8u,1u,upper)) return false;
    r->input_array=cell;r->index_array=cell+4u;r->initializer_call=base+(uint32_t)CALL;
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    if(europe) {*rx=UINT32_C(0x8c19df00);*tx=UINT32_C(0x8c1a9f40);return true;}
#endif
    *rx=UINT32_C(0x8c19d6c0);*tx=UINT32_C(0x8c1a9700);return true;
}
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
/* Rule D15 (docs/cdda-mk-gold-study.md): Mortal Kombat Gold (US)'s start-up
 * calls the upper wrapper at one place, right after a JSR whose delay slot
 * sets R8 to 8: MOV.L @(d,PC),R1 (the wrapper); MOV.L @(d,PC),R5;
 * MOV.L @(d,PC),R6; JSR @R1; MOV #0,R4. The place is listed by the program's
 * size; the SHA-256 that let this pass run leaves no other way in. */
static bool uniform_mk_gold_root(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,
    struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    static const struct witness root[]={{0,0x410b},{2,0xe808},{10,0x410b},{12,0xe400}};
    const size_t s=n==6326337u?0x4d722u:n==6290273u?0x4d002u:
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
        n==6327873u?0x4d722u:
#endif
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
        n==11634177u||n==11683073u?0x48498u:
#endif
        SIZE_MAX,call=s+10u;
    if(base!=UINT32_C(0x8c010000) || s==SIZE_MAX || !WORDS(p,n,s,root) || !target(p,n,base,s+4u,1u,upper) ||
       !literal(p,n,base,s+6u,5u,rx) || !literal(p,n,base,s+8u,6u,tx)) return false;
    r->input_array=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
    r->index_array=((base+(uint32_t)call+2u)&~3u)+4u*(u16(p+call-2u)&255u);
    r->initializer_call=base+(uint32_t)call;return true;
}
#endif
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
#if !KUI_NATIVE_B2_LAYOUT
#error "Rule D21 runs on round B2's route (KUI_NATIVE_B2_ARENA)"
#endif
/* Rule D21's pass: one exact program's call, every instruction of it.
 * MOV.L @(d,PC),R14 (at `hold`; R14 survives the calls between); MOV.L
 * @(d,PC),R6; MOV R14,R5; MOV.L @(d,PC),R2 (the wrapper); ADD #32,R5 in the
 * Euro Edition; ADD R14,R6; JSR @R2; MOV #0,R4. */
static bool uniform_register_root(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,
    const struct register_root *g,struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    const size_t s=g->root,call=register_root_call(g);
    if(base!=UINT32_C(0x8c010000) || n!=g->bytes ||
       !literal(p,n,base,g->hold,14u,rx) || *rx!=g->rx || !literal(p,n,base,s,6u,tx) || *tx!=g->tx ||
       u16(p+s+2u)!=0x65e3u || !target(p,n,base,s+4u,2u,upper) || (g->add && u16(p+s+6u)!=(0x7500u|g->add)) ||
       u16(p+call-2u)!=0x36ecu || u16(p+call)!=0x420bu || u16(p+call+2u)!=0xe400u) return false;
    r->input_array=g->rx_at;r->index_array=g->tx_at;r->initializer_call=base+(uint32_t)call;
    *tx+=*rx;*rx+=g->add;return true;
}
#endif
/* Rule D9's pass: every entry root from offset 12, counted as the other
 * passes count theirs. Returns 0, 1 or 2 (more than one: refused). */
static unsigned uniform_entry_roots(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,
    struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    unsigned found=0;
    KUI_SCAN_FOR(size_t,s,12u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu || !uniform_entry_root(p,n,base,s,upper,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r->input_array=rx_at;*rx=raw_rx;r->index_array=tx_at;*tx=raw_tx;
        r->initializer_call=base+(uint32_t)s;if(++found>1u) return found;
    }
    return found;
}
/* The raw buffers' alignment for a pass: 1 only for D3 and D4; rule D9's
 * buffers stay 4-aligned, as every aligned pass's (spec 3.2). */
static uint32_t raw_alignment(uint32_t unaligned) {
    return (unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D3 || unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D4)?1u:4u;
}
#endif
#endif
/* A reviewed uniform entry is a pure tail thunk: its three literal loads
 * supply the upper wrapper, RX and TX; JMP samples R3 before the zero-mode
 * delay slot and preserves the startup caller's PR. The thunk is named by
 * one image word, loaded by one immediate JSR/no-op caller, just as the
 * variable leaf above. It inherits no argument or target register. */
static bool uniform_tail_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    if(call<6u || call>n || n-call<4u || u16(p+call)!=0x432bu ||
       u16(p+call+2u)!=0xe400u || !target(p,n,base,call-6u,3u,upper) ||
       !literal(p,n,base,call-4u,5u,rx) || !literal(p,n,base,call-2u,6u,tx) ||
       !called_once(p,n,base,base+(uint32_t)call-6u)) return false;
    *rx_slot=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
    *tx_slot=((base+(uint32_t)call+2u)&~3u)+4u*(u16(p+call-2u)&255u);
    return true;
}
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
/* Rule D16 (docs/cdda-4-wheel-thunder-study.md 2.2 and 5): a listed
 * program whose two controller buffers come from its own heap, so no literal
 * names them. At the listed call: a JSR through the register that the upper
 * wrapper's literal fills at most 16 bytes before it, with MOV #0,R4 in its
 * delay slot; in the same 16 bytes the code loads the address of each cell;
 * both cells lie inside the program. The buffers are the listed ones; the
 * reader compares them with the cells before it uses them. */
static unsigned uniform_pool_root(const uint8_t *p,size_t n,uint32_t base,
    const struct kui_vmu_native_discovery *d,uint32_t upper,struct kui_vmu_native_layout *r,
    uint32_t *rx,uint32_t *tx) {
    if(base!=UINT32_C(0x8c010000) || d->image_bytes!=n) return 0u;
    const struct kui_native_pool_buffers *row=kui_native_pool_buffers_image(n,d->image_sha256);
    if(!row) return 0u;
    const size_t call=row->call-base,cell=row->cell-base;
    if(call<16u || call>n-4u || cell>n-8u || (u16(p+call)&0xf0ffu)!=0x400bu || u16(p+call+2u)!=0xe400u)
        return 0u;
    const unsigned reg=(u16(p+call)>>8)&15u;bool loaded=false,receive=false,send=false;
    for(size_t back=2u;back<=16u;back+=2u) {
        if(target(p,n,base,call-back,reg,upper)) loaded=true;
        for(unsigned at=0;at<15u;at++) {
            if(exact_literal(p,n,base,call-back,at,row->cell)) receive=true;
            if(exact_literal(p,n,base,call-back,at,row->cell+4u)) send=true;
        }
    }
    if(!loaded || !receive || !send) return 0u;
    r->input_array=row->cell;r->index_array=row->cell+4u;r->initializer_call=row->call;
    *rx=row->rx;*tx=row->tx;return 1u;
}
#endif
static bool uniform_from_bound(const void *image,size_t n,
    const struct kui_vmu_native_discovery *d,struct kui_vmu_native_layout *out,bool tail,bool r1,bool r5
    LAYOUT_RULES_ARG(bool store) LAYOUT_RULES_ARG(uint32_t unaligned)) {
    const uint8_t *p=image;uint32_t base=d->load_address;
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
    /* D18's program has the early server under the pd 1.50 library: read
     * its initializer, constructor and wrapper with pd 1.50's tables. */
    struct kui_vmu_native_discovery library=*d;
    if(unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D18) library.family=KUI_VMU_NATIVE_FAMILY_UNIFORM_V1;
    const struct kui_vmu_native_discovery *const tables=&library;
#else
    const struct kui_vmu_native_discovery *const tables=d;
#endif
    if(!uniform_initializer(p,n,base,tables)) return false;
    static const struct witness wrap[]={
        {0,0x4f22},{2,0x7ff4},{4,0x0002},{8,0x2f42},{10,0x4009},{12,0x1f51},{14,0x4009},
        {16,0xc90f},{18,0x1f02},{20,0x0002},{22,0x2039},{24,0xcbf0},{26,0x400e},
        {32,0x6242},{34,0x223b},{38,0x2422},{44,0x66f2},{46,0x6573},{48,0x430b},{50,0x54f1}
    };
    /* pd 1.46 omits the four instructions that store the lock pointer's P2
     * alias, so its helper call takes a no-op delay slot and the lock cell
     * keeps its cached pointer. */
    static const struct witness early_wrap[]={
        {0,0x4f22},{2,0x7ff4},{4,0x0002},{8,0x2f42},{10,0x4009},{12,0x1f51},{14,0x4009},
        {16,0xc90f},{18,0x1f02},{20,0x0002},{22,0x2039},{24,0xcbf0},{26,0x400e},{30,0x0009},
        {36,0x66f2},{38,0x6573},{40,0x430b},{42,0x54f1}
    };
    const bool early=kui_vmu_native_early_server(tables->family);
    unsigned found=0;size_t wrapper=0;
    KUI_SCAN_FOR(size_t,s,0,early && s<n && n-s>=44u,2u,KUI_SCAN_4F22,p,n,u16(p+s)==0x4f22u) {
        uint32_t capacity;
        if(u16(p+s)!=0x4f22u || u16(p+s+2u)!=0x7ff4u || !WORDS(p,n,s,early_wrap) ||
           !word_literal(p,n,base,s+6u,3u,0xff0fu) || !bsr_code(p,n,base,s+28u) ||
           !literal(p,n,base,s+32u,7u,&capacity) || capacity!=0xc000u ||
           !target(p,n,base,s+34u,3u,d->initializer)) continue;
        wrapper=s;if(++found>1u) return false;
    }
    KUI_SCAN_FOR(size_t,s,0,!early && s<n && n-s>=52u,2u,KUI_SCAN_4F22,p,n,u16(p+s)==0x4f22u) {
        uint32_t alias,capacity;
        if(u16(p+s)!=0x4f22u || u16(p+s+2u)!=0x7ff4u || !WORDS(p,n,s,wrap) ||
           !word_literal(p,n,base,s+6u,3u,0xff0fu) || !target(p,n,base,s+28u,4u,d->lock_cell) ||
           !literal(p,n,base,s+30u,3u,&alias) || alias!=0xa0000000u ||
           !literal(p,n,base,s+40u,7u,&capacity) || capacity!=0xc000u ||
           !bsr_code(p,n,base,s+36u) ||
           !target(p,n,base,s+42u,3u,d->initializer)) continue;
        wrapper=s;if(++found>1u) return false;
    }
    if(found!=1u) return false;
    static const struct witness upper[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},{12,0x2f86},{14,0x4f22},{16,0x7ff8},
        {20,0xee00},{24,0xe101},{30,0x1f51},{32,0x65e3},{34,0x2f62},{36,0x2342},{40,0x22e2},
        {46,0x2012},{48,0x23e2},{50,0x420b},{52,0x64c3},{54,0x63f2},{56,0x2338},{58,0x8909},
        {60,0x53f1},{62,0x2338},{64,0x8906},{68,0xe301},{70,0x2232},{74,0x65f2},{76,0x430b},{78,0x54f1}
    };
    found=0;size_t upper_site=0;
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=80u,2u,KUI_SCAN_2FE6,p,n,u16(p+s)==0x2fe6u) if(u16(p+s)==0x2fe6u && u16(p+s+2u)==0x2fd6u &&
       WORDS(p,n,s,upper) && upper_context(p,n,base,s,false) && target(p,n,base,s+72u,3u,base+(uint32_t)wrapper)) {
        upper_site=s;if(++found>1u) return false;
    }
    if(found!=1u) return false;
    struct kui_vmu_native_layout r={0};uint32_t rx=0,tx=0;found=0;
    KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu ||
           !uniform_root(p,n,base,s,base+(uint32_t)upper_site,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
#if KUI_NATIVE_LAYOUT_RULES
        /* Layout rule D4 (docs/cdda-groups-b-d-after-e1-study.md, "The
         * spec", commit 9): a later root with the first root's two raw
         * buffers is not a second root. The first root's call stays. */
        if(unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D4 && found==1u && raw_rx==rx && raw_tx==tx) continue;
#endif
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
    /* Existing complete roots keep their exact metadata. Only an image
     * without one may use the separately proved single-caller tail thunk. */
    if(!found && tail) KUI_SCAN_FOR(size_t,s,6u,s<n && n-s>=4u,2u,KUI_SCAN_432B,p,n,u16(p+s)==0x432bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if(!uniform_tail_root(p,n,base,s,base+(uint32_t)upper_site,
           &rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
    if(!found && r1) KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if(!uniform_r1_root(p,n,base,s,base+(uint32_t)upper_site,
           &rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
    if(!found && r5) KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu || !uniform_r5_root(p,n,base,s,base+(uint32_t)upper_site,
           &rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
#if KUI_NATIVE_LAYOUT_RULES
    if(!found && store) KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu || !uniform_store_root(p,n,base,s,base+(uint32_t)upper_site,
           &rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D19 &&
       (found=uniform_swapped_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx))>1u) return false;
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    /* D10. The previous call sets R8 in its delay slot. Reload the entire
     * target and both arguments from PC-relative literals, then supply R4
     * in this JSR's delay slot. Count every matching continuation, even
     * if a second one names the same buffers. */
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D10) {
        KUI_SCAN_FOR(size_t,s,12u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
            if(u16(p+s)!=0x410bu || u16(p+s+2u)!=0xe400u ||
               u16(p+s-10u)!=0x410bu || u16(p+s-8u)!=0xe808u ||
               !target(p,n,base,s-12u,1u,0x8c06bd22u) ||
               !target(p,n,base,s-6u,1u,base+(uint32_t)upper_site) ||
               !literal(p,n,base,s-4u,5u,&rx) || !literal(p,n,base,s-2u,6u,&tx))continue;
            r.input_array=((base+(uint32_t)s)&~3u)+4u*(u16(p+s-4u)&255u);
            r.index_array=((base+(uint32_t)s+2u)&~3u)+4u*(u16(p+s-2u)&255u);
            r.initializer_call=base+(uint32_t)s;
            if(++found>1u)return false;
        }
        if(r.initializer_call!=0x8c08b792u || base+upper_site!=0x8c068c8cu ||
           r.input_array!=0x8c08b860u || r.index_array!=0x8c08b864u)return false;
    }
#endif
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_R14) {
        /* One register root, guarded by the full image identity before this
         * pass. R14 survives across calls. R5=R14+32 and R6=R14+0xc040. */
        static const struct witness root[]={{0,0xd64a},{2,0x65e3},{4,0xd24a},
            {6,0x7520},{8,0x36ec},{10,0x420b},{12,0xe400}};
        if(n!=1670980u || u16(p+0xc6e4cu)!=0xde16u || !WORDS(p,n,0xc6f68u,root) ||
           !literal(p,n,base,0xc6e4cu,14u,&rx) || rx!=0x8c1b4504u ||
           !literal(p,n,base,0xc6f68u,6u,&tx) || tx!=0xc040u ||
           !target(p,n,base,0xc6f6cu,2u,base+(uint32_t)upper_site)) return false;
        r.input_array=0x8c0d6ea8u;r.index_array=0x8c0d7094u;
        r.initializer_call=0x8c0d6f72u;
        tx+=rx;rx+=32u;found=1u;
    }
#endif
    /* Rule D9 (docs/cdda-group-e-round-1-spec.md 3.2): its own pass only,
     * counting roots as the other passes do (two roots refuse). */
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D9 &&
       (found=uniform_entry_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx))>1u) return false;
#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D13 &&
       (found=uniform_hook_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx))>1u) return false;
#endif
#if KUI_NATIVE_B2_LAYOUT
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D14 &&
       (found=uniform_push_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx))>1u) return false;
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D20)
        found=uniform_rally_root(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx)?1u:0u;
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D15)
        found=uniform_mk_gold_root(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx)?1u:0u;
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
    const struct register_root *const held=unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D21?register_root_image(d):NULL;
    if(!found && held)
        found=uniform_register_root(p,n,base,base+(uint32_t)upper_site,held,&r,&rx,&tx)?1u:0u;
#endif
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D16)
        found=uniform_pool_root(p,n,base,d,base+(uint32_t)upper_site,&r,&rx,&tx);
#endif
#endif
#endif
#if KUI_NATIVE_LAYOUT_RULES
    /* Layout rule D3 (docs/cdda-groups-b-d-after-e1-study.md, "Why D3 is
     * safe"): the raw buffers may have any alignment. The initializer
     * rounds both up to 32 bytes, as the bases below do, and their spans
     * still allow the up to 31 bytes the rounding skips. */
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
    /* Only D3 and D4: rule D9's buffers stay 4-aligned (spec 3.2). */
#define RAW_ALIGNMENT raw_alignment(unaligned)
#elif defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    /* Rule D10's buffers stay 4-aligned: only D3 and D4 take any alignment. */
#define RAW_ALIGNMENT ((unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D3 || \
    unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D4)?1u:4u)
#else
#define RAW_ALIGNMENT (unaligned?1u:4u)
#endif
#else
#define RAW_ALIGNMENT 4u
#endif
    if(found!=1u || !ram(rx,0xc020u,RAW_ALIGNMENT) || !ram(tx,0x6020u,RAW_ALIGNMENT)) return false;
#undef RAW_ALIGNMENT
    r.version=1u;r.bytes=sizeof(r);r.initializer=d->initializer;r.initializer_wrapper=base+(uint32_t)wrapper;
    r.rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;r.inputs=1u;r.input_values[0]=rx;r.indices[0]=tx;
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
#if KUI_NATIVE_LAYOUT_RULES
    if(unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_R14) {
        r.input_values[0]=rx-32u;r.indices[0]=tx-r.input_values[0];
    }
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
    if(held) {r.input_values[0]=held->rx;r.indices[0]=held->tx;}
#endif
#endif
#endif
    r.rx_base=((rx+31u)&~31u)|0xa0000000u;r.tx_base=((tx+31u)&~31u)|0xa0000000u;
    for(unsigned i=0;i<48u;i++) r.rx_slots[i]=r.rx_base+1024u*i;
    if(!gun(p,n,base,d,&r.gun_flag) || !timers(p,n,base,&r.timer1_callback,&r.timer2_callback)) return false;
    *out=r;return true;
}
/* SDK rings are derived from admitted initializer arguments, never inferred
 * from zero runs. A source-file container may include their zero-initialized
 * storage. Require a complete ring inside that container or a disjoint ring;
 * a partial boundary crossing is not this provenance family. */
static bool ring_image_location(uint32_t load,uint32_t image_bytes,uint32_t address,
    uint32_t bytes,bool *inside) {
    if(!inside || !ram(load,image_bytes,4u) || !ram(address,bytes,32u)) return false;
    *inside=false;
    if(!overlaps(address,bytes,load,image_bytes)) return true;
    uint32_t start=phys(address),begin=phys(load);
    if(start<begin || start-begin>image_bytes || bytes>image_bytes-(start-begin)) return false;
    *inside=true;return true;
}
static bool source_ring(const uint8_t *p,size_t n,uint32_t load,uint32_t address,
    uint32_t bytes,bool *inside) {
    if(n>UINT32_MAX || !ring_image_location(load,(uint32_t)n,address,bytes,inside)) return false;
    if(!*inside) return true;
    size_t at_=phys(address)-phys(load);
    for(uint32_t i=0;i<bytes;i++) if(p[at_+i]) return false;
    return true;
}
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
static bool lake_layout(const struct kui_vmu_native_discovery *d,const struct kui_vmu_native_layout *l) {
    static const uint8_t slots[13]={0,1,2,5,7,8,13,14,19,20,6,12,18};
    if(!kui_native_lake13_image(d) || l->rx_layout!=KUI_VMU_NATIVE_RX_EXPLICIT48 ||
       l->inputs!=13u || l->initializer_call!=0x8c010808u || l->tx_base!=0xac14f200u ||
       l->input_array!=0x8c067a14u || l->index_array!=0x8c064a20u) return false;
    for(unsigned i=0;i<13u;i++)
        if(l->indices[i]!=slots[i] || l->input_values[i]!=0x8c148844u+i*0x820u) return false;
    return true;
}
#define LAKE_INPUTS(d,l,others) (lake_layout(d,l)?13u:(others))
#else
#define LAKE_INPUTS(d,l,others) (others)
#endif
#if defined(KUI_NATIVE_GGX6) && KUI_NATIVE_GGX6
#if KUI_NATIVE_GGX6==2
/* The sample's TX address as its distance from the index list: the number
 * itself lies in the range where the worker is linked, and there the check of
 * the worker's own addresses (tools/vmu_native_relocations.py) refuses it. */
#define GGX6_TX(d,l) ((l)->tx_base-(l)->index_array==0xac1023a0u-0x8c08c38cu)
#else
#define GGX6_TX(d,l) ((l)->tx_base==KUI_GGX6_FACT(d,0xac114680u,0xac1023a0u))
#endif
static bool ggx6_layout(const struct kui_vmu_native_discovery *d,const struct kui_vmu_native_layout *l) {
    static const uint8_t slots[6]={0,1,2,6,7,8};
    if(!kui_native_ggx6_image(d) || l->rx_layout!=KUI_VMU_NATIVE_RX_EXPLICIT48 ||
       l->inputs!=6u || l->initializer_call!=0x8c0101f0u || !GGX6_TX(d,l) ||
       l->input_array!=KUI_GGX6_FACT(d,0x8c0b1778u,0x8c09caf0u) ||
       l->index_array!=KUI_GGX6_FACT(d,0x8c09cfdcu,0x8c08c38cu)) return false;
    for(unsigned i=0;i<6u;i++)
        if(l->indices[i]!=slots[i] || l->input_values[i]!=KUI_GGX6_FACT(d,0x8c1115b0u,0x8c0ff2d0u)+i*0x820u) return false;
    return true;
}
#define GGX6_INPUTS(d,l,others) (ggx6_layout(d,l)?6u:(others))
#else
#define GGX6_INPUTS(d,l,others) (others)
#endif
#define LAYOUT_INPUTS(d,l,uniform) LAKE_INPUTS(d,l,GGX6_INPUTS(d,l,(uniform)?1u:12u))
static bool source_buffers(const uint8_t *p,size_t n,const struct kui_vmu_native_discovery *d,
    const struct kui_vmu_native_layout *l,bool *infile) {
    struct span {uint32_t address,bytes;} rings[KUI_VMU_NATIVE_LAYOUT_INPUTS+1u];
    unsigned count=1u;rings[0]=(struct span){l->tx_base,2u*KUI_NATIVE_TX_STRIDE(l->inputs)};*infile=false;
    bool uniform=l->rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48;
    if(l->rx_layout>KUI_VMU_NATIVE_RX_EXPLICIT48 || l->inputs!=LAYOUT_INPUTS(d,l,uniform)) return false;
    if(uniform) rings[count++]=(struct span){l->rx_base,0xc000u};
    else for(unsigned i=0;i<l->inputs;i++) {
        if(l->indices[i]>=24u) return false;
        rings[count++]=(struct span){l->rx_slots[l->indices[i]],0x800u};
    }
#if KUI_NATIVE_PD202
    /* pd 2.02's wrapper is 104 bytes long (docs/cdda-cleopatra-study.md 4.3). */
    const uint32_t wrapper_bytes=kui_vmu_native_pd202(d->family)?104u:uniform?52u:56u;
#else
#define wrapper_bytes (uniform?52u:56u)
#endif
    const struct span protected[]={
        {d->manager_initial,0x1100u},{d->manager_cell,4u},{d->lock_cell,5u},
        {l->gun_flag,kui_vmu_native_has_gun(d->family)?4u:0u},{l->timer1_callback,8u},{l->timer2_callback,8u},
        {l->input_array,l->inputs*4u},{l->index_array,(uniform?1u:l->inputs)*4u},
        {d->submit,12u},{d->initializer,12u},{l->initializer,12u},
        {l->initializer_wrapper,wrapper_bytes},{l->initializer_call,4u},
        {d->completion_call,4u},{d->consumer,2u},{d->gate,2u},{d->ready,2u}};
    for(unsigned i=0;i<count;i++) {
        bool inside;
        if(!source_ring(p,n,d->load_address,rings[i].address,rings[i].bytes,&inside)) return false;
        *infile|=inside;
        for(unsigned j=0;j<i;j++)
            if(overlaps(rings[i].address,rings[i].bytes,rings[j].address,rings[j].bytes)) return false;
        for(unsigned j=0;j<sizeof(protected)/sizeof(protected[0]);j++)
            if(overlaps(rings[i].address,rings[i].bytes,protected[j].address,protected[j].bytes)) return false;
    }
    return true;
}
#if !KUI_NATIVE_PD202
#undef wrapper_bytes
#endif
static bool layout_from_bound(const void *image,size_t n,
    const struct kui_vmu_native_discovery *d,struct kui_vmu_native_layout *out
    LAYOUT_RULES_ARG(uint32_t rules) LAYOUT_RULES_ARG(uint32_t *rule)) {
    struct kui_vmu_native_layout variable_layout,uniform_layout;
    bool variable_found=variable_from_bound(image,n,d,&variable_layout,false,false LAYOUT_RULES_ARG(false));
    bool uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false LAYOUT_RULES_ARG(false) LAYOUT_RULES_ARG(0u));
    /* The leaf root is tried only where no reviewed family resolves. Every
     * image with an earlier proof keeps exactly that proof, so cached
     * records stay current without a detector-epoch change. */
    if(!variable_found && !uniform_found)
        variable_found=variable_from_bound(image,n,d,&variable_layout,true,false LAYOUT_RULES_ARG(false));
    if(!variable_found && !uniform_found)
        uniform_found=uniform_from_bound(image,n,d,&uniform_layout,true,false,false LAYOUT_RULES_ARG(false) LAYOUT_RULES_ARG(0u));
    if(!variable_found && !uniform_found)
        uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,true,false LAYOUT_RULES_ARG(false) LAYOUT_RULES_ARG(0u));
    /* The zero-mode roots of the round-toward-zero startups come last, so
     * every image with an earlier proof keeps exactly that proof. */
    if(!variable_found && !uniform_found)
        variable_found=variable_from_bound(image,n,d,&variable_layout,false,true LAYOUT_RULES_ARG(false));
    if(!variable_found && !uniform_found)
        uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,true LAYOUT_RULES_ARG(false) LAYOUT_RULES_ARG(0u));
#if KUI_NATIVE_LAYOUT_RULES
    /* The layout rules (docs/cdda-groups-c-d-study.md, Round D-1) come after
     * every reviewed pass and only where asked, so every image with an
     * earlier proof keeps exactly that proof. */
    uint32_t applied=0u;
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,true,0u)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D2;
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       (variable_found=variable_from_bound(image,n,d,&variable_layout,false,false,true)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D1;
    /* Layout rule D3 (docs/cdda-groups-b-d-after-e1-study.md, "The spec",
     * commit 8): the reviewed uniform roots once more, with raw buffers of
     * any alignment. Last, and only for a reader that binds them. */
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED) && !variable_found && !uniform_found &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D3)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D3;
    /* Layout rule D4 (commit 9): D3's pass, where a second root with the
     * first root's two raw buffers is not counted. After D3, for the same
     * reader. */
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED) && !variable_found && !uniform_found &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D4)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D4;
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
    /* Layout rule D9 (docs/cdda-group-e-round-1-spec.md 3.2): the uniform
     * root as a function's whole entry, 4-aligned buffers. Last, so every
     * program with an earlier proof keeps it; under the D12 bit, for every
     * reader the rules run for: K-UI only, no reader binding. */
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D9)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D9;
#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D13)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D13;
#endif
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found && uefa_image(d) &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_R14))) applied=KUI_VMU_NATIVE_LAYOUT_RULE_R14;
#endif
#endif
#if KUI_NATIVE_MH2_LAYOUT && KUI_NATIVE_MH2_WRAPPER && KUI_NATIVE_EXIT_RULES
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && d->load_address==0x8c010000u &&
       kui_vmu_native_heap_mh2_image(d->image_sha256,d->image_bytes) &&
       (variable_found=variable_from_bound(image,n,d,&variable_layout,false,false,KUI_VMU_NATIVE_LAYOUT_RULE_D11)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D11;
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && d->load_address==0x8c010000u &&
       kui_native_vpoint_image(n,d->image_sha256) &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D10)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D10;
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
    /* Last of all, two exact programs (docs/cdda-hidden-start-study.md). */
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       early_row_image(d,KUI_VMU_NATIVE_LAYOUT_RULE_D17) &&
       (variable_found=variable_from_bound(image,n,d,&variable_layout,false,false,KUI_VMU_NATIVE_LAYOUT_RULE_D17)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D17;
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       early_row_image(d,KUI_VMU_NATIVE_LAYOUT_RULE_D18) &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D18)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D18;
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && kui_native_pool_buffers_image(n,d->image_sha256) &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D16)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D16;
#endif
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
    /* Layout rule D19: the last pass, 4-aligned buffers, so that every
     * program with an earlier proof keeps it. */
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D19)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D19;
#endif
#if KUI_NATIVE_B2_LAYOUT
    /* Round B2's exact programs, only for a launch with the round's reader. */
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_B2) && !variable_found && !uniform_found &&
       b2_layout_image(d,KUI_VMU_NATIVE_LAYOUT_RULE_D14) &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D14)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D14;
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_B2) && !variable_found && !uniform_found &&
       b2_layout_image(d,KUI_VMU_NATIVE_LAYOUT_RULE_D20) &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D20)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D20;
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_B2) && !variable_found && !uniform_found &&
       b2_layout_image(d,KUI_VMU_NATIVE_LAYOUT_RULE_D15) &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D15)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D15;
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_B2) && !variable_found && !uniform_found &&
       register_root_image(d) &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D21)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D21;
#endif
#endif
#endif
    if(variable_found==uniform_found) return false;
    struct kui_vmu_native_layout chosen=variable_found?variable_layout:uniform_layout;bool infile;
    if(d->family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 &&
       !kui_vmu_native_early_p2_layout_call_valid(image,n,d,chosen.initializer_call)) return false;
    if(!source_buffers(image,n,d,&chosen,&infile)) return false;
    chosen.version=infile?KUI_VMU_NATIVE_LAYOUT_INFILE_VERSION:KUI_VMU_NATIVE_LAYOUT_VERSION;
#if KUI_NATIVE_LAYOUT_RULES
    if(rule) *rule=applied;
#endif
    *out=chosen;return true;
}

#if KUI_NATIVE_EARLY_SDK_DISCOVERY
/* docs/cdda-early-sdk-spec.md 3.3: the pd 1.09 layout (family 4), the steps
 * of uniform_from_bound() with witnesses of its own, each the code of every
 * pd 1.09 and 1.09a program of the corpus. Each manager offset is today's
 * less 8 (0xfbc for 0xfc4, 0xfc0 for 0xfc8, 0xfe0 for 0xfe8 and so on). */
static bool pd109_entry(const uint8_t *p,size_t n,uint32_t base,const struct kui_vmu_native_discovery *d) {
    /* The driver entry through its constructor call: R4 to +0xfbc and R6
     * to +0xfc0, each rounded up to 32 bytes and given the P2 bits. */
    static const struct witness entry[]={
        {0,0x2fe6},{8,0x6233},{10,0x2fd6},{12,0x2fc6},{14,0x2fb6},{16,0x2fa6},{18,0x2f96},{20,0x2f86},{22,0x4f22},
        {24,0x2e32},{26,0x0246},{28,0x7004},{30,0x63e2},{32,0x0366},{34,0x70fc},{36,0x63e2},{38,0xe61f},
        {40,0x023e},{42,0x2268},{44,0x8d09},{46,0xe5e0},{50,0x61e2},{52,0x031e},{54,0x7320},{56,0x0136},
        {58,0x63e2},{60,0x023e},{62,0x2259},{64,0x0326},{68,0x64e2},{70,0x034e},{72,0x2638},{74,0x8906},
        {76,0x034e},{78,0x7320},{80,0x0436},{82,0x63e2},{84,0x023e},{86,0x2259},{88,0x0326},{92,0x63e2},
        {96,0x023e},{98,0x224b},{100,0x0326},{102,0x7004},{104,0x63e2},{106,0x023e},{108,0x224b},{110,0x0326},
        {114,0x430b},{116,0x0009}
    };
    /* The receive-slot constructor: slot k is the RX base plus k KiB for
     * all 48 slots (+0xfe0, the upper 24 at +0xfe0+96); the TX banks at
     * +0x10a0, +0x10a4 and +0xfc4. */
    static const struct witness construct[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},{12,0x2f86},{14,0x4f22},{16,0x7ffc},
        {20,0xed00},{24,0xec18},{26,0x63e2},{28,0x64d3},{32,0x6bd3},{34,0x03d6},{36,0x7004},{38,0x63e2},
        {40,0x67d3},{44,0x03d6},{48,0x7b01},{50,0x63e2},{52,0x3bc3},{56,0x013e},{58,0x323c},{60,0x317c},
        {62,0x324c},{64,0x2212},{66,0x375c},{70,0x63e2},{72,0x013e},{74,0x323c},{76,0x324c},{78,0x316c},
        {80,0x7260},{82,0x2212},{84,0x365c},{86,0x8fea},{88,0x7404},{90,0x62e2},{92,0xe608},{96,0xe500},
        {98,0x6323},{100,0x013e},{104,0x0216},{106,0x63e2},{110,0x6233},{114,0x022e},{118,0x321c},
        {122,0x0326},{124,0x63e2},{128,0x6233},{130,0x022e},{132,0x7010},{134,0x321c},{136,0x0326},
        {138,0x63e2},{142,0x6233},{144,0x022e},{148,0x0326}
    };
    size_t s,c;uint32_t alias,constructor;
    if(!at(d->initializer,base,n,118u,&s) || !WORDS(p,n,s,entry) ||
       !target(p,n,base,s+2u,14u,d->manager_cell) || !target(p,n,base,s+4u,3u,d->manager_initial) ||
       !word_literal(p,n,base,s+6u,0u,0xfbcu) || !word_literal(p,n,base,s+48u,0u,0xfbcu) ||
       !word_literal(p,n,base,s+66u,0u,0xfc0u) || !word_literal(p,n,base,s+90u,0u,0xfbcu) ||
       !literal(p,n,base,s+94u,4u,&alias) || alias!=0xa0000000u ||
       !literal(p,n,base,s+112u,3u,&constructor)) return false;
    return at(constructor,base,n,150u,&c) && WORDS(p,n,c,construct) &&
        target(p,n,base,c+18u,14u,d->manager_cell) &&
        word_literal(p,n,base,c+22u,0u,0x10acu) && word_literal(p,n,base,c+30u,6u,0x6000u) &&
        word_literal(p,n,base,c+42u,5u,0x400u) && word_literal(p,n,base,c+46u,0u,0xfc0u) &&
        word_literal(p,n,base,c+54u,2u,0xfe0u) && word_literal(p,n,base,c+68u,2u,0xfe0u) &&
        word_literal(p,n,base,c+94u,0u,0xfbcu) && word_literal(p,n,base,c+102u,0u,0x10a0u) &&
        word_literal(p,n,base,c+108u,0u,0xfbcu) && word_literal(p,n,base,c+112u,1u,0x3000u) &&
        word_literal(p,n,base,c+116u,0u,0x10a4u) && word_literal(p,n,base,c+120u,1u,0x6000u) &&
        word_literal(p,n,base,c+126u,0u,0xfbcu) && word_literal(p,n,base,c+140u,0u,0x10a0u) &&
        word_literal(p,n,base,c+146u,0u,0xfc4u);
}
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
/* Compute the retained R12 root only after a unique pd 1.09 API/wrapper
 * and no ordinary literal pair. The F1 caller loads R12 with the arena
 * pointer cell and clears 0x292f0 bytes there. The API caller dereferences
 * R12 twice, adds the RX and TX displacements, and calls in mode zero.
 * All three programs share these PC-relative encodings and one full SHA
 * per row, including the code between the clear and the two additions. */
static bool pd109_computed(const uint8_t *p,size_t n,const struct kui_vmu_native_discovery *d,
    uint32_t api,struct kui_vmu_native_layout *l,uint32_t *rx,uint32_t *tx) {
    const struct kui_native_airforce *row=kui_native_airforce_row(d);
    const uint32_t base=d->load_address;
    size_t start,cell;
    static const struct witness root[]={
        {0,0xd649},{2,0xe500},{4,0xdc47},{6,0x4d0b},{8,0x64c2},
        {78,0xd33f},{90,0x430b},{92,0x7420},
        {110,0x65c2},{112,0xd23a},{114,0x66c2},{116,0xd338},{118,0x352c},
        {120,0xd139},{122,0x363c},{124,0x410b},{126,0xe400}
    };
    if(!row || n!=row->bytes || base!=0x8c010000u ||
       !at(row->call-124u,base,n,128u,&start) || !WORDS(p,n,start,root) ||
       !exact_literal(p,n,base,start,6u,0x292f0u) ||
       !exact_literal(p,n,base,start+4u,12u,row->cell) ||
       !at(row->cell,base,n,4u,&cell) || u32(p+cell)!=row->arena ||
       !ram(row->arena,0x292f0u,32u) || row->arena<base+n ||
       !exact_literal(p,n,base,start+112u,2u,0x112b0u) ||
       !exact_literal(p,n,base,start+116u,3u,0x1d2d0u) ||
       !exact_literal(p,n,base,start+120u,1u,api))return false;
    l->initializer_call=row->call;
    l->input_array=row->cell;l->index_array=row->call+0xa8u;
    *rx=row->arena+0x112b0u;*tx=row->arena+0x1d2d0u;
    return true;
}
#endif
static bool pd109_from_bound(const void *image,size_t n,
    const struct kui_vmu_native_discovery *d,struct kui_vmu_native_layout *out) {
    const uint8_t *p=image;uint32_t base=d->load_address;
    if(!kui_vmu_native_pd109(d->family) || !pd109_entry(p,n,base,d)) return false;
    /* The wrapper: IRQs masked, then the entry called with the caller's R4
     * as TX, its R5 as RX and the capacity 0xc000 in R7. */
    static const struct witness wrap[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x4f22},{8,0x7ff4},{10,0x0002},{14,0x1f41},{16,0x4009},
        {18,0x2f52},{20,0x4009},{22,0xc90f},{24,0x1f02},{26,0x0002},{28,0x2039},{30,0xcbf0},{32,0x400e},
        {34,0xd52b},{36,0xe700},{38,0x9447},{40,0xde28},{42,0xdc26},{44,0xdd26},{46,0x4c0b},{48,0x66d2},
        {50,0xd528},{52,0xe700},{54,0x9440},{56,0x2e02},{58,0x4c0b},{60,0x56d1},{62,0xd526},{64,0xe700},
        {66,0x943a},{68,0x1e01},{70,0x4c0b},{72,0x56d2},{74,0xd524},{76,0xe700},{78,0x9435},{80,0x1e02},
        {82,0x4c0b},{84,0x56d3},{86,0x1e03},{88,0xe200},
        {90,0xd022},{92,0x6523},{94,0xd320},{96,0xde21},{98,0xd422},{100,0x2322},{102,0x2022},{104,0x4e0b},
        {106,0xe638},{108,0xd420},{110,0x9626},{112,0x4e0b},{114,0xe500},{116,0xd41f},{118,0x9622},
        {120,0x4e0b},{122,0xe500},{128,0x66f2},{130,0x6573},{132,0x430b},{134,0x54f1},{136,0xbf86},{138,0x2f02}
    };
    unsigned found=0;size_t wrapper=0;
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=140u,2u,KUI_SCAN_2FE6,p,n,u16(p+s)==0x2fe6u) {
        uint32_t capacity;
        if(u16(p+s)!=0x2fe6u || u16(p+s+6u)!=0x4f22u || u16(p+s+8u)!=0x7ff4u || !WORDS(p,n,s,wrap) ||
           !word_literal(p,n,base,s+12u,3u,0xff0fu) ||
           !literal(p,n,base,s+124u,7u,&capacity) || capacity!=0xc000u ||
           !target(p,n,base,s+126u,3u,d->initializer)) continue;
        wrapper=s;if(++found>1u) return false;
    }
    if(found!=1u) return false;
    /* The API: it keeps its R5 and R6 and, where neither is zero, calls the
     * wrapper with R4 = its R6 and R5 = its R5. */
    static const struct witness api[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},{12,0x2f86},{14,0x4f22},
        {16,0x7ff8},{20,0xed00},{24,0xe101},{28,0x1f51},{30,0x65d3},{32,0x2f62},{34,0x2342},{36,0xdc41},
        {40,0xd341},{42,0x22d0},{44,0x2010},{46,0x430b},{48,0x64c3},{50,0x62f2},{52,0x2228},{54,0x8909},
        {56,0x53f1},{58,0x2338},{60,0x8906},{62,0xd239},{64,0xe301},{66,0x2230},{70,0x55f1},{72,0x430b},
        {74,0x64f2}
    };
    found=0;size_t api_site=0;
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=76u,2u,KUI_SCAN_2FE6,p,n,u16(p+s)==0x2fe6u) {
        if(u16(p+s)!=0x2fe6u || u16(p+s+14u)!=0x4f22u || !WORDS(p,n,s,api) ||
           !word_literal(p,n,base,s+38u,6u,0x4e0u) ||
           !target(p,n,base,s+68u,3u,base+(uint32_t)wrapper)) continue;
        api_site=s;if(++found>1u) return false;
    }
    if(found!=1u) return false;
    /* Today's first root form only: exactly one call of the API with
     * literal R5 (RX) and R6 (TX) and mode zero, raw buffers 4-aligned. */
    struct kui_vmu_native_layout r={0};uint32_t rx=0,tx=0;found=0;
#if KUI_NATIVE_TWIN_START
    const struct kui_vmu_native_twin_start *twin=
        kui_vmu_native_twin_start_row(d->image_sha256,d->image_bytes);
#endif
    KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu ||
           !uniform_root(p,n,base,s,base+(uint32_t)api_site,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
#if KUI_NATIVE_TWIN_START
        /* The twin copy's call (docs/cdda-early-sdk-leftovers-spec.md 3.4):
         * the row's address, after the kept call, with the kept call's
         * buffers. Any other second call still refuses. */
        if(twin && found==1u && base+(uint32_t)s==twin->twin_api_call &&
           r.initializer_call==twin->api_call && raw_rx==rx && raw_tx==tx) continue;
#endif
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
#if defined(KUI_NATIVE_HYDRO_US) && KUI_NATIVE_HYDRO_US
    /* Hydro Thunder (US; docs/cdda-sound-memory-games-study.md 8.5): only
     * where no call has the first form, the reviewed root after a JSR whose
     * delay slot sets R5, as layout_from_bound's last fallback takes it.
     * Again exactly one call. K-UI's builder alone. */
    if(!found) KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu ||
           !uniform_r5_root(p,n,base,s,base+(uint32_t)api_site,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
#endif
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
    const bool computed=!found && pd109_computed(p,n,d,base+(uint32_t)api_site,&r,&rx,&tx);
    if(computed)found=1u;
#endif
    if(found!=1u || !ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u)) return false;
    r.version=1u;r.bytes=sizeof(r);r.initializer=d->initializer;r.initializer_wrapper=base+(uint32_t)wrapper;
    r.rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;r.inputs=1u;r.input_values[0]=rx;r.indices[0]=tx;
    r.rx_base=((rx+31u)&~31u)|0xa0000000u;r.tx_base=((tx+31u)&~31u)|0xa0000000u;
    for(unsigned i=0;i<48u;i++) r.rx_slots[i]=r.rx_base+1024u*i;
    /* No light-gun flag: gun_flag stays 0. */
    if(!timers(p,n,base,&r.timer1_callback,&r.timer2_callback)) return false;
    bool infile;
    if(!source_buffers(p,n,d,&r,&infile)) return false;
    r.version=infile?KUI_VMU_NATIVE_LAYOUT_INFILE_VERSION:KUI_VMU_NATIVE_LAYOUT_VERSION;
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
    if(computed) {
        r.version=KUI_VMU_NATIVE_LAYOUT_COMPUTED_VERSION;
        if(infile || !kui_native_airforce_pair(&r,d))return false;
    }
#endif
    *out=r;return true;
}
#endif
#if KUI_NATIVE_PD107_DISCOVERY
/* docs/cdda-early-sdk-pd107-spec.md 3.3: the pd 1.07 layout (family 5), the
 * steps of pd109_from_bound() with pd 1.07's own code. Each table is the
 * part's code and literal pool in every pd 1.07 program of the corpus; the
 * long literals whose values differ between programs are holes, and the
 * literals the layout needs are decoded from their loads. Each manager
 * offset is today's less 8, as pd 1.09's (0xfbc, 0xfc0, 0xfe0 and so on). */
struct pd107_hole {uint16_t first,end;};
static bool pd107_words(const uint8_t *p,size_t n,size_t s,const uint16_t *w,size_t bytes,
    const struct pd107_hole *hole,size_t holes) {
    if(s>n || bytes>n-s) return false;
    for(size_t at=0,k=0;at<bytes;at+=2u) {
        while(k<holes && at>=hole[k].end) ++k;
        if(k<holes && at>=hole[k].first) continue;
        if(u16(p+s+at)!=w[at/2u]) return false;
    }
    return true;
}
#define PD107_WORDS(p,n,s,w,h) pd107_words((p),(n),(s),(w),sizeof(w),(h),sizeof(h)/sizeof((h)[0]))
static const uint16_t pd107_entry_words[0x138u/2u]={
    0x2fe6,0xe51f,0xd345,0x2fd6,0x2fc6,0x6233,0x907b,0x2fb6,0x2fa6,0x2f96,0x4f22,0xde40,
    0x2e32,0x0246,0x63e2,0x7004,0x0366,0x70fc,0x63e2,0x023e,0x2258,0x8d09,0xe6e0,0x61e2,
    0x9069,0x031e,0x7320,0x0136,0x63e2,0x023e,0x2269,0x0326,0x64e2,0x9061,0x034e,0x2538,
    0x8906,0x034e,0x7320,0x0436,0x63e2,0x023e,0x2269,0x0326,0xd431,0x63e2,0x9053,0x023e,
    0x224b,0x0326,0x63e2,0x7004,0x023e,0x224b,0x0326,0xd32d,0x430b,0x0009,0xd42c,0xea04,
    0xd92c,0xeb00,0x6c43,0x6d43,0x60e2,0x63d2,0x9241,0x320c,0x323c,0x6120,0x2118,0x8901,
    0x490b,0x64c2,0x7b01,0x7c04,0x3ba3,0x8ff1,0x7d04,0xd224,0x420b,0x0009,0x63e2,0xe401,
    0x9030,0x0346,0x63e2,0x902e,0xd120,0x023e,0x902c,0x0216,0x63e2,0xe500,0x9027,0x023e,
    0x1254,0x63e2,0x023e,0x6133,0x70dc,0x033e,0x70f0,0x011e,0x901f,0x213b,0x0216,0x63e2,
    0x9019,0x023e,0x1245,0x6053,0x0009,0x4f26,0x69f6,0x6af6,0x6bf6,0x6cf6,0x6df6,0x000b,
    0x6ef6,0xd209,0x900e,0x6322,0x013e,0x2118,0x8b01,0xa09f,0x0009,0xa019,0x0009,0x0fbc,
    0x0fc0,0x0f90,0x0fb8,0x10ec,0x008c,0x0080,0x0fb0,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x0000,0xa000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x404f,0x6155
};
static const uint16_t pd107_constructor_words[0x124u/2u]={
    0x2fe6,0x2fd6,0x2fc6,0xed00,0xde41,0xec18,0x2fb6,0x67d3,0x9573,0x64d3,0x906f,0x6bd3,
    0x966e,0x2fa6,0x2f96,0x2f86,0x4f22,0x7ffc,0x63e2,0x03d6,0x63e2,0x7004,0x03d6,0x7b01,
    0x63e2,0x3bc3,0x9262,0x323c,0x9061,0x324c,0x013e,0x317c,0x2212,0x375c,0x63e2,0x9259,
    0x013e,0x323c,0x324c,0x7260,0x316c,0x365c,0x2212,0x8fea,0x7404,0xe608,0x62e2,0xe500,
    0x904e,0x6323,0x013e,0x904c,0x0216,0x63e2,0x914a,0x6233,0x9046,0x022e,0x9047,0x321c,
    0x0326,0x63e2,0x913c,0x6233,0x903e,0x022e,0x321c,0x7010,0x0326,0x63e2,0x9039,0x6233,
    0x022e,0x9039,0x0326,0x64e2,0xd31e,0x430b,0x7404,0xe500,0x64e2,0x9632,0xd31b,0x430b,
    0x7428,0xeb00,0x64e2,0xe378,0x922c,0x2b3f,0x031a,0x633f,0x342c,0x343c,0xb6aa,0x0009,
    0x7b01,0x3bc3,0x8bf2,0xe400,0x60e2,0x9320,0x330c,0x334c,0x7401,0x34c3,0x8ff8,0x23d0,
    0xd20f,0x64f3,0xd30f,0x61f3,0x430b,0xe004,0xd00e,0x6102,0x611c,0xe301,0x3137,0x8d19,
    0xe900,0xa018,0xe807,0x10ac,0x6000,0x0400,0x0fe0,0x0fc0,0x0fbc,0x10a0,0x3000,0x10a4,
    0x0fc4,0x0108,0x044c,0x0f90,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x689c,0xa05f
};
static const uint16_t pd107_wrapperA_words[0xf4u/2u]={
    0x2fe6,0x0002,0x9352,0x4009,0x2fd6,0x4009,0x2fc6,0xc90f,0x4f22,0x7ff4,0x1f41,0x2f52,
    0x1f02,0x0002,0x2039,0xcbf0,0x400e,0xe700,0xd527,0xdc24,0xdd24,0xde25,0x943f,0x4c0b,
    0x66d2,0xe700,0xd524,0x2e02,0x943a,0x4c0b,0x56d1,0xe700,0xd522,0x1e01,0x9434,0x4c0b,
    0x56d2,0xe700,0xd520,0x1e02,0x942f,0x4c0b,0x56d3,0xe200,0xd31e,0x6523,0xd420,0x1e03,
    0x2322,0xd01d,0xde1d,0x2022,0x4e0b,0xe638,0x9622,0xd41d,0x4e0b,0xe500,0x961e,0xd41c,
    0x4e0b,0xe500,0xd71b,0x66f2,0xd31b,0x6573,0x430b,0x54f1,0xbf86,0x2f02,0x50f2,0x0202,
    0x930c,0xc90f,0x4008,0x4008,0x2239,0x202b,0x400e,0x60f2,0x7f0c,0x4f26,0x6cf6,0x6df6,
    0x000b,0x6ef6,0xff0f,0x0900,0x0a00,0x0a20,0x0240,0xffff,0x0000,0x0000,0x0000,0x0000,
    0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0xc000,0x0000,
    0x0000,0x0000
};
static const uint16_t pd107_wrapperB_words[0x104u/2u]={
    0x2fe6,0x0002,0x9357,0x4009,0x2fd6,0x4009,0x2fc6,0xc90f,0x4f22,0x7ff4,0x1f41,0x2f52,
    0x1f02,0x0002,0x2039,0xcbf0,0x400e,0xe700,0xd52a,0xdc27,0xdd27,0xde28,0x9444,0x4c0b,
    0x66d2,0xe700,0xd527,0x2e02,0x943f,0x4c0b,0x56d1,0xe700,0xd525,0x1e01,0x9439,0x4c0b,
    0x56d2,0xe700,0xd523,0x1e02,0x9434,0x4c0b,0x56d3,0xe200,0xd321,0x6523,0xd423,0x1e03,
    0x2322,0xd020,0xde20,0x2022,0x4e0b,0xe638,0x9627,0xd420,0x4e0b,0xe500,0x9623,0xd41f,
    0x4e0b,0xe500,0xd71e,0x66f2,0xd31e,0x6573,0x430b,0x54f1,0xbf86,0x2f02,0xd31c,0x9217,
    0x6132,0x212b,0x2312,0x0302,0x910d,0x50f2,0xc90f,0x4008,0x4008,0x2319,0x203b,0x400e,
    0x60f2,0x7f0c,0x4f26,0x6cf6,0x6df6,0x000b,0x6ef6,0xff0f,0x0900,0x0a00,0x0a20,0x0240,
    0x3000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x0000,0x0000,0x0000,0x0000,0xc000,0x0000,0x0000,0x0000,0x6920,0xa05f
};
static const uint16_t pd107_api_words[0xdcu/2u]={
    0x4f22,0x7ff0,0x1f43,0x1f52,0x1f61,0x52f3,0xd309,0x2322,0xe100,0xd209,0x2210,0xe001,
    0xd108,0x2100,0x9608,0xe500,0xd407,0xd308,0x430b,0x0009,0xe200,0x2f22,0xa01d,0x0009,
    0x04e0,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x64f2,0xe334,0x243f,0x041a,0x644f,0xd21e,0x342c,0xb01e,0x0009,0x63f2,0x4308,0xd01c,
    0xe200,0x0326,0x63f2,0x7301,0x2f32,0xe218,0x61f2,0x3123,0x8bea,0x53f1,0x2338,0x890a,
    0x53f2,0x2338,0x8907,0xe301,0xd214,0x2230,0x55f2,0x54f1,0xd313,0x430b,0x0009,0x7f10,
    0x4f26,0x000b,0x0009,0x7ffc,0x2f42,0x62f2,0xe300,0x2232,0x62f2,0xe300,0x1231,0xd10d,
    0x6212,0x2228,0x8b18,0x62f2,0xe300,0x1232,0x62f2,0xe3ff,0x1233,0x62f2,0xe300,0x1234,
    0x62f2,0xe300,0x1235,0xa017,0x0009,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
    0x0000,0x0000
};
static const struct pd107_hole pd107_entry_holes[]={{0x116,0x120},{0x124,0x134}},
    pd107_constructor_holes[]={{0x110,0x120}},pd107_wrapperA_holes[]={{0xb8,0xec},{0xf0,0xf4}},
    pd107_wrapperB_holes[]={{0xc2,0xf8},{0xfc,0x100}},pd107_api_holes[]={{0x32,0x48},{0xca,0xdc}};
/* The driver entry through its constructor call: R4 to +0xfbc and R6 to
 * +0xfc0, each rounded up to 32 bytes and given the P2 bits; then the
 * receive-slot constructor (48 slots of 1 KiB from +0xfe0, the TX banks at
 * +0x10a0, +0x10a4 and +0xfc4). */
static bool pd107_entry(const uint8_t *p,size_t n,uint32_t base,const struct kui_vmu_native_discovery *d) {
    size_t s,c;uint32_t alias,constructor;
    if(!at(d->initializer,base,n,sizeof(pd107_entry_words),&s) || (phys(d->initializer)&3u) ||
       !PD107_WORDS(p,n,s,pd107_entry_words,pd107_entry_holes) ||
       !target(p,n,base,s+4u,3u,d->manager_initial) || !target(p,n,base,s+0x16u,14u,d->manager_cell) ||
       !word_literal(p,n,base,s+0xcu,0u,0xfbcu) || !word_literal(p,n,base,s+0x30u,0u,0xfbcu) ||
       !word_literal(p,n,base,s+0x42u,0u,0xfc0u) || !word_literal(p,n,base,s+0x5cu,0u,0xfbcu) ||
       !literal(p,n,base,s+0x58u,4u,&alias) || alias!=0xa0000000u ||
       !literal(p,n,base,s+0x6eu,3u,&constructor)) return false;
    return at(constructor,base,n,sizeof(pd107_constructor_words),&c) && !(phys(constructor)&3u) &&
        PD107_WORDS(p,n,c,pd107_constructor_words,pd107_constructor_holes) &&
        target(p,n,base,c+8u,14u,d->manager_cell) &&
        word_literal(p,n,base,c+0x14u,0u,0x10acu) && word_literal(p,n,base,c+0x34u,2u,0xfe0u) &&
        word_literal(p,n,base,c+0x38u,0u,0xfc0u) && word_literal(p,n,base,c+0x60u,0u,0xfbcu) &&
        word_literal(p,n,base,c+0x66u,0u,0x10a0u) && word_literal(p,n,base,c+0x74u,0u,0x10a4u) &&
        word_literal(p,n,base,c+0x92u,0u,0xfc4u);
}
/* timers() with pd 1.07's TMU1 registration as a second accepted witness:
 * the handler at +0 (R2), 0x244 at +4 (R0), the callback at +8 (R3) and its
 * argument at +12 (R2), 0xb0 bytes before the dispatcher. The dispatchers
 * are today's. TMU2's registration sits where today's does (0x52 after its
 * dispatcher) with its loads reordered: the handler at +2 (R3), 0x248 at +4
 * (R0), the callback at +8 (R2) and its argument at +10 (R3). */
static bool pd107_timer1_registration(const uint8_t *p,size_t n,uint32_t base,size_t handler,
    uint32_t callback,uint32_t argument) {
    static const struct witness one[]={{2,0x0122},{6,0x0126},{10,0x2352},{14,0x2262}};
    uint32_t entry;
    if(handler>n || n-handler<36u || handler<0xb0u) return false;
    const size_t s=handler-0xb0u;
    return word_literal(p,n,base,s+4u,0u,0x244u) && literal(p,n,base,s,2u,&entry) && ram(entry,2u,2u) &&
        phys(entry)==phys(base+(uint32_t)handler) && WORDS(p,n,s,one) &&
        exact_literal(p,n,base,s+8u,3u,callback) && exact_literal(p,n,base,s+12u,2u,argument);
}
static bool pd107_timer2_registration(const uint8_t *p,size_t n,uint32_t base,size_t handler,
    uint32_t callback,uint32_t argument) {
    static const struct witness two[]={{0,0x0222},{6,0x0236},{12,0x2242},{14,0x2352}};
    uint32_t entry;
    if(handler>n || n-handler<0x62u) return false;
    const size_t s=handler+0x52u;
    return word_literal(p,n,base,s+4u,0u,0x248u) && literal(p,n,base,s+2u,3u,&entry) && ram(entry,2u,2u) &&
        phys(entry)==phys(base+(uint32_t)handler) && WORDS(p,n,s,two) &&
        exact_literal(p,n,base,s+8u,2u,callback) && exact_literal(p,n,base,s+10u,3u,argument);
}
static bool pd107_timers(const uint8_t *p,size_t n,uint32_t base,uint32_t *one,uint32_t *two) {
    static const struct witness w[]={{2,0x6030},{6,0x2300},{10,0xe3df},{12,0x6241},{14,0x2239},{16,0x2421},
        {20,0x6141},{22,0x2129},{24,0x2411},{30,0x6012},{32,0x402b},{34,0x6432}};
    unsigned counts[2]={0,0};uint32_t chosen[2]={0,0};
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=36u,2u,KUI_SCAN_D3XX,p,n,(u16(p+s)&0xff00u)==0xd300u) {
        if((u16(p+s)&0xff00u)!=0xd300u || u16(p+s+2u)!=0x6030u) continue;
        if(!WORDS(p,n,s,w)) continue;
        uint32_t tstr,tcr,callback,arg;
        if(!literal(p,n,base,s,3u,&tstr) || tstr!=0xffd80004u || !literal(p,n,base,s+8u,4u,&tcr) ||
           !word_literal(p,n,base,s+18u,2u,0xfeffu) || !literal(p,n,base,s+26u,1u,&callback) ||
           !literal(p,n,base,s+28u,3u,&arg) || !ram(callback,8u,4u) || arg!=callback+4u) continue;
        unsigned i;
        if(u16(p+s+4u)==0xc9fdu && tcr==0xffd8001cu) i=0u;
        else if(u16(p+s+4u)==0xc9fbu && tcr==0xffd80028u) i=1u;
        else continue;
        if(!timer_registration(p,n,base,s,i,callback,arg) &&
           !(i==0u?pd107_timer1_registration(p,n,base,s,callback,arg):
                   pd107_timer2_registration(p,n,base,s,callback,arg))) continue;
        chosen[i]=callback;++counts[i];
    }
    if(counts[0]!=1u || counts[1]!=1u || overlaps(chosen[0],8u,chosen[1],8u)) return false;
    *one=chosen[0];*two=chosen[1];return true;
}
static bool pd107_from_bound(const void *image,size_t n,
    const struct kui_vmu_native_discovery *d,struct kui_vmu_native_layout *out,bool d2,uint32_t *rule) {
    const uint8_t *p=image;uint32_t base=d->load_address,applied=0u;
    if(!kui_vmu_native_pd107(d->family) || !pd107_entry(p,n,base,d)) return false;
    /* The wrapper, version A or B (B sets 0x3000 in A05F6920 after the
     * call, its pool 0xc later): IRQs masked, then the entry called with the
     * caller's R4 as TX, its R5 as RX and the capacity 0xc000 in R7. */
    unsigned found=0;size_t wrapper=0;
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=sizeof(pd107_wrapperA_words),4u,KUI_SCAN_2FE6,p,n,u16(p+s)==0x2fe6u) {
        if(u16(p+s)!=0x2fe6u || u16(p+s+2u)!=0x0002u) continue;
        const bool b=u16(p+s+4u)==0x9357u;
        uint32_t capacity;
        if(!(b?PD107_WORDS(p,n,s,pd107_wrapperB_words,pd107_wrapperB_holes):
               PD107_WORDS(p,n,s,pd107_wrapperA_words,pd107_wrapperA_holes)) ||
           !word_literal(p,n,base,s+4u,3u,0xff0fu) ||
           !literal(p,n,base,s+0x7cu,7u,&capacity) || capacity!=0xc000u ||
           !target(p,n,base,s+0x80u,3u,d->initializer) ||
           (b && !exact_literal(p,n,base,s+0x8cu,3u,0xa05f6920u))) continue;
        wrapper=s;if(++found>1u) return false;
    }
    if(found!=1u) return false;
    /* The API: where its R5 and R6 are not zero, it calls the wrapper with
     * R4 = its R6 and R5 = its R5. */
    found=0;size_t api_site=0;
    KUI_SCAN_FOR(size_t,s,0,s<n && n-s>=sizeof(pd107_api_words),4u,KUI_SCAN_4F22,p,n,u16(p+s)==0x4f22u) {
        if(u16(p+s)!=0x4f22u || u16(p+s+2u)!=0x7ff0u || !PD107_WORDS(p,n,s,pd107_api_words,pd107_api_holes) ||
           !word_literal(p,n,base,s+0x1cu,6u,0x4e0u) ||
           !target(p,n,base,s+0x88u,3u,base+(uint32_t)wrapper)) continue;
        api_site=s;if(++found>1u) return false;
    }
    if(found!=1u) return false;
    /* Today's first root form: exactly one call of the API with literal R5
     * (RX) and R6 (TX) and mode zero, raw buffers 4-aligned and TX 0xc020
     * bytes after RX. */
    struct kui_vmu_native_layout r={0};uint32_t rx=0,tx=0;found=0;
    KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu ||
           !uniform_root(p,n,base,s,base+(uint32_t)api_site,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
#if KUI_NATIVE_LAYOUT_RULES
    /* Layout rule D2 (docs/cdda-early-sdk-pd107-round-4-spec.md 3.5): only
     * where the first form found no root, and only when the caller asks for
     * D1 and D2. The same loop with D2's root form; exactly one root. The
     * tests after it stay. */
    if(!found && d2) KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu ||
           !uniform_store_root(p,n,base,s,base+(uint32_t)api_site,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;applied=KUI_VMU_NATIVE_LAYOUT_RULE_D2;if(++found>1u) return false;
    }
#else
    (void)d2;
#endif
    if(found!=1u || !ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u) || tx-rx!=0xc020u) return false;
    r.version=1u;r.bytes=sizeof(r);r.initializer=d->initializer;r.initializer_wrapper=base+(uint32_t)wrapper;
    r.rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;r.inputs=1u;r.input_values[0]=rx;r.indices[0]=tx;
    r.rx_base=((rx+31u)&~31u)|0xa0000000u;r.tx_base=((tx+31u)&~31u)|0xa0000000u;
    for(unsigned i=0;i<48u;i++) r.rx_slots[i]=r.rx_base+1024u*i;
    /* No light-gun flag: gun_flag stays 0. */
    if(!pd107_timers(p,n,base,&r.timer1_callback,&r.timer2_callback)) return false;
    bool infile;
    if(!source_buffers(p,n,d,&r,&infile)) return false;
    r.version=infile?KUI_VMU_NATIVE_LAYOUT_INFILE_VERSION:KUI_VMU_NATIVE_LAYOUT_VERSION;
    if(rule) *rule=applied;
    *out=r;return true;
}
#endif
#if KUI_NATIVE_PD202_DISCOVERY
#include "vmu_native_layout_pd202.inc"
#endif
static bool main_ram_object(uintptr_t address,size_t bytes,uint32_t *physical) {
#if UINTPTR_MAX > UINT32_MAX
    if(address>UINT32_MAX) return false;
#endif
    uint32_t a=(uint32_t)address,area=a&0xe0000000u,p=phys(a);
    if((area!=0u && area!=0x80000000u && area!=0xa0000000u) ||
       p<0x0c000000u || p>=0x0d000000u || bytes>0x0d000000u-p) return false;
    *physical=p;return true;
}
static bool object_overlap(const void *a,size_t an,const void *b,size_t bn) {
    uintptr_t ap=(uintptr_t)a,bp=(uintptr_t)b;
    if(ap<bp+bn && bp<ap+an) return true;
    uint32_t ar,br;
    return main_ram_object(ap,an,&ar) && main_ram_object(bp,bn,&br) && ar<br+bn && br<ar+an;
}
static bool layout_arguments(const void *image,size_t n,
    const struct kui_vmu_native_discovery *d,struct kui_vmu_native_layout *out) {
    return image && d && out && n>=0x300u && n<=0xc00000u &&
        (uintptr_t)image<=UINTPTR_MAX-n && (uintptr_t)d<=UINTPTR_MAX-sizeof(*d) &&
        (uintptr_t)out<=UINTPTR_MAX-sizeof(*out) &&
        !object_overlap(image,n,out,sizeof(*out)) && !object_overlap(d,sizeof(*d),out,sizeof(*out));
}
#if KUI_NATIVE_EARLY_SDK_DISCOVERY
bool kui_vmu_native_discover_layout_pd109(const void *image,size_t n,uint32_t load,
    struct kui_vmu_native_discovery *driver,struct kui_vmu_native_layout *out,
    const struct kui_sha256_prefix *source) {
    if(!layout_arguments(image,n,driver,out) || object_overlap(image,n,driver,sizeof(*driver))) return false;
    struct kui_vmu_native_discovery fresh;
    struct kui_vmu_native_layout layout;
    if(kui_vmu_native_discover_pd109(image,n,load,&fresh,source)!=KUI_VMU_NATIVE_RESOLVED ||
       !pd109_from_bound(image,n,&fresh,&layout)) return false;
    *driver=fresh;*out=layout;return true;
}
#endif
#if KUI_NATIVE_PD107_DISCOVERY
bool kui_vmu_native_discover_layout_pd107(const void *image,size_t n,uint32_t load,
    struct kui_vmu_native_discovery *driver,struct kui_vmu_native_layout *out,
    const struct kui_sha256_prefix *source,uint32_t rules,uint32_t *rule) {
    if(!layout_arguments(image,n,driver,out) || object_overlap(image,n,driver,sizeof(*driver))) return false;
    struct kui_vmu_native_discovery fresh;
    struct kui_vmu_native_layout layout;uint32_t applied=0u;
    if(kui_vmu_native_discover_pd107(image,n,load,&fresh,source)!=KUI_VMU_NATIVE_RESOLVED ||
       !pd107_from_bound(image,n,&fresh,&layout,(rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12)!=0u,&applied)) return false;
    if(rule) *rule=applied;
    *driver=fresh;*out=layout;return true;
}
#endif
#if KUI_NATIVE_PD202_DISCOVERY
bool kui_vmu_native_discover_layout_pd202(const void *image,size_t n,uint32_t load,
    struct kui_vmu_native_discovery *driver,struct kui_vmu_native_layout *out,
    const struct kui_sha256_prefix *source) {
    if(!layout_arguments(image,n,driver,out) || object_overlap(image,n,driver,sizeof(*driver))) return false;
    struct kui_vmu_native_discovery fresh;
    struct kui_vmu_native_layout layout;
    if(kui_vmu_native_discover_pd202(image,n,load,&fresh,source)!=KUI_VMU_NATIVE_RESOLVED ||
       !pd202_from_bound(image,n,&fresh,&layout)) return false;
    *driver=fresh;*out=layout;return true;
}
#endif
bool kui_vmu_native_layout_discover(const void *image,size_t n,
    const struct kui_vmu_native_discovery *d,struct kui_vmu_native_layout *out) {
    if(!layout_arguments(image,n,d,out)) return false;
    memset(out,0,sizeof(*out));
    return kui_vmu_native_discovery_cache_valid(d,image,n,d->load_address) &&
        layout_from_bound(image,n,d,out LAYOUT_RULES_ARG(0u) LAYOUT_RULES_ARG(NULL));
}
#if KUI_NATIVE_LAYOUT_RULES
bool kui_vmu_native_discover_layout_rules(const void *image,size_t n,uint32_t load,
    struct kui_vmu_native_discovery *driver,struct kui_vmu_native_layout *out,
    const struct kui_sha256_prefix *source,uint32_t rules,uint32_t *rule) {
    uint32_t applied=0u;
    if(rule) *rule=0u;
#elif !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
bool kui_vmu_native_discover_layout_prefixed(const void *image,size_t n,uint32_t load,
    struct kui_vmu_native_discovery *driver,struct kui_vmu_native_layout *out,
    const struct kui_sha256_prefix *source) {
#else
bool kui_vmu_native_discover_layout(const void *image,size_t n,uint32_t load,
    struct kui_vmu_native_discovery *driver,struct kui_vmu_native_layout *out) {
#endif
    if(!layout_arguments(image,n,driver,out) || object_overlap(image,n,driver,sizeof(*driver))) return false;
    memset(driver,0,sizeof(*driver));memset(out,0,sizeof(*out));
    struct kui_vmu_native_discovery fresh;
    struct kui_vmu_native_layout layout;
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
    enum kui_vmu_native_discovery_result result=kui_vmu_native_discover_prefixed(image,n,load,&fresh,source);
#else
    enum kui_vmu_native_discovery_result result=kui_vmu_native_discover(image,n,load,&fresh);
#endif
    if(result!=KUI_VMU_NATIVE_RESOLVED ||
       !layout_from_bound(image,n,&fresh,&layout LAYOUT_RULES_ARG(rules) LAYOUT_RULES_ARG(&applied))) return false;
#if KUI_NATIVE_LAYOUT_RULES
    if(rule) *rule=applied;
#endif
    *driver=fresh;*out=layout;return true;
}
#if KUI_NATIVE_LAYOUT_RULES
bool kui_vmu_native_discover_layout_prefixed(const void *image,size_t n,uint32_t load,
    struct kui_vmu_native_discovery *driver,struct kui_vmu_native_layout *out,
    const struct kui_sha256_prefix *source) {
    return kui_vmu_native_discover_layout_rules(image,n,load,driver,out,source,0u,NULL);
}
#endif

#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
bool kui_vmu_native_discover_layout(const void *image,size_t n,uint32_t load,
    struct kui_vmu_native_discovery *driver,struct kui_vmu_native_layout *out) {
    return kui_vmu_native_discover_layout_prefixed(image,n,load,driver,out,NULL);
}
#endif
static bool bind_failure(struct kui_vmu_native_layout_diagnostic *diag,uint32_t code,
    uint32_t address,uint32_t value,uint32_t expected) {
    if(diag) *diag=(struct kui_vmu_native_layout_diagnostic){code,address,value,expected};
    return false;
}
/* What a program adds to a raw buffer pointer before it masks it with ~31:
 * 31, so up; pd 2.02's root masks alone, so down (docs/cdda-cleopatra-study.md
 * 1.2: MOV #-32, then AND). */
#define RAW_ROUND(d) (kui_vmu_native_pd202((d)->family)?0u:31u)
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
/* Repeat the same four reads after checking the manager and all 48 slots.
 * The first pass admits only exact matches, so no mutable snapshot is needed. */
static bool computed_inputs(const struct kui_vmu_native_layout *l,kui_vmu_native_runtime_read read,
    void *context,struct kui_vmu_native_layout_diagnostic *diag,bool recheck) {
    uint32_t address[4],expected[4];
    kui_native_airforce_inputs(l,address,expected);
    for(unsigned i=0;i<4u;i++) {
        uint32_t value=0u;
        bool ok=read(context,address[i],4u,&value);
        if(!ok || value!=expected[i])
            return bind_failure(diag,recheck?KUI_VMU_LAYOUT_BIND_INPUT_CHANGED:
                ok?KUI_VMU_LAYOUT_BIND_INPUT_VALUE:KUI_VMU_LAYOUT_BIND_INPUT_READ,
                address[i],value,expected[i]);
    }
    return true;
}
#endif
bool kui_vmu_native_layout_bind_checked(const struct kui_vmu_native_layout *l,const struct kui_vmu_native_discovery *d,
    kui_vmu_native_runtime_read read,void *context,struct kui_vmu_native_runtime_config *out,
    struct kui_vmu_native_layout_diagnostic *diag) {
    if(diag) memset(diag,0,sizeof(*diag));
    if(!l || !d || !read || !out) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_ARGUMENT,0u,0u,1u);
#define SCHEMA(field,want) do {uint32_t expect=(want);if((field)!=expect) \
    return bind_failure(diag,KUI_VMU_LAYOUT_BIND_SCHEMA,(uint32_t)(uintptr_t)&(field),(field),expect);} while(0)
#define SPAN(address,bytes,align) do {if(!ram((address),(bytes),(align))) \
    return bind_failure(diag,KUI_VMU_LAYOUT_BIND_SPAN,(address),(bytes),(align));} while(0)
    bool infile=l->version==KUI_VMU_NATIVE_LAYOUT_INFILE_VERSION;
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
    const bool computed=l->version==KUI_VMU_NATIVE_LAYOUT_COMPUTED_VERSION && kui_native_airforce_pair(l,d);
    const uint32_t uniform_span=computed?0x3cu:4u;
    if(l->version!=KUI_VMU_NATIVE_LAYOUT_VERSION && !infile && !computed)
#else
#define uniform_span 4u
    if(l->version!=KUI_VMU_NATIVE_LAYOUT_VERSION && !infile)
#endif
        return bind_failure(diag,KUI_VMU_LAYOUT_BIND_SCHEMA,(uint32_t)(uintptr_t)&l->version,l->version,KUI_VMU_NATIVE_LAYOUT_VERSION);
    SCHEMA(l->bytes,sizeof(*l));SCHEMA(d->version,1u);SCHEMA(d->bytes,sizeof(*d));
    if(!kui_vmu_native_family_valid(d->family)) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_SCHEMA,
        (uint32_t)(uintptr_t)&d->family,d->family,KUI_VMU_NATIVE_FAMILY_UNIFORM_V1);
    SCHEMA(d->requirements,KUI_VMU_NATIVE_REQUIREMENTS);
    SCHEMA(out->version,1u);SCHEMA(out->bytes,sizeof(*out));SCHEMA(out->lease_header_bytes,32u);
    bool uniform=l->rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48;
    if(l->rx_layout>KUI_VMU_NATIVE_RX_EXPLICIT48)
        return bind_failure(diag,KUI_VMU_LAYOUT_BIND_SCHEMA,0u,l->rx_layout,KUI_VMU_NATIVE_RX_EXPLICIT48);
    SCHEMA(l->inputs,LAYOUT_INPUTS(d,l,uniform));
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    uint32_t rx=l->input_values[0],tx=l->indices[0];
    if(uniform && uefa_image(d)) {
        SCHEMA(l->initializer_call,0x8c0d6f72u);
        SCHEMA(l->input_array,0x8c0d6ea8u);SCHEMA(l->index_array,0x8c0d7094u);
        SCHEMA(l->input_values[0],0x8c1b4504u);SCHEMA(l->indices[0],0xc040u);
        tx+=rx;rx+=32u;
    }
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
    const struct register_root *const held=uniform?register_root_image(d):NULL;
    if(held) {
        SCHEMA(l->initializer_call,d->load_address+register_root_call(held));
        SCHEMA(l->input_array,held->rx_at);SCHEMA(l->index_array,held->tx_at);
        SCHEMA(l->input_values[0],held->rx);SCHEMA(l->indices[0],held->tx);
        tx+=rx;rx+=held->add;
    }
#endif
    SCHEMA(l->rx_base,(((uniform?rx:l->input_array)+RAW_ROUND(d))&~31u)|0xa0000000u);
    if(uniform) {SCHEMA(l->tx_base,((tx+RAW_ROUND(d))&~31u)|0xa0000000u);}
#else
    SCHEMA(l->rx_base,(((uniform?l->input_values[0]:l->input_array)+RAW_ROUND(d))&~31u)|0xa0000000u);
    if(uniform) {SCHEMA(l->tx_base,((l->indices[0]+RAW_ROUND(d))&~31u)|0xa0000000u);}
#endif
    SPAN(d->load_address,d->image_bytes,4u);SPAN(d->manager_cell,4u,4u);SPAN(d->lock_cell,5u,4u);
    SPAN(out->lease_address,out->lease_bytes,32u);
    SPAN(out->lease_address-out->lease_header_bytes,out->lease_bytes+out->lease_header_bytes,1u);
    SPAN(l->input_array,l->inputs*4u,4u);SPAN(l->tx_base,2u*KUI_NATIVE_TX_STRIDE(l->inputs),32u);SPAN(d->manager_initial,0x1100u,4u);
#if KUI_NATIVE_EXIT_RULE_FORMS
    /* Round 3 (docs/cdda-groups-b-d-after-e1-study.md, "The spec", commit
     * 7): the uniform form's two raw buffers may have any alignment (layout
     * rule D3). Their bases above stay the SDK's rounding of them, and their
     * spans stay 0xc020 and 0x6020 bytes of RAM. */
#define RAW_ALIGNMENT 1u
#else
#define RAW_ALIGNMENT 4u
#endif
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    if(uniform) {SPAN(l->index_array,uniform_span,4u);SPAN(rx,0xc020u,RAW_ALIGNMENT);
        SPAN(tx,0x6020u,RAW_ALIGNMENT);}
#else
    if(uniform) {SPAN(l->index_array,uniform_span,4u);SPAN(l->input_values[0],0xc020u,RAW_ALIGNMENT);
        SPAN(l->indices[0],0x6020u,RAW_ALIGNMENT);}
#endif
#undef RAW_ALIGNMENT
    /* docs/cdda-early-sdk-spec.md 3.5: pd 1.09 has no light-gun flag. */
    if(kui_vmu_native_has_gun(d->family)) {SPAN(l->gun_flag,4u,4u);}
    SPAN(l->timer1_callback,8u,4u);SPAN(l->timer2_callback,8u,4u);
    if(infile && !uniform) {SPAN(l->index_array,l->inputs*4u,4u);}
#undef SPAN
#undef SCHEMA
    uint32_t guard=out->lease_address-out->lease_header_bytes,guard_bytes=out->lease_bytes+out->lease_header_bytes;
    bool tx_inside,any_inside;
    if(!ring_image_location(d->load_address,d->image_bytes,l->tx_base,2u*KUI_NATIVE_TX_STRIDE(l->inputs),&tx_inside) ||
       (tx_inside && !infile))
        return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,l->tx_base,d->load_address,d->image_bytes);
    any_inside=tx_inside;
    enum {BLOCK_TX=1,BLOCK_IMAGE=4};
    const uint32_t blocked[][2]={{guard,guard_bytes},{l->tx_base,2u*KUI_NATIVE_TX_STRIDE(l->inputs)},{d->manager_initial,0x1100u},{d->lock_cell,5u},
        {d->load_address,d->image_bytes},{l->gun_flag,kui_vmu_native_has_gun(d->family)?4u:0u},
        {l->timer1_callback,8u},{l->timer2_callback,8u},{d->manager_cell,4u}};
    for(unsigned j=0;j<sizeof(blocked)/sizeof(blocked[0]);j++)
        if(j!=BLOCK_TX && !(j==BLOCK_IMAGE && infile && tx_inside) &&
           overlaps(l->tx_base,2u*KUI_NATIVE_TX_STRIDE(l->inputs),blocked[j][0],blocked[j][1]))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,l->tx_base,blocked[j][0],blocked[j][1]);
    /* The reviewed caller passes the original 4-byte-aligned immutable
     * pointer array. The SDK stores an aligned alias in fc8, but its loop
     * still reads the original saved R5, not the fc8 alias. */
    uint32_t array_offset=phys(l->input_array)-phys(d->load_address);
    if(phys(l->input_array)<phys(d->load_address) || array_offset>d->image_bytes ||
       l->inputs*4u>d->image_bytes-array_offset)
        return bind_failure(diag,KUI_VMU_LAYOUT_BIND_ARRAY_LOCATION,l->input_array,array_offset,d->image_bytes);
    for(unsigned j=0;j<sizeof(blocked)/sizeof(blocked[0]);j++)
        if(j!=BLOCK_IMAGE && overlaps(l->input_array,l->inputs*4u,blocked[j][0],blocked[j][1]))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_ARRAY_CONFLICT,l->input_array,blocked[j][0],blocked[j][1]);
    if(infile && !uniform) {
        uint32_t offset=phys(l->index_array)-phys(d->load_address);
        if(phys(l->index_array)<phys(d->load_address) || offset>d->image_bytes ||
           l->inputs*4u>d->image_bytes-offset)
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_ARRAY_LOCATION,l->index_array,offset,d->image_bytes);
        for(unsigned j=0;j<sizeof(blocked)/sizeof(blocked[0]);j++)
            if(j!=BLOCK_IMAGE && overlaps(l->index_array,l->inputs*4u,blocked[j][0],blocked[j][1]))
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_ARRAY_CONFLICT,l->index_array,blocked[j][0],blocked[j][1]);
    }
    struct kui_vmu_native_runtime_config c=*out;
    c.rx_layout=l->rx_layout;c.rx_base=l->rx_base;c.gun_flag=l->gun_flag;
    c.timer1_callback=l->timer1_callback;c.timer2_callback=l->timer2_callback;memset(c.rx_slots,0,sizeof(c.rx_slots));
    uint32_t raw[24]={0};
    if(uniform) {
        bool rx_inside;
        if(!ring_image_location(d->load_address,d->image_bytes,l->rx_base,0xc000u,&rx_inside) ||
           (rx_inside && !infile))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,l->rx_base,d->load_address,d->image_bytes);
        any_inside|=rx_inside;
        if(overlaps(l->rx_base,0xc000u,l->input_array,4u) || overlaps(l->rx_base,0xc000u,l->index_array,uniform_span))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,l->rx_base,l->input_array,4u);
        uint32_t offset=phys(l->index_array)-phys(d->load_address);
        if(phys(l->index_array)<phys(d->load_address) || offset>d->image_bytes || d->image_bytes-offset<uniform_span)
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_ARRAY_LOCATION,l->index_array,offset,d->image_bytes);
        for(unsigned j=0;j<sizeof(blocked)/sizeof(blocked[0]);j++) {
            if(j!=BLOCK_IMAGE && overlaps(l->index_array,uniform_span,blocked[j][0],blocked[j][1]))
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_ARRAY_CONFLICT,l->index_array,blocked[j][0],blocked[j][1]);
            if(!(j==BLOCK_IMAGE && infile && rx_inside) && overlaps(l->rx_base,0xc000u,blocked[j][0],blocked[j][1]))
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,l->rx_base,blocked[j][0],blocked[j][1]);
        }
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
        if(computed) {
            if(!computed_inputs(l,read,context,diag,false))return false;
        } else
#else
#undef uniform_span
#endif
        {
            if(!read(context,l->input_array,4u,&raw[0]))
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INPUT_READ,l->input_array,0u,l->input_values[0]);
            if(raw[0]!=l->input_values[0])
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INPUT_VALUE,l->input_array,raw[0],l->input_values[0]);
            if(!read(context,l->index_array,4u,&raw[1]))
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INPUT_READ,l->index_array,0u,l->indices[0]);
            if(raw[1]!=l->indices[0])
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INPUT_VALUE,l->index_array,raw[1],l->indices[0]);
        }
        for(unsigned i=0;i<48u;i++) c.rx_slots[i]=l->rx_base+1024u*i;
    } else for(unsigned i=0;i<l->inputs;i++) {
        if(l->indices[i]>=24u) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INDEX,l->index_array+4u*i,l->indices[i],24u);
        for(unsigned j=0;j<i;j++) if(l->indices[i]==l->indices[j])
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INDEX,l->index_array+4u*i,l->indices[i],l->indices[j]);
#if defined(KUI_NATIVE_GGX6) && KUI_NATIVE_GGX6
#define INDEX_READ_AGAIN(inputs) ((inputs)!=12u)
#elif defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
#define INDEX_READ_AGAIN(inputs) ((inputs)==13u)
#endif
#ifdef INDEX_READ_AGAIN
        /* Thirteen or six: the index as well, in the running game. */
        if(INDEX_READ_AGAIN(l->inputs)) {
            uint32_t index=0u;
            if(!read(context,l->index_array+4u*i,4u,&index) || index!=l->indices[i])
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INDEX,l->index_array+4u*i,index,l->indices[i]);
        }
#endif
        if(!read(context,l->input_array+4u*i,4u,&raw[i]))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INPUT_READ,l->input_array+4u*i,0u,l->input_values[i]);
        if(raw[i]!=l->input_values[i])
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INPUT_VALUE,l->input_array+4u*i,raw[i],l->input_values[i]);
        if(!ram(raw[i],0x820u,4u)) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_SPAN,raw[i],0x820u,4u);
        uint32_t buffer=((raw[i]+31u)&~31u)|0xa0000000u;
        if(!ram(buffer,0x800u,32u)) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_SPAN,buffer,0x800u,32u);
        bool rx_inside;
        if(!ring_image_location(d->load_address,d->image_bytes,buffer,0x800u,&rx_inside) || (rx_inside && !infile))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,buffer,d->load_address,d->image_bytes);
        any_inside|=rx_inside;
        for(unsigned j=0;j<sizeof(blocked)/sizeof(blocked[0]);j++)
            if(!(j==BLOCK_IMAGE && infile && rx_inside) && overlaps(buffer,0x800u,blocked[j][0],blocked[j][1]))
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,buffer,blocked[j][0],blocked[j][1]);
        if(overlaps(buffer,0x800u,l->input_array,l->inputs*4u))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,buffer,l->input_array,l->inputs*4u);
        if(infile && overlaps(buffer,0x800u,l->index_array,l->inputs*4u))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,buffer,l->index_array,l->inputs*4u);
        for(unsigned j=0;j<i;j++) if(overlaps(buffer,0x800u,c.rx_slots[l->indices[j]],0x800u))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT,buffer,c.rx_slots[l->indices[j]],0x800u);
        c.rx_slots[l->indices[i]]=buffer;c.rx_slots[l->indices[i]+24u]=buffer+0x400u;
    }
    if(infile && !any_inside)
        return bind_failure(diag,KUI_VMU_LAYOUT_BIND_SCHEMA,(uint32_t)(uintptr_t)&l->version,l->version,KUI_VMU_NATIVE_LAYOUT_VERSION);
    /* docs/cdda-early-sdk-spec.md 3.5: pd 1.09's offsets are 8 lower. */
    const uint32_t shift=kui_vmu_native_manager_shift(d->family);
    for(unsigned i=0;i<48u;i++) if(c.rx_slots[i]!=l->rx_slots[i])
        return bind_failure(diag,KUI_VMU_LAYOUT_BIND_SLOT_PROVENANCE,d->manager_initial+0xfe8u-shift+4u*i,c.rx_slots[i],l->rx_slots[i]);
    uint32_t value;
    if(!read(context,d->manager_cell,4u,&value)) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_MANAGER_READ,d->manager_cell,0u,d->manager_initial);
    if(!ram(value,0x1100u,4u) || phys(value)!=phys(d->manager_initial))
        return bind_failure(diag,KUI_VMU_LAYOUT_BIND_MANAGER_VALUE,d->manager_cell,value,d->manager_initial);
    uint32_t manager=value;
    if(!read(context,manager+0xfc4u-shift,4u,&value)) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_TX_READ,manager+0xfc4u-shift,0u,l->tx_base);
    if(value!=l->tx_base) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_TX_VALUE,manager+0xfc4u-shift,value,l->tx_base);
    if(!read(context,manager+0xfc8u-shift,4u,&value)) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_RX_READ,manager+0xfc8u-shift,0u,l->rx_base);
    if(value!=l->rx_base) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_RX_VALUE,manager+0xfc8u-shift,value,l->rx_base);
    for(unsigned i=0;i<48u;i++) {
        uint32_t address=manager+0xfe8u-shift+4u*i;
        if(!read(context,address,4u,&value)) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_SLOT_READ,address,0u,c.rx_slots[i]);
        if(value!=c.rx_slots[i]) return bind_failure(diag,KUI_VMU_LAYOUT_BIND_SLOT_VALUE,address,value,c.rx_slots[i]);
    }
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
    if(computed) {
        if(!computed_inputs(l,read,context,diag,true))return false;
    } else
#endif
    {
        for(unsigned i=0;i<l->inputs;i++) {
            value=0u;
            if(!read(context,l->input_array+4u*i,4u,&value) || value!=raw[i])
                return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INPUT_CHANGED,l->input_array+4u*i,value,raw[i]);
        }
        if(uniform && (!read(context,l->index_array,4u,&value) || value!=raw[1]))
            return bind_failure(diag,KUI_VMU_LAYOUT_BIND_INPUT_CHANGED,l->index_array,value,raw[1]);
    }
    *out=c;return true;
}
bool kui_vmu_native_layout_bind(const struct kui_vmu_native_layout *l,const struct kui_vmu_native_discovery *d,
    kui_vmu_native_runtime_read read,void *context,struct kui_vmu_native_runtime_config *out) {
    return kui_vmu_native_layout_bind_checked(l,d,read,context,out,NULL);
}
