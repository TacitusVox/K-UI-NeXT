/* SPDX-License-Identifier: GPL-3.0-only */
/* QVA1. One disc, one physical DMA stream. No writes to the CE image,
 * mapped DLL, disc, SD, scheduler, clocks or decoder state. H is inside
 * the existing D9 header. See read_qsk1.py for field names. */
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

/* Single completed DMA piece, before DMA_END. QWT3 stops at 109 rows.
 * The loss ring for seed flags 525 stops before the QWT3 log. */
typedef uint16_t u16;
#define LAST 0x5ec00u
#define TEMP ((volatile u16 *)(D9+0x39d00u))
#define FIRST 0x4f400u
struct edit { u16 pageoff, words; };
static const struct edit edits[]={
    {0x0248,25},
    {0xf366,80},
    {0xf46e,81},
    {0xf57a,52},
    {0xf646,51},
};
#define COUNT (sizeof(edits)/sizeof(*edits))
/* Only the new SH-4 code, in order. */
static const u16 code[]={
    /* 01c40248 */
    0x07fe,0x56fe,0x92aa,0xf469,0xf440,0xf43d,0x7d01,0x005a,
    0x4000,0x311a,0x4021,0x4011,0x301e,0x4021,0x3027,0x8b00,
    0x6023,0x3c07,0x8b00,0x60c3,0x2701,0x6592,0x35d7,0x8dea,
    0x7702,
    /* 01c4f366 */
    0xe3fc,0x6245,0x6150,0x423c,0x6745,0x611c,0x321c,0x8451,
    0x473c,0x610c,0x6023,0xd632,0x371c,0x026c,0x6073,0x006c,
    0x2520,0x8051,0x6245,0x8452,0x423c,0x6745,0x610c,0x321c,
    0x8453,0x473c,0x610c,0x6023,0x371c,0x026c,0x6073,0x076c,
    0x6023,0x8052,0x6073,0x8053,0x8541,0x6203,0x8454,0x423c,
    0x6741,0x610c,0x321c,0x8455,0x473c,0x610c,0x6023,0x7404,
    0x371c,0x026c,0x6073,0x076c,0x6023,0x8054,0x6073,0x8055,
    0x8541,0x6203,0x8456,0x423c,0x6741,0x610c,0x321c,0x8457,
    0x473c,0x610c,0x6023,0x7404,0x371c,0x026c,0x6073,0x036c,
    0x672c,0x663c,0x6073,0x8056,0x6063,0x8057,0xafae,0x7510,
    /* 01c4f46e */
    0xe3fc,0x6245,0x6150,0x423c,0x6745,0x611c,0x321c,0x8451,
    0x473c,0x610c,0x6023,0xd633,0x371c,0x026c,0x6073,0x006c,
    0x2520,0x8051,0x6245,0x8452,0x423c,0x6745,0x610c,0x321c,
    0x8453,0x473c,0x610c,0x6023,0x371c,0x026c,0x6073,0x076c,
    0x6023,0x8052,0x6073,0x8053,0x8541,0x6203,0x8454,0x423c,
    0x6741,0x610c,0x321c,0x8455,0x473c,0x610c,0x6023,0x7404,
    0x371c,0x026c,0x6073,0x076c,0x6023,0x8054,0x6073,0x8055,
    0x8541,0x6203,0x8456,0x423c,0x6741,0x610c,0x321c,0x8457,
    0x473c,0x610c,0x6023,0x7404,0x371c,0x912a,0x026c,0x6073,
    0x036c,0x672c,0x663c,0x6073,0x8056,0x6063,0x8057,0xafad,
    0x351c,
    /* 01c4f57a */
    0xeafc,0x6245,0x6145,0x42ac,0xd627,0x41ac,0x6023,0x036c,
    0x6013,0x006c,0x2530,0x8051,0x6045,0x6145,0x40ac,0x41ac,
    0x036c,0x6013,0x016c,0x6033,0x8052,0x6013,0x8053,0x8541,
    0x6141,0x40ac,0x7404,0x41ac,0x036c,0x6013,0x016c,0x6033,
    0x8054,0x6013,0x8055,0x8541,0x6141,0x40ac,0x7404,0x41ac,
    0x9228,0x036c,0x6013,0x016c,0x673c,0x661c,0x6073,0x8056,
    0x6063,0x8057,0xafca,0x352c,
    /* 01c4f646 */
    0xeafc,0x6245,0x6145,0x42ac,0xd626,0x41ac,0x6023,0x036c,
    0x6013,0x006c,0x2530,0x8051,0x6045,0x6145,0x40ac,0x41ac,
    0x036c,0x6013,0x016c,0x6033,0x8052,0x6013,0x8053,0x8541,
    0x6141,0x40ac,0x7404,0x41ac,0x036c,0x6013,0x016c,0x6033,
    0x8054,0x6013,0x8055,0x8541,0x6141,0x40ac,0x7404,0x41ac,
    0x036c,0x6013,0x016c,0x673c,0x661c,0x6073,0x8056,0x6063,
    0x8057,0xafcb,0x7510,
};
_Static_assert(sizeof(code)==578 && 0x39d00u+sizeof(code)<=0x3a000u,"QVA1 scratch");
static u32 __attribute__((noinline)) mapped(u32 slot,u32 va) {
    u32 blk=GET(slot+4*(va>>16));
    if(!valid(blk,76) || !(GET(blk)&32u))return 0;
    u32 pg=GET(blk+12+4*((va>>12)&15)),p=0x80000000u|(pg&0x1ffff000u);
    if(!valid(p,4096) || pg!=((p&0x1fffffffu)|0x359u))return 0;
    return p|0x20000000u|(va&4095u);
}
static int __attribute__((noinline)) matches(u32 slot) {
    const u16 *check=code;
    for(u32 i=0;i<COUNT;i++) {
        const volatile u16 *src=(const volatile u16 *)mapped(slot,0x1c40000+edits[i].pageoff);
        if(!src)return 1;
        for(u32 j=0;j<edits[i].words;j++)if(src[j]!=*check++)return 2;
    }
    return 0;
}
/* Read-only checkpoint. Walk the game's fixed CE slot; never dereference
 * virtual user memory. The uncached physical observation may miss a dirty
 * alias. Report uncertainty, never try to repair the mapping. */
