/* SPDX-License-Identifier: GPL-3.0-only */
#include "proto.h"
#include <string.h>
int cleo_on;const uint8_t *cleo_ref;size_t cleo_ref_bytes;
static uint16_t h(const uint8_t *p) {return (uint16_t)(p[0]|p[1]<<8);}
static uint32_t w(const uint8_t *p) {return h(p)|(uint32_t)h(p+2)<<16;}
static bool hole(size_t offset) {   /* a word of 156 that a PC-relative long load within reach names */
    static uint8_t map[1u<<20];static bool made;
    if(!made) {
        for(size_t a=0;a+4u<=cleo_ref_bytes;a+=2u) if((h(cleo_ref+a)>>12)==13u) {
            size_t word=((a+4u)&~(size_t)3u)+4u*(h(cleo_ref+a)&255u);
            if(word<sizeof(map)*4u) map[word/4u]=1u;
        }
        made=true;
    }
    return map[offset/4u]!=0u;
}
bool cleo_same(const uint8_t *p,size_t n,size_t at,uint32_t first,uint32_t end) {
    size_t from=first-CLEO_BASE,bytes=end-first;
    if(at>n || n-at<bytes || ((at^from)&3u)) return false;
    for(size_t i=0;i<bytes;i+=2u) if(h(p+at+i)!=h(cleo_ref+from+i) && !hole(from+i)) return false;
    return true;
}
uint32_t cleo_lit(const uint8_t *p,size_t at,uint32_t first,uint32_t load) {
    size_t a=load-CLEO_BASE,word=((a+4u)&~(size_t)3u)+4u*(h(cleo_ref+a)&255u);
    return w(p+at+(word-(first-CLEO_BASE)));
}
size_t cleo_only(const uint8_t *p,size_t n,uint32_t first,uint32_t end) {
    size_t found=SIZE_MAX,from=first-CLEO_BASE;
    for(size_t at=from&3u;at+(end-first)<=n;at+=4u) {
        if(h(p+at)!=h(cleo_ref+from) && !hole(from)) continue;
        if(!cleo_same(p,n,at,first,end)) continue;
        if(found!=SIZE_MAX) return SIZE_MAX;
        found=at;
    }
    return found;
}
/* Every literal of the pair but two is a fixed system address and must be 156's own; the global-pointer cell is the
 * same word for both routines and lies in main RAM; the clean-up is an even address in the image. */
bool cleo_exit_pair(const uint8_t *p,size_t n,size_t at,uint32_t *cleanup) {
    const uint32_t first=UINT32_C(0x8c0137bc),end=UINT32_C(0x8c013830);
    if(!cleo_same(p,n,at,first,end)) return false;
    uint32_t cell=w(p+at+0x50u);*cleanup=w(p+at+0x70u);
    for(size_t i=0x54u;i<0x70u;i+=4u) if(w(p+at+i)!=w(cleo_ref+(first-CLEO_BASE)+i)) return false;
    return !(cell&3u) && cell>=UINT32_C(0x8c010000) && cell<UINT32_C(0x8d000000) &&
        !(*cleanup&1u) && *cleanup>=CLEO_BASE && *cleanup-CLEO_BASE<n;
}
