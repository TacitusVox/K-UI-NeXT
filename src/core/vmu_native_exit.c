/* SPDX-License-Identifier: GPL-3.0-only */
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
#include "kui/native_v8j.h"
#include "kui/hash.h"
#endif
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_patch.h"
#include "kui/native_scan_index.h"
#include "kui/vmu_native_terminal_dispatch.h"
#include <string.h>
/* An argument, a value or an expression that only K-UI's second pass has
 * (KUI_NATIVE_EXIT_RULES). Without it each expands to today's text. */
#if KUI_NATIVE_EXIT_RULES
#define EXIT_RULES_PARAM(declaration) ,declaration
#define EXIT_RULES_VALUE(value) ,value
#define EXIT_RULES_PICK(rules_text,today_text) rules_text
/* The data-word proof pass (docs/cdda-data-word-proof.md) runs every
 * interior scan of its check with the island proof. */
#define EXIT_NO_INTERIORS(islands) \
    ((islands)?kui_vmu_native_patch_no_interiors_islands:kui_vmu_native_patch_no_interiors)
#define EXIT_NO_INTERIOR(islands) \
    ((islands)?kui_vmu_native_patch_no_interior_islands:kui_vmu_native_patch_no_interior)
/* Census data words (docs/cdda-groups-b-d-after-e1-study.md, "The spec"):
 * in the data-word proof's pass only, a census load at a position no shape
 * owns is skipped when the literal island proof holds that halfword as data
 * (its alignment halfword may also be 0xffff, for this question only). Every
 * census refuses through EXIT_CENSUS_REFUSE. K-UI withdraws the rule by
 * KUI_NATIVE_EXIT_CENSUS_DATA_WORDS 0, with no new reader. */
#ifndef KUI_NATIVE_EXIT_CENSUS_DATA_WORDS
#define KUI_NATIVE_EXIT_CENSUS_DATA_WORDS 1
#endif
static bool exit_census_data(const uint8_t *p,size_t bytes,uint32_t load,size_t at,bool islands) {
    return KUI_NATIVE_EXIT_CENSUS_DATA_WORDS && islands &&
        kui_vmu_native_patch_island_data(p,bytes,load,(uint32_t)at);
}
#define EXIT_CENSUS_REFUSE(at,refusal) {if(exit_census_data(p,bytes,load,(at),islands)) continue;return refusal;}
#else
#define EXIT_CENSUS_REFUSE(at,refusal) return refusal
#define EXIT_NO_INTERIORS(islands) kui_vmu_native_patch_no_interiors
#define EXIT_NO_INTERIOR(islands) kui_vmu_native_patch_no_interior
#define EXIT_RULES_PARAM(declaration)
#define EXIT_RULES_VALUE(value)
#define EXIT_RULES_PICK(rules_text,today_text) today_text
#endif
/* Round B2 (docs/cdda-b2-build.md): South Park Rally (US)'s own start-up loads
 * the boot entry once more. The two censuses of the early pair pass by that
 * one load, at `start`; SIZE_MAX names none. K-UI's build only. */
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
#define EXIT_START_PARAM(declaration) ,declaration
#define EXIT_START_VALUE(value) ,value
#define EXIT_START_LOAD(at) ((at)==start)
#else
#define EXIT_START_PARAM(declaration)
#define EXIT_START_VALUE(value)
#define EXIT_START_LOAD(at) false
#endif
/* What the last interior scan may run beside the ordinary proof: the two
 * pools of MagForce Racing (US), or those of Virtual-On (US). K-UI's build
 * only. */
#if KUI_NATIVE_EXIT_RULES
enum {EXIT_POOLS_ONE,EXIT_POOLS_PAIR,EXIT_POOLS_HALF};
#endif
#if KUI_NATIVE_EXIT_RULES && (KUI_NATIVE_ISLAND_PAIR || (defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA))
#define EXIT_POOLS_PARAM ,unsigned pools
#define EXIT_POOLS_VALUE(value) ,value
#else
#define EXIT_POOLS_PARAM
#define EXIT_POOLS_VALUE(value)
#endif
struct witness {uint16_t at,word;};
#if KUI_NATIVE_STAGE_FAST_SCAN
#include "kui/native_scan_bytes.h"
#define u16 kui_native_scan_le16
#define u32 kui_native_scan_le32
#else
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p) {return (uint32_t)u16(p)|(uint32_t)u16(p+2u)<<16;}
#endif
static uint32_t physical(uint32_t a) {return a&UINT32_C(0x1fffffff);}
static bool direct(uint32_t a) {
    uint32_t area=a&UINT32_C(0xe0000000),p=physical(a);
    return (area==0u || area==UINT32_C(0x80000000) || area==UINT32_C(0xa0000000)) &&
        p>=UINT32_C(0x0c000000) && p<UINT32_C(0x0d000000);
}
static bool in_image(uint32_t a,uint32_t load,size_t bytes,uint32_t span) {
    uint32_t at=physical(a),base=physical(load);
    return direct(a) && at>=base && at-base<=bytes && span<=bytes-(at-base);
}
static bool words(const uint8_t *p,size_t at,const struct witness *w,size_t count) {
    for(size_t i=0;i<count;i++) if(u16(p+at+w[i].at)!=w[i].word) return false;
    return true;
}
#define WORDS(p,at,w) words((p),(at),(w),sizeof(w)/sizeof((w)[0]))
static bool literal(const uint8_t *p,size_t bytes,uint32_t load,size_t at,unsigned reg,
    uint32_t *address,uint32_t *value) {
    if(at>bytes || bytes-at<2u) return false;
    uint16_t op=u16(p+at);
    if((op&UINT16_C(0xff00))!=(UINT16_C(0xd000)|(reg<<8))) return false;
    *address=((load+(uint32_t)at+4u)&~3u)+4u*(op&255u);
    if(!in_image(*address,load,bytes,4u)) return false;
    *value=u32(p+physical(*address)-physical(load));return true;
}
static bool value_at(const uint8_t *p,size_t bytes,uint32_t load,size_t at,unsigned reg,
    size_t slot,uint32_t expected) {
    uint32_t address,value;
    return literal(p,bytes,load,at,reg,&address,&value) &&
        address==load+(uint32_t)slot && value==expected;
}
static bool code_at(const uint8_t *p,size_t bytes,uint32_t load,size_t at,unsigned reg,
    size_t slot,uint32_t *value) {
    uint32_t address;
    return literal(p,bytes,load,at,reg,&address,value) && address==load+(uint32_t)slot &&
        !(*value&1u) && in_image(*value,load,bytes,2u);
}
static bool short_at(const uint8_t *p,size_t bytes,uint32_t load,size_t at,unsigned reg,
    size_t slot,uint16_t expected) {
    if(at>bytes || bytes-at<2u || slot>bytes || bytes-slot<2u) return false;
    uint16_t op=u16(p+at);
    return (op&UINT16_C(0xff00))==(UINT16_C(0x9000)|(reg<<8)) &&
        load+(uint32_t)at+4u+2u*(op&255u)==load+(uint32_t)slot && u16(p+slot)==expected;
}
struct exit_shape {uint32_t second,vector,boot,vector_loads[3];};
/* pd 1.46 (syBt 1.04) exits: two adjacent routines and one shared literal
 * pool. The first jumps through the BIOS vector cell with R4=1; the second
 * calls the SDK cleanup routine, then jumps through the same cell with R4=2.
 * The halfword after the second is linker fill; both pool words are decoded. */
static bool exit_early_pair(const uint8_t *p,size_t bytes,uint32_t load,size_t at,uint32_t *cleanup) {
    static const struct witness w[]={
        {0,0xd206},{2,0x6322},{4,0x432b},{6,0xe401},
        {8,0x4f22},{10,0xd305},{12,0x430b},{14,0x0009},{16,0xd302},{18,0xe402},
        {20,0x6032},{22,0x402b},{24,0x4f26}
    };
    return bytes-at>=0x24u && (u16(p+at+26u)==0u || u16(p+at+26u)==UINT16_C(0xffff)) && WORDS(p,at,w) &&
        value_at(p,bytes,load,at,2u,at+0x1cu,UINT32_C(0x8c0000e0)) &&
        value_at(p,bytes,load,at+16u,3u,at+0x1cu,UINT32_C(0x8c0000e0)) &&
        code_at(p,bytes,load,at+10u,3u,at+0x20u,cleanup);
}
/* The early pair owns exactly two vector loads. A separately proved compact
 * loader may own one bootstrap load; an unknown consumer never becomes safe
 * merely because both adjacent SDK exits can be intercepted. */
static bool early_consumers(const uint8_t *p,size_t bytes,uint32_t load,size_t pair,
    size_t exec EXIT_RULES_PARAM(size_t boot) EXIT_RULES_PARAM(bool islands) EXIT_START_PARAM(size_t start)) {
    unsigned vectors=0u,boots=0u;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=bytes,2u,KUI_SCAN_MOVL,p,bytes,(u16(p+at)&0xf000u)==0xd000u) {
        uint16_t op=u16(p+at);uint32_t address,value;
        if((op&UINT16_C(0xf000))!=UINT16_C(0xd000) ||
           !literal(p,bytes,load,at,(op>>8)&15u,&address,&value) || !direct(value)) continue;
        if(physical(value)==UINT32_C(0x0c0000e0)) {
            if(at!=pair && at!=pair+16u) EXIT_CENSUS_REFUSE(at,false);
            ++vectors;
        } else if(physical(value)==UINT32_C(0x0c008300)) {
            if(EXIT_START_LOAD(at)) continue;
            if(exec==SIZE_MAX || at!=exec+EXIT_RULES_PICK(boot,78u)) EXIT_CENSUS_REFUSE(at,false);
            ++boots;
        }
    }
    return vectors==2u && boots==(exec==SIZE_MAX?0u:1u);
}
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
/* Rule 21 (docs/cdda-early-sdk-pd107-spec.md 3.5): syBt 1.01's exits in the
 * pd 1.07 programs. Two routines 18 bytes apart that call the firmware's
 * system-call vector and return: the first (at 0 mod 4) with R4=1; the
 * second calls the SDK cleanup routine, then the vector with R4=2. Both
 * vector loads name one pool word holding 8C0000E0; the cleanup is a
 * routine in the image. */
