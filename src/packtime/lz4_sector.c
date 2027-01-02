/* SPDX-License-Identifier: GPL-3.0-only */
/* LZ4 block format, one 2,048-byte sector. Written for the SH-4: aligned
 * loads only, and every length is checked before a copy. */
#include "sector_codecs.h"
#include <stddef.h>
#include <string.h>

enum { HASH_SLOTS=2048, MIN_MATCH=4, LAST_LITERALS=5, LAST_MATCH=12 };

static inline uint32_t word_at(const uint8_t *p) {
    return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static inline uint32_t slot_of(uint32_t word) {return word*2654435761u>>21;}
static uint8_t *put_length(uint8_t *out,uint32_t rest) {
    for(;rest>=255u;rest-=255u) *out++=255u;
    *out++=(uint8_t)rest;
    return out;
}
/* One item: literals, then a match of LENGTH bytes (0 ends the block). */
static uint8_t *put_item(uint8_t *out,const uint8_t *from,uint32_t literals,uint32_t distance,uint32_t length) {
    const uint32_t extra=length?length-MIN_MATCH:0;
    *out++=(uint8_t)((literals<15u?literals:15u)<<4|(extra<15u?extra:15u));
    if(literals>=15u) out=put_length(out,literals-15u);
    memcpy(out,from,literals);
    out+=literals;
    if(length) {
        *out++=(uint8_t)distance;
        *out++=(uint8_t)(distance>>8);
        if(extra>=15u) out=put_length(out,extra-15u);
    }
    return out;
}
int kui_lz4_pack(const uint8_t *in,uint8_t *out) {
    static uint16_t seen[HASH_SLOTS];          /* position + 1, 0 is empty */
    uint8_t *const begin=out;
    uint32_t at=0,from=0;
    memset(seen,0,sizeof(seen));
    while(at+LAST_MATCH<KUI_SECTOR_BYTES) {
        const uint32_t word=word_at(in+at),slot=slot_of(word);
        uint32_t old=seen[slot];
        seen[slot]=(uint16_t)(at+1u);
        if(!old-- || word_at(in+old)!=word) {++at;continue;}
        uint32_t length=MIN_MATCH;
        while(at>from && old && in[at-1u]==in[old-1u]) {--at;--old;++length;}
        while(at+length<KUI_SECTOR_BYTES-LAST_LITERALS && in[at+length]==in[old+length]) ++length;
        if((uint32_t)(out-begin)+(at-from)+32u>=KUI_SECTOR_BYTES) return 0;
        out=put_item(out,in+from,at-from,at-old,length);
        at+=length;
        from=at;
        if(at+LAST_MATCH<KUI_SECTOR_BYTES) seen[slot_of(word_at(in+at-2u))]=(uint16_t)(at-1u);
    }
    if((uint32_t)(out-begin)+(KUI_SECTOR_BYTES-from)+16u>=KUI_SECTOR_BYTES) return 0;
    return (int)(put_item(out,in+from,KUI_SECTOR_BYTES-from,0,0)-begin);
}

/* Widest copy that both addresses allow. The regions may overlap when the
 * distance is at least the width of one round: 8, 4 and 4 bytes. */
static inline uint8_t *copy(uint8_t *to,const uint8_t *from,uint32_t count) {
    if(count>=12u) {
        const uintptr_t skew=(uintptr_t)to^(uintptr_t)from;
        if(!(skew&3u)) {
            while((uintptr_t)to&3u) {*to++=*from++;--count;}
            uint32_t *w=__builtin_assume_aligned(to,4);
            const uint32_t *r=__builtin_assume_aligned(from,4);
            for(uint32_t rounds=count>>3;rounds;--rounds) {
                const uint32_t a=r[0],b=r[1];
                w[0]=a;w[1]=b;w+=2;r+=2;
            }
            count&=7u;
            to=(uint8_t *)w;from=(const uint8_t *)r;
        } else if(!(skew&1u)) {
            if((uintptr_t)to&1u) {*to++=*from++;--count;}
            uint16_t *w=__builtin_assume_aligned(to,2);
            const uint16_t *r=__builtin_assume_aligned(from,2);
            for(uint32_t rounds=count>>2;rounds;--rounds) {
                const uint16_t a=r[0],b=r[1];
                w[0]=a;w[1]=b;w+=2;r+=2;
            }
            count&=3u;
            to=(uint8_t *)w;from=(const uint8_t *)r;
        } else {
            for(uint32_t rounds=count>>2;rounds;--rounds) {
                uint8_t a=from[0],b=from[1];
                to[0]=a;to[1]=b;a=from[2];b=from[3];to[2]=a;to[3]=b;
                from+=4;to+=4;
            }
            count&=3u;
        }
    }
    while(count) {*to++=*from++;--count;}
    return to;
}
int kui_lz4_unpack(const uint8_t *in,uint32_t bytes,uint8_t *out,uint32_t room) {
    const uint8_t *const end=in+bytes;
    uint8_t *at=out,*const limit=out+room;
    for(;;) {
        if(in>=end) return -1;
        const uint32_t token=*in++;
        uint32_t count=token>>4;
        if(count==15u) {
            uint32_t more;
            do {if(in>=end) return -1;more=*in++;count+=more;} while(more==255u);
        }
        if(count) {
            if(count>(uint32_t)(end-in) || count>(uint32_t)(limit-at)) return -2;
            at=copy(at,in,count);
            in+=count;
        }
        if(in>=end) break;
        if(end-in<2) return -3;
        const uint32_t distance=in[0]|(uint32_t)in[1]<<8;
        in+=2;
        count=token&15u;
        if(count==15u) {
            uint32_t more;
            do {if(in>=end) return -1;more=*in++;count+=more;} while(more==255u);
        }
        count+=MIN_MATCH;
        if(!distance || distance>(uint32_t)(at-out) || count>(uint32_t)(limit-at)) return -4;
        const uint8_t *from=at-distance;
        if(distance>=8u || count<12u) at=copy(at,from,count);
        else while(count) {*at++=*from++;--count;}
    }
    return (int)(at-out);
}
