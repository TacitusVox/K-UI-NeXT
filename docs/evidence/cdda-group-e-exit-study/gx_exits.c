/* SPDX-License-Identifier: GPL-3.0-only */
/* Group E exit study (docs/cdda-group-e-exit-study.md): K-UI's exit check on one program, in each pass the launch
 * check runs, with where it refuses. Built from the study's instrumented copies of vmu_native_exit.c and
 * vmu_native_patch.c (instrument.py) and the tree's other native sources, with K-UI's switches. Passes: bare (no
 * rule, no window), the rule pass, the data-word proof (no bit and every bit); then, where the driver and heap give
 * the three windows the record builder adds (driver submit, heap initializer, heap release), the first pass, the
 * rule pass and the proof with every bit. Optional INIT RELEASE (hex) supply the heap's two entries where the heap
 * scan is ambiguous (a reviewed second start, as round 2b's prototype gives them). Every load of the system-call
 * vector (0C0000E0) or the boot entry (0C008300) is listed by position. Prints flags, numbers and addresses only.
 * usage: gx_exits STARTUP RULE_BITS(hex) [INIT RELEASE] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/sha256_prefix.h"
int kx_line,kx_census_at,kx_proto,kx_isl;unsigned kx_census_val,kx_int_site,kx_int_target,kx_int_kind;
static void reset(void){kx_line=0;kx_census_at=-1;kx_census_val=0;kx_int_site=kx_int_target=kx_int_kind=0;kx_isl=0;kx_proto=0;}
static uint16_t h16(const uint8_t *p){return (uint16_t)(p[0]|p[1]<<8);}
static uint32_t h32(const uint8_t *p){return h16(p)|(uint32_t)h16(p+2)<<16;}
static void pass(const char *name,bool ok,const struct kui_vmu_native_exit *e,uint32_t load){
    printf(",\"%s\":{\"ok\":%s",name,ok?"true":"false");
    if(ok) printf(",\"family\":%u,\"count\":%u,\"entries\":[\"%08x\",\"%08x\",\"%08x\",\"%08x\"],\"thunk\":\"%08x\",\"proto\":%d",
        e->family,e->count,e->entries[0],e->entries[1],e->entries[2],e->entries[3],e->exec_thunk,kx_proto);
    else {
        printf(",\"line\":%d",kx_line);
        if(kx_census_at>=0) printf(",\"census_at\":\"%08x\",\"census_value\":\"%08x\"",load+(uint32_t)kx_census_at,kx_census_val);
        if(kx_int_kind) printf(",\"interior\":%u,\"interior_site\":\"%08x\",\"interior_target\":\"%08x\",\"island_line\":%d",
            kx_int_kind,load+kx_int_site,kx_int_target|0x80000000u,kx_isl);
    }
    printf("}");
}
int main(int argc,char **argv){
    if(argc!=3 && argc!=5) return 2;
    uint32_t bits=(uint32_t)strtoul(argv[2],NULL,16);
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long len=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *img=malloc((size_t)len);if(!img||fread(img,1,(size_t)len,f)!=(size_t)len)return 2;fclose(f);
    const uint32_t load=0x8c010000u;size_t sel=0;
    /* The extent, and a listed zero tail's prefix, as the launch check takes them. */
    bool ext=kui_vmu_native_program_extent(img,(size_t)len,load,&sel);
    size_t n=ext?sel:(size_t)len,cut=0;struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,img,n,whole);
    if(ext && sel==(size_t)len && kui_vmu_native_heap_start_row_extent(img,n,load,&marks,&cut)) n=cut;
    printf("{\"bytes\":%ld,\"n\":%zu,\"extent_ok\":%s",len,n,ext?"true":"false");
    printf(",\"loads\":[");int k=0;
    for(size_t at=0;at+2<=n;at+=2){uint16_t op=h16(img+at);if((op&0xf000)!=0xd000)continue;
        uint32_t a=((load+(uint32_t)at+4u)&~3u)+4u*(op&255u),o=a-load;if(o+4>n)continue;uint32_t v=h32(img+o);
        if((v&0x1fffffffu)==0x0c0000e0u||(v&0x1fffffffu)==0x0c008300u)
            printf("%s[\"%08x\",%u,\"%08x\"]",k++?",":"",load+(uint32_t)at,(op>>8)&15u,v);}
    printf("]");
    struct kui_vmu_native_exit e;
    reset();pass("bare",kui_vmu_native_exit_discover(img,n,load,&e),&e,load);
    reset();pass("rules_bare",kui_vmu_native_exit_discover_rules(img,n,load,NULL,0,bits,&e),&e,load);
    reset();pass("proof_bare",kui_vmu_native_exit_discover_proof(img,n,load,NULL,0,0u,&e),&e,load);
    reset();pass("proof_rules_bare",kui_vmu_native_exit_discover_proof(img,n,load,NULL,0,bits,&e),&e,load);
    struct kui_vmu_native_discovery d,rd;memset(&d,0,sizeof d);struct kui_vmu_native_layout rl;uint32_t rule=0;
    int dr=(int)kui_vmu_native_discover(img,n,load,&d);
    bool lay=kui_vmu_native_discover_layout_rules(img,n,load,&rd,&rl,NULL,
        KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED,&rule);
    if(lay) d=rd;
    struct kui_vmu_native_heap heap;memset(&heap,0,sizeof heap);
    int hr=(int)kui_vmu_native_heap_discover(img,n,load,&heap);
    if(argc==5){heap.initializer=(uint32_t)strtoul(argv[3],NULL,16);heap.release=(uint32_t)strtoul(argv[4],NULL,16);}
    printf(",\"driver\":%d,\"layout\":%s,\"heap\":%d",dr,lay?"true":"false",hr);
    if((dr==1||lay) && (hr==1 || argc==5)){
        const struct kui_vmu_native_patch_window w[]={{d.submit,12u},{heap.initializer,12u},{heap.release,20u}};
        printf(",\"windows\":[\"%08x\",\"%08x\",\"%08x\"]",d.submit,heap.initializer,heap.release);
        reset();pass("first",kui_vmu_native_exit_discover_guarded(img,n,load,w,3,&e),&e,load);
        reset();pass("rules",kui_vmu_native_exit_discover_rules(img,n,load,w,3,bits,&e),&e,load);
        reset();pass("proof_rules",kui_vmu_native_exit_discover_proof(img,n,load,w,3,bits,&e),&e,load);
    }
    printf("}\n");kui_sha256_prefix_free(&marks);free(img);return 0;
}