static bool exit_pd107_pair(const uint8_t *p,size_t bytes,uint32_t load,size_t at,
    uint32_t *vector,uint32_t *cleanup) {
    static const struct witness w[]={
        {0,0x4f22},{4,0x6322},{6,0xe401},{8,0x430b},{10,0x0009},{12,0x4f26},{14,0x000b},{16,0x0009},
        {18,0x4f22},{22,0x430b},{24,0x0009},{28,0x6032},{30,0xe402},{32,0x400b},{34,0x0009},
        {36,0x4f26},{38,0x000b},{40,0x0009}
    };
    uint32_t first,second,value;
    if(at&3u || bytes-at<42u || !WORDS(p,at,w) ||
       !literal(p,bytes,load,at+2u,2u,&first,&value) || value!=UINT32_C(0x8c0000e0) ||
       !literal(p,bytes,load,at+26u,3u,&second,&value) || second!=first ||
       !literal(p,bytes,load,at+20u,3u,&second,cleanup) || (*cleanup&1u) ||
       !in_image(*cleanup,load,bytes,2u)) return false;
    *vector=first;return true;
}
/* The pair owns both vector loads, and nothing loads the boot entry. */
static bool pd107_consumers(const uint8_t *p,size_t bytes,uint32_t load,size_t pair,bool islands) {
    unsigned vectors=0u;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=bytes,2u,KUI_SCAN_MOVL,p,bytes,(u16(p+at)&0xf000u)==0xd000u) {
        uint16_t op=u16(p+at);uint32_t address,value;
        if((op&UINT16_C(0xf000))!=UINT16_C(0xd000) ||
           !literal(p,bytes,load,at,(op>>8)&15u,&address,&value) || !direct(value)) continue;
        if(physical(value)==UINT32_C(0x0c0000e0)) {
            if(at!=pair+2u && at!=pair+26u) EXIT_CENSUS_REFUSE(at,false);
            ++vectors;
        } else if(physical(value)==UINT32_C(0x0c008300)) EXIT_CENSUS_REFUSE(at,false);
    }
    return vectors==2u;
}
#endif
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
/* Rule 26 (docs/cdda-cleopatra-study.md 1.4): the exits of the pd 2.02
 * programs, 58 bytes apart. The PVR pair's work with its loads in another
 * order, and each routine also reads the C library's global pointer. All 14
 * pool words are the pair's own: ten are exact, the cleanup is a routine in
 * the image and the global pointer's cell is a RAM word. */
static bool exit_pd202_pair(const uint8_t *p,size_t bytes,uint32_t load,size_t at,uint32_t *cleanup) {
    static const struct witness w[]={
        {2,0x6332},{10,0x2322},{12,0x6010},{14,0x600c},{16,0x8801},{18,0x8b0e},{22,0x6020},{24,0x600c},
        {26,0x8801},{28,0x8b02},{32,0x432b},{34,0x0009},{40,0x2032},{44,0x6132},{46,0x412b},{48,0xe403},
        {52,0x6022},{54,0x402b},{56,0xe401},{58,0x4f22},{64,0x420b},{66,0x6332},{70,0xe402},{72,0x6032},
        {74,0x402b},{76,0x4f26}
    };
    uint32_t slot,global,again;
    return !(at&3u) && bytes-at>=0x74u && WORDS(p,at,w) &&
        literal(p,bytes,load,at,3u,&slot,&global) && slot==load+(uint32_t)at+0x50u && direct(global) && !(global&3u) &&
        value_at(p,bytes,load,at+4u,1u,at+0x58u,UINT32_C(0x8c0080fc)) &&
        short_at(p,bytes,load,at+6u,2u,at+0x4eu,0x00ffu) &&
        value_at(p,bytes,load,at+8u,3u,at+0x54u,UINT32_C(0xa05f811c)) &&
        value_at(p,bytes,load,at+20u,2u,at+0x5cu,UINT32_C(0x8c0080fe)) &&
        value_at(p,bytes,load,at+30u,3u,at+0x60u,UINT32_C(0x8c008300)) &&
        value_at(p,bytes,load,at+36u,0u,at+0x68u,UINT32_C(0x8c000064)) &&
        value_at(p,bytes,load,at+38u,3u,at+0x64u,UINT32_C(0x8c008000)) &&
        value_at(p,bytes,load,at+42u,3u,at+0x6cu,UINT32_C(0x8c0000e0)) &&
        value_at(p,bytes,load,at+50u,2u,at+0x6cu,UINT32_C(0x8c0000e0)) &&
        value_at(p,bytes,load,at+68u,3u,at+0x6cu,UINT32_C(0x8c0000e0)) &&
        code_at(p,bytes,load,at+60u,2u,at+0x70u,cleanup) &&
        literal(p,bytes,load,at+62u,3u,&slot,&again) && slot==load+(uint32_t)at+0x50u && again==global;
}
#endif
struct exec_shape {uint32_t family,thunk,boot;};
/* The alternate table is useful only after its common fatal entry has itself
 * become a terminal hook. Prove all four pure argument wrappers, the complete
 * fatal call path to an already admitted SDK exit, and the actual allocator's
 * alternate/default selector wrappers. No arbitrary dispatch pointer is made
 * acceptable by the presence of a generic indirect call. */
