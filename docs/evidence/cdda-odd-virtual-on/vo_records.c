/* SPDX-License-Identifier: GPL-3.0-only */
/* Virtual-On (US and Japan): the launch record each program
 * would get, made with K-UI's own functions in the order the spec gives (the
 * layout proof with its rules, the row through the arena plan's test hook,
 * the exits guarded by the submit window alone: first today's pass, then the
 * rule pass), then encoded, decoded and replayed by the production codec.
 * Compiled from the production sources with K-UI's own switches per file.
 * Prints addresses, families and answers only, never program bytes.
 * usage: vo_records RULE_BITS(hex) < "ID<TAB>PATH" lines */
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
    const uint32_t bits=(uint32_t)strtoul(argv[1],NULL,16),load=UINT32_C(0x8c010000);
    static uint8_t image[16u<<20];char line[4096];int bad=0;
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;
        char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) return 3;
        size_t length=fread(image,1,sizeof(image),f);fclose(f);size_t n=0u;
        bool extent=kui_vmu_native_program_extent(image,length,load,&n);
        struct kui_vmu_native_resolution r;memset(&r,0,sizeof(r));uint32_t rule=0u;
        bool layout=kui_vmu_native_discover_layout_rules(image,n,load,&r.driver,&r.layout,NULL,
            KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED,&rule);
        struct kui_vmu_native_heap sdk;
        int heap=(int)kui_vmu_native_heap_discover(image,n,load,&sdk);
        struct kui_vmu_native_heap_fixed_hook hook;
        bool plan=layout && kui_vmu_native_heap_arena_plan(image,n,r.driver.image_sha256,load,&r.heap,&r.call,&hook);
        const struct kui_vmu_native_patch_window window={r.driver.submit,12u};
        bool first=plan && kui_vmu_native_exit_discover_guarded(image,n,load,&window,1u,&r.exits);
        bool deferred=plan && kui_vmu_native_deferred_maple_startup(r.driver.family,r.call.call,r.layout.initializer_call);
        bool ruled=plan && !first && !deferred && kui_vmu_native_exit_discover_rules(image,n,load,&window,1u,bits,&r.exits);
        bool half=false;
#if KUI_NATIVE_ISLAND_HALF
        half=plan && !first && !ruled && !deferred && kui_vmu_native_exit_discover_half(image,n,load,&window,1u,bits,&r.exits);
#endif
        printf("%s size %zu whole-file %s | layout %s rule %u | SDK heap answer %d | row %s\n",line,length,
            yes(extent && n==length),yes(layout),(unsigned)rule,heap,yes(plan));
        if(!plan || !(first||ruled||half)) {printf("  NO RECORD\n");bad=1;continue;}
        const uint32_t begin=physical(r.call.entry_begin),end=begin+r.call.entry_bytes;
        printf("  arena %08X-%08X | call %08X literal %08X target %08X return %08X\n",(unsigned)r.call.entry_begin,
            (unsigned)(r.call.entry_begin+r.call.entry_bytes),(unsigned)r.call.call,(unsigned)hook.slot,
            (unsigned)hook.target,(unsigned)r.call.return_pr);
        printf("  driver family %u submit %08X | exits by %s, family %u, count %u, entries %08X %08X %08X | deferred start-up %s\n",
            (unsigned)r.driver.family,(unsigned)r.driver.submit,first?"today's pass":ruled?"the rule pass":"the rule pass with the two-pool proof",
            (unsigned)r.exits.family,(unsigned)r.exits.count,(unsigned)r.exits.entries[0],(unsigned)r.exits.entries[1],(unsigned)r.exits.entries[2],yes(deferred));
        /* every address the record's layout and driver name, against the arena */
        const uint32_t *words=(const uint32_t *)&r.layout;unsigned inside=0u;
        for(size_t i=0;i<sizeof(r.layout)/4u;i++) {
            uint32_t a=physical(words[i]);
            if(a>=begin && a<end) {inside++;printf("  LAYOUT WORD %zu INSIDE THE ARENA %08X\n",i,(unsigned)words[i]);}
        }
        words=(const uint32_t *)&r.driver;
        for(size_t i=0;i<sizeof(r.driver)/4u;i++) {
            uint32_t a=physical(words[i]);
            if((words[i]>>29)==4u && a>=begin && a<end) {inside++;printf("  DRIVER WORD %zu INSIDE THE ARENA %08X\n",i,(unsigned)words[i]);}
        }
        printf("  layout rx form %u inputs %u | raw buffers",(unsigned)r.layout.rx_layout,(unsigned)r.layout.inputs);
        uint32_t low=UINT32_MAX,high=0u;
        for(unsigned i=0;i<r.layout.inputs && i<KUI_VMU_NATIVE_LAYOUT_INPUTS;i++) {
            uint32_t v=r.layout.input_values[i];
            if((v>>29)==4u || (v>>29)==5u) {uint32_t a=physical(v);if(a<low)low=a;if(a>high)high=a;}
        }
        if(r.layout.tx_base||r.layout.rx_base)
            printf(" tx %08X rx %08X",(unsigned)r.layout.tx_base,(unsigned)r.layout.rx_base);
        if(low<=high) printf(" inputs from %08X to %08X",(unsigned)low,(unsigned)high);
        printf(" | words inside the arena %u\n",inside);
        uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],expected[32];struct kui_vmu_native_resolution back;
        bool shape=schema(&r),encoded=shape && kui_vmu_native_resolution_cache_encode(&r,wire,sizeof(wire));
        if(encoded) memcpy(expected,wire+CACHE_DIGEST_OFFSET,32u);
        bool replayed=encoded && kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),expected,&back) &&
            !memcmp(&back,&r,sizeof(r));
        printf("  record: schema %s, kind %u, encoded %s, replayed equal %s\n",yes(shape),(unsigned)kind(&r),yes(encoded),yes(replayed));
        struct kui_vmu_native_heap_lease lease;
        bool leased=kui_vmu_native_heap_arena_lease(&r.heap,r.call.entry_begin,r.call.entry_bytes,UINT32_C(0x47000),&lease);
        struct kui_native_sdk_sci_family fam;
        int family=kui_native_sdk_sci_family_find(image,n,load,&fam);
        printf("  lease made %s | clear of the stage %s (K-UI's window %s) | over the program %s | SCI family %d vector %08X %s the arena\n",
            yes(leased),yes(kui_vmu_native_stage_arena_safe((uint32_t)n,UINT32_C(0x8ce00000),UINT32_C(0x8cf00000),
                r.call.entry_begin,r.call.entry_bytes)),
            yes(!kui_vmu_native_pool_meets_stage(UINT32_C(0x47000),&r)),yes(begin<physical(load)+n),family,(unsigned)fam.vector,
            physical(fam.vector)>=begin && physical(fam.vector)<end?"INSIDE":"outside");
        if(!replayed || !leased || inside || deferred) bad=1;
    }
    return bad;
}
