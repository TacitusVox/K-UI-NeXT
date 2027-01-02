/* SPDX-License-Identifier: GPL-3.0-only */
/* Packer for a block in the manner of ZX0, one 2,048-byte sector: hash
 * chains, one step of lazy choice, gains counted in bits.
 *
 * The block: LITERALS n, then items until the output is full.
 *   after literals: 0 = match at the last distance, 1 = match at a new one
 *   after a match:  0 = literals,                   1 = match at a new one
 * Counts are Elias gamma numbers, highest bit first, each following bit led
 * by a 0 and the end marked by a 1. A new distance d is the number
 * (d-1)/128+1, then one byte: (d-1)%128 above the first bit of length-1.
 * Control bits share bytes that lie where the unpacker needs the next one. */
#include "sector_codecs.h"
#include "kui/target.h"
#include <string.h>

enum { HEADS=1024, CHAIN=16, NONE=0xffff };

static uint16_t head[HEADS],older[KUI_SECTOR_BYTES];
static uint8_t gamma_bits[KUI_SECTOR_BYTES+2u];

struct writer {uint8_t *at,*control;uint32_t mask;};
static inline void put_bit(struct writer *w,uint32_t bit) {
    if(!w->mask) {w->control=w->at++;*w->control=0;w->mask=128u;}
    if(bit) *w->control|=(uint8_t)w->mask;
    w->mask>>=1;
}
static inline uint32_t top_bit(uint32_t value) {
    uint32_t top=1;
    while(top<=value) top<<=1;
    return top>>1;
}
static void put_gamma(struct writer *w,uint32_t value) {
    for(uint32_t bit=top_bit(value)>>1;bit;bit>>=1) {put_bit(w,0);put_bit(w,value&bit);}
    put_bit(w,1);
}

struct match {int gain;uint32_t length,distance;};      /* distance 0: the last one again */
static inline uint32_t slot_of(const uint8_t *p) {return ((uint32_t)p[0]<<2^(uint32_t)p[1]*0x9fu)&(HEADS-1u);}
static inline uint32_t same(const uint8_t *a,const uint8_t *b,const uint8_t *end) {
    const uint8_t *const from=b;
    while(b<end && *a==*b) {++a;++b;}
    return (uint32_t)(b-from);
}
static inline void insert(const uint8_t *in,uint32_t at) {
    if(at+1u>=KUI_SECTOR_BYTES) return;
    const uint32_t slot=slot_of(in+at);
    older[at]=head[slot];
    head[slot]=(uint16_t)at;
}
static struct match find(const uint8_t *in,uint32_t at,uint32_t last,bool repeat) {
    struct match best={0,0,0};
    const uint8_t *const end=in+KUI_SECTOR_BYTES;
    if(repeat && last<=at) {
        const uint32_t length=same(in+at-last,in+at,end);
        if(length) best=(struct match){(int)(8u*length)-1-gamma_bits[length],length,0};
    }
    if(at+1u>=KUI_SECTOR_BYTES) return best;
    uint32_t longest=1;
    int tries=CHAIN;
    for(uint32_t old=head[slot_of(in+at)];old!=NONE && tries--;old=older[old]) {
        if(at+longest>=KUI_SECTOR_BYTES || in[old+longest]!=in[at+longest]) continue;
        const uint32_t length=same(in+old,in+at,end);
        if(length<=longest) continue;
        const uint32_t distance=at-old;
        const int gain=(int)(8u*length)-8-gamma_bits[((distance-1u)>>7)+1u]-gamma_bits[length-1u];
        if(gain>best.gain) best=(struct match){gain,length,distance};
        longest=length;
        if(length>=64u) break;
    }
    return best;
}
static void put_literals(struct writer *w,const uint8_t *from,uint32_t count,bool first) {
    if(!first) put_bit(w,0);
    put_gamma(w,count);
    while(count--) *w->at++=*from++;
}
static void put_new(struct writer *w,uint32_t distance,uint32_t length) {
    const uint32_t back=distance-1u,value=length-1u;
    put_bit(w,1);
    put_gamma(w,(back>>7)+1u);
    *w->at++=(uint8_t)((back&127u)<<1|(value==1u));
    if(value==1u) return;
    bool lead=false;
    for(uint32_t bit=top_bit(value)>>1;bit;bit>>=1) {
        if(lead) put_bit(w,0);
        put_bit(w,value&bit);
        lead=true;
    }
    put_bit(w,1);
}
int kui_zx_pack(const uint8_t *in,uint8_t *out) {
    if(!gamma_bits[1]) for(uint32_t v=1;v<=KUI_SECTOR_BYTES;v++) {
        uint8_t bits=1;
        for(uint32_t x=v;x>1u;x>>=1) bits=(uint8_t)(bits+2u);
        gamma_bits[v]=bits;
    }
    memset(head,0xff,sizeof(head));
    struct writer w={out,NULL,0};
    uint32_t at=1,from=0,last=1;
    bool first=true;
    insert(in,0);                              /* the first byte is a literal */
    struct match now=find(in,1,last,true);
    while(at<KUI_SECTOR_BYTES) {
        /* Every item still to come costs at least its literals. */
        if((uint32_t)(w.at-out)+(at-from)+8u>=KUI_SECTOR_BYTES) return 0;
        insert(in,at);
        if(now.gain<=0) {
            if(++at<KUI_SECTOR_BYTES) now=find(in,at,last,true);
            continue;
        }
        if(at+1u<KUI_SECTOR_BYTES && now.length<32u) {
            const struct match next=find(in,at+1u,last,true);
            if(next.gain>now.gain+(at==from?3:0)) {++at;now=next;continue;}
        }
        const uint32_t literals=at-from;
        if(literals) {put_literals(&w,in+from,literals,first);first=false;}
        if(!now.distance && literals) {put_bit(&w,0);put_gamma(&w,now.length);}
        else {
            if(now.distance) last=now.distance;
            put_new(&w,last,now.length);
        }
        const uint32_t end=at+now.length;
        while(++at<end) insert(in,at);
        from=at;
        if(at<KUI_SECTOR_BYTES) {
            now=find(in,at,last,false);
            if(now.length==1u) now.gain=0;
        }
    }
    if(at>from) put_literals(&w,in+from,at-from,first);
    return w.at-out<(int)KUI_SECTOR_BYTES?(int)(w.at-out):0;
}

