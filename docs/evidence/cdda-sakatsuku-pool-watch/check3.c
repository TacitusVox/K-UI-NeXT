/* Check 3 of docs/cdda-sakatsuku-pool-watch.md: the patch site.
 * usage: check3 GATEWAY_LINK_ADDRESS WORKER_LINK_BASE PAYLOAD 1ST_READ.BIN... */
#include "vmu_native_heap.c"
#include "kui/vmu_native_patch.h"
#include <stdio.h>
#include <stdlib.h>
static const uint16_t stage_tail[6]={0x0302u,0x6073u,0x9270u,0xc90fu,0x4008u,0x2329u};
static int branch_target(unsigned at,uint16_t op,unsigned *target) {
    unsigned hi=op>>8;
    if(hi==0x89u||hi==0x8bu||hi==0x8du||hi==0x8fu) {*target=at+4u+2u*(unsigned)(int)(int8_t)(op&255u);return 1;}
    if((op>>12)==0xau||(op>>12)==0xbu) {int d=op&0xfffu;if(d&0x800)d-=0x1000;*target=at+4u+2u*(unsigned)d;return 1;}
    return 0;
}
int main(int argc,char **argv) {
    if(argc<5) return 2;
    uint32_t gateway=strtoul(argv[1],0,16),base=strtoul(argv[2],0,16),payload=strtoul(argv[3],0,16);
    int bad=0;
    /* The reviewed body: no branch lands in +0x96..+0xAD; words 74-79 are the stage's. */
    unsigned landing=0,branches=0;
    for(unsigned i=0;i<103u;i++) {
        unsigned t;
        if(branch_target(2u*i,heap_bottom_allocate_words[i],&t)) {++branches;
            if(t>=0x96u && t<=0xadu) {printf("branch at +%02X lands at +%02X\n",2u*i,t);++landing;}}
    }
    printf("reviewed body: %u branches, %u land in +96..+AD\n",branches,landing);bad|=landing!=0;
    int same=!memcmp(heap_bottom_allocate_words+74,stage_tail,sizeof(stage_tail));
    printf("reviewed words 74-79 equal the stage's compared bytes: %s\n",same?"yes":"NO");bad|=!same;
    /* Each disc's program. */
    for(int a=4;a<argc;a++) {
        FILE *f=fopen(argv[a],"rb");if(!f) return 2;
        static uint8_t image[0x400000];size_t n=fread(image,1,sizeof(image),f);fclose(f);
        struct kui_vmu_native_heap h;
        enum kui_vmu_native_heap_result r=kui_vmu_native_heap_discover(image,n,0x8c010000u,&h);
        printf("program %d: %zu bytes, discover %d family %lu allocate %08lX release %08lX sentinel %08lX\n",
            a-3,n,(int)r,(unsigned long)h.family,(unsigned long)h.allocate,(unsigned long)h.release,(unsigned long)h.sentinel);
        if(r!=KUI_VMU_NATIVE_HEAP_FOUND || h.family!=KUI_VMU_NATIVE_HEAP_TAIL32) {bad=1;continue;}
        uint32_t at=h.allocate+0x94u,o=at-0x8c010000u,ro=h.release+0xaeu-0x8c010000u;
        int words=1;
        for(unsigned i=0;i<103u;i++) if(memcmp(image+(h.allocate-0x8c010000u)+2u*i,&heap_bottom_allocate_words[i],2)) {
            if(2u*i==0x44u || (2u*i>=0x46u && 2u*i<0x62u)) continue; words=0;}
        uint16_t mask;memcpy(&mask,image+ro,2);
        int tail=!memcmp(image+o,stage_tail,12);
        int interior=kui_vmu_native_patch_no_interior(image,n,0x8c010000u,at,12u);
        printf("  site %08lX (address&2=%lu): body words match %s, 12 bytes match %s, release+AE %04X, no branch or pool into the window in the whole program: %s\n",
            (unsigned long)at,(unsigned long)(at&2u),words?"yes":"NO",tail?"yes":"NO",mask,interior?"yes":"NO");
        bad|=!words||!tail||mask!=0xff0fu||!interior;
        /* The veneer to the relocated gateway, P1 and P2. */
        for(unsigned p2=0;p2<2;p2++) {
            uint32_t target=(gateway-base+payload)|(p2?0xa0000000u:0u);
            if(!p2) target=(target&0x1fffffffu)|0x80000000u;
            uint16_t v[6];
            if(!kui_vmu_native_patch_encode(at,target,v)) {printf("  encode refused\n");bad=1;continue;}
            uint32_t lit_at=((at&~3u)+4u)+4u*(v[0]&255u);
            unsigned li=(lit_at-at)/2u;
            uint32_t lit=v[li]|((uint32_t)v[li+1]<<16);
            int ok=(v[0]&0xff00u)==0xd000u && v[1]==0x402bu && v[2]==9u && li+1u<6u && lit==target;
            printf("  veneer %04X %04X %04X %04X %04X %04X: mov.l @(%u,pc),r0 reads +%u = %08lX; jmp @r0; nop. Gateway %08lX: %s\n",
                v[0],v[1],v[2],v[3],v[4],v[5],(v[0]&255u)*4u,(unsigned)(lit_at-at),(unsigned long)lit,(unsigned long)target,ok?"yes":"NO");
            bad|=!ok;
        }
    }
    printf("result: %s\n",bad?"FAIL":"PASS");
    return bad;
}
