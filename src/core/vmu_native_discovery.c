/* SPDX-License-Identifier: GPL-3.0-only */
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
#include "kui/native_v8j.h"
#include "kui/vmu_native_patch.h"
#endif
#include "kui/vmu_native_discovery.h"
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK && \
    !(defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3)
#error "KUI_NATIVE_RALLY_LOCK needs KUI_NATIVE_EARLY_P2_FORM3"
#endif
#include "kui/hash.h"
#include "kui/native_scan_index.h"
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
#include "kui/sha256_prefix.h"
#endif
#include <string.h>

struct witness {int16_t offset;uint16_t value;};
/* Authored sparse contracts shared by the reviewed uniform SDK routines.
 * A new compiler/SDK shape needs another family, never a fuzzy acceptance. */
static const struct witness words[]={
    {0,0x9028},{2,0x63e2},{4,0x023e},{6,0x12c6},{8,0x9029},{10,0x63e2},
    {84,0x10f4},{94,0x0fd8},{-192,0x401b},{-258,0x60e2},{-256,0x001e},
    {-254,0x8801},{-252,0x8d02},{-248,0xa0d3},{-246,0xe0fd},
    {266,0x0316},{272,0x2320},{22,0x22ca},{24,0x0326},{58,0x22ca},
    {60,0x0326},{170,0x03d6},{176,0x23d0},{198,0x024e},{200,0x2228},
    {214,0x5036},{216,0xc801},{230,0x401b},{232,0x8906},{248,0xe000},
    {328,0x420b},{366,0x430b}
};
static uint16_t u16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
static uint32_t u32(const uint8_t *p) {return (uint32_t)u16(p)|(uint32_t)u16(p+2)<<16;}
static uint32_t physical(uint32_t a) {return a&0x1fffffffu;}
/* U0, P1 and P2 expose the same physical Dreamcast RAM. A disjoint virtual
 * destination may still overwrite the supposedly immutable executable. */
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
static void hash(const void *p,size_t n,uint8_t out[32]) {
    struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,p,n);kui_sha256_digest(&h,out);
}
static bool sdk_at(const uint8_t *p,size_t n,uint32_t base,size_t site,
    struct kui_vmu_native_discovery *r) {
    if(site<0x53cu || site>n || n-site<0x1b8u || (site&1u)) return false;
    for(unsigned i=0;i<sizeof(words)/sizeof(words[0]);i++)
        if(u16(p+site+words[i].offset)!=words[i].value) return false;
    size_t init=site-0x53cu;
    static const uint16_t begin[5]={0x2fe6,0xde3e,0xd33e,0x9071,0x6233};
    for(unsigned i=0;i<5u;i++) if(u16(p+init+2u*i)!=begin[i]) return false;
    uint32_t manager_cell=u32(p+site+0x1a4u),lock_cell=u32(p+site+0x1a0u);
    /* Decode the initializer's two exact PC-relative loads, including its
     * halfword-aligned instruction position, rather than guessing RAM holes. */
    size_t cell=((base+(uint32_t)init+6u)&~3u)-base+4u*0x3eu;
    size_t object=((base+(uint32_t)init+8u)&~3u)-base+4u*0x3eu;
    if(cell>n || n-cell<4u || object>n || n-object<4u) return false;
    uint32_t manager=u32(p+object);
    if(!ram(manager_cell) || !ram(manager) || !ram(lock_cell) ||
       ((manager_cell|manager|lock_cell)&3u) ||
       u32(p+cell)!=manager_cell || physical(manager)>0x0d000000u-0x1100u ||
       physical(manager_cell)!=physical(manager)+0x10fcu) return false;
    size_t lock;
    if(!index_of(lock_cell,base,n,4u,&lock) || u32(p+lock)!=lock_cell+4u) return false;
    r->submit=base+(uint32_t)site;r->resume=r->submit+12u;
    r->initializer=base+(uint32_t)init;r->manager_cell=manager_cell;
    r->manager_initial=manager;r->lock_cell=lock_cell;return true;
}
static bool wrapper_at(const uint8_t *p,size_t n,uint32_t base,size_t site,size_t call,
    struct kui_vmu_native_discovery *r) {
    if(call<8u || call>n || n-call<6u || (call&1u)) return false;
    uint16_t load=u16(p+call),test=u16(p+call-8u);
    if((load&0xff00u)!=0xd300u || u16(p+call+2u)!=0x430bu ||
       u16(p+call+4u)!=0x0009u || (test!=0x4c11u && test!=0x4d11u) ||
       u16(p+call-6u)!=0x8901u) return false;
    uint32_t address=((base+(uint32_t)call+4u)&~3u)+4u*(load&255u);
    size_t slot;
    if(!index_of(address,base,n,20u,&slot) || slot<4u) return false;
    uint32_t consumer=u32(p+slot),gate=u32(p+slot-4u),ready=u32(p+slot+16u);
    if(!ram(consumer) || !ram(gate) || !ram(ready) || ((consumer|gate|ready)&1u) ||
       physical(consumer)!=physical(base)+(uint32_t)site+0x116u ||
       physical(gate)!=physical(base)+(uint32_t)site+0xbeu ||
       physical(ready)!=physical(base)+(uint32_t)site+0x100u) return false;
    r->completion_slot=address;r->completion_call=base+(uint32_t)call+2u;
    r->consumer=consumer;r->gate=gate;r->ready=ready;r->gate_register=(test>>8)&15u;
    return true;
}
/* A PC-relative MOV.L of register reg at offset at, decoded to its literal. */
static bool pc_literal(const uint8_t *p,size_t n,uint32_t base,size_t at,unsigned reg,uint32_t *value) {
    if(at>n || n-at<2u || (u16(p+at)&0xff00u)!=(0xd000u|reg<<8)) return false;
    size_t slot;
    if(!index_of(((base+(uint32_t)at+4u)&~3u)+4u*(u16(p+at)&255u),base,n,4u,&slot)) return false;
    *value=u32(p+slot);return true;
}
static bool pc_word(const uint8_t *p,size_t n,uint32_t base,size_t at,unsigned reg,uint16_t value) {
    if(at>n || n-at<2u || (u16(p+at)&0xff00u)!=(0x9000u|reg<<8)) return false;
    size_t slot=at+4u+2u*(u16(p+at)&255u);(void)base;
    return slot<=n && n-slot>=2u && u16(p+slot)==value;
}
/* One compiler emits its frame sizes and a contiguous pointer island after a
 * forward BRA/NOP. A pointer's low half can decode as BSR to the delay slot
 * of the heap call. Recognize data only when every word has its own complete
 * preceding load, neither scalar has another reader, and there is no entry
 * anywhere in the island (including the barrier delay). Never exempt a raw
 * pointer or an address-generation instruction in the startup-head scan. */
