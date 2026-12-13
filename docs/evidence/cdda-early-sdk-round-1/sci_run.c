/* SPDX-License-Identifier: GPL-3.0-only */
/* Early SDK round 1, check 3 (docs/cdda-early-sdk-spec.md 5): the production
 * early_family() (src/core/native_sdk_sci_family.inc) on one of the owner's
 * programs, read in place, built with KUI_NATIVE_SCI_EARLY_LOOP 0 or 1.
 * usage: sci_run PROGRAM [MUTATION]
 * MUTATION (applied to a private copy, never written back), at the one loop
 * window found:
 *   fixed   one fixed word of the loop window changed (+0x10)
 *   second  the window's 0x32 bytes copied over a free 2-aligned zero run
 * Prints one JSON line: the result and the roles. No program bytes. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/hash.h"
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
/* The base's file has no loop switch; it is then 0 here. */
#ifndef KUI_NATIVE_SCI_EARLY_LOOP
#define KUI_NATIVE_SCI_EARLY_LOOP 0
#endif
#include "native_sdk_sci_family.inc"
static long loop_window(const uint8_t *p,size_t n,unsigned *count) {
    long found=-1;*count=0u;
#if KUI_NATIVE_SCI_EARLY_LOOP
    static const uint16_t holes[]={0x2eu};
    for(size_t at=0u;at<n && n-at>=0x32u;at+=2u) {
        if((u16(p+at)&0xff00u)!=0x9600u || u16(p+at+2u)!=0xe540u ||
           !normalized(p+at,0x32u,holes,1u,family_init_loop))continue;
        found=(long)at;++*count;
    }
#else
    (void)p;(void)n;
#endif
    return found;
}
int main(int argc,char **argv) {
    if(argc<2)return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *p=malloc((size_t)length+16u);if(!p || fread(p,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const size_t n=(size_t)length;const uint32_t load=UINT32_C(0x8c010000);
    const char *mutation=argc>2?argv[2]:"";
    bool applied=false;unsigned windows;long w=loop_window(p,n,&windows);
    if(*mutation) {
        if(windows!=1u) {printf("{\"mutation\":\"%s\",\"applied\":false}\n",mutation);return 0;}
        if(!strcmp(mutation,"fixed")) {p[w+0x10]^=1u;applied=true;}
        else if(!strcmp(mutation,"second")) {
            for(size_t at=0u;at+0x34u<=n;at+=4u) {
                size_t k=0u;while(k<0x34u && !p[at+k])k++;
                if(k==0x34u) {memcpy(p+at,p+w,0x32u);applied=true;break;}
                at+=k&~(size_t)3;
            }
        } else return 2;
    }
    struct early_family e;memset(&e,0,sizeof(e));
    int r=early_family(p,n,load,&e);
    printf("{\"loop\":%d,\"mutation\":\"%s\",\"applied\":%s,\"windows\":%u,\"result\":%d",
           KUI_NATIVE_SCI_EARLY_LOOP,mutation,applied?"true":"false",windows,r);
    if(r==1)
        printf(",\"stub\":\"%08x\",\"common\":\"%08x\",\"selected\":\"%08x\",\"original\":\"%08x\",\"event\":\"%08x\","
               "\"nesting\":\"%08x\"",e.stub,e.common,e.selected,e.original,e.event,e.nesting);
    printf("}\n");
    free(p);return 0;
}
