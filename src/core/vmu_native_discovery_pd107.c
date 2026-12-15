/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-early-sdk-pd107-spec.md 3.3: the pd 1.07 controller driver
 * (family 5), found from the image alone. K-UI's record builder and host
 * tests only; every other build compiles this file to nothing. Each table
 * is the driver's code in every pd 1.07 program of the corpus, as exact
 * halfwords; a literal word whose value differs between programs is a hole,
 * and each literal the record needs is decoded from its own load. */
#include "kui/vmu_native_discovery.h"
#ifndef KUI_NATIVE_PD107_DISCOVERY
#define KUI_NATIVE_PD107_DISCOVERY 0
#endif
#if KUI_NATIVE_PD107_DISCOVERY
#if !KUI_NATIVE_PD107
#error "Family 5's discovery needs the family-5 record form (KUI_NATIVE_PD107)"
#endif
#if KUI_ON_CONSOLE && !KUI_GUI_DIGEST_REUSE
#error "Family 5's discovery is for K-UI's record builder and host tests"
#endif
#include "kui/hash.h"
#include "kui/native_scan_index.h"
#include "kui/sha256_prefix.h"
#include <string.h>

/* From the DMA start routine at S-0x8e through the consumer's first 0x20
 * bytes at S+0x10e: the routine, the submit window at S, the gate at
 * S+0x90, the ready at S+0xf8 and the consumer. The window's two MOV.W
 * literals are 0x10ec at S+0xa6 and 0x0fd0 at S+0xb0. The four long
 * literals from S+0xba to S+0xc9 (the manager cell, the lock cell and two
 * routines) are the one hole. */
#define PD107_BEFORE 0x8eu
#define PD107_BLOCK 0x1bcu
#define PD107_HOLE_FIRST (PD107_BEFORE+0xbau)
#define PD107_HOLE_END (PD107_BEFORE+0xcau)
static const uint16_t pd107_block[PD107_BLOCK/2u]={
    0x2fe6,0x2fd6,0x2f86,0x4f22,0xde4f,0x64e2,0x9091,0x004e,0x8801,0x8901,0xa07e,0xe0fd,
    0x908c,0xed01,0x024e,0x5326,0x23d8,0x8901,0xa076,0xe0ff,0xd348,0x6032,0x401b,0x8905,
    0xd147,0xb1d5,0x2f16,0x7f04,0xa06c,0xe0fe,0x63e2,0x6233,0x9079,0x012e,0x7004,0x0316,
    0xbeb1,0x0009,0x62e2,0x6023,0x0009,0x6323,0x9170,0x313c,0x6112,0x4108,0x936d,0x330c,
    0x313c,0x6012,0x916a,0x312c,0x2102,0x63e2,0x9062,0x083e,0x7804,0x6033,0x0009,0x6433,
    0x915e,0x314c,0x6412,0x4408,0x935b,0x330c,0xd233,0x343c,0x420b,0x6442,0x2802,0x63e2,
    0x9050,0x023e,0x12d6,0xe500,0x63e2,0x9050,0x0356,0x63e2,0x904a,0x023e,0x22da,0x0326,
    0x63e2,0x6033,0x0009,0x6233,0x9142,0x312c,0x6112,0x4108,0x923f,0x320c,0x312c,0x6012,
    0x913e,0x313c,0x2102,0x63e2,0x903b,0x023e,0x22da,0xe718,0x0326,0xe600,0x63e2,0x9035,
    0x0356,0x64e2,0x7428,0x60e2,0x9331,0x330c,0x336c,0x6230,0x2228,0x8d08,0x7601,0x8446,
    0x8047,0x6053,0x0009,0x8046,0x5346,0x1437,0x1406,0x3673,0x8fed,0x742c,0x63e2,0x9014,
    0xd210,0x0356,0x6322,0x2350,0x6053,0x0009,0x4f26,0x68f6,0x6df6,0x000b,0x6ef6,0x4f22,
    0xd309,0x6432,0x9005,0x024e,0x2228,0x8915,0x4f26,0x000b,0xe0fd,0x0fb8,0x10ec,0x0fac,
    0x10b0,0x10a0,0x10a8,0x0fd0,0x0fc4,0x10ac,0x0fd4,0x0f90,0x0000,0x0000,0x0000,0x0000,
    0x0000,0x0000,0x0000,0x0000,0x9075,0x034e,0x5036,0xc801,0x8902,0x4f26,0x000b,0xe0ff,
    0xd339,0x6032,0x401b,0x8906,0xd138,0xb135,0x2f16,0x7f04,0x4f26,0x000b,0xe0fe,0xe000,
    0x4f26,0x000b,0x0009,0xe101,0x905e,0xd233,0x6322,0xe200,0x0316,0xd12f,0x6312,0x2320,
    0x000b,0x6023,0xd22e,0x6322,0x9053,0x013e,0x2118,0x8901,0xa040,0x0009,0x2fe6,0x2fd6,
    0x2fc6,0x2fb6,0x2fa6,0x2f96,0x2f86,0xe906
};
/* The window's six words, which start the search, and the two its resume
 * runs (S+12 MOV.W 0x0fd0 into R0, S+14 the R5 store). */