static bool startup_frame_pool(const uint8_t *p,size_t n,uint32_t base,size_t pos,
    size_t *lo,size_t *hi) {
    enum { POINTERS=13 };
    size_t word=pos&~(size_t)3u,begin=word;
    if(n-word<4u || !ram(u32(p+word))) return false;
    while(begin>=4u && word-begin<4u*POINTERS && ram(u32(p+begin-4u))) begin-=4u;
    size_t end=begin+4u*POINTERS;
    if(begin<12u || end>n || word>=end) return false;
    const size_t first=begin-6u,barrier=first-4u;
    uint16_t jump=u16(p+barrier);
    if((jump&0xf800u)!=0xa000u || barrier+4u+2u*(jump&0x7ffu)<end ||
       barrier+4u+2u*(jump&0x7ffu)>n-2u || u16(p+barrier+2u)!=0x0009u ||
       u16(p+first)!=0xff7cu || u16(p+first+2u)!=0x0084u || u16(p+first+4u)!=0u) return false;
    for(unsigned i=0;i<POINTERS;i++) if(!ram(u32(p+begin+4u*i))) return false;
    uint32_t mask=0u;unsigned dec=0u,inc=0u;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=n,2u,KUI_SCAN_TRANS|KUI_SCAN_WORD|KUI_SCAN_MOVL|KUI_SCAN_MOVW,p,n,
        (u16(p+at)&0xe000u)==0xa000u || (u16(p+at)&0xff00u)==0x8900u || (u16(p+at)&0xff00u)==0x8b00u ||
        (u16(p+at)&0xff00u)==0x8d00u || (u16(p+at)&0xff00u)==0x8f00u || (u16(p+at)&0xff00u)==0xc700u ||
        (!(at&3u) && n-at>=4u && ram(u32(p+at))) || (u16(p+at)&0xf000u)==0xd000u || (u16(p+at)&0xf000u)==0x9000u) {
        uint16_t op=u16(p+at);
        size_t target=SIZE_MAX;
        if((op&0xe000u)==0xa000u) {
            int d=op&4095u;if(d&2048)d-=4096;
            target=(size_t)((int32_t)at+4+2*d);
        } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u ||
                  (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u) {
            target=(size_t)((int32_t)at+4+2*(int8_t)op);
        } else if((op&0xff00u)==0xc700u) target=((at+4u)&~(size_t)3u)+4u*(op&255u);
        if(target>=barrier+2u && target<end) return false;
        if(!(at&3u) && n-at>=4u) {
            uint32_t addr=u32(p+at),v=physical(addr);
            if(ram(addr) && v>=physical(base)+barrier+2u && v<physical(base)+end) return false;
        }
        if((op&0xf000u)==0xd000u) {
            target=((at+4u)&~(size_t)3u)+4u*(op&255u);
            if(target>=barrier+2u && target<end) {
                if(at>=barrier || target<begin) return false;
                mask|=1u<<((target-begin)/4u);
            }
        } else if((op&0xf000u)==0x9000u) {
            target=at+4u+2u*(op&255u);
            if(target>=barrier+2u && target<end) {
                if(at+4u>barrier) return false;
                if(target==first && (op>>8)==0x90u && u16(p+at+2u)==0x3f0cu) ++dec;
                else if(target==first+2u && (op>>8)==0x91u && u16(p+at+2u)==0x3f1cu) ++inc;
                else return false;
            }
        }
    }
    *lo=begin;*hi=end;
    return mask==(1u<<POINTERS)-1u && dec==1u && inc==1u;
}
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
/* One program's second P2 form has an apparent BSR to startup+0x80.
 * The instruction is the low half of JSR's literal after RTS/NOP, in
 * an island proved in the GUI. The stage already has the verified prefix
 * digest. Fresh discovery has no driver digest yet. */
static bool v8j_startup_literal(const uint8_t *p,size_t n,uint32_t base,size_t at,
    const struct kui_vmu_native_discovery *driver) {
    if(n!=V8J_PROGRAM_BYTES || base!=0x8c010000u || at!=0x4b564u ||
       u16(p+0x4b54cu)!=0xd305u || u16(p+0x4b54eu)!=0x430bu ||
       u16(p+0x4b550u)!=9u || u16(p+0x4b55eu)!=0x000bu ||
       u16(p+0x4b560u)!=9u || u16(p+0x4b562u)!=0u ||
       u32(p+0x4b564u)!=0x8c05b11cu) return false;
    if(driver->image_bytes==n) return kui_native_v8j_owner(driver->image_sha256);
#if KUI_VMU_NATIVE_PATCH_ISLANDS
    if(!kui_vmu_native_patch_island_data(p,n,base,(uint32_t)at))return false;
#endif
    uint8_t digest[32];
    hash(p,n,digest);
    return kui_native_v8j_owner(digest);
}
#define V8J_DRIVER(arg) ,arg
#else
#define V8J_DRIVER(arg)
#endif
/* No bypass of the lock normalization on the way to the borrowed heap call.
 * The deferred layout also proves through the later Maple call. Both heads
 * have no internal branches or literal pools. Only syntactic branches from
 * the separately proven frame pool are data; raw pointers and MOVA into
 * either head always refuse. */
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* With the second start-up form (docs/cdda-f1-later-round-1b-spec.md 3.2)
 * the head's length is the caller's: 86 or 130 bytes for the first form,
 * 0x96 for the second, which passes deferred false (no frame-pool data). */
