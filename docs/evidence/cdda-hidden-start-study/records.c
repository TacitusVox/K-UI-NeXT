/* SPDX-License-Identifier: GPL-3.0-only */
/* Hidden-start study (cause 4): the launch record each program gets, encoded, then decoded and replayed by the production
 * codec, with the room checks K-UI makes for the CD music lease. From the B2 study's records.c, without its arena rows.
 * Linked twice: with the study's layout rows (WIRE_OUT writes the record) and with K-UI's own layout code (WIRE_IN reads it
 * back: what a reader's stage does). Prints addresses, families and answers only, never program bytes.
 * usage: records RULE_BITS(hex) < "ID<TAB>PATH" lines */
#include "vmu_native_resolution_cache.c"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/native_sdk_sci_family.h"
#include "kui/vmu_native_program.h"
#include <stdio.h>
#include <stdlib.h>
static const char *yes(bool b) {return b?"yes":"no";}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    const uint32_t bits=(uint32_t)strtoul(argv[1],NULL,16),load=UINT32_C(0x8c010000),LEASE=UINT32_C(0x47000);
    const uint32_t all=bits|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|
        KUI_VMU_NATIVE_RESOLUTION_START_ROWS|KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107;
    static uint8_t image[16u<<20];char line[4096];int bad=0;
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;
        char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) return 3;
        size_t length=fread(image,1,sizeof(image),f);fclose(f);size_t n=0u;
        bool extent=kui_vmu_native_program_extent(image,length,load,&n);
        const char *in=getenv("WIRE_IN"),*out=getenv("WIRE_OUT");char at[1024];
        uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],want[32];struct kui_vmu_native_resolution r,back;
        if(in) {
            snprintf(at,sizeof(at),"%s/%s",in,line);FILE *g=fopen(at,"rb");
            bool ok=g && fread(wire,1u,sizeof(wire),g)==sizeof(wire);if(g) fclose(g);
            if(ok) memcpy(want,wire+CACHE_DIGEST_OFFSET,32u);
            ok=ok && kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),want,&back);
            printf("%s replayed with K-UI's own code: %s\n",line,yes(ok));if(!ok) bad=1;
            continue;
        }
        bool proof=false;uint32_t applied=0u;
        bool ok=discover(image,n,load,&r,NULL,all,&proof,&applied,true);
        printf("%s size %zu whole file %s | record %s",line,length,yes(extent && n==length),yes(ok));
        if(!ok) {printf("\n");bad=1;continue;}
        printf(" | layout rule %u, version %u, receive form %u, inputs %u\n",(unsigned)applied,(unsigned)r.layout.version,
            (unsigned)r.layout.rx_layout,(unsigned)r.layout.inputs);
        printf("  driver family %u: submit %08X server call %08X manager %08X cell %08X lock cell %08X initializer %08X\n",
            (unsigned)r.driver.family,(unsigned)r.driver.submit,(unsigned)r.driver.completion_call,(unsigned)r.driver.manager_initial,
            (unsigned)r.driver.manager_cell,(unsigned)r.driver.lock_cell,(unsigned)r.driver.initializer);
        printf("  layout: initializer %08X wrapper %08X call %08X | send %08X receive %08X | gun %08X timers %08X %08X\n",
            (unsigned)r.layout.initializer,(unsigned)r.layout.initializer_wrapper,(unsigned)r.layout.initializer_call,
            (unsigned)r.layout.tx_base,(unsigned)r.layout.rx_base,(unsigned)r.layout.gun_flag,
            (unsigned)r.layout.timer1_callback,(unsigned)r.layout.timer2_callback);
        if(r.layout.rx_layout==KUI_VMU_NATIVE_RX_EXPLICIT48) {
            uint32_t low=UINT32_MAX,high=0u;
            printf("  indices at %08X:",(unsigned)r.layout.index_array);
            for(unsigned i=0;i<r.layout.inputs;i++) {
                uint32_t v=r.layout.input_values[i];if(v<low)low=v;if(v>high)high=v;
                printf(" %u",(unsigned)r.layout.indices[i]);
            }
            printf(" | inputs at %08X, from %08X to %08X\n",(unsigned)r.layout.input_array,(unsigned)low,(unsigned)high);
        }
        const uint32_t begin=physical(r.call.entry_begin)|0x80000000u;
        printf("  heap family %u: initializer %08X slot %08X allocate %08X release %08X | call %08X\n",(unsigned)r.heap.family,
            (unsigned)r.heap.initializer,(unsigned)r.heap.initializer_slot,(unsigned)r.heap.allocate,(unsigned)r.heap.release,(unsigned)r.call.call);
        printf("  pool %08X-%08X (%u KiB), after the lease %08X-%08X (%u KiB), lease is 1/%.1f of it\n",(unsigned)begin,
            (unsigned)(begin+r.call.entry_bytes),(unsigned)(r.call.entry_bytes>>10),(unsigned)(begin+LEASE+64u),
            (unsigned)(begin+r.call.entry_bytes),(unsigned)((r.call.entry_bytes-LEASE-64u)>>10),(double)r.call.entry_bytes/(LEASE+64u));
        printf("  exits family %u count %u\n",(unsigned)r.exits.family,(unsigned)r.exits.count);
        bool encoded=kui_vmu_native_resolution_cache_encode(&r,wire,sizeof(wire));
        if(encoded) memcpy(want,wire+CACHE_DIGEST_OFFSET,32u);
        bool same=encoded && kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),want,&back) && !memcmp(&back,&r,sizeof(r));
        if(encoded && out) {snprintf(at,sizeof(at),"%s/%s",out,line);FILE *g=fopen(at,"wb");if(g) {fwrite(wire,1u,sizeof(wire),g);fclose(g);}}
        printf("  record: kind %u, encoded %s, replayed equal %s",(unsigned)kind(&r),yes(encoded),yes(same));
        if(encoded) {printf(", digest ");for(unsigned i=0;i<8u;i++) printf("%02x",want[i]);}
        struct kui_native_sdk_sci_family fam;int family=kui_native_sdk_sci_family_find(image,n,load,&fam);
        printf("\n  pool meets the stage window %s | stage placement at the pool's bottom %s | SCI family %d vector %08X normal %08X\n",
            yes(kui_vmu_native_pool_meets_stage(LEASE,&r)),
            yes(kui_vmu_native_stage_bottom_allocation_safe(&r.heap,(uint32_t)n,UINT32_C(0x8ce00000),UINT32_C(0x8cf00000),
                r.call.entry_begin,LEASE+32u)),family,(unsigned)fam.vector,(unsigned)fam.normal);
        if(!same) bad=1;
    }
    return bad;
}