static int terminal_dispatch(const uint8_t *p,size_t bytes,uint32_t load,
    uint32_t first_exit,uint32_t second_exit,uint32_t *common_out,uint32_t *table_out) {
    static const struct witness common_words[]={
        {0,0x4f22},{4,0x3f0c},{8,0x2f56},{10,0x2f46},{14,0x2f36},
        {16,0x64f3},{18,0x420b},{20,0x740c},{24,0x430b},{26,0x0009},
        {30,0x3f1c},{32,0x4f26},{34,0x000b},{36,0x0009}
    };
    static const struct witness exit_words[]={{0,0x4f22},{4,0x430b},{6,0x0009},
        {10,0x422b},{12,0x4f26}};
    unsigned found=0u;uint32_t selected_common=0u,selected_table=0u;
    struct kui_vmu_native_heap heap={0};bool heap_ready=false;
    KUI_SCAN_FOR(size_t,at,2u,at+0xf2u<=bytes,4u,KUI_SCAN_4F22,p,bytes,u16(p+at)==0x4f22u) {
        if(u16(p+at)!=0x4f22u || !WORDS(p,at,common_words)) continue;
        uint32_t slot,value,log,fatal,cleanup,target;
        if(!literal(p,bytes,load,at+6u,3u,&slot,&value) || !in_image(value,load,bytes,1u) ||
           !literal(p,bytes,load,at+12u,2u,&slot,&log) || (log&1u) || !in_image(log,load,bytes,2u) ||
           !literal(p,bytes,load,at+22u,3u,&slot,&fatal) || (fatal&1u) || !in_image(fatal,load,bytes,14u)) continue;
        uint16_t op=u16(p+at+2u),op2=u16(p+at+28u);
        if((op&0xff00u)!=0x9000u || (op2&0xff00u)!=0x9100u) continue;
        size_t small=at+6u+2u*(op&255u),large=at+32u+2u*(op2&255u);
        if(small>bytes-2u || large>bytes-2u || u16(p+small)!=0xff00u || u16(p+large)!=0x010cu) continue;
        size_t fat=(size_t)(physical(fatal)-physical(load));
        if(!WORDS(p,fat,exit_words) ||
           !literal(p,bytes,load,fat+2u,3u,&slot,&cleanup) || (cleanup&1u) || !in_image(cleanup,load,bytes,2u) ||
           !literal(p,bytes,load,fat+8u,2u,&slot,&target) ||
           (target!=first_exit && target!=second_exit)) continue;
        uint32_t common=load+(uint32_t)at;bool wrappers=true;
        for(unsigned i=0;i<8u;i++) {
            const struct kui_vmu_native_terminal_dispatch_word *w=&kui_vmu_native_terminal_dispatch_words[i];
            if((u32(p+at+w->offset)&w->mask)!=w->value) {wrappers=false;break;}
        }
        if(!wrappers) continue;
        if(!heap_ready) {
            if(kui_vmu_native_heap_discover(p,bytes,load,&heap)!=KUI_VMU_NATIVE_HEAP_FOUND) return -1;
            heap_ready=true;
        }
        /* Both complete tail wrappers share the immutable selector pointer.
         * Their R4 arguments are exactly alternate and original tables. */
        if(u16(p+at+0x94u)!=0x432bu || u16(p+at+0x96u)!=0x0009u ||
           u16(p+at+0x9cu)!=0x432bu || u16(p+at+0x9eu)!=0x0009u ||
           !literal(p,bytes,load,at+0x90u,3u,&slot,&value) || value!=heap.initializer+0x46u ||
           !literal(p,bytes,load,at+0x98u,3u,&slot,&value) || value!=heap.initializer+0x46u ||
           !literal(p,bytes,load,at+0x92u,4u,&slot,&value) || (value&3u) || !in_image(value,load,bytes,16u)) continue;
        uint32_t table=value;
        if(table==heap.dispatch_table ||
           !literal(p,bytes,load,at+0x9au,4u,&slot,&value) || value!=heap.dispatch_table) continue;
        size_t tab=(size_t)(physical(table)-physical(load));bool entries=true;
        for(unsigned i=0;i<4u;i++)
            if(u32(p+tab+4u*i)!=common+kui_vmu_native_terminal_dispatch_entries[i]) {entries=false;break;}
        if(!entries) continue;
        /* A duplicate table cannot silently select a different capability. */
        unsigned copies=0u;
        KUI_SCAN_FOR(size_t,pos,0u,pos+16u<=bytes,4u,(physical(common+kui_vmu_native_terminal_dispatch_entries[0])>=UINT32_C(0x0c000000) && physical(common+kui_vmu_native_terminal_dispatch_entries[0])<UINT32_C(0x0d000000)?KUI_SCAN_WORD:0u),p,bytes,u32(p+pos)==common+kui_vmu_native_terminal_dispatch_entries[0]) {
            bool same=true;
            for(unsigned i=0;i<4u;i++) if(u32(p+pos+4u*i)!=common+kui_vmu_native_terminal_dispatch_entries[i]) {same=false;break;}
            if(same) ++copies;
        }
        if(copies!=1u || ++found>1u) return -1;
        selected_common=common;selected_table=table;
    }
    if(!found) return 0;
    *common_out=selected_common;*table_out=selected_table;return 1;
}
static bool exec_prologue(const uint8_t *p,size_t bytes,size_t at) {
    if(bytes-at<24u) return false;
    /* A body whose thunk was removed/corrupted must not silently become a
     * pair-only image. These conservative exclusions do not admit a loader;
     * a complete exact loader is still required for the three-entry families. */
    if(u16(p+at)==0x2fe6u && u16(p+at+2u)==0x2fd6u && u16(p+at+4u)==0x4f22u &&
       u16(p+at+6u)==0x7ff4u && u16(p+at+8u)==0x1f42u &&
       (u16(p+at+10u)&0xff00u)==0xd400u && (u16(p+at+12u)&0xff00u)==0xd300u &&
       u16(p+at+14u)==0x1f51u && u16(p+at+16u)==0x430bu && u16(p+at+18u)==0xed00u)
        return true;
    return u16(p+at)==0x2fe6u && u16(p+at+2u)==0x4f22u && u16(p+at+4u)==0x7ff4u &&
        u16(p+at+6u)==0x1f42u && (u16(p+at+8u)&0xff00u)==0xd300u &&
        (u16(p+at+10u)&0xff00u)==0xd400u && u16(p+at+12u)==0x430bu &&
        u16(p+at+14u)==0x1f51u && (u16(p+at+16u)&0xff00u)==0xd300u &&
        u16(p+at+18u)==0xe500u && u16(p+at+20u)==0x430bu;
}
static bool exit_pair(const uint8_t *p,size_t bytes,uint32_t load,size_t at,uint32_t *cleanup) {
    /* Both complete SDK exits, before any cleanup or branch to boot RAM.
     * PC-relative loads are decoded and bound to their shared literal pool. */
    static const struct witness w[]={
        {2,0x6030},{4,0x600c},{6,0x8801},{8,0x8b0e},{12,0x6020},{14,0x600c},
        {16,0x8801},{18,0x8b02},{22,0x412b},{24,0x0009},{30,0x2012},
        {34,0x6312},{36,0x432b},{38,0xe403},{42,0x6212},{44,0x422b},{46,0xe401},
        {48,0x4f22},{52,0x430b},{54,0x0009},{58,0xe402},{60,0x6032},
        {62,0x402b},{64,0x4f26}
    };
    /* The halfword after the unconditional JMP and its delay slot is
     * linker fill. Admit only the two canonical fill values; no executable
     * instruction or literal witness is optional. */
    return bytes-at>=0x60u && (u16(p+at+66u)==0u || u16(p+at+66u)==UINT16_C(0xffff)) && WORDS(p,at,w) &&
        value_at(p,bytes,load,at,3u,at+0x44u,UINT32_C(0x8c0080fc)) &&
        value_at(p,bytes,load,at+10u,2u,at+0x48u,UINT32_C(0x8c0080fe)) &&
        value_at(p,bytes,load,at+20u,1u,at+0x4cu,UINT32_C(0x8c008300)) &&
        value_at(p,bytes,load,at+26u,0u,at+0x54u,UINT32_C(0x8c000064)) &&
        value_at(p,bytes,load,at+28u,1u,at+0x50u,UINT32_C(0x8c008000)) &&
        value_at(p,bytes,load,at+32u,1u,at+0x58u,UINT32_C(0x8c0000e0)) &&
        value_at(p,bytes,load,at+40u,1u,at+0x58u,UINT32_C(0x8c0000e0)) &&
        value_at(p,bytes,load,at+56u,3u,at+0x58u,UINT32_C(0x8c0000e0)) &&
        code_at(p,bytes,load,at+50u,3u,at+0x5cu,cleanup);
}
static bool exit_pvr_pair(const uint8_t *p,size_t bytes,uint32_t load,size_t at,uint32_t *cleanup) {
    /* This SDK first writes its PVR register, then performs the same
     * three platform-vector exits. The cleanup entry is at +0x36, before
     * its first call. Every branch, delay slot and pointer transport below
     * is independently constrained; this is not an optional-instruction mask. */
    static const struct witness w[]={
        {6,0x2232},{8,0x6010},{10,0x600c},{12,0x8801},{14,0x8b0e},
        {18,0x6030},{20,0x600c},{22,0x8801},{24,0x8b02},{28,0x422b},{30,0x0009},
        {36,0x2022},{40,0x6122},{42,0x412b},{44,0xe403},{48,0x6032},
        {50,0x402b},{52,0xe401},{54,0x4f22},{58,0x430b},{60,0x0009},
        {64,0xe402},{66,0x6032},{68,0x402b},{70,0x4f26},{74,0x0000}
    };
    return bytes-at>=0x6cu && WORDS(p,at,w) &&
        value_at(p,bytes,load,at,1u,at+0x50u,UINT32_C(0x8c0080fc)) &&
        short_at(p,bytes,load,at+2u,3u,at+0x48u,UINT16_C(0x00ff)) &&
        value_at(p,bytes,load,at+4u,2u,at+0x4cu,UINT32_C(0xa05f811c)) &&
        value_at(p,bytes,load,at+16u,3u,at+0x54u,UINT32_C(0x8c0080fe)) &&
        value_at(p,bytes,load,at+26u,2u,at+0x58u,UINT32_C(0x8c008300)) &&
        value_at(p,bytes,load,at+32u,0u,at+0x60u,UINT32_C(0x8c000064)) &&
        value_at(p,bytes,load,at+34u,2u,at+0x5cu,UINT32_C(0x8c008000)) &&
        value_at(p,bytes,load,at+38u,2u,at+0x64u,UINT32_C(0x8c0000e0)) &&
        value_at(p,bytes,load,at+46u,3u,at+0x64u,UINT32_C(0x8c0000e0)) &&
        value_at(p,bytes,load,at+62u,3u,at+0x64u,UINT32_C(0x8c0000e0)) &&
        code_at(p,bytes,load,at+56u,3u,at+0x68u,cleanup);
}
static bool exec_loader(const uint8_t *p,size_t bytes,uint32_t load,size_t at,uint32_t exit,bool pvr,
    struct exec_shape *shape EXIT_RULES_PARAM(bool filled)) {
    /* Generic executable loader transports its saved R5 as an indirect call
     * target after loading a file and invoking cleanup. Its reviewed thunk
     * supplies 8c008300, so interception must precede the loader's entry. */
    static const struct witness w[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x4f22},{6,0x7ff4},{8,0x1f42},{14,0x1f51},
        {16,0x430b},{18,0xed00},{22,0x65d3},{24,0x430b},{26,0x54f2},
        {28,0x6e03},{30,0x2ee8},{32,0x8911},{36,0x65f3},{38,0x430b},{40,0x64e3},
        {44,0x65f2},{46,0x56f1},{48,0x430b},{50,0x64e3},{52,0x2008},
        {54,0x8d01},{56,0x64e3},{58,0xedff},{62,0x430b},{64,0x0009},
        {66,0xa001},{68,0x0009},{70,0xedff},{74,0x430b},{76,0x0009},
        {78,0x2dd8},{80,0x8902},{84,0x430b},{86,0x0009}
    };
    static const struct witness tail[]={
        {88,0x52f1},
        {90,0x420b},{92,0x0009},{94,0xe001},{96,0x7f0c},{98,0x4f26},
        {100,0x6df6},{102,0x000b},{104,0x6ef6},{110,0xafc7},{112,0xe601},{114,0x0000}
    };
    static const struct witness pvr_tail[]={
        {92,0x2322},{94,0x51f1},{96,0x410b},{98,0x0009},{100,0xe001},
        {102,0x7f0c},{104,0x4f26},{106,0x6df6},{108,0x000b},{110,0x6ef6},
        {116,0xafc4},{118,0xe601},{122,0x0000}
    };
    size_t thunk=pvr?112u:106u,context_slot=pvr?0x7cu:0x74u;
    size_t thunk_context_slot=pvr?0xa4u:0x98u,boot_slot=pvr?0xa0u:0x94u;
    /* K-UI's second pass, rule e: `filled` asks for the ordinary loader
     * whose unused halfword at + 114, the last word of `tail`, is 0xffff. */
    if(bytes-at<(pvr?0xa8u:0x9cu) || !WORDS(p,at,w) ||
       (pvr?!WORDS(p,at,pvr_tail):EXIT_RULES_PICK(
           (filled?!words(p,at,tail,sizeof(tail)/sizeof(tail[0])-1u) || u16(p+at+114u)!=UINT16_C(0xffff):
               !WORDS(p,at,tail)),!WORDS(p,at,tail)))) return false;
    uint32_t address,context,thunk_context,target;
    if(!literal(p,bytes,load,at+10u,4u,&address,&context) || address!=load+at+context_slot ||
       (context&3u) || !in_image(context,load,bytes,8u) ||
       !literal(p,bytes,load,at+thunk,4u,&address,&thunk_context) || address!=load+at+thunk_context_slot ||
       thunk_context!=context+4u ||
       !value_at(p,bytes,load,at+thunk+2u,5u,at+boot_slot,UINT32_C(0x8c008300))) return false;
    if(pvr && (!value_at(p,bytes,load,at+88u,3u,at+0x9cu,UINT32_C(0xa05f811c)) ||
       !short_at(p,bytes,load,at+90u,2u,at+0x78u,UINT16_C(0x00ff)))) return false;
    static const uint16_t calls[]={12u,20u,34u,42u,60u,72u,82u};
    for(unsigned i=0;i<sizeof(calls)/sizeof(calls[0]);i++) {
        if(!code_at(p,bytes,load,at+calls[i],3u,at+context_slot+4u+4u*i,&target)) return false;
        if(i==6u && physical(target)!=physical(exit)) return false;
    }
    *shape=(struct exec_shape){pvr?KUI_VMU_NATIVE_EXIT_PVR_CLEAR:KUI_VMU_NATIVE_EXIT_FAMILY,
        (uint32_t)thunk,(uint32_t)thunk+2u};
    return true;
}
static bool exec_compact(const uint8_t *p,size_t bytes,uint32_t load,size_t at,
    struct exec_shape *shape) {
    /* The compact SDK still loads the file, calls its cleanup routine and
     * invokes the caller's saved R5; it omits the older error/exit path.
     * Intercept its entry, before any of those calls, and its BIOS thunk's
     * sole encoded bootstrap consumer remains bound by consumers(). */
    static const struct witness w[]={
        {0,0x2fe6},{2,0x4f22},{4,0x7ff4},{6,0x1f42},{12,0x430b},{14,0x1f51},
        {18,0xe500},{20,0x430b},{22,0x54f2},{24,0x6e03},{26,0x2ee8},{28,0x890b},
        {32,0x65f3},{34,0x430b},{36,0x64e3},{40,0x65f2},{42,0x56f1},{44,0x430b},{46,0x64e3},
        {50,0x420b},{52,0x64e3},{56,0x430b},{58,0x0009},{60,0x52f1},{62,0x420b},{64,0x0009},
        {66,0xe001},{68,0x7f0c},{70,0x4f26},{72,0x000b},{74,0x6ef6},{80,0xafd6},{82,0xe601}
    };
    if(bytes-at<0x78u || !WORDS(p,at,w)) return false;
    uint32_t address,context,thunk_context,target;
    if(!literal(p,bytes,load,at+10u,4u,&address,&context) || address!=load+at+0x54u ||
       (context&3u) || !in_image(context,load,bytes,8u) ||
       !literal(p,bytes,load,at+76u,4u,&address,&thunk_context) || address!=load+at+0x74u ||
       thunk_context!=context+4u ||
       !value_at(p,bytes,load,at+78u,5u,at+0x70u,UINT32_C(0x8c008300))) return false;
    static const uint16_t calls[]={8u,16u,30u,38u,48u,54u};
    for(unsigned i=0;i<sizeof(calls)/sizeof(calls[0]);i++)
        if(!code_at(p,bytes,load,at+calls[i],i==4u?2u:3u,at+0x58u+4u*i,&target)) return false;
    *shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_PVR_COMPACT,76u,78u};return true;
}
/* Every byte of the compact loader and its pool is bound above. The thunk
 * tail-branches back to the intercepted entry; it is the only other allowed
 * outside entry. Refuse outside encoded branches, raw image pointers and
 * PC-relative reads/address transports to any remaining body/pool byte.
 * In particular, borrowing its bootstrap literal cannot bypass the loader
 * entry. This retains the existing encoded-control contract; arbitrary
 * synthesized destinations are not inferred. */