static const uint16_t pd107_window[8]={0x63e2,0x9050,0x023e,0x12d6,0xe500,0x63e2,0x9050,0x0356};
/* The Maple server entry through two words after its consumer call. The
 * call (JSR @R2) is 0x38 bytes after the entry, after CMP/PZ R12, BF/S,
 * MOV #0,R13 and the consumer's load (MOV.L @(disp,PC),R2 at +0x36). */
#define PD107_SERVER 0x40u
#define PD107_SERVER_CALL 0x38u
static const uint16_t pd107_server[PD107_SERVER/2u]={
    0xe301,0xd23b,0x2fe6,0x2fd6,0x2fc6,0x2fb6,0x2fa6,0x2f96,0x2f86,0x4f22,0xd138,0x410b,
    0x2232,0x88fe,0x8f07,0x6c03,0xe101,0x9064,0xd335,0x6232,0x0216,0xa055,0x0009,0xda33,
    0x4c11,0x8f46,0xed00,0xd232,0x420b,0x0009,0x62a3,0xd032
};
/* The driver entry at S-0x3d2, its first 0x24 bytes: R3 loads the static
 * manager and R14 the manager cell, R0 the offset 0xfbc; the entry stores
 * the static manager in the cell and the two buffers at +0xfbc (R4) and
 * +0xfc0 (R6). The layout proof witnesses the rest. */
#define PD107_ENTRY_AT 0x3d2u
static const uint16_t pd107_entry_head[18]={
    0x2fe6,0xe51f,0xd345,0x2fd6,0x2fc6,0x6233,0x907b,0x2fb6,0x2fa6,0x2f96,0x4f22,0xde40,
    0x2e32,0x0246,0x63e2,0x7004,0x0366,0x70fc
};
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p) {return (uint32_t)u16(p)|(uint32_t)u16(p+2)<<16;}
static uint32_t physical(uint32_t a) {return a&0x1fffffffu;}
static bool ram(uint32_t a) {
    uint32_t area=a&0xe0000000u,p=physical(a);
    return (area==0u || area==0x80000000u || area==0xa0000000u) &&
        p>=0x0c010000u && p<0x0d000000u;
}
static bool valid(const void *image,size_t n,uint32_t base) {
    return image && n>=2u && n<=0xc00000u && n<=UINTPTR_MAX-(uintptr_t)image &&
        ram(base) && !(base&3u) && n<=0x0d000000u-physical(base);
}
static bool index_of(uint32_t a,uint32_t base,size_t n,size_t bytes,size_t *at) {
    uint32_t p=physical(a),b=physical(base);
    if(!ram(a) || (a&3u) || p<b || p-b>n || bytes>n-(p-b)) return false;
    *at=p-b;return true;
}
static bool direct_ram_span(uintptr_t a,size_t n,uint32_t *p) {
#if UINTPTR_MAX > UINT32_MAX
    if(a>UINT32_MAX) return false;
#endif
    uint32_t address=(uint32_t)a,area=address&0xe0000000u;
    *p=physical(address);
    return (area==0u || area==0x80000000u || area==0xa0000000u) &&
        *p>=0x0c000000u && *p<0x0d000000u && n<=0x0d000000u-*p;
}
static bool aliased_overlap(uintptr_t a,size_t an,uintptr_t b,size_t bn) {
    uint32_t ap,bp;
    return direct_ram_span(a,an,&ap) && direct_ram_span(b,bn,&bp) &&
        ap<bp+bn && bp<ap+an;
}
/* A PC-relative MOV.L of register reg at offset at, decoded to its literal
 * and the literal's offset. */