static bool startup_head_no_entries(const uint8_t *p,size_t n,uint32_t base,size_t head,bool deferred,uint32_t bytes
    V8J_DRIVER(const struct kui_vmu_native_discovery *driver)) {
    uint32_t first=physical(base)+(uint32_t)head,last=first+bytes;
#else
static bool startup_head_no_entries(const uint8_t *p,size_t n,uint32_t base,size_t head,bool deferred) {
    uint32_t first=physical(base)+(uint32_t)head,last=first+(deferred?130u:86u);
#endif
    size_t pool_begin=0u,pool_end=0u;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=n,2u,KUI_SCAN_TRANS|KUI_SCAN_WORD,p,n,
        (u16(p+at)&0xe000u)==0xa000u || (u16(p+at)&0xff00u)==0x8900u || (u16(p+at)&0xff00u)==0x8b00u ||
        (u16(p+at)&0xff00u)==0x8d00u || (u16(p+at)&0xff00u)==0x8f00u || (u16(p+at)&0xff00u)==0xc700u ||
        (!(at&3u) && n-at>=4u && ram(u32(p+at)))) {
        uint16_t op=u16(p+at);uint32_t target=0u;bool transport=false;
        if((op&0xe000u)==0xa000u) {
            int32_t d=op&0xfffu;if(d&0x800) d-=0x1000;
            target=physical(base)+(uint32_t)at+4u+(uint32_t)(2*d);transport=true;
        } else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u ||
                  (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u) {
            int32_t d=op&255u;if(d&128) d-=256;
            target=physical(base)+(uint32_t)at+4u+(uint32_t)(2*d);transport=true;
        } else if((op&0xff00u)==0xc700u) {
            target=((physical(base)+(uint32_t)at+4u)&~3u)+4u*(op&255u);transport=true;
        }
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
        if(transport && head==0x4b720u && bytes==0x96u && !deferred &&
           target==first+0x80u && v8j_startup_literal(p,n,base,at,driver)) transport=false;
#endif
        if(transport && target>first && target<last) {
            if(!deferred || (op&0xff00u)==0xc700u) return false;
            if(!(at>=pool_begin && at<pool_end) &&
               (pool_end || !startup_frame_pool(p,n,base,at,&pool_begin,&pool_end))) return false;
        }
        if(!(at&3u) && n-at>=4u) {
            uint32_t value=u32(p+at);
            if(ram(value) && physical(value)>first && physical(value)<last) return false;
        }
    }
    return true;
}
static bool source_code(uint32_t value,uint32_t base,size_t n) {
    return ram(value) && !(value&1u) && physical(value)>=physical(base) &&
        physical(value)-physical(base)<=n-2u;
}
/* One exact startup register allocation, independently linked to the lock
 * cell and to the later heap/Maple role records. Its source lock starts as
 * cell+4; MOV.L/OR/MOV.L installs only its P2 alias. No inherited register
 * chooses a pointer, and every instruction through the call delay is fixed.
 * The following ordinary calls are not assumed to preserve cache state:
 * the later live coherence gate must prove both idle copies explicitly. */
static bool startup_p2_at(const uint8_t *p,size_t n,uint32_t base,size_t s,
    const struct kui_vmu_native_discovery *driver,bool deferred) {
    static const struct witness w[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},
        {12,0x4f22},{14,0x7ff0},{20,0x0002},{26,0x2019},
        {30,0xcbf0},{34,0x6242},{36,0x223b},{38,0x2422},{40,0x400e},
        {44,0x420b},{46,0x0009},{50,0xeee0},{54,0x6522},{58,0x2539},{64,0x6032},
        {66,0x251b},{68,0x202b},{72,0x20e9},{74,0x3508},{76,0x6403},{78,0x1f03},
        {80,0x75e0},{82,0x420b},{84,0x7420}
    };
    static const struct witness ordinary[]={
        {16,0x1f41},{28,0x1f52},{32,0x2f62},{88,0x55f2},{90,0x66f2},{92,0x430b},
        {94,0x54f1},{98,0x420b},{100,0x0009},{108,0x430b},{110,0xe400}
    };
    static const struct witness extended[]={
        {16,0x2f42},{28,0x1f52},{32,0x1f61},{86,0x60f2},{90,0xc903},{92,0x430b},
        {94,0x6403},{96,0x55f2},{98,0xe700},{102,0xe601},{104,0x430b},{106,0x64f2},
        {110,0x430b},{112,0x54f1},{116,0x420b},{118,0x0009},{126,0x430b},{128,0xe400}
    };
    if(s>n || n-s<(deferred?130u:112u)) return false;
    const struct witness *tail=deferred?extended:ordinary;
    unsigned count=deferred?sizeof(extended)/sizeof(*extended):sizeof(ordinary)/sizeof(*ordinary);
    for(unsigned i=0;i<count;i++) if(u16(p+s+tail[i].offset)!=tail[i].value) return false;
    for(unsigned i=0;i<sizeof(w)/sizeof(w[0]);i++)
        if(u16(p+s+w[i].offset)!=w[i].value) return false;
    uint32_t cell,alias,end_cell,again,mask,area,upper,heap,rx,tx,value;
    size_t end;
    if(!pc_literal(p,n,base,s+18u,4u,&cell) || cell!=driver->lock_cell ||
       !pc_word(p,n,base,s+22u,1u,0xff0fu) ||
       !pc_literal(p,n,base,s+24u,3u,&alias) || alias!=0xa0000000u ||
       !pc_literal(p,n,base,s+42u,2u,&value) || !source_code(value,base,n) ||
       !pc_literal(p,n,base,s+48u,2u,&end_cell) || !index_of(end_cell,base,n,4u,&end) ||
       !ram(u32(p+end)) || !pc_literal(p,n,base,s+52u,3u,&mask) || mask!=0xe0000000u ||
       !pc_literal(p,n,base,s+56u,2u,&area) || area!=0x80000000u ||
       !pc_literal(p,n,base,s+60u,3u,&again) || again!=end_cell ||
       !pc_literal(p,n,base,s+62u,1u,&upper) || upper!=0x0d000000u ||
       !pc_literal(p,n,base,s+70u,2u,&heap) || !source_code(heap,base,n)) return false;
    if(deferred && (!pc_literal(p,n,base,s+88u,3u,&value) || !source_code(value,base,n) ||
                    !pc_literal(p,n,base,s+100u,3u,&value) || !source_code(value,base,n))) return false;
    size_t tail_base=s+(deferred?18u:0u);
    if(!pc_literal(p,n,base,s+(deferred?108u:86u),3u,&value) || !source_code(value,base,n) ||
       !pc_literal(p,n,base,tail_base+96u,2u,&value) || !source_code(value,base,n) ||
       !pc_literal(p,n,base,tail_base+102u,3u,&value) || !source_code(value,base,n) ||
       !pc_literal(p,n,base,tail_base+104u,5u,&rx) || !ram(rx) ||
       !pc_literal(p,n,base,tail_base+106u,6u,&tx) || !ram(tx)) return false;
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    return startup_head_no_entries(p,n,base,s,deferred,deferred?130u:86u V8J_DRIVER(driver));
#else
    return startup_head_no_entries(p,n,base,s,deferred);