static bool exec_compact_no_external_interiors(const uint8_t *p,size_t bytes,
    uint32_t load,size_t exec) {
    uint32_t first=physical(load)+(uint32_t)exec,last=first+0x78u;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=bytes,2u,KUI_SCAN_TRANS | KUI_SCAN_WORD | KUI_SCAN_MOVL | KUI_SCAN_MOVW,p,bytes,(u16(p+at)&0xe000u)==0xa000u || (u16(p+at)&0xff00u)==0x8900u || (u16(p+at)&0xff00u)==0x8b00u || (u16(p+at)&0xff00u)==0x8d00u || (u16(p+at)&0xff00u)==0x8f00u || (!((load+(uint32_t)at)&3u) && at+4u<=bytes && direct(u32(p+at))) || (u16(p+at)&0xf000u)==0xd000u || (u16(p+at)&0xff00u)==0xc700u || (u16(p+at)&0xf000u)==0x9000u) {
        if(at>=exec && at<exec+0x78u) continue;
        uint16_t op=u16(p+at);int32_t displacement=0;bool branch=false;
        if((op&0xf000u)==0xa000u || (op&0xf000u)==0xb000u) {
            displacement=(int32_t)((op&4095u)^2048u)-2048;branch=true;
        } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u ||
                  (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u) {
            displacement=(int32_t)((op&255u)^128u)-128;branch=true;
        }
        if(branch) {
            uint32_t target=physical(load+(uint32_t)at+4u+(uint32_t)(2*displacement));
            if(target>first && target<last && target!=first+76u) return false;
        }
        if(!((load+(uint32_t)at)&3u) && at+4u<=bytes) {
            uint32_t value=u32(p+at),target=physical(value);
            if(direct(value) && target>first && target<last && target!=first+76u) return false;
        }
        uint32_t target;
        if((op&0xf000u)==0xd000u || (op&0xff00u)==0xc700u) {
            target=((physical(load)+(uint32_t)at+4u)&~3u)+4u*(op&255u);
            if(target>=first && target<last) return false;
        } else if((op&0xf000u)==0x9000u) {
            target=physical(load)+(uint32_t)at+4u+2u*(op&255u);
            if(target>=first && target<last) return false;
        }
    }
    return true;
}
#if KUI_NATIVE_EXIT_RULES
/* Rule f closes the PVR loader's whole body (168 bytes) the way the function
 * above closes the compact loader's: its start and its thunk (+ 112) are the
 * only ways in. No encoded branch from outside into it, no aligned pointer
 * word to its inside, and no PC-relative read or address transport from
 * outside that reaches any of its bytes. */
static bool exec_pvr_no_external_interiors(const uint8_t *p,size_t bytes,
    uint32_t load,size_t exec) {
    uint32_t first=physical(load)+(uint32_t)exec,last=first+0xa8u;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=bytes,2u,KUI_SCAN_TRANS | KUI_SCAN_WORD | KUI_SCAN_MOVL | KUI_SCAN_MOVW,p,bytes,(u16(p+at)&0xe000u)==0xa000u || (u16(p+at)&0xff00u)==0x8900u || (u16(p+at)&0xff00u)==0x8b00u || (u16(p+at)&0xff00u)==0x8d00u || (u16(p+at)&0xff00u)==0x8f00u || (!((load+(uint32_t)at)&3u) && at+4u<=bytes && direct(u32(p+at))) || (u16(p+at)&0xf000u)==0xd000u || (u16(p+at)&0xff00u)==0xc700u || (u16(p+at)&0xf000u)==0x9000u) {
        if(at>=exec && at<exec+0xa8u) continue;
        uint16_t op=u16(p+at);int32_t displacement=0;bool branch=false;
        if((op&0xf000u)==0xa000u || (op&0xf000u)==0xb000u) {
            displacement=(int32_t)((op&4095u)^2048u)-2048;branch=true;
        } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u ||
                  (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u) {
            displacement=(int32_t)((op&255u)^128u)-128;branch=true;
        }
        if(branch) {
            uint32_t target=physical(load+(uint32_t)at+4u+(uint32_t)(2*displacement));
            if(target>first && target<last && target!=first+112u) return false;
        }
        if(!((load+(uint32_t)at)&3u) && at+4u<=bytes) {
            uint32_t value=u32(p+at),target=physical(value);
            if(direct(value) && target>first && target<last && target!=first+112u) return false;
        }
        uint32_t target;
        if((op&0xf000u)==0xd000u || (op&0xff00u)==0xc700u) {
            target=((physical(load)+(uint32_t)at+4u)&~3u)+4u*(op&255u);
            if(target>=first && target<last) return false;
        } else if((op&0xf000u)==0x9000u) {
            target=physical(load)+(uint32_t)at+4u+2u*(op&255u);
            if(target>=first && target<last) return false;
        }
    }
    return true;
}
#endif
/* A second CRT may remain linked beside the active executable loader. Its
 * complete restart path changes FPSCR and SP, clears BSS, initializes the
 * platform and enters the BIOS bootstrap. Cover its ENTRY, not just the
 * eventual bootstrap call: the worker must retire before those changes.
 * No reachability assumption makes an additional firmware consumer safe. */
static bool crt_prologue(const uint8_t *p,size_t bytes,size_t at) {
    if(bytes-at<0x4cu || u16(p+at)!=0x006au || u16(p+at+2u)!=0xc906u ||
       u16(p+at+4u)!=0x406au || (u16(p+at+6u)&0xff00u)!=0xc700u ||
       u16(p+at+8u)!=0x6f02u) return false;
    /* The exclusion does not depend on the bootstrap value: corrupting
     * that literal must not hide this path and authorize a pair/loader-only
     * proof. The complete body and all literal transports remain required. */
    return true;
}
/* K-UI's second pass, rule h (docs/cdda-groups-b-d-after-e1-study.md, "The
 * spec"): `relaxed` drops the stack's two placement conditions (32-aligned,
 * 32 bytes below the range's end); the stack stays direct and 4-aligned and
 * the range keeps all of its conditions. */
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
/* E2: the clear begins inside the image and every byte from there to the end is zero. */
static bool crt_zero_bss(const uint8_t *p,size_t bytes,uint32_t load,uint32_t begin) {
    if(physical(begin)<=physical(load) || physical(begin)>=physical(load)+(uint32_t)bytes) return false;
    for(size_t i=physical(begin)-physical(load);i<bytes;i++) if(p[i]) return false;
    return true;
}
bool kui_vmu_native_exit_crt_zero_bss(const void *image,size_t bytes,const struct kui_vmu_native_exit *e) {
    if(!image || !e || (e->family!=KUI_VMU_NATIVE_EXIT_PAIR_RESTART && e->family!=KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART))
        return false;
    uint32_t entry=e->entries[e->family==KUI_VMU_NATIVE_EXIT_PAIR_RESTART?2u:3u];
    if(physical(entry)<physical(e->load) || physical(entry)-physical(e->load)>bytes || bytes-(physical(entry)-physical(e->load))<0x48u)
        return false;
    return physical(u32((const uint8_t *)image+(physical(entry)-physical(e->load))+0x44u))!=physical(e->load)+(uint32_t)bytes;
}
#endif
static bool crt_bootstrap(const uint8_t *p,size_t bytes,uint32_t load,size_t at
    EXIT_RULES_PARAM(bool relaxed)) {
    static const struct witness w[]={
        {0,0x006a},{2,0xc906},{4,0x406a},{8,0x6f02},
        {14,0xe000},{16,0x6303},{18,0xa002},{20,0x3548},
        {22,0x0434},{24,0x7001},{26,0x3507},{28,0x89fb},
        {32,0x400b},{34,0x0009},{38,0x400b},{40,0x0009},
        {44,0x400b},{46,0x0009},{48,0xaffe},{50,0x0009}
    };
    if(bytes-at<0x4cu || !WORDS(p,at,w) ||
       (u16(p+at+6u)&0xff00u)!=0xc700u) return false;
    uint32_t stack_slot=((load+(uint32_t)at+10u)&~3u)+4u*(u16(p+at+6u)&255u);
    if(stack_slot!=load+(uint32_t)at+0x40u) return false;
    uint32_t stack=u32(p+at+0x40u),slot,begin,end,initialize,cleanup;
    if(!literal(p,bytes,load,at+10u,5u,&slot,&end) || slot!=load+(uint32_t)at+0x48u ||
       !literal(p,bytes,load,at+12u,4u,&slot,&begin) || slot!=load+(uint32_t)at+0x44u ||
       !direct(begin) || !direct(end) || !direct(stack) || (stack&EXIT_RULES_PICK((relaxed?3u:31u),31u)) ||
       (begin&UINT32_C(0xe0000000))!=(end&UINT32_C(0xe0000000)) ||
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
       (physical(begin)!=physical(load)+(uint32_t)bytes && !(relaxed && crt_zero_bss(p,bytes,load,begin))) ||
#else
       physical(begin)!=physical(load)+(uint32_t)bytes ||
#endif
       physical(end)<=physical(begin)+32u ||
       EXIT_RULES_PICK((!relaxed && physical(stack)!=physical(end)-32u),physical(stack)!=physical(end)-32u) ||
       !code_at(p,bytes,load,at+30u,0u,at+0x3cu,&initialize) ||
       !value_at(p,bytes,load,at+36u,0u,at+0x34u,UINT32_C(0x8c008300)) ||
       !code_at(p,bytes,load,at+42u,0u,at+0x38u,&cleanup)) return false;
    uint32_t first=physical(load)+(uint32_t)at,last=first+0x4cu;
    return !(physical(initialize)>=first && physical(initialize)<last) &&
        !(physical(cleanup)>=first && physical(cleanup)<last);
}
/* Entry interception covers every execution of this restart body, not just
 * entries into its patched first twelve bytes. Refuse encoded outside
 * branches and aligned image pointers into the rest of the body or pool.
 * The sole exception is its exact BRA-self/NOP halt entry: this closed,
 * nonmutating sink cannot reach any restart operation or the BIOS call.
 * Its internal branches are already completely bound by crt_bootstrap().
 * This conservative scan makes no claim about arbitrary computed targets. */
static bool crt_no_external_interiors(const uint8_t *p,size_t bytes,uint32_t load,size_t crt) {
    uint32_t first=physical(load)+(uint32_t)crt,last=first+0x4cu;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=bytes,2u,KUI_SCAN_TRANS | KUI_SCAN_WORD,p,bytes,(u16(p+at)&0xe000u)==0xa000u || (u16(p+at)&0xff00u)==0x8900u || (u16(p+at)&0xff00u)==0x8b00u || (u16(p+at)&0xff00u)==0x8d00u || (u16(p+at)&0xff00u)==0x8f00u || (!((load+(uint32_t)at)&3u) && at+4u<=bytes && direct(u32(p+at)))) {
        if(at>=crt && at<crt+0x4cu) continue;
        uint16_t op=u16(p+at);int32_t displacement=0;bool branch=false;
        if((op&0xf000u)==0xa000u || (op&0xf000u)==0xb000u) {
            displacement=(int32_t)((op&4095u)^2048u)-2048;branch=true;
        } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u ||
                  (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u) {
            displacement=(int32_t)((op&255u)^128u)-128;branch=true;
        }
        if(branch) {
            uint32_t target=physical(load+(uint32_t)at+4u+(uint32_t)(2*displacement));
            if(target>first && target<last && target!=first+48u) return false;
        }
        if(!((load+(uint32_t)at)&3u) && at+4u<=bytes) {
            uint32_t pointer=u32(p+at),target=physical(pointer);
            if(direct(pointer) && target>first && target<last && target!=first+48u) return false;
        }
    }
    return true;
}
static bool consumers(const uint8_t *p,size_t bytes,uint32_t load,size_t pair,size_t exec,
    const struct exit_shape *pair_shape,const struct exec_shape *exec_shape,size_t crt
    EXIT_RULES_PARAM(size_t table) EXIT_RULES_PARAM(unsigned *data) EXIT_RULES_PARAM(bool islands)) {
    bool pair_only=exec_shape->family==KUI_VMU_NATIVE_EXIT_PAIR_ONLY;
    unsigned vectors=0u,boots=0u;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=bytes,2u,KUI_SCAN_MOVL,p,bytes,(u16(p+at)&0xf000u)==0xd000u) {
        uint16_t op=u16(p+at);uint32_t address,value;
        if((op&UINT16_C(0xf000))!=UINT16_C(0xd000) ||
           !literal(p,bytes,load,at,(op>>8)&15u,&address,&value) || !direct(value)) continue;
#if KUI_NATIVE_EXIT_RULES
        /* Rule f: a hit whose own position lies inside the closed PVR
         * loader's table of literals (44 bytes from `table`) is a data word
         * of that table. It is counted, not judged. */
        if(table!=SIZE_MAX && at>=table && at<table+0x2cu &&
           (physical(value)==UINT32_C(0x0c0000e0) || physical(value)==UINT32_C(0x0c008300))) {
            ++*data;continue;
        }
#endif
        if(physical(value)==UINT32_C(0x0c0000e0)) {
            if(at!=pair+pair_shape->vector_loads[0] && at!=pair+pair_shape->vector_loads[1] &&
               at!=pair+pair_shape->vector_loads[2]) EXIT_CENSUS_REFUSE(at,false);
            ++vectors;
        } else if(physical(value)==UINT32_C(0x0c008300)) {
            if(at!=pair+pair_shape->boot && (pair_only || at!=exec+exec_shape->boot) &&
               (crt==SIZE_MAX || at!=crt+36u)) EXIT_CENSUS_REFUSE(at,false);
            ++boots;
        }
    }
    return vectors==3u && boots==(pair_only?1u:crt==SIZE_MAX?2u:3u);
}
#include "vmu_native_firmware_exit.inc"