#ifndef KUI_SH_COMPILER
/* The same unpacker in C, for tests on the PC. The console uses
 * zx_sector_sh4.S. */
struct reader {const uint8_t *at,*end;uint32_t byte,left;bool bad;};
static uint32_t get_bit(struct reader *r) {
    if(!r->left) {
        if(r->at>=r->end) {r->bad=true;return 1;}
        r->byte=*r->at++;r->left=8;
    }
    return r->byte>>--r->left&1u;
}
static uint32_t get_gamma(struct reader *r,uint32_t value) {
    while(!get_bit(r)) value=value<<1|get_bit(r);
    return value;
}
int kui_zx_unpack(const uint8_t *in,uint32_t bytes,uint8_t *out,uint32_t room) {
    struct reader r={in,in+bytes,0,0,false};
    uint32_t at=0,distance=1;
    bool literals=true;
    while(at<room) {
        uint32_t count;
        if(literals) {
            count=get_gamma(&r,1);
            if(r.bad || !count || count>room-at || count>(uint32_t)(r.end-r.at)) return -1;
            memcpy(out+at,r.at,count);
            at+=count;r.at+=count;
            if(at==room) break;
            literals=false;
            if(!get_bit(&r)) {count=get_gamma(&r,1);goto match;}
        } else if(!get_bit(&r)) {literals=true;continue;}
        distance=((get_gamma(&r,1)-1u)&0xffffffu)<<7;
        if(r.bad || r.at>=r.end) return -1;
        const uint32_t low=*r.at++;
        distance+=(low>>1)+1u;
        count=1;
        if(!(low&1u)) do count=count<<1|get_bit(&r); while(!get_bit(&r));
        ++count;
match:
        if(r.bad || !count || distance>at || count>room-at) return -1;
        for(;count;--count,++at) out[at]=out[at-distance];
    }
    return (int)at;
}
#endif