#endif
}
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* The second start-up form (docs/cdda-f1-later-round-1b-spec.md 3.2): one
 * exact register allocation, from the prologue through the Maple call's
 * delay slot (0x96 bytes). It loads the lock cell into R2, reads its word,
 * ORs in R8 = A0000000 and stores it back: only the P2 alias. It then masks
 * IMASK to 15 (the mask kept in R13), makes three calls, calls one routine
 * through P2 with R4 = 0x121, sets CCR's 0x20 bit, sizes the pool from the
 * end cell, calls the heap initializer through R1 (its slot loaded 2 bytes
 * before, R4 += 32 in the delay slot), makes four ordinary calls and calls
 * the Maple initializer with R5 and R6 in RAM. Every instruction is fixed;
 * each PC-relative load is checked by its register and value. No branch,
 * MOVA or raw pointer may enter the head: there is no frame-pool exception.
 * Its anchors are three runs of this table: the prologue (0 to 8), the lock
 * store (12 to 14) and the pool's sizing with the heap call (34 to 39). */
static const struct witness form2[]={
    {0x00,0x2f86},{0x02,0x2f96},{0x04,0x2fa6},{0x06,0x2fb6},{0x08,0x2fc6},{0x0a,0x2fd6},
    {0x0c,0x2fe6},{0x0e,0x4f22},{0x10,0x7ffc},{0x12,0x6a43},{0x14,0x6b53},{0x16,0x6c63},
    {0x1c,0x6122},{0x20,0x218b},{0x22,0x2212},{0x24,0x0002},{0x28,0xcbf0},{0x2a,0x400e},
    {0x2e,0x410b},{0x30,0x0009},{0x34,0x410b},{0x36,0x0009},{0x3a,0x410b},{0x3c,0x0009},
    {0x40,0x218b},{0x44,0x410b},{0x46,0xe8e0},{0x48,0x6092},{0x4a,0xcb20},{0x4c,0x2902},
    {0x50,0x6512},{0x54,0x245b},{0x56,0x2489},{0x5a,0x2519},{0x5e,0x251b},{0x60,0x358c},
    {0x62,0x3548},{0x66,0x351c},{0x6a,0x410b},{0x6c,0x7420},{0x70,0x410b},{0x72,0xe400},
    {0x76,0x64a3},{0x78,0x65b3},{0x7a,0xe601},{0x7c,0x410b},{0x7e,0xe700},{0x82,0x410b},
    {0x84,0x64c3},{0x88,0x410b},{0x8a,0x0009},{0x92,0x410b},{0x94,0xe400}
};
static const uint8_t form2_anchors[3][2]={{0,9},{12,3},{34,6}};
static bool form2_words(const uint8_t *p,unsigned from,unsigned count) {
    for(unsigned i=from;i<from+count;i++) if(u16(p+form2[i].offset)!=form2[i].value) return false;
    return true;
}
/* Its PC-relative loads: the offset, and the register (high nibble) with
 * what its value must be (low nibble). The values of FORM2_EQ and
 * FORM2_WORD come from form2_values, in order. */
enum {FORM2_EQ,FORM2_WORD,FORM2_LOCK,FORM2_END,FORM2_CODE,FORM2_RAM};
static const uint8_t form2_loads[][2]={
    {0x18,0x90|FORM2_EQ},{0x1a,0x20|FORM2_LOCK},{0x1e,0x80|FORM2_EQ},{0x26,0xd0|FORM2_WORD},
    {0x42,0x40|FORM2_WORD},{0x4e,0x10|FORM2_END},{0x52,0x40|FORM2_EQ},{0x58,0x10|FORM2_EQ},
    {0x5c,0x10|FORM2_EQ},{0x64,0x10|FORM2_WORD},{0x68,0x10|FORM2_CODE},{0x8c,0x50|FORM2_RAM},
    {0x8e,0x60|FORM2_RAM},{0x2c,0x10|FORM2_CODE},{0x32,0x10|FORM2_CODE},{0x38,0x10|FORM2_CODE},
    {0x3e,0x10|FORM2_CODE},{0x6e,0x10|FORM2_CODE},{0x74,0x10|FORM2_CODE},{0x80,0x10|FORM2_CODE},
    {0x86,0x10|FORM2_CODE},{0x90,0x10|FORM2_CODE}
};
static const uint32_t form2_values[]={
    0xff00001cu,0xa0000000u,0xff0fu,0x0121u,0x80000000u,0xe0000000u,0x0d000000u,0xc000u};
static bool startup_p2_form2_at(const uint8_t *p,size_t n,uint32_t base,size_t s,
    const struct kui_vmu_native_discovery *driver) {
    if(s>n || n-s<0x96u || !form2_words(p+s,0u,sizeof(form2)/sizeof(form2[0]))) return false;
    unsigned k=0;
    for(unsigned i=0;i<sizeof(form2_loads)/sizeof(form2_loads[0]);i++) {
        const size_t at=s+form2_loads[i][0];const unsigned reg=form2_loads[i][1]>>4,kind=form2_loads[i][1]&15u;
        uint32_t value;size_t end;
        if(kind==FORM2_WORD) {
            if(!pc_word(p,n,base,at,reg,(uint16_t)form2_values[k++])) return false;
        } else if(!pc_literal(p,n,base,at,reg,&value) ||
                  (kind==FORM2_EQ?value!=form2_values[k++]:
                   kind==FORM2_LOCK?value!=driver->lock_cell:
                   kind==FORM2_END?!index_of(value,base,n,4u,&end) || !ram(u32(p+end)):
                   kind==FORM2_CODE?!source_code(value,base,n):!ram(value))) return false;
    }
    return startup_head_no_entries(p,n,base,s,false,0x96u V8J_DRIVER(driver));
}
#endif
static const uint16_t startup_p2_prologue[]={
    0x2fe6,0x2fd6,0x2fc6,0x2fb6,0x2fa6,0x2f96,0x4f22,0x7ff0,0x1f41};
static const uint16_t startup_p2_lock[]={0x6242,0x223b,0x2422};
static const uint16_t startup_p2_heap[]={0x20e9,0x3508,0x6403,0x1f03,0x75e0,0x420b,0x7420};
static bool startup_words(const uint8_t *p,const uint16_t *expected,unsigned count) {
    for(unsigned i=0;i<count;i++) if(u16(p+2u*i)!=expected[i]) return false;
    return true;
}
/* Return 0 for no candidate, 1 for one complete normalizer, -1 for a hinted
 * but unproved/ambiguous head. Two independent disjoint anchors are only a
 * refusal hint, never acceptance. Thus a changed prologue, load register,
 * literal alias or lock operation cannot silently become cached-lock early
 * metadata. Every accepted head still passes the complete exact contract. */
