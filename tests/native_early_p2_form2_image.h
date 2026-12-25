/* SPDX-License-Identifier: GPL-3.0-only */
/* An authored image with the second family 3 start-up form
 * (docs/cdda-f1-later-round-1b-spec.md 3.2) for host tests: the 53 fixed
 * words at F2_HEAD, each PC-relative load's literal in a pool after the head,
 * and NOPs elsewhere. f2_first_form() adds a head of the first form (MDK2's
 * ordinary layout) at another offset. No program's bytes: the words are the
 * form's own, as the discovery's tables state them. */
#ifndef KUI_TEST_NATIVE_EARLY_P2_FORM2_IMAGE_H
#define KUI_TEST_NATIVE_EARLY_P2_FORM2_IMAGE_H
#include "kui/vmu_native_discovery.h"
#include <stdint.h>
#include <string.h>

#define F2_LOAD UINT32_C(0x8c010000)
#define F2_BYTES 0x1000u
#define F2_HEAD 0x400u
#define F2_LOCK (F2_LOAD+0x800u)
#define F2_END_CELL (F2_LOAD+0x900u)
#define F2_END_WORD UINT32_C(0x8c100000)
#define F2_HEAP_TARGET (F2_LOAD+0x20u)
#define F2_MAPLE_TARGET (F2_LOAD+0x60u)
#define F2_FIRST_HEAD 0x600u

