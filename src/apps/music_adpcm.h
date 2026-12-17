/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_MUSIC_ADPCM_H
#define KUI_MUSIC_ADPCM_H
#include "kui/music_ogg.h"
#include <string.h>

/* Yamaha 4-bit AICA stream. Each byte carries the earlier sample low.
 * Quantize against reconstructed history, never against the last input. */
static unsigned aica_code(int sample,int *history,int *step) {
    static const unsigned scale[]={230,230,230,230,307,409,512,614};
    int diff=sample-*history;
    int level=(diff<0?-diff:diff)*4/ *step;
    if(level>7) level=7;
    int change=((2*level+1)* *step)>>3;
    /* AICA implementations differ on clipping large deltas. Select
     * an unambiguous nibble so the encoder and chip always agree. */
    while(change>32767) {
        --level;
        change=((2*level+1)* *step)>>3;
    }
    int next=*history+(diff<0?-change:change);
    *history=next<-32768?-32768:next>32767?32767:next;
    int size=(int)(scale[level]*(unsigned)*step>>8);
    *step=size<127?127:size>24576?24576:size;
    return (unsigned)level|(diff<0?8u:0u);
}

/* A long stream carries prediction state across the loop point. Fade the
 * edges over 128 frames, use 64 quiet frames for settling, then close the
 * predictor exactly at the cold-start state. Dropping one trailing frame
 * on odd songs keeps byte boundaries without accumulating half-samples. */
static bool encode_aica_loop(struct kui_ogg *ogg,uint8_t *dst,size_t bytes,bool (*cancel)(void)) {
    if(!ogg || !dst || ogg->channels!=1 || bytes<512 || bytes!=ogg->frames/2u) return false;
    const size_t frames=bytes*2u;
    int step=127,history=0;
    for(size_t at=0;at<frames-64u;) {
        int16_t pcm[512];
        size_t n=frames-64u-at;
        if(n>512) n=512;
        if((cancel && cancel()) || kui_ogg_fill(ogg,pcm,n*2u)!=n*2u) return false;
        for(size_t i=0;i<n;i++,at++) {
            int gain=at<128?(int)at:at<frames-256?128:at<frames-128?(int)(frames-128-at):0;
            unsigned code=aica_code(pcm[i]*gain/128,&history,&step);
            if(at&1u) dst[at/2]|=(uint8_t)(code<<4);
            else dst[at/2]=(uint8_t)code;
        }
    }
    if(step!=127 || history < -16 || history > 16) return false;
    /* At step 127, codes A,4,1,B add -79,+142,+57,-119 and restore
     * step 127. Invert the signs for -1. The remaining pairs add zero. */
    size_t pos=bytes-32;
    unsigned flip=history>0?0x88u:0;
    for(int n=history>0?history:-history;n;n--) {
        dst[pos++]=(uint8_t)(0x4a^flip);
        dst[pos++]=(uint8_t)(0xb1^flip);
    }
    memset(dst+pos,0x80,bytes-pos);
    return true;
}
#endif
