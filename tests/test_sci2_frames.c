/* SPDX-License-Identifier: GPL-3.0-only */
/* Compare both encoders against independent bitwise CRC and bit reversal. */
#include "card.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static bool no_tx(void *x,const uint8_t *p) { (void)x;(void)p;assert(0); }
static uint8_t flip(uint8_t b) {
    uint8_t r=0;
    for(unsigned i=0;i<8;++i)r=(uint8_t)((r<<1)|((b>>i)&1));
    return r;
}
static uint16_t serial(uint16_t c,uint8_t data) {
    c=(uint16_t)(c^((uint16_t)data<<8));
    for(unsigned i=0;i<8;++i)c=(uint16_t)((c<<1) ^ (c&0x8000u?0x1021u:0));
    return c;
}
static unsigned s=17;
static uint8_t stream(void){s=s*1664525u+1013904223u;return s>>24;}
int main(void) {
    static struct sci2_reader r;
    static _Alignas(32) uint8_t slots[SCI2_SLOT_BYTES(15)];
    assert(sci2_prepare(&r,slots,sizeof(slots),15));
    for(unsigned c=0;c<65536;++c)
        for(unsigned b=0;b<256;++b) {
            uint16_t gold=serial((uint16_t)c,(uint8_t)b);
            assert(gold==(uint16_t)((c<<8)^r.crc[(c>>8)^b]));
            assert(gold==fold((uint16_t)c,(uint8_t)b));
            assert(reverse_byte(b)==r.reverse[b] && flip((uint8_t)b)==r.reverse[b]);
        }
    static _Alignas(32) uint8_t src[544];
    struct sci2_writer w[2]={{0}};
    w[1].tables=&r;
    for(unsigned i=0;i<16384;++i) {
        const unsigned shift=i&31u,slot=(i>>5)&1u,framed=(i>>6)&1u;
        const uint8_t token=i&128u?0xfc:0xfe;
        for(unsigned n=0;n<sizeof(src);++n)src[n]=i<256?(uint8_t)n:stream();
        uint16_t crc=0;
        for(unsigned n=0;n<512;++n)crc=serial(crc,src[shift+n]);
        for(unsigned trial=0;trial<2;++trial) {
            memset(w[trial].wire,0x99,sizeof(w[trial].wire));
            w[trial].frame=framed?no_tx:NULL;
            assert(prepare_tx(w+trial,slot,src+shift,token)==crc);
            const uint8_t *p=w[trial].wire[slot];
            if(framed)assert(*p++==flip(token));
            for(unsigned n=0;n<512;++n)assert(p[n]==flip(src[n+shift]));
            if(framed)assert(p[512]==flip(crc>>8)&&p[513]==flip(crc));
        }
        assert(!memcmp(w[0].wire,w[1].wire,sizeof(w[0].wire)));
    }
    puts("PASS 16,777,216 states vs serial CRC16, 16,384 independent SH4 frame-prep payloads with scalar and table backends, both tokens, slots and transfer formats, 32 alignments");
}