/* This extension owns a terminal check, never a CRT restart. A recognizable
 * restart stays unsupported even if its bootstrap pointer is damaged and
 * therefore disappears from the platform-literal census. */
static bool firmware_exit_no_crt(const uint8_t *p,size_t bytes) {
    for(size_t at=0;at+0x4cu<=bytes;at+=4u)
        if(crt_prologue(p,bytes,at)) return false;
    return true;
}

static bool aliases_overlap(uintptr_t a,size_t an,uintptr_t b,size_t bn) {
#if UINTPTR_MAX>UINT32_MAX
    if(a>UINT32_MAX || b>UINT32_MAX) return false;
#endif
    return direct((uint32_t)a) && direct((uint32_t)b) &&
        an<=UINT32_C(0x0d000000)-physical((uint32_t)a) &&
        bn<=UINT32_C(0x0d000000)-physical((uint32_t)b) &&
        physical((uint32_t)a)<physical((uint32_t)b)+bn &&
        physical((uint32_t)b)<physical((uint32_t)a)+an;
}
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
/* Rule 26's pair stands alone: no loader, no restart routine and nothing
 * that begins as a firmware check. */
static bool pd202_pair_alone(const uint8_t *p,size_t bytes) {
    for(size_t at=0;at+24u<=bytes;at+=4u) if(exec_prologue(p,bytes,at)) return false;
    for(size_t at=0;at+8u<=bytes;at+=2u) if(firmware_exit_prefix(p,bytes,at)) return false;
    return firmware_exit_no_crt(p,bytes);
}
#endif
#if KUI_NATIVE_EXIT_RULES
/* K-UI's second pass (docs/cdda-group-b-exit-study.md, "Round 1's spec").
 * The one body below serves both passes. `rules` holds the bits of the rules
 * a pass may use, and EXIT_RULES_SECOND marks the second pass. The first
 * pass has no bit: every rule's condition is then false and the check is the
 * one every other build compiles. `used` collects the rule a result came
 * through; the second pass returns a result only for exactly one, under
 * that rule's own family. */
#define EXIT_RULES_SECOND UINT32_C(0x80000000)
/* The data-word proof pass: every interior scan with the island proof. */
#define EXIT_RULES_ISLANDS UINT32_C(0x40000000)
#define EXIT_RULE(family) KUI_VMU_NATIVE_EXIT_RULE_BIT(family)
static bool exit_rule_family(uint32_t used,uint32_t *family) {
    if(!used || (used&(used-1u))) return false;
    uint32_t index=0u;
    while(!(used>>index&1u)) ++index;
    if(index>KUI_VMU_NATIVE_EXIT_RULE_LAST-KUI_VMU_NATIVE_EXIT_RULE_FIRST) return false;
    *family=KUI_VMU_NATIVE_EXIT_RULE_FIRST+index;return true;
}
static bool exit_discover(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,
    struct kui_vmu_native_exit *out,uint32_t rules EXIT_POOLS_PARAM EXIT_START_PARAM(size_t start)) {
    uint32_t used=0u,rule_family=0u;
    const bool islands=(rules&EXIT_RULES_ISLANDS)!=0u;
#else
bool kui_vmu_native_exit_discover_guarded(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,
    struct kui_vmu_native_exit *out) {
#endif
    if(!out) return false;
    uintptr_t begin=(uintptr_t)image,dest=(uintptr_t)out;
    if(bytes>UINTPTR_MAX-begin || sizeof(*out)>UINTPTR_MAX-dest ||
       (dest<begin+bytes && begin<dest+sizeof(*out)) ||
       aliases_overlap(begin,bytes,dest,sizeof(*out))) return false;
    uintptr_t extra=(uintptr_t)additional;
    if(additional && extra_count) {
        if(extra_count>(UINTPTR_MAX-extra)/sizeof(*additional)) return false;
        size_t extra_bytes=extra_count*sizeof(*additional);
        if((dest<extra+extra_bytes && extra<dest+sizeof(*out)) ||
           aliases_overlap(extra,extra_bytes,dest,sizeof(*out))) return false;
    }
    memset(out,0,sizeof(*out));
    if(!image || bytes<0x9cu || bytes>UINT32_C(0xc00000) || (load&3u) ||
       physical(load)<UINT32_C(0x0c010000) || !direct(load) ||
       bytes>UINT32_C(0x0d000000)-physical(load) || extra_count>5u ||
       (extra_count && !additional)) return false;
    const uint8_t *p=image;unsigned count=0u;size_t pair=0u,exec=0u;uint32_t cleanup=0u;
    bool pvr=false,early=false;struct exit_shape pair_shape={0};struct exec_shape exec_shape={0};
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
    bool pd107=false;uint32_t pd107_vector=0u;
#endif
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    bool pd202=false;
#endif
    KUI_SCAN_FOR(size_t,at,0,at+0x60u<=bytes,4u,KUI_SCAN_D3XX | KUI_SCAN_D1XX | KUI_SCAN_D206 | KUI_SCAN_4F22,p,bytes,(u16(p+at)&0xff00u)==0xd300u || (u16(p+at)&0xff00u)==0xd100u || u16(p+at)==0xd206u || u16(p+at)==0x4f22u) {
        uint16_t op=u16(p+at),next=u16(p+at+2u);uint32_t target;
        if((op&UINT16_C(0xff00))==UINT16_C(0xd300) && next==UINT16_C(0x6030) &&
           exit_pair(p,bytes,load,at,&target)) {
            pair=at;cleanup=target;pvr=false;
            pair_shape=(struct exit_shape){48u,0x58u,20u,{32u,40u,56u}};
            if(++count>1u) return false;
        } else if((op&UINT16_C(0xff00))==UINT16_C(0xd100) &&
           (next&UINT16_C(0xff00))==UINT16_C(0x9300) && exit_pvr_pair(p,bytes,load,at,&target)) {
            pair=at;cleanup=target;pvr=true;
            pair_shape=(struct exit_shape){54u,0x64u,26u,{38u,46u,62u}};
            if(++count>1u) return false;
        } else if(op==UINT16_C(0xd206) && next==UINT16_C(0x6322) &&
           exit_early_pair(p,bytes,load,at,&target)) {
            pair=at;cleanup=target;early=true;
            if(++count>1u) return false;
        }
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
        /* Rule 21: the pd 1.07 pair, only with its bit. */
        else if(op==UINT16_C(0x4f22) && (next&UINT16_C(0xff00))==UINT16_C(0xd200) &&
           (rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PD107_PAIR)) &&
           exit_pd107_pair(p,bytes,load,at,&pd107_vector,&target)) {
            pair=at;cleanup=target;pd107=true;
            if(++count>1u) return false;
        }
#endif
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
        /* Rule 26: the pd 2.02 pair, only with its bit. */
        else if((op&UINT16_C(0xff00))==UINT16_C(0xd300) && next==UINT16_C(0x6332) &&
           (rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PD202_PAIR)) && exit_pd202_pair(p,bytes,load,at,&target)) {
            pair=at;cleanup=target;pd202=true;
            if(++count>1u) return false;
        }
#endif
    }
    if(count!=1u) return false;
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_PD107) && KUI_NATIVE_PD107
    /* Rule 21: no loader; the two 12-byte windows with the caller's in one
     * interior scan, plain or with the island proof. */
    if(pd107) {
        if(!pd107_consumers(p,bytes,load,pair,islands)) return false;
        struct kui_vmu_native_patch_window windows[7]={
            {load+(uint32_t)pair,12u},{load+(uint32_t)pair+18u,12u}};
        for(size_t i=0;i<extra_count;i++) windows[2u+i]=additional[i];
        if(!EXIT_NO_INTERIORS(islands)(image,bytes,load,windows,2u+extra_count)) return false;
        used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PD107_PAIR);
        if(!exit_rule_family(used,&rule_family)) return false;
        *out=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(*out),
            .family=rule_family,.load=load,.image_bytes=(uint32_t)bytes,.count=2u,
            .entries={load+(uint32_t)pair,load+(uint32_t)pair+18u,0u,0u},
            .bios_vector_literal=pd107_vector,.exec_thunk=0u,.cleanup=cleanup};
        if(!kui_vmu_native_exit_shape_valid(out)) {memset(out,0,sizeof(*out));return false;}
        return true;
    }
#endif
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    /* Rule 26: the pair alone, with the ordinary pair-only census in its own
     * shape, no terminal dispatch, and the two 12-byte windows with the
     * caller's in one interior scan, plain or with the island proof. */
    if(pd202) {
        const struct exit_shape own={58u,0x6cu,30u,{42u,50u,68u}};
        const struct exec_shape alone={KUI_VMU_NATIVE_EXIT_PAIR_ONLY,0u,0u};
        const uint32_t first=load+(uint32_t)pair,second=first+own.second;uint32_t common,table;
        if(!pd202_pair_alone(p,bytes) ||
           !consumers(p,bytes,load,pair,SIZE_MAX,&own,&alone,SIZE_MAX,SIZE_MAX,NULL,islands) ||
           terminal_dispatch(p,bytes,load,first,second,&common,&table)) return false;
        struct kui_vmu_native_patch_window windows[7]={{first,12u},{second,12u}};
        for(size_t i=0;i<extra_count;i++) windows[2u+i]=additional[i];
        if(!EXIT_NO_INTERIORS(islands)(image,bytes,load,windows,2u+extra_count)) return false;
        used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PD202_PAIR);
        if(!exit_rule_family(used,&rule_family)) return false;
        *out=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(*out),
            .family=rule_family,.load=load,.image_bytes=(uint32_t)bytes,.count=2u,.entries={first,second,0u,0u},
            .bios_vector_literal=first+own.vector,.exec_thunk=0u,.cleanup=cleanup};
        if(!kui_vmu_native_exit_shape_valid(out)) {memset(out,0,sizeof(*out));return false;}
        return true;
    }
