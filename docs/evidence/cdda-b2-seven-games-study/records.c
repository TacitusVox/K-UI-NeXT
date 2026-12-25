/* SPDX-License-Identifier: GPL-3.0-only */
/* CD music B2 study: the launch record each of the seven programs would get with the trial layout rules (layout_rules.py), the
 * trial exit rows (exit_rules.py) and a placeholder arena row (rows.py; the real place needs a console RAM map), made with
 * K-UI's own functions in the B1 build spec's order, then encoded, decoded and replayed by the production codec. Taken from
 * the B1 build spec's b1_records.c. Prints addresses, families and answers only, never program bytes.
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
    const uint32_t bits=(uint32_t)strtoul(argv[1],NULL,16),load=UINT32_C(0x8c010000);
    static uint8_t image[16u<<20];char line[4096];int bad=0;
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;
        char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) return 3;
        size_t length=fread(image,1,sizeof(image),f);fclose(f);size_t n=0u;
        bool extent=kui_vmu_native_program_extent(image,length,load,&n);
        const char *in=getenv("WIRE_IN"),*out=getenv("WIRE_OUT");char at[1024];
        if(in) {  /* a second build, with K-UI's own layout and exit code: replay what the first one encoded */
            uint8_t w[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],want[32];struct kui_vmu_native_resolution got;
            snprintf(at,sizeof(at),"%s/%s",in,line);FILE *f2=fopen(at,"rb");
            bool ok=f2 && fread(w,1u,sizeof(w),f2)==sizeof(w);if(f2) fclose(f2);
            if(ok) memcpy(want,w+CACHE_DIGEST_OFFSET,32u);
            ok=ok && kui_vmu_native_resolution_cache_replay(image,n,load,w,sizeof(w),want,&got);
            printf("%s replayed by the production code: %s\n",line,yes(ok));if(!ok) bad=1;
            continue;
        }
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
        printf("%s size %zu whole-file %s | layout %s rule %u | SDK heap answer %d | B2 placeholder row %s\n",line,length,
            yes(extent && n==length),yes(layout),(unsigned)rule,heap,yes(plan));
        if(!plan || !(first||ruled)) {printf("  NO RECORD\n");bad=1;continue;}
        const uint32_t begin=physical(r.call.entry_begin),end=begin+r.call.entry_bytes;
        printf("  arena %08X-%08X | call %08X literal %08X target %08X return %08X\n",(unsigned)r.call.entry_begin,
            (unsigned)(r.call.entry_begin+r.call.entry_bytes),(unsigned)r.call.call,(unsigned)hook.slot,
            (unsigned)hook.target,(unsigned)r.call.return_pr);
        printf("  driver family %u submit %08X | exits by %s, family %u, count %u | deferred start-up %s\n",
            (unsigned)r.driver.family,(unsigned)r.driver.submit,first?"today's pass":"the rule pass",
            (unsigned)r.exits.family,(unsigned)r.exits.count,yes(deferred));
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
        if(encoded && out) {snprintf(at,sizeof(at),"%s/%s",out,line);FILE *f2=fopen(at,"wb");if(f2) {fwrite(wire,1u,sizeof(wire),f2);fclose(f2);}}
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