static void __attribute__((noinline)) observe(u32 lba) {
    ++H[16];
    u32 slot=GET(0x8c1558b8u);
    if(!valid(slot,2048))goto miss;
    u32 p=mapped(slot,0x1c3a000);
    if(!p)goto miss;
    H[21]=(p&0x1ffff000u)|0x359u;
    u32 a=GET(p+0x960),b=GET(p+0x994),c=GET(p+0x9cc);
    H[22]=a; H[23]=b; H[24]=c;
    if(a==0xe1008902u && b==0xa021e403u && c==0xa005e403u) {
        ++H[28+matches(slot)];
        if(!H[18])H[25]=lba;
        ++H[18]; H[26]=lba;
    } else if(a==0x518f8902u && b==0xa021e400u && c==0xa005e401u)++H[19];
    else ++H[20];
    return;
miss:
    ++H[17];
}
static u32 crc512(u32 addr) {
    u32 c=~0u;
    for(u32 i=0;i<512;i+=4) {
        c^=GET(addr+i);
        for(u32 j=0;j<32;j++)c=(c>>1)^((0u-(c&1u))&0xedb88320u);
    }
    return ~c;
}

/* Block 0x5e800 includes the tail of the first row and both following
 * loops. Check it once in each state, after all stores. */
static const u32 guards[][3]={
    {0x49c00u-TARGET,0xd04312b7u,0x0cccbc97u},
    {0x4f600u-TARGET,0x28183ecdu,0xf3855930u},
    {0x5e600u-TARGET,0xf42359d9u,0xf474a2d4u},
    {0x5e800u-TARGET,0x1fd58d90u,0xe5496bd6u},
    {0x5ea00u-TARGET,0x0fa2a688u,0x7b23c1e6u},
};
static int __attribute__((noinline)) blocks(u32 p,u32 applied) {
    for(u32 i=0;i<sizeof(guards)/sizeof(*guards);i++)
        if(crc512(p+guards[i][0])!=guards[i][1+applied])return 0;
    return 1;
}
static void __attribute__((noinline)) apply(u32 p,int restore) {
    u32 k=0;
    for(u32 i=0;i<COUNT;i++){
        volatile u16 *dst=(volatile u16 *)(p+(FIRST-TARGET)+edits[i].pageoff);
        for(u32 j=0;j<edits[i].words;j++,k++){
            if(restore)dst[j]=TEMP[k];
            else {TEMP[k]=dst[j]; dst[j]=code[k];}
        }
    }
}
static void scrub(void) {
    for(u32 j=0;j<sizeof(code)/2;j++)TEMP[j]=0;
}
static int __attribute__((noinline)) change(u32 p) {
    p|=0x20000000u;
    u32 a=p+0x160u,b=p+0x194u,c=p+0x1ccu;
    H[8]=crc512(p);
    if(H[8]!=0xd04312b7u || GET(a)!=0x518f8902u || GET(b)!=0xa021e400u ||
       GET(c)!=0xa005e401u || !blocks(p,0)) { ++H[4]; return 0; }
#define SET16(x,v) (*(volatile uint16_t *)(uintptr_t)(x)=(v))
    SET16(a+2,0xe100); SET16(b,0xe403); SET16(c,0xe403);
    apply(p,0);
    H[9]=GET(a); H[10]=GET(b); H[11]=GET(c);
    if(blocks(p,1)) {
        scrub(); H[27]=31; ++H[7]; return 0;
    }
    ++H[5];
    SET16(a+2,0x518f); SET16(b,0xe400); SET16(c,0xe401);
    apply(p,1); scrub();
    if(blocks(p,0))return 0;
    ++H[6];
    return 1; /* Do not acknowledge a partial write as a good transfer. */
}
/* A zero length is a separate observation call from probe_time_begin.
 * Nonzero lengths come only from completed DMA pieces before DMA_END. */
int __attribute__((section(".entry"))) qsk_entry(u32 dest,u32 begin,u32 n) {
    if(H[0]!=0x314b5351u || GET(D9)!=0x4d454357u)return 0;
    if(!n) {
        if(!dest && begin-521020u<8836u) observe(begin);
        return 0;
    }
    ++H[1];
    if(begin>=TOTAL || n>TOTAL-begin) {++H[3];return 0;}
    if(begin>=TARGET+512u || begin+n<=TARGET)return 0;
    ++H[2];
    H[12]=begin; H[13]=n; H[14]=dest; H[15]=GET(D9+56);
    if(begin>TARGET || begin+n<LAST || !valid(dest,n) || (begin&3u)) {
        ++H[3];return 0;
    }
    return change(dest+(TARGET-begin));
}
