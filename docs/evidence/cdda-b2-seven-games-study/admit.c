/* SPDX-License-Identifier: GPL-3.0-only */
/* CD music B2 study: K-UI's own launch proof on each program, step by step and whole. Compiled around the production
 * vmu_native_resolution_cache.c, linked with either the current layout proof or the study's copy (layout_rules.py).
 * Prints addresses, families and answers only, never program bytes.
 * usage: admit RULE_BITS(hex) [brief] < "ID<TAB>PATH" lines */
#include "vmu_native_resolution_cache.c"
#include "kui/vmu_native_program.h"
#include <stdio.h>
#include <stdlib.h>
static const char *yes(bool b) {return b?"yes":"no";}
int main(int argc,char **argv) {
    if(argc<2) return 2;
    const uint32_t bits=(uint32_t)strtoul(argv[1],NULL,16),load=UINT32_C(0x8c010000);const bool brief=argc>2;
    const uint32_t all=bits|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|
        KUI_VMU_NATIVE_RESOLUTION_START_ROWS|KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107;
    static uint8_t image[16u<<20];char line[4096];
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;
        char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) return 3;
        size_t length=fread(image,1,sizeof(image),f);fclose(f);size_t n=0u;
        if(!kui_vmu_native_program_extent(image,length,load,&n)) n=length;
        struct kui_vmu_native_resolution r;memset(&r,0,sizeof(r));uint32_t rule=0u;
        bool layout=kui_vmu_native_discover_layout_rules(image,n,load,&r.driver,&r.layout,NULL,
            KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED,&rule);
        printf("%s\tlayout=%s rule=%u",line,yes(layout),(unsigned)rule);
        if(layout) printf(" version=%u form=%u root=%08X rx=%08X tx=%08X",(unsigned)r.layout.version,(unsigned)r.layout.rx_layout,
            (unsigned)r.layout.initializer_call,(unsigned)r.layout.rx_base,(unsigned)r.layout.tx_base);
        if(brief) {printf("\n");continue;}
        struct kui_vmu_native_heap h;struct kui_vmu_native_heap_call c;memset(&h,0,sizeof h);memset(&c,0,sizeof c);
        int heap=(int)kui_vmu_native_heap_discover(image,n,load,&h);
        printf("\n  SDK heap answer %d (1 found, 0 none, -2 more than one)",heap);
        if(heap==1) {
            bool call=h.initializer_slot && kui_vmu_native_heap_call_discover(image,n,&h,&c);
            printf(": family %u initializer %08X slot %08X allocate %08X release %08X | start-up call proved %s",
                (unsigned)h.family,(unsigned)h.initializer,(unsigned)h.initializer_slot,(unsigned)h.allocate,(unsigned)h.release,yes(call));
            if(call) printf(" at %08X (load %08X)",(unsigned)c.call,(unsigned)c.load);
        }
        printf("\n");
        struct kui_vmu_native_discovery d;
        if(layout || kui_vmu_native_discover(image,n,load,&d)==1) {
            if(layout) d=r.driver;
            struct kui_vmu_native_patch_window w[3]={{d.submit,12u},{h.initializer,12u},{h.release,20u}};
            for(unsigned k=1u;k<=3u;k+=2u) {
                if(k==3u && heap!=1) break;
                struct kui_vmu_native_exit e;bool ok;
                printf("  exits, %s guarded:",k==1u?"submit alone":"submit, heap init and heap release");
                ok=kui_vmu_native_exit_discover_guarded(image,n,load,w,k,&e);printf(" today's pass %s",yes(ok));
                if(ok) printf(" (family %u, count %u)",(unsigned)e.family,(unsigned)e.count);
                ok=kui_vmu_native_exit_discover_rules(image,n,load,w,k,bits,&e);printf(", rule pass %s",yes(ok));
                if(ok) printf(" (family %u, count %u)",(unsigned)e.family,(unsigned)e.count);
                ok=kui_vmu_native_exit_discover_proof(image,n,load,w,k,0u,&e);printf(", data-word pass %s",yes(ok));
                ok=kui_vmu_native_exit_discover_proof(image,n,load,w,k,bits,&e);printf(", data-word with rules %s\n",yes(ok));
            }
        }
        struct kui_vmu_native_resolution whole;bool proof=false;uint32_t applied=0u;
        bool ok=discover(image,n,load,&whole,NULL,all,&proof,&applied,true);
        printf("  the whole launch proof: %s",ok?"A RECORD":"no record");
        if(ok) {
            uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
            printf(", layout rule %u, exits family %u count %u, through the proof pass %s, encoded %s",(unsigned)applied,
                (unsigned)whole.exits.family,(unsigned)whole.exits.count,yes(proof),
                yes(kui_vmu_native_resolution_cache_encode(&whole,wire,sizeof(wire))));
        }
        printf("\n");
    }
    return 0;
}