static int startup_p2(const uint8_t *p,size_t n,uint32_t base,
    const struct kui_vmu_native_discovery *driver,size_t *chosen) {
    unsigned found=0;
    KUI_SCAN_FOR(size_t,at,0,at+2u<=n,2u,KUI_SCAN_P2,p,n,
        u16(p+at)==startup_p2_prologue[0] || u16(p+at)==startup_p2_lock[0] || u16(p+at)==startup_p2_heap[0] ||
        u16(p+at)==form2[form2_anchors[0][0]].value || u16(p+at)==form2[form2_anchors[1][0]].value ||
        u16(p+at)==form2[form2_anchors[2][0]].value) {
        uint16_t op=u16(p+at);size_t s;
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
        /* The second form's candidates: its anchors' first words, none a
         * trigger of the first form. Two anchors make a candidate, which the
         * whole form must then prove (docs/cdda-f1-later-round-1b-spec.md 3.2). */
        s=SIZE_MAX;
        for(unsigned a=0;a<3u;a++) {
            const struct witness *w=&form2[form2_anchors[a][0]];
            if(op==w->value && at>=(size_t)w->offset) s=at-(size_t)w->offset;
        }
        if(s!=SIZE_MAX) {
            if(n-s>=0x96u && !(found && s==*chosen)) {
                unsigned anchors=0;
                for(unsigned a=0;a<3u;a++) anchors+=form2_words(p+s,form2_anchors[a][0],form2_anchors[a][1]);
                if(anchors>=2u) {
                    if(!startup_p2_form2_at(p,n,base,s,driver) || ++found>1u) return -1;
                    *chosen=s;
                }
            }
            continue;
        }
#endif
        if(op==startup_p2_prologue[0]) s=at;
        else if(op==startup_p2_lock[0] && at>=34u) s=at-34u;
        else if(op==startup_p2_heap[0] && at>=72u) s=at-72u;
        else continue;
        if(n-s<112u || (found && s==*chosen)) continue;
        bool deferred=u16(p+s+16u)==0x2f42u;
        bool prologue=startup_words(p+s,startup_p2_prologue,8u) &&
            (u16(p+s+16u)==startup_p2_prologue[8] || deferred);
        unsigned anchors=(unsigned)prologue+
            startup_words(p+s+34u,startup_p2_lock,sizeof(startup_p2_lock)/2u)+
            startup_words(p+s+72u,startup_p2_heap,sizeof(startup_p2_heap)/2u);
        if(anchors<2u) continue;
        if(!startup_p2_at(p,n,base,s,driver,deferred) || ++found>1u) return -1;
        *chosen=s;
    }
    return found?1:0;
}
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
/* Only full, freshly hashed prefix identities give this interpretation to
 * two non-adjacent calls. See docs/cdda-group-e-round-1b-spec.md. */
const struct kui_native_split_start *kui_native_split_start(const struct kui_vmu_native_discovery *d) {
    static const struct kui_native_split_start rows[]={
        {2809024u,0x8c0b8ca0u,0x8c078660u,0x8c06ed60u,{
            0x35,0x3d,0x70,0xbe,0x96,0xa5,0x4b,0xac,0x7d,0x27,0xde,0x0e,0x8c,0xf4,0xa3,0x24,
            0x96,0x04,0xf8,0xb9,0x60,0x87,0x54,0x99,0x9e,0xde,0x5b,0xe8,0x95,0x84,0xe6,0x79}},
        {2809440u,0x8c0b8cc0u,0x8c078660u,0x8c06ed60u,{
            0xf6,0x4a,0xe1,0x48,0xd8,0xed,0x2d,0x50,0x7d,0x5c,0xed,0x9f,0xce,0xd7,0xb4,0x01,
            0x7f,0x40,0xda,0x92,0x4d,0x2d,0x57,0xc3,0x09,0xd8,0xaf,0x4f,0xc7,0xfc,0x9e,0x94}},
        {2806112u,0x8c0b8ac0u,0x8c0785c0u,0x8c06ed80u,{
            0xcd,0x3c,0xee,0x4b,0x22,0x38,0x3c,0x21,0x8d,0xff,0xad,0x0a,0xfd,0xab,0xdb,0x03,
            0xa8,0xf4,0x64,0x03,0xff,0x4f,0x62,0xce,0x01,0xa4,0x53,0x96,0x4b,0x0d,0x6a,0x21}}
    };
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(rows[i].bytes==d->image_bytes && !memcmp(rows[i].sha256,d->image_sha256,32u)) return rows+i;
    return NULL;
}
/* The caller owns an immutable verified prefix. All offsets are within the
 * shortest row. The digest covers the complete instructions, literal pools
 * and the unique incoming links, including data resembling branches. Check
 * the live role literals separately before either hook has been installed. */
static bool split_roles(const uint8_t *p,const struct kui_vmu_native_discovery *d,
    const struct kui_native_split_start *row) {
    const uint32_t base=0x8c010000u;
    const uint8_t *s=p+(row->start-base),*h=p+(row->heap-base),*m=p+(row->maple-base);
    return d->load_address==base && d->lock_cell==0x8c012124u &&
        d->initializer==0x8c01d06cu && d->submit==0x8c01d5a8u &&
        u32(p+0x2124u)==d->lock_cell+4u && u32(s+0x134u)==d->lock_cell &&
        u32(s+0x138u)==0xa0000000u && u16(s+0x14u)==0x2312u &&
        u32(s+0x140u)==row->heap && u32(s+0x168u)==row->maple &&
        u32(h+0x4cu)==0x8c014bc8u && u32(m+0x20u)==0x8c012644u &&
        u32(p+0x2700u)==0x8c01be3cu && u32(p+0xbf04u)==d->initializer;
}
#endif
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
/* An ordinary heap call follows an in-place normalization of the
 * controller lock. Only these reviewed executable prefixes qualify. */