static bool pc_slot(const uint8_t *p,size_t n,uint32_t base,size_t at,unsigned reg,uint32_t *value,size_t *slot) {
    if(at>n || n-at<2u || (u16(p+at)&0xff00u)!=(0xd000u|reg<<8)) return false;
    if(!index_of(((base+(uint32_t)at+4u)&~3u)+4u*(u16(p+at)&255u),base,n,4u,slot)) return false;
    *value=u32(p+*slot);return true;
}
static bool pc_literal(const uint8_t *p,size_t n,uint32_t base,size_t at,unsigned reg,uint32_t *value) {
    size_t slot;return pc_slot(p,n,base,at,reg,value,&slot);
}
static bool pc_word(const uint8_t *p,size_t n,size_t at,unsigned reg,uint16_t value) {
    if(at>n || n-at<2u || (u16(p+at)&0xff00u)!=(0x9000u|reg<<8)) return false;
    size_t slot=at+4u+2u*(u16(p+at)&255u);
    return slot<=n && n-slot>=2u && u16(p+slot)==value;
}
static bool halfwords(const uint8_t *p,const uint16_t *w,size_t count,size_t hole,size_t hole_end) {
    for(size_t i=0;i<count;i++) if((2u*i<hole || 2u*i>=hole_end) && u16(p+2u*i)!=w[i]) return false;
    return true;
}
/* Every aligned word that holds the lock cell's address (any alias), every
 * PC-relative MOV.L that loads such a word, and none of the five
 * instructions after a load stores through its register (MOV.L Rm,@Rn).
 * The cell then keeps the image's cached pointer, lock cell + 4. */
static bool lock_never_stored(const uint8_t *p,size_t n,uint32_t base,uint32_t lock) {
    unsigned words=0;
    KUI_SCAN_FOR(size_t,w,0,w<n && n-w>=4u,4u,(physical(lock)>=0x0c000000u && physical(lock)<0x0d000000u?KUI_SCAN_WORD:0u),p,n,physical(u32(p+w))==physical(lock)) {
        if(physical(u32(p+w))!=physical(lock)) continue;
        ++words;
        /* (base+at+4)&~3 + 4*disp == base+w with disp at most 255. */
        size_t from=w>1024u?w-1024u:0u;
        for(size_t at=from;at<w;at+=2u) {
            uint16_t op=u16(p+at);size_t slot;uint32_t value;
            if((op&0xf000u)!=0xd000u || !pc_slot(p,n,base,at,(op>>8)&15u,&value,&slot) || slot!=w) continue;
            const unsigned reg=(op>>8)&15u;
            for(size_t x=at+2u;x<=at+10u && x<n && n-x>=2u;x+=2u) {
                uint16_t store=u16(p+x);
                if((store&0xf00fu)==0x2002u && ((store>>8)&15u)==reg) return false;
            }
        }
    }
    return words!=0u;
}
/* The block at site S: the routine, window, gate, ready and consumer; the
 * manager cell from the routine's R14 literal, the same cell in the gate,
 * the ready and the consumer; the lock cell from the routine's load before
 * its TAS.B, the same cell in the window's and the two later lock loads; the
 * driver entry at S-0x3d2 with the static manager, cell - 0x10f4. */