#endif
    if(early) {
        unsigned loaders=0u,prologues=0u;
        size_t selected=SIZE_MAX;
#if KUI_NATIVE_EXIT_RULES
        bool ordinary=false;
#endif
        KUI_SCAN_FOR(size_t,at,0,at+24u<=bytes,4u,KUI_SCAN_2FE6,p,bytes,u16(p+at)==0x2fe6u) {
            if(u16(p+at)!=UINT16_C(0x2fe6)) continue;
            if(exec_prologue(p,bytes,at)) ++prologues;
            struct exec_shape shape;
            if(exec_compact(p,bytes,load,at,&shape)) {
                selected=at;
                if(++loaders>1u) return false;
            }
#if KUI_NATIVE_EXIT_RULES
            /* Rule c, family 14: beside the early pair the ordinary loader's
             * shape counts as the loader, with its unused halfword 0 and its
             * seventh call reaching the pair's first routine. It is held as
             * family 1 holds the same loader: its entry window and the
             * census, with its load of the boot entry at + 108. */
            else if((rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_EARLY_LOADER)) &&
               exec_loader(p,bytes,load,at,load+(uint32_t)pair,false,&shape,false)) {
                selected=at;ordinary=true;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_EARLY_LOADER);
                if(++loaders>1u) return false;
            }
#if KUI_NATIVE_BURRRN
            /* T36901M has the early pair and an ordinary loader with a
             * filled halfword at +114. Keep the full loader/caller census.
             * Both record directions pin this combination to one image. */
            else if((rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_BURRRN)) &&
               bytes==1360672u && load==UINT32_C(0x8c010000) &&
               pair==0xb2894u && at==0xcea48u &&
               exec_loader(p,bytes,load,at,load+(uint32_t)pair,false,&shape,true)) {
                selected=at;ordinary=true;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_BURRRN);
                if(++loaders>1u) return false;
            }
#endif
#endif
        }
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
        /* The additional conditional boot call runs during ordinary
         * initialization. Hook its head and the primary CRT jump only once
         * the heap initializer returns. On re-entry the jump is reached
         * before any clearing and the head before replacing the stack. */
        if(bytes==V8J_PROGRAM_BYTES && load==0x8c010000u && pair==0x33e94u &&
           !prologues && !loaders && !used && extra_count<=4u &&
           (rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_V8J))) {
            struct kui_sha256 h;
            uint8_t digest[32];
            kui_sha256_init(&h);kui_sha256_update(&h,image,bytes);kui_sha256_digest(&h,digest);
            if(!kui_native_v8j_owner(digest) ||
               u32(p+0x7f528u)!=0x8c008300u || u16(p+0x7f4e6u)!=0x470bu ||
               u32(p+0x4acd0u)!=0x8c08f4c0u || u32(p+0x4ad88u)!=0x8c08f4c0u ||
               u32(p+0x2cu)!=0x8c05acd8u || u32(p+0x4ace0u)!=0x8c05ace4u) return false;
            struct kui_vmu_native_patch_window windows[8]={
                {0x8c043e94u,8u},{0x8c043e9cu,12u},{0x8c08f4c0u,12u},{0x8c05acd8u,12u}};
            for(size_t i=0;i<extra_count;i++)windows[4u+i]=additional[i];
            if(!kui_vmu_native_patch_no_interiors(image,bytes,load,windows,4u+extra_count))return false;
            *out=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(*out),
                .family=KUI_VMU_NATIVE_EXIT_V8J,.load=load,.image_bytes=(uint32_t)bytes,.count=4u,
                .entries={windows[0].begin,windows[1].begin,windows[2].begin,windows[3].begin},
                .bios_vector_literal=load+(uint32_t)pair+0x1cu,.cleanup=cleanup};
            return true;
        }
#endif
        /* A corrupted bootstrap literal/thunk must not erase evidence of a
         * loader and downgrade the image to the pair-only capability. */
        size_t firmware_entry=SIZE_MAX;
        int firmware=loaders||prologues?0:
            firmware_exit_extra(p,bytes,load,pair,true,false,NULL,&firmware_entry EXIT_RULES_VALUE(SIZE_MAX)
                EXIT_RULES_VALUE(islands) EXIT_START_VALUE(start));
        if(firmware<0 || (firmware && !firmware_exit_no_crt(p,bytes)) || prologues!=loaders ||
           (!firmware && !early_consumers(p,bytes,load,pair,selected EXIT_RULES_VALUE(ordinary?108u:78u)
               EXIT_RULES_VALUE(islands) EXIT_START_VALUE(start))) ||
           (EXIT_RULES_PICK(loaders && !ordinary,loaders) &&
            !exec_compact_no_external_interiors(p,bytes,load,selected))) return false;
        uint32_t entries=loaders||firmware?3u:2u;
        struct kui_vmu_native_patch_window windows[8]={
            {load+(uint32_t)pair,8u},{load+(uint32_t)pair+8u,12u}};
        if(loaders) windows[2]=(struct kui_vmu_native_patch_window){load+(uint32_t)selected,12u};
        if(firmware) windows[2]=(struct kui_vmu_native_patch_window){load+(uint32_t)firmware_entry,12u};
        for(size_t i=0;i<extra_count;i++) windows[entries+i]=additional[i];
        if(!EXIT_NO_INTERIORS(islands)(image,bytes,load,windows,entries+extra_count)) return false;
#if KUI_NATIVE_EXIT_RULES
        if((rules&EXIT_RULES_SECOND) && !exit_rule_family(used,&rule_family)) return false;
#endif
        *out=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(*out),
            .family=firmware==2?KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL:
                firmware?KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_CHECK:
                loaders?KUI_VMU_NATIVE_EXIT_EARLY_COMPACT:KUI_VMU_NATIVE_EXIT_EARLY_PAIR,
            .load=load,.image_bytes=(uint32_t)bytes,.count=entries,
            .entries={load+(uint32_t)pair,load+(uint32_t)pair+8u,entries==3u?windows[2].begin:0u,0u},
            .bios_vector_literal=load+(uint32_t)pair+0x1cu,
            .exec_thunk=loaders?load+(uint32_t)selected+EXIT_RULES_PICK((ordinary?106u:76u),76u):0u,
            .cleanup=cleanup};
#if KUI_NATIVE_EXIT_RULES
        if(rule_family) {
            out->family=rule_family;
            if(!kui_vmu_native_exit_shape_valid(out)) {memset(out,0,sizeof(*out));return false;}
        }
#endif
        return true;
    }
    count=0u;bool loader_prologue=false;
    KUI_SCAN_FOR(size_t,at,0,at+24u<=bytes,4u,KUI_SCAN_2FE6,p,bytes,u16(p+at)==0x2fe6u) {
        if(u16(p+at)!=UINT16_C(0x2fe6)) continue;
        if(exec_prologue(p,bytes,at)) loader_prologue=true;
        if(bytes-at<0x78u) continue;
        struct exec_shape shape={0};bool matched=false;
        if(u16(p+at+2u)==UINT16_C(0x2fd6) && u16(p+at+4u)==UINT16_C(0x4f22) &&
           u16(p+at+6u)==UINT16_C(0x7ff4))
            matched=exec_loader(p,bytes,load,at,load+(uint32_t)pair,pvr,&shape EXIT_RULES_VALUE(false));
        else if(pvr && u16(p+at+2u)==UINT16_C(0x4f22) && u16(p+at+4u)==UINT16_C(0x7ff4))
            matched=exec_compact(p,bytes,load,at,&shape);
#if KUI_NATIVE_EXIT_RULES
        /* Rule b, family 13: beside a PVR pair the ordinary loader's shape
         * is tried as well, with its unused halfword 0. The census below is
         * family 1's with the PVR pair's shape; a restart routine is not
         * added to it. */
        if(!matched && pvr && (rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_PAIR_LOADER)) &&
           exec_loader(p,bytes,load,at,load+(uint32_t)pair,false,&shape,false)) {
            matched=true;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_PAIR_LOADER);
        }
        /* Rule e, family 16: beside the ordinary pair, the ordinary loader
         * whose every word matches but its unused halfword, which is the
         * linker's other fill value, 0xffff. All else is family 1's. */
        if(!matched && !pvr && (rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_FAMILY_FILL)) &&
           exec_loader(p,bytes,load,at,load+(uint32_t)pair,false,&shape,true)) {
            matched=true;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_FAMILY_FILL);
        }
        /* Rule g, family 18 (docs/cdda-groups-b-d-after-e1-study.md, "The
         * spec"): beside the ordinary pair the compact loader counts as the
         * loader exactly as beside the PVR pair: its full witness, its two
         * literals, its thunk's boot load and its six calls. Its census
         * below is family 3's with the ordinary pair's shape: the pair's
         * loads and the loader's boot load at + 78, nothing else, so a
         * firmware check beside it refuses. Its body is not closed. */
        if(!matched && !pvr && (rules&(EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT)
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
                | EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE)
#endif
                )) &&
           u16(p+at+2u)==UINT16_C(0x4f22) && u16(p+at+4u)==UINT16_C(0x7ff4) &&
           exec_compact(p,bytes,load,at,&shape)) {
            matched=true;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT);
        }
#endif
        if(matched) {exec=at;exec_shape=shape;if(++count>1u) return false;}
    }
    uint32_t entries=3u;bool firmware=false;
#if KUI_NATIVE_EXIT_RULES
    /* Rule d, family 15: beside a PVR pair and exactly one loader, the
     * compact one, the firmware question is asked as well, with the place
     * of the loader's load of the boot entry. Its answer must be the
     * firmware check, in a program without a restart routine: the check is
     * the fourth entry and its census stands in place of consumers(), as
     * for family 9. No check, or a negative answer, refuses. The question
     * is asked beside no other loader. */
    size_t fourth=SIZE_MAX;
    if(count==1u && pvr && exec_shape.family==KUI_VMU_NATIVE_EXIT_PVR_COMPACT &&
       (rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE))) {
        size_t firmware_entry=SIZE_MAX;
        if(firmware_exit_extra(p,bytes,load,pair,false,true,&pair_shape,&firmware_entry,
               exec+exec_shape.boot,islands EXIT_START_VALUE(SIZE_MAX))<=0 || !firmware_exit_no_crt(p,bytes)) return false;
        fourth=firmware_entry;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE);
    }
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    /* Rule j, ordinary pair. Preserve g's result when the firmware
     * check is absent. Select j only for the complete four-entry proof. */
    if(count==1u && used==EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT)) {
        size_t entry=SIZE_MAX;
        if((rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE)) &&
           firmware_exit_extra(p,bytes,load,pair,false,false,&pair_shape,&entry,
               exec+exec_shape.boot,islands EXIT_START_VALUE(SIZE_MAX))>0) {
            if(!firmware_exit_no_crt(p,bytes)) return false;
            fourth=entry;used=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE);
        } else if(!(rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT))) return false;
    }
#endif
#endif
#if KUI_NATIVE_EXIT_RULES
    bool restart_census=false;