const struct kui_native_f3_start *kui_native_f3_start(const struct kui_vmu_native_discovery *d) {
    static const struct kui_native_f3_start rows[]={
        {3201376u,0x8c021c64u,0x8c02c8d0u,0x8c02ce0cu,0x8c02b6a0u,
            0x8c066c44u,0x8c066d9cu,0x8c066c6eu,0x8c066db8u,0x8c02442cu,0x8c066cbeu,{
            0xdb,0x71,0x88,0xb8,0x52,0xd0,0xdd,0x9c,0xee,0x7d,0x1f,0xd5,0x2a,0x03,0xac,0x30,
            0x1b,0x38,0xe1,0xf0,0xc8,0x9e,0xb3,0x77,0x90,0xf4,0x44,0x78,0xcc,0x19,0xa1,0xb1}},
        {2379424u,0x8c04631cu,0x8c0519e4u,0x8c051f20u,0x8c0507b4u,
            0x8c0670beu,0x8c0671c0u,0x8c0670ecu,0x8c0671dcu,0x8c049540u,0x8c06711cu,{
            0xb2,0xa6,0xf8,0x92,0x9e,0x7d,0x83,0x49,0x37,0xbc,0xeb,0xb1,0x8f,0x3b,0x8f,0xe1,
            0x6e,0x76,0xeb,0xbc,0x2f,0x00,0xe7,0xb8,0xee,0x2b,0x4c,0x5c,0x0d,0xbb,0x99,0x17}},
        {2379296u,0x8c04631cu,0x8c0519e4u,0x8c051f20u,0x8c0507b4u,
            0x8c0670feu,0x8c067200u,0x8c06712cu,0x8c06721cu,0x8c049540u,0x8c06715cu,{
            0x3e,0xb8,0x4a,0x4b,0x43,0xbb,0x2e,0xe7,0x34,0x4b,0xe1,0x88,0xd4,0x3a,0x04,0xd7,
            0x6b,0xb2,0x5b,0x92,0xd2,0xf1,0xfb,0x26,0xff,0x7e,0xc3,0x5c,0x7d,0x6b,0x5d,0x56}}
    };
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(d->image_bytes==rows[i].bytes && !memcmp(d->image_sha256,rows[i].digest,32u))
            return rows+i;
    return NULL;
}
#endif
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK
/* South Park Rally (US) (docs/cdda-south-park-lock.md). Its start-up routine
 * at 8C0B5280 stores the lock's P2 pointer before its first call, and the
 * controller start-up is called from another routine. */
const struct kui_native_f3_start *kui_native_rally_start(const struct kui_vmu_native_discovery *d) {
    static const struct kui_native_f3_start row={1182628u,0x8c012124u,0x8c01d588u,0x8c01dac4u,0x8c01c358u,
        0x8c0b528cu,0x8c0b52d8u,0x8c0b5298u,0x8c0b52e0u,0x8c014a00u,0x8c0abc96u,{
        0xe0,0x65,0xc0,0xd3,0x70,0x54,0x05,0xc7,0x3a,0xf6,0x08,0xeb,0xa6,0x54,0xa5,0x8c,
        0x25,0xe5,0xa8,0x78,0x08,0x8c,0x0d,0xa4,0x44,0x2c,0x71,0xc5,0x2e,0xc6,0xcc,0x77}};
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
    /* Europe (docs/cdda-south-park-lock.md): the same library at the same
     * places, the game's own part 0x780 higher. */
    static const struct kui_native_f3_start europe={1184772u,0x8c012124u,0x8c01d588u,0x8c01dac4u,0x8c01c358u,
        0x8c0b5a0cu,0x8c0b5a58u,0x8c0b5a18u,0x8c0b5a60u,0x8c014a00u,0x8c0ac416u,{
        0xe3,0xdb,0x6d,0x0a,0xa0,0xcb,0x10,0xc9,0x6d,0x0e,0xa6,0x2f,0x82,0xa9,0x12,0xd1,
        0xdd,0x61,0x84,0x7d,0xac,0x49,0x7f,0x3c,0x3f,0x2a,0xc3,0xad,0x74,0x31,0xce,0x4e}};
    if(d->image_bytes==europe.bytes && !memcmp(d->image_sha256,europe.digest,32u)) return &europe;
#endif
    return d->image_bytes==row.bytes && !memcmp(d->image_sha256,row.digest,32u)?&row:NULL;
}
#endif
#if (defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS) || (defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK)
static bool f3_roles(const uint8_t *p,const struct kui_vmu_native_discovery *d,
    const struct kui_native_f3_start *r) {
    const uint32_t base=0x8c010000u;
    return d->load_address==base && d->lock_cell==r->cell && d->initializer==r->init &&
        d->submit==r->submit && u32(p+(r->cell-base))==r->cell+4u &&
        u32(p+(r->literals-base))==r->cell && u32(p+(r->literals-base)+4u)==0xa0000000u &&
        u16(p+(r->store-base))==0x2312u && u32(p+(r->slot-base))==r->allocator &&
        u16(p+(r->heap-base))==0x410bu && u16(p+(r->controller-base))==0x410bu;
}
#endif
static bool early_p2_call_sites(const void *image,size_t n,
    const struct kui_vmu_native_discovery *driver,uint32_t *heap,uint32_t *maple) {
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
    if(driver && driver->family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1) {
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
        const struct kui_native_f3_start *f3=kui_native_f3_start(driver);
        if(f3) {
            if(driver->version!=KUI_VMU_NATIVE_DISCOVERY_VERSION || driver->bytes!=sizeof(*driver) ||
               n!=f3->bytes || !valid(image,n,driver->load_address) || !f3_roles(image,driver,f3))return false;
            *heap=f3->heap;*maple=f3->controller;
            return true;
        }
#endif
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK
        const struct kui_native_f3_start *rally=kui_native_rally_start(driver);
        if(rally) {
            if(driver->version!=KUI_VMU_NATIVE_DISCOVERY_VERSION || driver->bytes!=sizeof(*driver) ||
               n!=rally->bytes || !valid(image,n,driver->load_address) || !f3_roles(image,driver,rally))return false;
            *heap=rally->heap;*maple=rally->controller;
            return true;
        }
#endif
        const struct kui_native_split_start *row=kui_native_split_start(driver);
        if(row) {
            if(driver->version!=KUI_VMU_NATIVE_DISCOVERY_VERSION || driver->bytes!=sizeof(*driver) ||
               n!=row->bytes || !valid(image,n,driver->load_address) || !split_roles(image,driver,row)) return false;
            *heap=row->heap+0x20u;*maple=row->maple+12u;
            return true;
        }
    }
#endif
    size_t startup=0;
    if(!driver || driver->family!=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 ||
       driver->version!=KUI_VMU_NATIVE_DISCOVERY_VERSION || driver->bytes!=sizeof(*driver) ||
       driver->image_bytes!=n || !valid(image,n,driver->load_address) ||
       startup_p2(image,n,driver->load_address,driver,&startup)!=1) return false;
    uint32_t start=driver->load_address+(uint32_t)startup;
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    if(u16((const uint8_t *)image+startup)==form2[0].value) {*heap=start+0x6au;*maple=start+0x92u;return true;}
#endif
    *heap=start+82u;
    *maple=start+(u16((const uint8_t *)image+startup+16u)==0x2f42u?126u:108u);
    return true;
}
bool kui_vmu_native_early_p2_calls_valid(const void *image,size_t n,
    const struct kui_vmu_native_discovery *driver,uint32_t heap_call,uint32_t maple_call) {
    uint32_t heap,maple;
    return early_p2_call_sites(image,n,driver,&heap,&maple) && heap_call==heap && maple_call==maple;
}
bool kui_vmu_native_early_p2_layout_call_valid(const void *image,size_t n,
    const struct kui_vmu_native_discovery *driver,uint32_t maple_call) {
    uint32_t heap,maple;
    return early_p2_call_sites(image,n,driver,&heap,&maple) && maple_call==maple;
}
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
bool kui_vmu_native_early_p2_form2_call(const void *image,size_t n,
    const struct kui_vmu_native_discovery *driver,uint32_t out[6]) {
    /* The one start-up of the second form: its heap call 0x28 bytes before
     * the Maple call (the first form's are 26 or 44), every load proved. */
    uint32_t heap,maple,target,cell;
    if(!out || !early_p2_call_sites(image,n,driver,&heap,&maple) || maple-heap!=0x28u) return false;
    const uint8_t *p=image;const uint32_t base=driver->load_address;
    /* The slot: the literal the load before the JSR reads; its word the
     * target. The end cell's word W from the load at +0x4E. */
    const size_t at=heap-2u-base;
    const uint32_t slot=((base+(uint32_t)at+4u)&~3u)+4u*(u16(p+at)&255u);
    if(!pc_literal(p,n,base,at,1u,&target) || !pc_literal(p,n,base,at-0x1au,1u,&cell)) return false;
    /* R4 = (W|80000000)&~31 (R8 = -32 from +0x46); R5 = ((W&E0000000)|0D000000)
     * - 32 - R4 + (int16)C000; the delay slot adds 32 to R4. */
    const uint32_t w=u32(p+(physical(cell)-physical(base))),r4=(w|0x80000000u)&~UINT32_C(31);
    const uint32_t r5=((w&0xe0000000u)|0x0d000000u)-32u-r4+UINT32_C(0xffffc000);
    const uint32_t first=r4+32u;
    /* As the ordinary proof requires of a pool. */
    if(!ram(first) || r5<64u || ((first|r5)&31u) || !ram(first+r5-1u) ||
       physical(first)>physical(first+r5-1u)) return false;
    /* The load is the slot's one PC-relative consumer; no word names it. */
    KUI_SCAN_FOR(size_t,i,0,i+2u<=n,2u,KUI_SCAN_WORD|KUI_SCAN_MOVL,p,n,
        (!(i&3u) && n-i>=4u && ram(u32(p+i))) || (u16(p+i)&0xf000u)==0xd000u) {
        if(!(i&3u) && n-i>=4u && ram(u32(p+i)) && physical(u32(p+i))==physical(slot)) return false;
        const uint16_t op=u16(p+i);
        if((op&0xf000u)==0xd000u && i!=at &&
           physical(((base+(uint32_t)i+4u)&~3u)+4u*(op&255u))==physical(slot)) return false;
    }
    out[0]=slot;out[1]=target;out[2]=heap-2u;out[3]=heap;out[4]=first;out[5]=r5;
    return true;
}
#endif
/* The pd 1.46 server entry, completion_call-0x3a: it saves R8-R14 and PR,
 * calls the lock helper with the busy word set to one in the delay slot, and
 * records a -2 (lock held) result in manager+0x10e8 for the API wrappers'
 * retry. The helper returns -3 or -1 unless the driver is idle and Maple DMA
 * has stopped, then TAS.Bs the byte the lock cell points at: -2 if it was
 * already held, 0 once this server holds it. The other words are the
 * unchanged exit branches, identical in every reviewed image. */