static bool block_at(const uint8_t *p,size_t n,uint32_t base,size_t site,
    struct kui_vmu_native_discovery *r) {
    if((site&3u)!=2u || site<PD107_ENTRY_AT || site>n || n-site<PD107_BLOCK-PD107_BEFORE) return false;
    const size_t s=site-PD107_BEFORE;
    if(!halfwords(p+s,pd107_block,PD107_BLOCK/2u,PD107_HOLE_FIRST,PD107_HOLE_END) ||
       !halfwords(p+site,pd107_window,8u,0u,0u) ||
       !pc_word(p,n,site+2u,0u,0x10ecu) || !pc_word(p,n,site+12u,0u,0x0fd0u) ||
       u16(p+site+0xa6u)!=0x10ecu || u16(p+site+0xb0u)!=0x0fd0u) return false;
    uint32_t cell,lock,value;
    static const struct {int16_t at;uint8_t reg;} cells[]={{0x92,3},{0xfc,2},{0x10e,2}},
        locks[]={{0x7a,2},{0xda,3},{0x104,1}};
    if(!pc_literal(p,n,base,site-0x86u,14u,&cell) || !pc_literal(p,n,base,site-0x66u,3u,&lock)) return false;
    for(unsigned i=0;i<3u;i++)
        if(!pc_literal(p,n,base,site+(size_t)cells[i].at,cells[i].reg,&value) || value!=cell ||
           !pc_literal(p,n,base,site+(size_t)locks[i].at,locks[i].reg,&value) || value!=lock) return false;
    const uint32_t manager=cell-0x10f4u;
    size_t entry=site-PD107_ENTRY_AT,at;
    if(!ram(cell) || !ram(manager) || !ram(lock) || ((cell|lock)&3u) ||
       physical(manager)>0x0d000000u-0x1100u ||
       !halfwords(p+entry,pd107_entry_head,18u,0u,0u) ||
       !pc_literal(p,n,base,entry+4u,3u,&value) || value!=manager ||
       !pc_literal(p,n,base,entry+0x16u,14u,&value) || value!=cell ||
       !pc_word(p,n,entry+0xcu,0u,0x0fbcu)) return false;
    if(!index_of(lock,base,n,4u,&at) || u32(p+at)!=lock+4u || !lock_never_stored(p,n,base,lock)) return false;
    r->submit=base+(uint32_t)site;r->resume=r->submit+12u;
    r->initializer=base+(uint32_t)entry;r->manager_cell=cell;
    r->manager_initial=manager;r->lock_cell=lock;return true;
}
/* The one server: CMP/PZ R12; BF/S; MOV #0,R13; the consumer's load into
 * R2; JSR @R2; NOP, 0x38 bytes after its entry. The gate's slot is 12
 * bytes before the consumer's and the ready's 16 after; the consumer's slot
 * is loaded once and the consumer's address is in exactly one image word. */
