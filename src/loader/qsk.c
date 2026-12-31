/* SPDX-License-Identifier: GPL-3.0-only */
/* QSK2. One disc, one physical DMA stream. No writes to the CE image,
 * mapped DLL, disc, SD, scheduler, clocks or decoder state. H is inside
 * the existing D9 header. See read_qsk2.py for field names. */
#include <stdint.h>
typedef uint32_t u32;
#define D9 0x8cf90000u
#define GET(a) (*(volatile const u32 *)(uintptr_t)(a))
#define H ((volatile u32 *)(D9+704u))
#define LO 0x8c010000u
#define TARGET ((541236u-541089u)*2048u+0x400u)
#define TOTAL (248u*2048u)
static int valid(u32 p,u32 n) {
    return !(p&3u) && p-LO<=D9-LO-n;
}
/* Read-only checkpoint. Walk the game's fixed CE slot; never dereference
 * virtual user memory. The uncached physical observation may miss a dirty
 * alias. Report uncertainty, never try to repair the mapping. */
static void __attribute__((noinline)) observe(u32 lba) {
    ++H[16];
    u32 slot=GET(0x8c1558b8u);
    if(!valid(slot,2048))goto miss;
    u32 blk=GET(slot+4u*0x1c3u);
    if(!valid(blk,76) || !(GET(blk)&32u))goto miss;
    u32 page=GET(blk+12+4*10);
    u32 p=0x80000000u|(page&0x1ffff000u);
    if(!valid(p,4096) || page!=((p&0x1fffffffu)|0x359u))goto miss;
    H[21]=page;
    p|=0x20000000u;
    u32 a=GET(p+0x960),b=GET(p+0x994),c=GET(p+0x9cc);
    H[22]=a; H[23]=b; H[24]=c;
    if(a==0x518f8902u && b==0xa021e403u && c==0xa005e403u) {
        if(!H[18])H[25]=lba;
        ++H[18]; H[26]=lba;
    } else if(a==0x518f8902u && b==0xa021e400u && c==0xa005e401u)++H[19];
    else ++H[20];
    return;
miss:
    ++H[17];
}
static u32 crc512(u32 addr) {
    static const u32 lut[16]={
        0,0x1db71064,0x3b6e20c8,0x26d930ac,0x76dc4190,0x6b6b51f4,0x4db26158,0x5005713c,
        0xedb88320,0xf00f9344,0xd6d6a3e8,0xcb61b38c,0x9b64c2b0,0x86d3d2d4,0xa00ae278,0xbdbdf21c
    };
    u32 c=~0u;
    for(u32 i=0;i<512;i+=4) {
        c^=GET(addr+i);
        for(u32 j=0;j<8;j++)c=(c>>4)^lut[c&15];
    }
    return ~c;
}
static int __attribute__((noinline)) change(u32 p) {
    p|=0x20000000u;
    u32 a=p+0x160u,b=p+0x194u,c=p+0x1ccu;
    H[8]=crc512(p);
    if(H[8]!=0xd04312b7u || GET(a)!=0x518f8902u || GET(b)!=0xa021e400u ||
       GET(c)!=0xa005e401u) { ++H[4]; return 0; }
#define SET16(x,v) (*(volatile uint16_t *)(uintptr_t)(x)=(v))
    /* Preserve the original lateness threshold at a+2. Only the two
     * modes that sacrifice reference pictures are redirected. */
    SET16(b,0xe403); SET16(c,0xe403);
    H[9]=GET(a); H[10]=GET(b); H[11]=GET(c);
    if(H[9]==0x518f8902u && H[10]==0xa021e403u && H[11]==0xa005e403u) {
        ++H[7]; return 0;
    }
    ++H[5];
    SET16(b,0xe400); SET16(c,0xe401);
    if(GET(a)==0x518f8902u && GET(b)==0xa021e400u && GET(c)==0xa005e401u)return 0;
    ++H[6];
    return 1; /* Do not acknowledge a partial write as a good transfer. */
}
/* A zero length is a separate observation call from probe_time_begin.
 * Nonzero lengths come only from completed DMA pieces before DMA_END. */
int __attribute__((section(".entry"))) qsk_entry(u32 dest,u32 begin,u32 n) {
    if(H[0]!=0x324b5351u || GET(D9)!=0x4d454357u)return 0;
    if(!n) {
        if(!dest && begin-521020u<8836u) observe(begin);
        return 0;
    }
    ++H[1];
    if(begin>=TOTAL || n>TOTAL-begin) {++H[3];return 0;}
    if(begin>=TARGET+512u || begin+n<=TARGET)return 0;
    ++H[2];
    H[12]=begin; H[13]=n; H[14]=dest; H[15]=GET(D9+56);
    if(begin>TARGET || begin+n<TARGET+512u || !valid(dest,n) || (begin&3u)) {
        ++H[3];return 0;
    }
    return change(dest+(TARGET-begin));
}
