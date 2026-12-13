/* SPDX-License-Identifier: GPL-3.0-only */
/* pd 1.07 round 2, checks 3, 4 and 5 (docs/cdda-early-sdk-pd107-spec.md 5): K-UI's production discovery on one of
 * the owner's programs, read in place. Built in the base tree (d72ce8cb) and in the round's tree with the same
 * switches as K-UI's objects; the pd 1.07 parts only where KUI_NATIVE_PD107_DISCOVERY is set.
 *   driver: today's discovery, pd 1.09's and pd 1.07's results and families, and each one's layout
 *   heap:   the plain scan, the 2.01 scan, the 1.01 scan, and the start-up call proof of the one found
 *   exits:  the first pass, the rules pass with RULES (hex), the data-word proof pass without and with RULES;
 *           where pd 1.07's driver and syMalloc 1.01 are both found, with the three windows the reader patches
 *           (the submit 12, the initializer 12, the release 20), as the study's landing107.c passes them
 * usage: k107_run PROGRAM RULES. Prints one JSON line: results, families, addresses, no program bytes. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
static const char *tf(bool v) {return v?"true":"false";}
static void heap_out(const char *name,int r,const struct kui_vmu_native_heap *h,const void *image,size_t n) {
    printf(",\"%s\":%d",name,r);
    if(r!=KUI_VMU_NATIVE_HEAP_FOUND) return;
    printf(",\"%s_family\":%u,\"%s_layout\":%u,\"%s_initializer\":\"%08x\",\"%s_slot\":\"%08x\"",
        name,h->family,name,h->layout,name,h->initializer,name,h->initializer_slot);
    struct kui_vmu_native_heap_call c;memset(&c,0,sizeof c);
    bool call=kui_vmu_native_heap_call_discover(image,n,h,&c);
    printf(",\"%s_call\":%s",name,tf(call));
    if(call) printf(",\"%s_call_at\":\"%08x\",\"%s_pool\":\"%08x\",\"%s_pool_bytes\":%u",name,c.call,name,c.entry_begin,name,c.entry_bytes);
}
int main(int argc,char **argv) {
    if(argc<3) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file) return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length+16u);if(!image || fread(image,1,(size_t)length,file)!=(size_t)length) return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000),rules=(uint32_t)strtoul(argv[2],NULL,16);size_t selected=0u;
    bool extent=kui_vmu_native_program_extent(image,(size_t)length,load,&selected);
    size_t n=extent?selected:(size_t)length;
    printf("{\"bytes\":%ld,\"extent\":%zu",length,n);
    struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;
    int r=kui_vmu_native_discover(image,n,load,&d);
    printf(",\"today\":%d",r);
    if(r==KUI_VMU_NATIVE_RESOLVED) printf(",\"today_family\":%u",d.family);
    printf(",\"today_layout\":%s",tf(kui_vmu_native_discover_layout(image,n,load,&d,&l)));
    r=kui_vmu_native_discover_pd109(image,n,load,&d,NULL);
    printf(",\"pd109\":%d",r);
    if(r==KUI_VMU_NATIVE_RESOLVED) printf(",\"pd109_family\":%u",d.family);
    printf(",\"pd109_layout\":%s",tf(kui_vmu_native_discover_layout_pd109(image,n,load,&d,&l,NULL)));
#if KUI_NATIVE_PD107_DISCOVERY
    r=kui_vmu_native_discover_pd107(image,n,load,&d,NULL);
    printf(",\"pd107\":%d",r);
    if(r==KUI_VMU_NATIVE_RESOLVED)
        printf(",\"pd107_family\":%u,\"submit\":\"%08x\",\"manager_cell\":\"%08x\",\"manager_initial\":\"%08x\","
               "\"lock_cell\":\"%08x\",\"consumer\":\"%08x\",\"gate\":\"%08x\",\"ready\":\"%08x\",\"initializer\":\"%08x\"",
               d.family,d.submit,d.manager_cell,d.manager_initial,d.lock_cell,d.consumer,d.gate,d.ready,d.initializer);
    memset(&l,0,sizeof l);
    bool lay=kui_vmu_native_discover_layout_pd107(image,n,load,&d,&l,NULL);
    printf(",\"pd107_layout\":%s",tf(lay));
    if(lay) printf(",\"wrapper\":\"%08x\",\"initializer_call\":\"%08x\",\"rx\":\"%08x\",\"tx\":\"%08x\",\"timer1\":\"%08x\","
                   "\"timer2\":\"%08x\",\"gun_flag\":\"%08x\"",l.initializer_wrapper,l.initializer_call,l.input_values[0],
                   l.indices[0],l.timer1_callback,l.timer2_callback,l.gun_flag);
#endif
    struct kui_vmu_native_heap h;
    struct kui_vmu_native_patch_window windows[3];size_t count=0;
    heap_out("heap",kui_vmu_native_heap_discover(image,n,load,&h),&h,image,n);
    heap_out("heap201",kui_vmu_native_heap_discover_v201(image,n,load,&h),&h,image,n);
#if KUI_NATIVE_PD107_DISCOVERY
    r=kui_vmu_native_heap_discover_v101(image,n,load,&h);
    heap_out("heap101",r,&h,image,n);
    if(r==KUI_VMU_NATIVE_HEAP_FOUND && kui_vmu_native_discover_pd107(image,n,load,&d,NULL)==KUI_VMU_NATIVE_RESOLVED) {
        windows[0].begin=d.submit;windows[0].bytes=12u;windows[1].begin=h.initializer;windows[1].bytes=12u;
        windows[2].begin=h.release;windows[2].bytes=20u;count=3u;
    }
#endif
    printf(",\"exit_windows\":%zu",count);
    struct kui_vmu_native_exit e;
    bool first=kui_vmu_native_exit_discover_guarded(image,n,load,count?windows:NULL,count,&e);
    printf(",\"exit_first\":%s",tf(first));
    if(first) printf(",\"exit_first_family\":%u",e.family);
    bool rule=!first && kui_vmu_native_exit_discover_rules(image,n,load,count?windows:NULL,count,rules,&e);
    printf(",\"exit_rules\":%s",tf(rule));
    if(rule) printf(",\"exit_rules_family\":%u",e.family);
    bool proof=!first && !rule && (kui_vmu_native_exit_discover_proof(image,n,load,count?windows:NULL,count,0u,&e) ||
        kui_vmu_native_exit_discover_proof(image,n,load,count?windows:NULL,count,rules,&e));
    printf(",\"exit_proof\":%s",tf(proof));
    if(proof) printf(",\"exit_proof_family\":%u",e.family);
    printf("}\n");
    free(image);return 0;
}