static int server(const uint8_t *p,size_t n,uint32_t base,size_t site,struct kui_vmu_native_discovery *r) {
    unsigned found=0;size_t call=0;
    for(size_t at=PD107_SERVER_CALL-8u;at<n && n-at>=12u;at+=2u) {
        if(u16(p+at)!=0x4c11u || u16(p+at+2u)!=0x8f46u || u16(p+at+4u)!=0xed00u ||
           (u16(p+at+6u)&0xff00u)!=0xd200u || u16(p+at+8u)!=0x420bu || u16(p+at+10u)!=0x0009u) continue;
        if(++found>1u) return -2;
        call=at+8u;
    }
    if(!found) return 0;
    const size_t entry=call-PD107_SERVER_CALL;
    size_t slot,gate_slot,ready_slot;uint32_t consumer;
    if(n-entry<PD107_SERVER || !halfwords(p+entry,pd107_server,PD107_SERVER/2u,0u,0u) ||
       !pc_slot(p,n,base,call-2u,2u,&consumer,&slot) || slot<12u ||
       !index_of(base+(uint32_t)slot-12u,base,n,32u,&gate_slot)) return -1;
    ready_slot=slot+16u;
    const uint32_t gate=u32(p+gate_slot),ready=u32(p+ready_slot),s=physical(base)+(uint32_t)site;
    if(!ram(consumer) || !ram(gate) || !ram(ready) || ((consumer|gate|ready)&1u) ||
       physical(consumer)!=s+0x10eu || physical(gate)!=s+0x90u || physical(ready)!=s+0xf8u) return -1;
    unsigned loads=0,words=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=2u,2u,KUI_SCAN_MOVL|KUI_SCAN_WORD,p,n,(u16(p+at)&0xf000u)==0xd000u || (!(at&3u) && n-at>=4u && physical(u32(p+at))==physical(consumer))) {
        uint16_t op=u16(p+at);size_t to;uint32_t value;
        if((op&0xf000u)==0xd000u && pc_slot(p,n,base,at,(op>>8)&15u,&value,&to) && to==slot) ++loads;
        if(!(at&3u) && n-at>=4u && physical(u32(p+at))==physical(consumer)) ++words;
    }
    if(loads!=1u || words!=1u) return -1;
    r->completion_call=base+(uint32_t)call;r->completion_slot=base+(uint32_t)slot;
    r->consumer=consumer;r->gate=gate;r->ready=ready;r->gate_register=12u;
    return 1;
}
static bool finish(struct kui_vmu_native_discovery *r,const void *p,size_t n,uint32_t base,
    const struct kui_sha256_prefix *source) {
    r->version=KUI_VMU_NATIVE_DISCOVERY_VERSION;r->bytes=sizeof(*r);
    r->family=KUI_VMU_NATIVE_FAMILY_PD107_V1;
    r->image_bytes=(uint32_t)n;
    r->load_address=base;r->requirements=KUI_VMU_NATIVE_REQUIREMENTS;
    if(source) {
        if(p!=source->source || n>source->bytes)return false;
        if(n==source->bytes)memcpy(r->image_sha256,source->whole,sizeof(r->image_sha256));
        else if(!kui_sha256_prefix_digest(source,p,n,r->image_sha256,NULL))return false;
        return true;
    }
    struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,p,n);kui_sha256_digest(&h,r->image_sha256);
    return true;
}
enum kui_vmu_native_discovery_result kui_vmu_native_discover_pd107(
    const void *image,size_t n,uint32_t base,struct kui_vmu_native_discovery *out,
    const struct kui_sha256_prefix *source) {
    if(!out) return KUI_VMU_NATIVE_INVALID;
    uintptr_t start=(uintptr_t)image,dest=(uintptr_t)out;
    if(sizeof(*out)>UINTPTR_MAX-dest || n>UINTPTR_MAX-start ||
       (dest<start+n && start<dest+sizeof(*out)) ||
       aliased_overlap(start,n,dest,sizeof(*out))) return KUI_VMU_NATIVE_INVALID;
    memset(out,0,sizeof(*out));if(!valid(image,n,base)) return KUI_VMU_NATIVE_INVALID;
    const uint8_t *p=image;unsigned windows=0;size_t site=0;
    /* Every even site with the window's six words is a candidate: more than
     * one, or one that is not the whole driver (its S+12 and S+14 among
     * them), is no record. */
    for(size_t at=0;at<n && n-at>=12u;at+=2u) {
        if(u16(p+at)!=pd107_window[0] || !halfwords(p+at,pd107_window,6u,0u,0u)) continue;
        if(++windows>1u) return KUI_VMU_NATIVE_AMBIGUOUS;
        site=at;
    }
    if(!windows) return KUI_VMU_NATIVE_NOT_FOUND;
    struct kui_vmu_native_discovery r={0};
    if(!block_at(p,n,base,site,&r)) return KUI_VMU_NATIVE_INCOMPLETE;
    int found=server(p,n,base,site,&r);
    if(found==-2) return KUI_VMU_NATIVE_AMBIGUOUS;
    if(found!=1 || !finish(&r,image,n,base,source)) return KUI_VMU_NATIVE_INCOMPLETE;
    *out=r;return KUI_VMU_NATIVE_RESOLVED;
}
#endif