#endif
    if(!count && !loader_prologue) {
        size_t firmware_entry=SIZE_MAX;
#if KUI_NATIVE_EXIT_RULES
        /* Rule h, family 19: beside the ordinary pair, with no loader and no
         * loader prologue, exactly one restart routine, its body the relaxed
         * witness and closed. The firmware question is asked with the place
         * of the routine's load of the boot entry (+ 36), and its census
         * stands in place of consumers(): the pair's loads and that one.
         * Rule i, family 20: the same, and the question finds the firmware
         * check (its own loads at + 16 and + 24); the check is the third
         * entry and the routine the fourth. */
        size_t restart=SIZE_MAX;
        if(!pvr && (rules&(EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_RESTART)|
               EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART)))) {
            for(size_t at=0;at+0x4cu<=bytes;at+=4u)
                if(crt_prologue(p,bytes,at)) {
                    if(restart!=SIZE_MAX) return false;
                    restart=at;
                }
            if(restart!=SIZE_MAX && (!crt_bootstrap(p,bytes,load,restart,true) ||
               !crt_no_external_interiors(p,bytes,load,restart))) return false;
        }
#endif
        int capability=firmware_exit_extra(p,bytes,load,pair,false,pvr,&pair_shape,&firmware_entry
            EXIT_RULES_VALUE(restart==SIZE_MAX?SIZE_MAX:restart+36u) EXIT_RULES_VALUE(islands)
            EXIT_START_VALUE(SIZE_MAX));
        if(capability<0) return false;
#if KUI_NATIVE_EXIT_RULES
        if(restart!=SIZE_MAX && capability) {
            if(capability!=1 || !(rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART))) return false;
            exec=firmware_entry;firmware=true;fourth=restart;
            used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART);
            exec_shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_FIRMWARE_CHECK,0u,0u};
        } else if(restart!=SIZE_MAX) {
            if(!(rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_RESTART))) return false;
            exec=restart;restart_census=true;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_RESTART);
            exec_shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_PAIR_RESTART,0u,0u};
        } else
#endif
        if(capability) {
            if(!firmware_exit_no_crt(p,bytes)) return false;
            exec=firmware_entry;firmware=true;
            exec_shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_FIRMWARE_CHECK,0u,0u};
        } else if(!pvr) {
            exec_shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_PAIR_ONLY,0u,0u};entries=2u;
#if KUI_NATIVE_EXIT_RULES
        } else if(rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY)) {
            /* Rule a, family 12: the PVR pair alone takes the branch of the
             * ordinary pair alone. Its census below is family 4's, with the
             * PVR pair's shape. */
            exec_shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_PAIR_ONLY,0u,0u};entries=2u;
            used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY);
#endif
        } else return false;
    } else if(count!=1u) return false;
    size_t crt=SIZE_MAX;
#if KUI_NATIVE_EXIT_RULES
    /* Rule f, family 17: beside a PVR pair and exactly one loader, the PVR
     * one, whose whole body is closed, a census hit inside the loader's own
     * table of literals (loader + 124 to + 168) is a data word and is
     * skipped. Exactly one such word: none is the plain arrangement, two or
     * more refuse. A restart routine refuses, because its census below
     * skips nothing. */
    size_t table=SIZE_MAX;unsigned data=0u;
    if(count==1u && pvr && exec_shape.family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR &&
       (rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL)) &&
       exec_pvr_no_external_interiors(p,bytes,load,exec)) table=exec+0x7cu;
#endif
    bool ordinary_consumers=firmware || EXIT_RULES_PICK(fourth!=SIZE_MAX || restart_census ||,)
        consumers(p,bytes,load,pair,exec,&pair_shape,&exec_shape,SIZE_MAX
            EXIT_RULES_VALUE(table) EXIT_RULES_VALUE(&data) EXIT_RULES_VALUE(islands));
#if KUI_NATIVE_EXIT_RULES
    if(data>1u) return false;
    if(data) used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL);
#endif
    if(exec_shape.family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR) {
        /* The reviewed extension is the PVR-clear executable family with
         * exactly one complete additional CRT restart entry. A malformed or
         * unaccounted consumer never falls back to the older proof. */
        unsigned matches=0u;
        for(size_t at=0;at+0x4cu<=bytes;at+=4u)
            if(crt_prologue(p,bytes,at)) {
                if(++matches>1u || !crt_bootstrap(p,bytes,load,at EXIT_RULES_VALUE(false))) return false;
                crt=at;
            }
        if(matches) {
            if(!crt_no_external_interiors(p,bytes,load,crt) ||
               !consumers(p,bytes,load,pair,exec,&pair_shape,&exec_shape,crt
                   EXIT_RULES_VALUE(SIZE_MAX) EXIT_RULES_VALUE(NULL) EXIT_RULES_VALUE(islands))) return false;
            exec_shape.family=KUI_VMU_NATIVE_EXIT_CRT_BOOTSTRAP;entries=4u;
        } else if(!ordinary_consumers) return false;
    } else if(!ordinary_consumers) return false;
    uint32_t terminal_table=0u;
    if(exec_shape.family==KUI_VMU_NATIVE_EXIT_PAIR_ONLY) {
        uint32_t common;
        int capability=terminal_dispatch(p,bytes,load,load+(uint32_t)pair,
            load+(uint32_t)pair+pair_shape.second,&common,&terminal_table);
        if(capability<0) return false;
#if KUI_NATIVE_EXIT_RULES
        /* There is no terminal-dispatch form of the PVR pair. */
        if(capability && pvr) return false;
#endif
        if(capability) {
            exec_shape.family=KUI_VMU_NATIVE_EXIT_TERMINAL_DISPATCH;
            exec=(size_t)(physical(common)-physical(load));entries=3u;
        }
    }
#if KUI_NATIVE_EXIT_RULES
    if(fourth!=SIZE_MAX) {entries=4u;crt=fourth;}
#endif
    struct kui_vmu_native_patch_window windows[9]={
        {load+(uint32_t)pair,12u},{load+(uint32_t)pair+pair_shape.second,12u},{load+(uint32_t)exec,12u}};
    if(entries==4u) windows[3]=(struct kui_vmu_native_patch_window){load+(uint32_t)crt,12u};
    for(size_t i=0;i<extra_count;i++) windows[entries+i]=additional[i];
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
    if(pools==EXIT_POOLS_HALF) {
        if(!kui_vmu_native_patch_no_interiors_half(image,bytes,load,windows,entries+extra_count)) return false;
    } else
#endif
#if KUI_NATIVE_EXIT_RULES && KUI_NATIVE_ISLAND_PAIR
    if(pools==EXIT_POOLS_PAIR) {
        if(used!=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART) ||
           !kui_vmu_native_patch_no_interiors_pair(image,bytes,load,windows,entries+extra_count)) return false;
    } else
#endif
    if(!EXIT_NO_INTERIORS(islands)(image,bytes,load,windows,entries+extra_count)) return false;
#if KUI_NATIVE_EXIT_RULES
    if((rules&EXIT_RULES_SECOND) && !exit_rule_family(used,&rule_family)) return false;
#endif
    *out=(struct kui_vmu_native_exit){.version=KUI_VMU_NATIVE_EXIT_VERSION,.bytes=sizeof(*out),
        .family=exec_shape.family,.load=load,.image_bytes=(uint32_t)bytes,.count=entries,
        .entries={windows[0].begin,windows[1].begin,entries>=3u?windows[2].begin:0u,
            entries==4u?windows[3].begin:0u},
        .bios_vector_literal=load+(uint32_t)pair+pair_shape.vector,
        .exec_thunk=terminal_table||firmware EXIT_RULES_PICK(|| restart_census,)?0u:
            entries>=3u?load+(uint32_t)exec+exec_shape.thunk:0u,.cleanup=cleanup};
    if(terminal_table) out->terminal_dispatch.table=terminal_table;
#if KUI_NATIVE_EXIT_RULES
    if(rule_family) {
        out->family=rule_family;
        if(!kui_vmu_native_exit_shape_valid(out)) {memset(out,0,sizeof(*out));return false;}
    }
#endif
    return true;
}
#if KUI_NATIVE_EXIT_RULES
bool kui_vmu_native_exit_discover_guarded(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,
    struct kui_vmu_native_exit *out) {
    return exit_discover(image,bytes,load,additional,extra_count,out,0u
        EXIT_POOLS_VALUE(EXIT_POOLS_ONE) EXIT_START_VALUE(SIZE_MAX));
}
bool kui_vmu_native_exit_discover_rules(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,uint32_t rules,
    struct kui_vmu_native_exit *out) {
    return exit_discover(image,bytes,load,additional,extra_count,out,
        (rules&~(EXIT_RULES_SECOND|EXIT_RULES_ISLANDS))|EXIT_RULES_SECOND
        EXIT_POOLS_VALUE(EXIT_POOLS_ONE) EXIT_START_VALUE(SIZE_MAX));
}
#if KUI_NATIVE_ISLAND_PAIR
/* Reviewed member of the GUI-only two-pool rule. The identity permits
 * another proof attempt. It supplies no pointers or geometry. */
bool kui_vmu_native_exit_pair_image(const uint8_t sha256[32],size_t bytes) {
    static const uint8_t magforce_us[32]={
        0x8d,0xaa,0x65,0x9f,0x15,0xe1,0xad,0x90,0xbe,0xe4,0x24,0x21,0x1c,0xef,0xc4,0x7b,
        0xb7,0xe4,0xed,0xa7,0x10,0xab,0x7b,0x74,0xa4,0xab,0x8f,0x59,0x0e,0x39,0x1e,0xa3};
    return bytes==535880u && sha256 && !memcmp(sha256,magforce_us,sizeof(magforce_us));
}
bool kui_vmu_native_exit_discover_pair(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,uint32_t rules,
    const uint8_t sha256[32],struct kui_vmu_native_exit *out) {
    const uint32_t family=KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART;
    return load==0x8c010000u && (rules&EXIT_RULE(family)) && kui_vmu_native_exit_pair_image(sha256,bytes) &&
        exit_discover(image,bytes,load,additional,extra_count,out,
            EXIT_RULE(family)|EXIT_RULES_SECOND|EXIT_RULES_ISLANDS
            EXIT_POOLS_VALUE(EXIT_POOLS_PAIR) EXIT_START_VALUE(SIZE_MAX)) && out->family==family;
}
#endif
bool kui_vmu_native_exit_discover_proof(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,uint32_t rules,
    struct kui_vmu_native_exit *out) {
    rules&=~(EXIT_RULES_SECOND|EXIT_RULES_ISLANDS);
    return exit_discover(image,bytes,load,additional,extra_count,out,
        rules?rules|EXIT_RULES_SECOND|EXIT_RULES_ISLANDS:EXIT_RULES_ISLANDS
        EXIT_POOLS_VALUE(EXIT_POOLS_ONE) EXIT_START_VALUE(SIZE_MAX));
}
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
/* South Park Rally (US) (docs/cdda-b2-build.md). The first routine its main
 * calls makes sure that the stack lies no higher than 8C010000, and calls the
 * boot entry only when it does. It runs once, on the disc's own start-up
 * stack at 8C00F400 and before the call that the reader's hook borrows, so the
 * boot entry is never called. The routine is checked here, and its one load
 * of the boot entry passed by. All else is today's check, and its family. */