static bool early_server(const uint8_t *p,size_t n,uint32_t base,const struct kui_vmu_native_discovery *r) {
    static const uint16_t entry[31]={
        0x2fe6,0x2fd6,0x2fc6,0x2fb6,0x2fa6,0x2f96,0x2f86,0x4f22,0x7ffc,0xd234,0xea01,0xd332,0xed00,
        0xd82f,0xd92f,0x420b,0x23a2,0x88fe,0x8f04,0x6c03,0x9053,0x6282,0xa0ab,0x02a6,0x4c11,0x8901,
        0xa09c,0x0009,0xd32b,0x430b,0x0009};
    static const uint16_t helper[33]={
        0xd339,0x906b,0x4f22,0x6432,0x024e,0x2228,0x8902,0x4f26,0x000b,0xe0fd,0x9063,0x034e,0x5036,
        0xc801,0x8902,0x4f26,0x000b,0xe0ff,0xd32f,0x6032,0x401b,0x8906,0xd12f,0xb0b6,0x2f16,0x7f04,
        0x4f26,0x000b,0xe0fe,0xe000,0x4f26,0x000b,0x0009};
    size_t s,h;uint32_t value,busy,lock,cell;
    if(r->completion_call<base+0x3au || !index_of(r->completion_call-0x3au,base,n,sizeof(entry),&s)) return false;
    for(unsigned i=0;i<31u;i++) if(u16(p+s+2u*i)!=entry[i]) return false;
    if(!pc_literal(p,n,base,s+18u,2u,&value) || (value&1u) ||
       !index_of(value&~3u,base,n,sizeof(helper)+2u,&h)) return false;
    h+=value&2u;
    for(unsigned i=0;i<33u;i++) if(u16(p+h+2u*i)!=helper[i]) return false;
    return pc_literal(p,n,base,s+22u,3u,&busy) && ram(busy) && !(busy&3u) &&
        pc_literal(p,n,base,s+26u,8u,&value) && value==r->manager_cell &&
        pc_literal(p,n,base,s+28u,9u,&cell) && ram(cell) && !(cell&3u) &&
        pc_word(p,n,base,s+40u,0u,0x10e8u) &&
        pc_literal(p,n,base,h,3u,&value) && value==r->manager_cell &&
        pc_word(p,n,base,h+2u,0u,0xfc0u) && pc_word(p,n,base,h+20u,0u,0x10f4u) &&
        pc_literal(p,n,base,h+36u,3u,&lock) && lock==r->lock_cell;
}
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
static bool split_finish(const uint8_t *p,struct kui_vmu_native_discovery *r) {
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
    const struct kui_native_f3_start *f3=kui_native_f3_start(r);
    if(f3) {
        if(r->family!=KUI_VMU_NATIVE_FAMILY_EARLY_V1 || !f3_roles(p,r,f3))return false;
        r->family=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1;
        return true;
    }
#endif
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK
    const struct kui_native_f3_start *rally=kui_native_rally_start(r);
    if(rally) {
        if(r->family!=KUI_VMU_NATIVE_FAMILY_EARLY_V1 || !f3_roles(p,r,rally))return false;
        r->family=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1;
        return true;
    }
#endif
    const struct kui_native_split_start *row=kui_native_split_start(r);
    if(!row) return true;
    /* Never override a different complete startup or a prior ambiguity. */
    if(r->family!=KUI_VMU_NATIVE_FAMILY_EARLY_V1 || !split_roles(p,r,row)) return false;
    r->family=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1;
    return true;
}
#endif
static bool finish(struct kui_vmu_native_discovery *r,const void *p,size_t n,uint32_t base,
    const struct kui_sha256_prefix *source) {
    r->version=KUI_VMU_NATIVE_DISCOVERY_VERSION;r->bytes=sizeof(*r);
    r->family=early_server(p,n,base,r)?KUI_VMU_NATIVE_FAMILY_EARLY_V1:KUI_VMU_NATIVE_FAMILY_UNIFORM_V1;
    if(r->family==KUI_VMU_NATIVE_FAMILY_EARLY_V1) {
        size_t startup=0;int normalizer=startup_p2(p,n,base,r,&startup);
        if(normalizer<0) return false;
        if(normalizer) r->family=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1;
    }
    r->image_bytes=(uint32_t)n;
    r->load_address=base;r->requirements=KUI_VMU_NATIVE_REQUIREMENTS;
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
    if(source) {
        if(p!=source->source || n>source->bytes)return false;
        if(n==source->bytes)memcpy(r->image_sha256,source->whole,sizeof(r->image_sha256));
        else if(!kui_sha256_prefix_digest(source,p,n,r->image_sha256,NULL))return false;
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
        return split_finish(p,r);
#else
        return true;
#endif
    }
#else
    (void)source;
#endif
    hash(p,n,r->image_sha256);
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
    return split_finish(p,r);
#else
    return true;
#endif
}
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
enum kui_vmu_native_discovery_result kui_vmu_native_discover_prefixed(
    const void *image,size_t n,uint32_t base,struct kui_vmu_native_discovery *out,
    const struct kui_sha256_prefix *source) {
#else
enum kui_vmu_native_discovery_result kui_vmu_native_discover(
    const void *image,size_t n,uint32_t base,struct kui_vmu_native_discovery *out) {
    const struct kui_sha256_prefix *source=NULL;
#endif
    if(!out) return KUI_VMU_NATIVE_INVALID;
    uintptr_t start=(uintptr_t)image,dest=(uintptr_t)out;
    if(sizeof(*out)>UINTPTR_MAX-dest || n>UINTPTR_MAX-start ||
       (dest<start+n && start<dest+sizeof(*out)) ||
       aliased_overlap(start,n,dest,sizeof(*out))) return KUI_VMU_NATIVE_INVALID;
    memset(out,0,sizeof(*out));if(!valid(image,n,base)) return KUI_VMU_NATIVE_INVALID;
    const uint8_t *p=image;unsigned found=0,partial=0;
    struct kui_vmu_native_discovery chosen={0};
    KUI_SCAN_FOR(size_t,site,0x53cu,site<n && n-site>=0x1b8u,2u,KUI_SCAN_9028,p,n,u16(p+site)==0x9028u) {
        if(u16(p+site)!=0x9028u || u16(p+site+2u)!=0x63e2u) continue;
        struct kui_vmu_native_discovery r={0};
        if(!sdk_at(p,n,base,site,&r)) continue;
        ++partial;
        KUI_SCAN_FOR(size_t,call,8u,call<n && n-call>=6u,2u,KUI_SCAN_D3XX,p,n,(u16(p+call)&0xff00u)==0xd300u) {
            if(!wrapper_at(p,n,base,site,call,&r)) continue;
            if(++found>1u) return KUI_VMU_NATIVE_AMBIGUOUS;
            chosen=r;
        }
        /* More than one SDK body is ambiguous even if one wrapper is absent.
         * Never choose the first candidate from an image/overlay collection. */
        if(partial>1u) return KUI_VMU_NATIVE_AMBIGUOUS;
    }
    if(!found) return partial?KUI_VMU_NATIVE_INCOMPLETE:KUI_VMU_NATIVE_NOT_FOUND;
    if(!finish(&chosen,image,n,base,source)) return KUI_VMU_NATIVE_INCOMPLETE;
    *out=chosen;return KUI_VMU_NATIVE_RESOLVED;
}
#if !KUI_ON_CONSOLE || KUI_GUI_DIGEST_REUSE
enum kui_vmu_native_discovery_result kui_vmu_native_discover(
    const void *image,size_t n,uint32_t base,struct kui_vmu_native_discovery *out) {
    return kui_vmu_native_discover_prefixed(image,n,base,out,NULL);
}
#endif
bool kui_vmu_native_discovery_cache_valid(const struct kui_vmu_native_discovery *r,
    const void *image,size_t n,uint32_t base) {
    if(!r || !valid(image,n,base) || r->version!=KUI_VMU_NATIVE_DISCOVERY_VERSION ||
       r->bytes!=sizeof(*r) || !kui_vmu_native_family_valid(r->family) ||
       r->requirements!=KUI_VMU_NATIVE_REQUIREMENTS || r->image_bytes!=n ||
       r->load_address!=base || r->submit<base || r->completion_call<base+2u) return false;
    /* A cache is untrusted metadata. Recheck uniqueness as well as hashes:
     * a forged record must not select one of several plausible SDK copies.
     * This conservative reference implementation trades cache speed for
     * complete replay of discovery; an installer can never trust addresses
     * merely because a previous boot wrote a file containing them. */
    struct kui_vmu_native_discovery fresh;
    return kui_vmu_native_discover(image,n,base,&fresh)==KUI_VMU_NATIVE_RESOLVED &&
        !memcmp(r,&fresh,sizeof(fresh));
}