struct f2_word {uint16_t offset,value;};
/* The second form's 53 fixed words (the discovery's own table). */
static const struct f2_word f2_words[]={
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
#define F2_WORDS (sizeof(f2_words)/sizeof(f2_words[0]))
/* Its loads: offset, register, 1 for MOV.W, the literal. */
struct f2_load {uint16_t offset;uint8_t reg,wide;uint32_t value;};
static const struct f2_load f2_loads[]={
    {0x18,9,0,UINT32_C(0xff00001c)},{0x1a,2,0,F2_LOCK},{0x1e,8,0,UINT32_C(0xa0000000)},
    {0x26,13,1,0xff0fu},{0x42,4,1,0x0121u},{0x4e,1,0,F2_END_CELL},{0x52,4,0,UINT32_C(0x80000000)},
    {0x58,1,0,UINT32_C(0xe0000000)},{0x5c,1,0,UINT32_C(0x0d000000)},{0x64,1,1,0xc000u},
    {0x68,1,0,F2_HEAP_TARGET},{0x8c,5,0,UINT32_C(0x8c200000)},{0x8e,6,0,UINT32_C(0x8c200100)},
    {0x2c,1,0,F2_LOAD+0x40u},{0x32,1,0,F2_LOAD+0x44u},{0x38,1,0,F2_LOAD+0x48u},{0x3e,1,0,F2_LOAD+0x4cu},
    {0x6e,1,0,F2_LOAD+0x50u},{0x74,1,0,F2_LOAD+0x54u},{0x80,1,0,F2_LOAD+0x58u},{0x86,1,0,F2_LOAD+0x5cu},
    {0x90,1,0,F2_MAPLE_TARGET}
};
#define F2_LOADS (sizeof(f2_loads)/sizeof(f2_loads[0]))
/* The first form, ordinary (startup_p2_at's w and ordinary tables). */
static const struct f2_word f2_first_words[]={
    {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},
    {12,0x4f22},{14,0x7ff0},{20,0x0002},{26,0x2019},
    {30,0xcbf0},{34,0x6242},{36,0x223b},{38,0x2422},{40,0x400e},
    {44,0x420b},{46,0x0009},{50,0xeee0},{54,0x6522},{58,0x2539},{64,0x6032},
    {66,0x251b},{68,0x202b},{72,0x20e9},{74,0x3508},{76,0x6403},{78,0x1f03},
    {80,0x75e0},{82,0x420b},{84,0x7420},
    {16,0x1f41},{28,0x1f52},{32,0x2f62},{88,0x55f2},{90,0x66f2},{92,0x430b},
    {94,0x54f1},{98,0x420b},{100,0x0009},{108,0x430b},{110,0xe400}
};
static const struct f2_load f2_first_loads[]={
    {18,4,0,F2_LOCK},{22,1,1,0xff0fu},{24,3,0,UINT32_C(0xa0000000)},{42,2,0,F2_LOAD+0x70u},
    {48,2,0,F2_END_CELL},{52,3,0,UINT32_C(0xe0000000)},{56,2,0,UINT32_C(0x80000000)},{60,3,0,F2_END_CELL},
    {62,1,0,UINT32_C(0x0d000000)},{70,2,0,F2_LOAD+0x74u},{86,3,0,F2_LOAD+0x78u},{96,2,0,F2_LOAD+0x7cu},
    {102,3,0,F2_LOAD+0x80u},{104,5,0,UINT32_C(0x8c200200)},{106,6,0,UINT32_C(0x8c200300)}
};

static inline void f2_put16(uint8_t *p,size_t at,uint16_t v) {p[at]=(uint8_t)v;p[at+1u]=(uint8_t)(v>>8);}
static inline void f2_put32(uint8_t *p,size_t at,uint32_t v) {f2_put16(p,at,(uint16_t)v);f2_put16(p,at+2u,(uint16_t)(v>>16));}
static inline uint32_t f2_get32(const uint8_t *p,size_t at) {
    return (uint32_t)p[at]|(uint32_t)p[at+1u]<<8|(uint32_t)p[at+2u]<<16|(uint32_t)p[at+3u]<<24;
}
/* Writes a head's words and loads at head; long literals from head+pool,
 * word literals after them. Returns each load's literal offset in
 * slots[i] (4 bytes for MOV.L, 2 for MOV.W). */
static inline void f2_put_head(uint8_t *image,size_t head,size_t pool,const struct f2_word *words,unsigned nwords,
    const struct f2_load *loads,unsigned nloads,size_t *slots) {
    for(unsigned i=0;i<nwords;i++)f2_put16(image,head+words[i].offset,words[i].value);
    size_t longs=head+pool,shorts=head+pool+4u*nloads;
    for(unsigned i=0;i<nloads;i++) {
        const size_t at=head+loads[i].offset;
        if(loads[i].wide) {
            f2_put16(image,shorts,(uint16_t)loads[i].value);
            f2_put16(image,at,(uint16_t)(0x9000u|loads[i].reg<<8|(unsigned)((shorts-at-4u)/2u)));
            if(slots)slots[i]=shorts;
            shorts+=2u;
        } else {
            f2_put32(image,longs,loads[i].value);
            f2_put16(image,at,(uint16_t)(0xd000u|loads[i].reg<<8|(unsigned)((longs-((at+4u)&~(size_t)3u))/4u)));
            if(slots)slots[i]=longs;
            longs+=4u;
        }
    }
}
/* The image: NOPs, the lock cell (holding cell+4, as the SDK's), the end
 * cell's word, and the second form at F2_HEAD. slots as above. */
static inline void f2_image(uint8_t image[F2_BYTES],size_t slots[F2_LOADS]) {
    for(size_t i=0;i<F2_BYTES;i+=2u)f2_put16(image,i,0x0009u);
    f2_put32(image,F2_LOCK-F2_LOAD,F2_LOCK+4u);
    f2_put32(image,F2_END_CELL-F2_LOAD,F2_END_WORD);
    f2_put_head(image,F2_HEAD,0xa0u,f2_words,F2_WORDS,f2_loads,F2_LOADS,slots);
}
/* A head of the first form at F2_FIRST_HEAD (its pool from +0x80). */
static inline void f2_first_form(uint8_t image[F2_BYTES]) {
    f2_put_head(image,F2_FIRST_HEAD,0x80u,f2_first_words,sizeof(f2_first_words)/sizeof(f2_first_words[0]),
        f2_first_loads,sizeof(f2_first_loads)/sizeof(f2_first_loads[0]),NULL);
}
/* The driver the image's start-up belongs to: pd 1.46's, EARLY_P2. */
static inline void f2_driver(struct kui_vmu_native_discovery *d,size_t n) {
    memset(d,0,sizeof(*d));
    d->version=KUI_VMU_NATIVE_DISCOVERY_VERSION;d->bytes=sizeof(*d);d->family=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1;
    d->image_bytes=(uint32_t)n;d->load_address=F2_LOAD;d->lock_cell=F2_LOCK;
}
/* The closed form's pool for an end word: R4+32 and R5. */
static inline uint32_t f2_pool_first(uint32_t w) {return ((w|UINT32_C(0x80000000))&~UINT32_C(31))+32u;}
static inline uint32_t f2_pool_bytes(uint32_t w) {
    const uint32_t r4=(w|UINT32_C(0x80000000))&~UINT32_C(31);
    return ((w&UINT32_C(0xe0000000))|UINT32_C(0x0d000000))-32u-r4+UINT32_C(0xffffc000);
}
#endif