bool kui_vmu_native_exit_discover_rally(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,
    const uint8_t sha256[32],struct kui_vmu_native_exit *out) {
    static const uint8_t rally_us[32]={
        0xe0,0x65,0xc0,0xd3,0x70,0x54,0x05,0xc7,0x3a,0xf6,0x08,0xeb,0xa6,0x54,0xa5,0x8c,
        0x25,0xe5,0xa8,0x78,0x08,0x8c,0x0d,0xa4,0x44,0x2c,0x71,0xc5,0x2e,0xc6,0xcc,0x77};
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    /* Europe: the same routine 0x780 higher. */
    static const uint8_t rally_europe[32]={
        0xe3,0xdb,0x6d,0x0a,0xa0,0xcb,0x10,0xc9,0x6d,0x0e,0xa6,0x2f,0x82,0xa9,0x12,0xd1,
        0xdd,0x61,0x84,0x7d,0xac,0x49,0x7f,0x3c,0x3f,0x2a,0xc3,0xad,0x74,0x31,0xce,0x4e};
    const bool europe=bytes==1184772u;
    const uint8_t *const own=europe?rally_europe:rally_us;
    const size_t OWN_BYTES=europe?1184772u:1182628u,ROUTINE=europe?0xa59e0u:0xa5260u;
#else
    enum {OWN_BYTES=1182628u,ROUTINE=0xa5260};
    const uint8_t *const own=rally_us;
#endif
    static const struct witness w[]={{2,0x4f22},{4,0x7ffc},{6,0x3f16},{8,0x8b02},{12,0x410b},{14,0x0009},
        {16,0x7f04},{18,0x4f26},{20,0x000b},{22,0x0009}};
    return image && load==0x8c010000u && bytes==OWN_BYTES && sha256 && !memcmp(sha256,own,32u) &&
        WORDS((const uint8_t *)image,ROUTINE,w) &&
        value_at(image,bytes,load,ROUTINE,1u,ROUTINE+0x18u,UINT32_C(0x8c010000)) &&
        value_at(image,bytes,load,ROUTINE+10u,1u,ROUTINE+0x1cu,UINT32_C(0x8c008300)) &&
        exit_discover(image,bytes,load,additional,extra_count,out,0u,EXIT_POOLS_ONE,ROUTINE+10u) &&
        out->family==KUI_VMU_NATIVE_EXIT_EARLY_PAIR;
}
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
/* Mortal Kombat Gold (US), both versions (docs/cdda-mk-gold-study.md). Its
 * start-up calls the boot entry only while a flag of its own is zero, and the
 * program file holds 1 there; no other word of the file names the flag. The
 * test is checked here, with the flag's word, and its one load of the boot
 * entry passed by. All else is today's check, and its family. */
bool kui_vmu_native_exit_discover_mk_gold(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,
    const uint8_t sha256[32],struct kui_vmu_native_exit *out) {
    static const struct {uint32_t bytes,routine,pool,flag;uint8_t sha256[32];} rows[]={
        /* 758-T-9701N, V1.006 */
        {6326337u,0x4e440u,0xd4u,0x8c21f03cu,{
            0x05,0x18,0x52,0x48,0x20,0xd8,0xa2,0x4d,0x69,0x78,0xb4,0x94,0xcf,0x71,0xa3,0x19,
            0x63,0x5b,0xbe,0x6f,0x8a,0xd2,0xc8,0x94,0x1c,0xf8,0x5b,0xfa,0x41,0xd1,0xe3,0x7a}},
        /* 759-T-9701N, V1.001 */
        {6290273u,0x4d8a0u,0x94u,0x8c21cbd4u,{
            0xe2,0x42,0x1e,0xa4,0xc5,0x02,0xa5,0x93,0x80,0xe0,0xff,0x7b,0x93,0x35,0xaa,0x84,
            0x87,0x81,0x61,0x06,0x14,0x71,0xd8,0x50,0x5b,0x0c,0x81,0xed,0x36,0x2a,0x99,0x8c}},
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
        /* 757-T9701D, Europe V1.006 */
        {6327873u,0x4e440u,0xd4u,0x8c21f61cu,{
            0x7a,0x7d,0x07,0xf5,0x6d,0xd5,0xd7,0xa5,0x6e,0xc6,0x0a,0x8f,0x37,0x01,0x68,0xb3,
            0x3e,0xef,0xda,0x74,0xbf,0xfd,0xcc,0x17,0x3f,0x38,0xf2,0x7a,0x97,0xfb,0x34,0x4e}},
#endif
    };
    static const struct witness w[]={{0,0x2f86},{0x10,0x4f22},{0x12,0x410b},{0x14,0x6ef3},{0x18,0x6132},
        {0x1a,0x2118},{0x1c,0x8f03},{0x1e,0xe101},{0x22,0x420b},{0x24,0x2312},{0x28,0x410b},{0x2a,0x0009}};
    if(!image || load!=0x8c010000u || !sha256) return false;
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++) {
        if(bytes!=rows[i].bytes || memcmp(sha256,rows[i].sha256,32u)) continue;
        const uint8_t *p=image,*flag=p+(rows[i].flag-load);const size_t at=rows[i].routine,pool=at+rows[i].pool;
        return WORDS(p,at,w) && value_at(p,bytes,load,at+0x16u,3u,pool,rows[i].flag) &&
            flag[0]==1u && !(flag[1]|flag[2]|flag[3]) &&
            value_at(p,bytes,load,at+0x20u,2u,pool+4u,UINT32_C(0x8c008300)) &&
            exit_discover(image,bytes,load,additional,extra_count,out,0u,EXIT_POOLS_ONE,at+0x20u) &&
            out->family==KUI_VMU_NATIVE_EXIT_EARLY_PAIR;
    }
    return false;
}
#endif
#if defined(KUI_NATIVE_EXIT_LEFTOVER) && KUI_NATIVE_EXIT_LEFTOVER
/* Sydney 2000 (docs/stragglers-for-3.0-study.md, 3). Beside its own start-up
 * the program holds a second one, the GNU compiler's, which nothing leads to.
 * Is the word at `slot` a constant? Then a PC-relative load before it reads
 * it, and its halfwords are no instructions. */
static bool leftover_constant(const uint8_t *p,size_t slot) {
    for(size_t at=slot>1024u?slot-1024u:0u;at+4u<=slot;at+=2u) {
        const uint16_t op=u16(p+at);
        if((op&0xf000u)==0xd000u && ((at+4u)&~(size_t)3u)+4u*(op&255u)==slot) return true;
    }
    return false;
}
/* No way into the routine's 0x4c bytes: nothing runs on into it, and no
 * branch, pointer or address computation outside it names it. Its halt loop
 * at + 48 may be named, as in crt_no_external_interiors(). */
static bool leftover_unreached(const uint8_t *p,size_t bytes,uint32_t load,size_t crt) {
    const uint32_t first=physical(load)+(uint32_t)crt,last=first+0x4cu,halt=first+48u;
    if(crt<4u) return false;
    const uint16_t before=u16(p+crt-4u);
    if(before!=0x000bu && before!=0x002bu && (before&0xf000u)!=0xa000u && (before&0xf0ffu)!=0x402bu &&
       (before&0xf0ffu)!=0x0023u && !leftover_constant(p,crt-4u)) return false;
    for(size_t at=0;at+2u<=bytes;at+=2u) {
        if(at>=crt && at<crt+0x4cu) continue;
        const uint16_t op=u16(p+at);int32_t d=0;bool named=false;
        if((op&0xe000u)==0xa000u) {d=(int32_t)((op&4095u)^2048u)-2048;named=true;}
        else if((op&0xf900u)==0x8900u) {d=(int32_t)((op&255u)^128u)-128;named=true;}
        uint32_t target=physical(load+(uint32_t)at+4u+(uint32_t)(2*d));
        if((op&0xff00u)==0xc700u) {target=physical(((load+(uint32_t)at+4u)&~3u)+4u*(op&255u));named=true;}
        if(named && target>=first && target<last && target!=halt && !leftover_constant(p,at&~(size_t)3u)) return false;
        if(!(at&3u) && at+4u<=bytes) {
            const uint32_t pointer=u32(p+at);
            if(direct(pointer) && physical(pointer)>=first && physical(pointer)<last && physical(pointer)!=halt) return false;
        }
    }
    return true;
}
/* Exactly one such routine, whole and with no way into it: its one load of
 * the boot entry is passed by. All else is today's check, and its family. */
bool kui_vmu_native_exit_discover_leftover(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,struct kui_vmu_native_exit *out) {
    static const struct witness w[]={{0,0x006a},{2,0xc906},{4,0x406a},{8,0x6f02},{14,0xe000},{16,0x6303},
        {18,0xa002},{20,0x3548},{22,0x0434},{24,0x7001},{26,0x3507},{28,0x89fb},{32,0x400b},{34,0x0009},
        {38,0x400b},{40,0x0009},{44,0x400b},{46,0x0009},{48,0xaffe},{50,0x0009}};
    const uint8_t *p=image;size_t crt=SIZE_MAX;
    if(!image || load!=0x8c010000u || bytes>UINT32_C(0xc00000)) return false;
    for(size_t at=0;at+0x4cu<=bytes;at+=4u) {
        if(!crt_prologue(p,bytes,at)) continue;
        if(crt!=SIZE_MAX || !WORDS(p,at,w) ||
           !value_at(p,bytes,load,at+36u,0u,at+0x34u,UINT32_C(0x8c008300))) return false;
        crt=at;
    }
    return crt!=SIZE_MAX && leftover_unreached(p,bytes,load,crt) &&
        exit_discover(image,bytes,load,additional,extra_count,out,0u,EXIT_POOLS_ONE,crt+36u) &&
        out->family==KUI_VMU_NATIVE_EXIT_EARLY_PAIR;
}
#endif
/* Virtual-On (US) (docs/cdda-b2-build.md): rule g's record, with the interior
 * scan that proves its pool beside the earlier one. The identity permits the
 * attempt. It supplies no pointers or geometry. */
bool kui_vmu_native_exit_discover_half(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t extra_count,uint32_t rules,
    const uint8_t sha256[32],struct kui_vmu_native_exit *out) {
    static const uint8_t virtual_on_us[32]={
        0x9c,0xff,0xbc,0x89,0xb8,0xfb,0x1f,0xe2,0x31,0xec,0xaa,0x51,0xd5,0x4f,0x81,0x6f,
        0xc9,0x3d,0x93,0x74,0xab,0xc0,0x39,0x57,0xa2,0x29,0x86,0xc5,0xbc,0x8a,0xa6,0x8f};
    const uint32_t family=KUI_VMU_NATIVE_EXIT_PAIR_COMPACT;
    return load==0x8c010000u && bytes==1633612u && (rules&EXIT_RULE(family)) && sha256 &&
        !memcmp(sha256,virtual_on_us,sizeof(virtual_on_us)) &&
        exit_discover(image,bytes,load,additional,extra_count,out,
            EXIT_RULE(family)|EXIT_RULES_SECOND|EXIT_RULES_ISLANDS,EXIT_POOLS_HALF,SIZE_MAX) && out->family==family;
}
#endif
#endif
bool kui_vmu_native_exit_discover(const void *image,size_t bytes,uint32_t load,
    struct kui_vmu_native_exit *out) {
    return kui_vmu_native_exit_discover_guarded(image,bytes,load,NULL,0u,out);
}
