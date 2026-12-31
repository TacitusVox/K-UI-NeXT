/* SPDX-License-Identifier: GPL-3.0-only */
/* QVA12. One disc, one physical DMA stream. The DMA hook edits only the
 * incoming buffer. The Quartz gate can postpone one due start node. H is inside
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

/* Single completed DMA piece, before DMA_END. QWT3 stops at 64 rows.
 * The loss ring for seed flags 525 stops before the QWT3 log. */
typedef uint16_t u16;
#define LAST 0x6da00u
#define TEMP ((volatile u16 *)(D9+0x39400u))
#define FIRST 0x44400u
/* Read-only copy in the same private D9 area, loaded and checked before arming. */
#define code ((const volatile u16 *)(D9+0x38800u))
#define NBYTES 3066u
_Static_assert(0x38800u + NBYTES <= 0x39400u && 0x39400u + NBYTES <= 0x3a000u, "table or rollback overrun");
struct edit { u32 pageoff, words; };
static const struct edit edits[]={
    {0xda4u,49u},
    {0xa0b2u,26u},
    {0xa466u,2u},
    {0xa4d6u,140u},
    {0xa600u,32u},
    {0xaf92u,36u},
    {0xb0bcu,170u},
    {0xb22au,39u},
    {0xb3aeu,40u},
    {0x1a184u,218u},
    {0x1a362u,110u},
    {0x1a46au,111u},
    {0x1a576u,80u},
    {0x1a642u,79u},
    {0x1a930u,31u},
    {0x1ad4cu,3u},
    {0x1ad5au,12u},
    {0x1ad7eu,5u},
    {0x1ad98u,25u},
    {0x1ba88u,43u},
    {0x1bb58u,24u},
    {0x1bbdau,9u},
    {0x1bd64u,3u},
    {0x1bda6u,2u},
    {0x1bdb0u,10u},
    {0x1bdeeu,2u},
    {0x1bdf8u,2u},
    {0x1be10u,2u},
    {0x1be1au,2u},
    {0x1be3cu,2u},
    {0x1be46u,2u},
    {0x1be62u,2u},
    {0x1be6cu,2u},
    {0x1c770u,22u},
    {0x291acu,186u},
    {0x2942cu,10u},
};
#define COUNT (sizeof(edits)/sizeof(*edits))
_Static_assert(NBYTES<=3072u && !(NBYTES&1u) && COUNT<=64,"QVA12 data/backup layout");
static u32 __attribute__((noinline)) mapped(u32 slot,u32 va) {
    u32 blk=GET(slot+4*(va>>16));
    if(!valid(blk,76) || !(GET(blk)&32u))return 0;
    u32 pg=GET(blk+12+4*((va>>12)&15)),p=0x80000000u|(pg&0x1ffff000u);
    if(!valid(p,4096) || pg!=((p&0x1fffffffu)|0x359u))return 0;
    return p|0x20000000u|(va&4095u);
}
static int __attribute__((noinline)) matches(u32 slot) {
    const volatile u16 *check=code;
    for(u32 i=0;i<COUNT;i++) {
        const volatile u16 *src=(const volatile u16 *)mapped(slot,0x1c35000+edits[i].pageoff);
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
/* The same CRC-32 for each 512-byte guard, four bits per step.
 * Bound the time spent in the completed-transfer hook on rollback. */
static u32 crc512(u32 addr) {
    static const u32 nibble[16]={
        0x00000000u,0x1db71064u,0x3b6e20c8u,0x26d930acu,
        0x76dc4190u,0x6b6b51f4u,0x4db26158u,0x5005713cu,
        0xedb88320u,0xf00f9344u,0xd6d6a3e8u,0xcb61b38cu,
        0x9b64c2b0u,0x86d3d2d4u,0xa00ae278u,0xbdbdf21cu,
    };
    u32 c=~0u;
    for(u32 i=0;i<512;i+=4) {
        c^=GET(addr+i);
        for(u32 j=0;j<8;j++)c=(c>>4)^nibble[c&15u];
    }
    return ~c;
}

/* Block 0x5e800 includes the tail of the first row and both following
 * loops. Check it once in each state, after all stores. */
static const u32 guards[][3]={
    {0x49c00u-TARGET,0xd04312b7u,0x0cccbc97u},
    {0x45000u-TARGET,0x50350128u,0xb89f8188u},
    {0x45200u-TARGET,0x4b226b50u,0xf2098a42u},
    {0x4e400u-TARGET,0xc255a96bu,0xa3c13e6eu},
    {0x4e800u-TARGET,0x37d18e8du,0x4f9f2b9fu},
    {0x4ea00u-TARGET,0xfcf2aeb6u,0x19dd704au},
    {0x4f200u-TARGET,0xb02011c8u,0x6290c3b9u},
    {0x4f400u-TARGET,0x1aff82f5u,0xf531de18u},
    {0x4f600u-TARGET,0x28183ecdu,0xc1fe2069u},
    {0x5e400u-TARGET,0xa3d97871u,0x48078546u},
    {0x5e600u-TARGET,0xf42359d9u,0x83e5d5d4u},
    {0x5e800u-TARGET,0x1fd58d90u,0xf1edeecdu},
    {0x5ea00u-TARGET,0x0fa2a688u,0xeb8d927du},
    {0x5ec00u-TARGET,0x5e494e7eu,0xe99a8399u},
    {0x5f000u-TARGET,0x96df1521u,0x1fe05853u},
    {0x5fe00u-TARGET,0xaeefa182u,0x610f6ec6u},
    {0x60000u-TARGET,0xff0649dbu,0x2b83025du},
    {0x60200u-TARGET,0x8660d4bdu,0x246d6565u},
    {0x60a00u-TARGET,0x0b02d360u,0x01036560u},
    {0x6d400u-TARGET,0x00a46e43u,0x37fe5d59u},
    {0x6d600u-TARGET,0x992d38a9u,0x47135c5du},
    {0x6d800u-TARGET,0xab10bec9u,0xb68005c3u},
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
    for(u32 j=0;j<NBYTES/2;j++)TEMP[j]=0;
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
        scrub(); H[27]=0xffffffffu; H[31]=0xfu; ++H[7]; return 0;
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
    if(begin>=TARGET+512u || begin+n<=0x45000u)return 0;
    ++H[2];
    H[12]=begin; H[13]=n; H[14]=dest; H[15]=GET(D9+56);
    if(begin>0x45000u || begin+n<LAST || !valid(dest,n) || (begin&3u)) {
        ++H[3];return 0;
    }
    return change(dest+(TARGET-begin));
}
