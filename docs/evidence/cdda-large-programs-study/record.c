/* SPDX-License-Identifier: GPL-3.0-only */
/* The launch record K-UI's own proof gives a program held whole, field by field, optionally on the program without its
 * last CUT bytes (the direct tail's six). Compiled around the production vmu_native_resolution_cache.c with K-UI's own
 * switches (record.sh). Prints addresses, families, counts and answers only, never program bytes.
 * WIRE_OUT=DIR (scratch only) also writes the record itself to DIR/NUMBER.rec for stage_proof.sh.
 * usage: record RULE_BITS(hex) < "ID<TAB>PATH<TAB>CUT" lines */
#include "vmu_native_resolution_cache.c"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_program.h"
#include "kui/native_sdk_sci_family.h"
#include <stdio.h>
#include <stdlib.h>
static const char *yes(bool b) {return b?"yes":"no";}
int main(int argc,char **argv) {
    if(argc<2) return 2;
    const uint32_t bits=(uint32_t)strtoul(argv[1],NULL,16),load=UINT32_C(0x8c010000);
    const uint32_t all=bits|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|
        KUI_VMU_NATIVE_RESOLUTION_START_ROWS|KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107;
    static uint8_t image[16u<<20];char line[4096];
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t'),*tab2=tab?strchr(tab+1,'\t'):NULL;if(!tab2) continue;*tab=*tab2=0;
        const size_t cut=strtoul(tab2+1,NULL,0);
        FILE *f=fopen(tab+1,"rb");if(!f) return 3;
        size_t length=fread(image,1,sizeof(image),f);fclose(f);size_t n=0u;
        const bool extent=kui_vmu_native_program_extent(image,length,load,&n);
        printf("%s: %zu bytes, live program %s %zu%s\n",line,length,extent?"proved":"NOT PROVED",n,cut?", without its last bytes":"");
        n=(extent?n:length)-cut;
        struct kui_vmu_native_resolution r;memset(&r,0,sizeof r);bool proof=false;uint32_t rule=0u;
        const bool ok=discover(image,n,load,&r,NULL,all,&proof,&rule,true);
        printf("  record on %zu bytes: %s%s%s, layout rule %u\n",n,yes(ok),proof?", data-word proof":"",ok?"":" (none)",(unsigned)rule);
        if(!ok) continue;
        const char *dir=getenv("WIRE_OUT");
        if(dir) { /* the record as K-UI hands it to the stage: 1,024 bytes and their digest; scratch only */
            uint8_t wire[1024+32];char path[4096];
            if(!kui_vmu_native_resolution_cache_encode(&r,wire,1024u) ||
               !kui_vmu_native_resolution_cache_record_digest(wire,1024u,wire+1024)) return 4;
            snprintf(path,sizeof path,"%s/%.*s.rec",dir,(int)strcspn(line,"-"),line);
            FILE *w=fopen(path,"wb");if(!w || fwrite(wire,1,sizeof wire,w)!=sizeof wire || fclose(w)) return 5;
        }
        printf("  driver family %u submit %08X | layout version %u form %u start-up call %08X rx %08X tx %08X\n",(unsigned)r.driver.family,
            (unsigned)r.driver.submit,(unsigned)r.layout.version,(unsigned)r.layout.rx_layout,(unsigned)r.layout.initializer_call,
            (unsigned)r.layout.rx_base,(unsigned)r.layout.tx_base);
        printf("  heap family %u layout %u initializer %08X slot %08X allocate %08X release %08X\n",(unsigned)r.heap.family,
            (unsigned)r.heap.layout,(unsigned)r.heap.initializer,(unsigned)r.heap.initializer_slot,(unsigned)r.heap.allocate,(unsigned)r.heap.release);
        printf("  heap cells: begin %08X copy %08X bytes %08X sentinel %08X cursor %08X dispatch %08X table %08X\n",(unsigned)r.heap.begin_cell,
            (unsigned)r.heap.begin_copy_cell,(unsigned)r.heap.bytes_cell,(unsigned)r.heap.sentinel,(unsigned)r.heap.cursor_cell,
            (unsigned)r.heap.dispatch_cell,(unsigned)r.heap.dispatch_table);
        const uint32_t first=kui_vmu_native_pool_first(&r);
        printf("  start-up call %08X load %08X return %08X | pool %08X-%08X, %u bytes\n",(unsigned)r.call.call,(unsigned)r.call.load,
            (unsigned)r.call.return_pr,(unsigned)first,(unsigned)(first+r.call.entry_bytes),(unsigned)r.call.entry_bytes);
        printf("  exits family %u count %u | pool meets program %s, stage (0x47000) %s, (0x37000) %s\n",(unsigned)r.exits.family,
            (unsigned)r.exits.count,yes(kui_vmu_native_pool_overlaps_program(&r)),yes(kui_vmu_native_pool_meets_stage(0x47000u,&r)),
            yes(kui_vmu_native_pool_meets_stage(0x37000u,&r)));
        struct kui_native_sdk_sci_family fam;
        const int family=kui_native_sdk_sci_family_find(image,n,load,&fam);
        printf("  SCI family %d vector %08X\n",family,(unsigned)fam.vector);
    }
    return 0;
}
