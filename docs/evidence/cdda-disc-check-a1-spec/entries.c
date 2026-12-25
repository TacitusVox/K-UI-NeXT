/* SPDX-License-Identifier: GPL-3.0-only */
/* A1 spec (docs/cdda-disc-check-a1-spec.md, 3): the production exit
 * discovery (src/core/vmu_native_exit.c, K-UI's "late" build state of
 * tests/run_native_exit_rules.sh) on one program, in K-UI's pass order:
 * the first pass, the rules pass, then the data-word proof pass without and
 * with the rule bits. Prints the record's family, count and entries, each
 * entry's window, and the BIOS system-vector function each entry's own code
 * loads into R4 before its vector jump (scanned in the entry's first 0x30
 * bytes, or up to the next recorded entry: "mov #n,r4" after a load of
 * the vector literal). Addresses only.
 * usage: entries FILE [BYTES]  (BYTES: the reviewed zero-tail prefix) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_exit.h"
#define LOAD UINT32_C(0x8c010000)
static uint16_t u16(const uint8_t *p,size_t n,uint32_t a) {
    size_t o=a-LOAD;return o+2u<=n?(uint16_t)(p[o]|p[o+1]<<8):0xffffu;
}
static uint32_t u32(const uint8_t *p,size_t n,uint32_t a) {
    size_t o=a-LOAD;return o+4u<=n?(uint32_t)p[o]|(uint32_t)p[o+1]<<8|(uint32_t)p[o+2]<<16|(uint32_t)p[o+3]<<24:0u;
}
/* The R4 values an entry's code sets in delay slots or just before a jump
 * through the vector cell: a bitmask of 1<<n for each "mov #n,r4" (E4nn)
 * found within 12 bytes after a mov.l of 8C0000E0 or AC0000E0. */
static unsigned functions(const uint8_t *p,size_t n,const struct kui_vmu_native_exit *e,unsigned i) {
    unsigned mask=0u;uint32_t entry=e->entries[i],end=entry+0x30u;
    /* Stop at the next recorded entry: the pairs' routines are adjacent. */
    for(unsigned j=0;j<e->count;j++) if(e->entries[j]>entry && e->entries[j]<end) end=e->entries[j];
    for(uint32_t a=entry;a<end;a+=2u) {
        uint16_t op=u16(p,n,a);
        if((op&0xf000u)!=0xd000u) continue;
        uint32_t v=u32(p,n,((a+4u)&~3u)+4u*(op&255u));
        if(v!=UINT32_C(0x8c0000e0) && v!=UINT32_C(0xac0000e0)) continue;
        for(uint32_t b=a+2u;b<a+14u;b+=2u) {
            uint16_t q=u16(p,n,b);
            if((q&0xff00u)==0xe400u) {mask|=1u<<(q&15u);break;}
        }
    }
    return mask;
}
int main(int argc,char **argv) {
    if(argc<2) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    static uint8_t image[0xc00000];
    size_t n=fread(image,1,sizeof(image),f);fclose(f);
    if(argc>2) {size_t want=strtoul(argv[2],NULL,0);if(want<n)n=want;}
    struct kui_vmu_native_exit e;const char *pass="first";
    const uint32_t all=UINT32_C(0x3fffffff);
    bool ok=kui_vmu_native_exit_discover_guarded(image,n,LOAD,NULL,0u,&e);
    if(!ok) {pass="rules";ok=kui_vmu_native_exit_discover_rules(image,n,LOAD,NULL,0u,all,&e);}
    if(!ok) {pass="proof";ok=kui_vmu_native_exit_discover_proof(image,n,LOAD,NULL,0u,0u,&e);}
    if(!ok) {pass="proof-rules";ok=kui_vmu_native_exit_discover_proof(image,n,LOAD,NULL,0u,all,&e);}
    if(!ok) {printf("{\"found\":false}\n");return 0;}
    printf("{\"found\":true,\"pass\":\"%s\",\"family\":%u,\"count\":%u,\"entries\":[",pass,(unsigned)e.family,(unsigned)e.count);
    for(unsigned i=0;i<e.count;i++)
        printf("%s{\"at\":\"%08X\",\"window\":%u,\"r4\":%u}",i?",":"",(unsigned)e.entries[i],
            (unsigned)kui_vmu_native_exit_window(&e,i),functions(image,n,&e,i));
    printf("]}\n");return 0;
}
