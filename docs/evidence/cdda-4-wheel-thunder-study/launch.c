/* SPDX-License-Identifier: GPL-3.0-only */
/* CD music study of cause 2 (4 Wheel Thunder): K-UI's whole launch proof on each program's short start, and what the reader
 * does with the record. Compiled three times: with the study's rows (trial_rows.py) and K-UI's switches (make), with K-UI's own
 * code and switches, and with the same code and the everyday CD music reader's switches (check).
 * Prints addresses, families and answers only, never program bytes.
 * usage: launch make DIR RULE_BITS(hex) < "ID<TAB>PATH" lines     launch check DIR STAGE_END(hex) SP(hex) < the same lines */
#include "vmu_native_resolution_cache.c"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/vmu_native_heap_budget.h"
#include "kui/native_sdk_sci_family.h"
#include "kui/native_top_stack.h"
#include <stdio.h>
#include <stdlib.h>
static const char *yes(bool b) {return b?"yes":"no";}
static uint8_t image[16u<<20];static size_t held;
static bool look(void *context,uint32_t address,uint32_t *value) {  /* the image alone, as before any start-up code ran */
    (void)context;const uint32_t at=(address&0x1fffffffu)-0x0c010000u;
    if((address&3u) || at>held || held-at<4u) return false;
    *value=get32(image+at);return true;
}
int main(int argc,char **argv) {
    const uint32_t load=UINT32_C(0x8c010000),lease=UINT32_C(0x47000);char line[4096],at[1024];int bad=0;
    if(argc<4) return 2;
    const bool make=!strcmp(argv[1],"make");
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;
        char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) return 3;
        size_t length=fread(image,1,sizeof(image),f);fclose(f);size_t n=0u;
        const bool extent=kui_vmu_native_program_extent(image,length,load,&n);held=n;
        printf("%s: %zu bytes, program end %s\n",line,length,extent?(n==length?"proved, the whole file":"proved, shorter"):"NOT PROVED");
        if(!extent) {bad=1;continue;}
        struct kui_vmu_native_resolution r;uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],pin[32];
        snprintf(at,sizeof(at),"%s/%s.wire",argv[2],line);
#if defined(STUDY_MAKE)
        if(make) {
            const uint32_t all=(uint32_t)strtoul(argv[3],NULL,16)|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|
                KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|KUI_VMU_NATIVE_RESOLUTION_START_ROWS|
                KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107;
            bool proof=false;uint32_t applied=0u;
            if(!discover(image,n,load,&r,NULL,all,&proof,&applied,true)) {printf("  no record\n");bad=1;continue;}
            struct kui_vmu_native_resolution back;
            const bool encoded=kui_vmu_native_resolution_cache_encode(&r,wire,sizeof(wire));
            if(encoded) {memcpy(pin,wire+CACHE_DIGEST_OFFSET,32u);
                FILE *o=fopen(at,"wb");if(!o || fwrite(wire,1u,sizeof(wire),o)!=sizeof(wire)) return 4;fclose(o);}
            printf("  a record: layout rule %u, through the proof pass %s, kind %u, encoded %s, replayed equal here %s\n",(unsigned)applied,
                yes(proof),(unsigned)kind(&r),yes(encoded),yes(encoded && kui_vmu_native_resolution_cache_replay(image,n,load,
                wire,sizeof(wire),pin,&back) && !memcmp(&back,&r,sizeof(r))));
        } else
#endif
        {
            f=fopen(at,"rb");if(!f || fread(wire,1u,sizeof(wire),f)!=sizeof(wire)) return 5;fclose(f);
            memcpy(pin,wire+CACHE_DIGEST_OFFSET,32u);
            const bool ok=kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),pin,&r);
            printf("  the record replayed by this code: %s\n",yes(ok));if(!ok) {bad=1;continue;}
        }
        (void)make;
        printf("  driver family %u, submit %08X, start-up call %08X, buffers' cells %08X %08X, receive %08X send %08X\n",
            (unsigned)r.driver.family,(unsigned)r.driver.submit,(unsigned)r.layout.initializer_call,(unsigned)r.layout.input_array,
            (unsigned)r.layout.index_array,(unsigned)r.layout.input_values[0],(unsigned)r.layout.indices[0]);
        printf("  heap family %u, initializer %08X, slot %08X, call: load %08X JSR %08X return %08X, pool %08X + %X, tail form %s\n",
            (unsigned)r.heap.family,(unsigned)r.heap.initializer,(unsigned)r.heap.initializer_slot,(unsigned)r.call.load,(unsigned)r.call.call,
            (unsigned)r.call.return_pr,(unsigned)r.call.entry_begin,(unsigned)r.call.entry_bytes,
            yes(kui_vmu_native_heap_call_is_tail(&r.heap,&r.call)));
        printf("  exits family %u, count %u, first %08X, needs an extended reader %s\n",(unsigned)r.exits.family,(unsigned)r.exits.count,
            (unsigned)r.exits.entries[0],yes(kui_vmu_native_extended_sdk_proof(&r)));
        printf("  pool over the program %s, in the reader's window %s, under four leases %s\n",yes(kui_vmu_native_pool_overlaps_program(&r)),
            yes(kui_vmu_native_pool_meets_stage(lease,&r)),yes(r.call.entry_bytes/4u<lease+32u));
#if !defined(STUDY_MAKE)
        if(argc>4) {
            const uint32_t end=(uint32_t)strtoul(argv[3],NULL,16),sp=(uint32_t)strtoul(argv[4],NULL,16);
            struct kui_vmu_native_heap_budget budget;struct kui_native_sdk_sci_family sci;
            const int b=(int)kui_vmu_native_heap_budget_prepare(image,n,&r.heap,&r.call,look,NULL,lease+32u,&budget);
            const int s=kui_native_sdk_sci_family_find(image,n,load,&sci);
            printf("  reader ending at %08X: lease place safe %s, start-up stack %08X accepted %s, budget plan %d (0 none, below 0 refused), "
                "card-interrupt family %d\n",(unsigned)end,yes(kui_vmu_native_stage_bottom_allocation_safe(&r.heap,(uint32_t)n,
                UINT32_C(0x8ce00000),end,r.call.entry_begin,r.call.entry_bytes)),(unsigned)sp,
                yes(kui_native_owner_stack_ok(sp,r.call.entry_begin,r.call.entry_bytes)),b,s);
            if(s==1) printf("  card-interrupt vector %08X\n",(unsigned)sci.vector);
            if(b<0) bad=1;
        }
#endif
    }
    return bad;
}
