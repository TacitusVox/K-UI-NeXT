/* C/D study (docs/cdda-groups-c-d-study.md): for one startup program, each gate of K-UI's CD music admission in
 * today's source, in the record path's own order, and the whole record as K-UI builds it (round 1's rules, the
 * data-word proof, the reviewed second heap start), then K-UI's three pool rules and the reader's placement check.
 * Prints flags, numbers and addresses only, never program bytes. usage: gates STARTUP CDDA_STAGE_END(hex) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_sdk_sci_family.h"
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/vmu_native_stage_window.h"
#include "kui/sha256_prefix.h"
#define STAGE UINT32_C(0x8ce00000)
static const char *tf(bool b) {return b?"true":"false";}
static uint32_t physical(uint32_t a) {return a&UINT32_C(0x1fffffff);}
/* vmu_native_resolution_cache.c's release_window, copied: the allocator's release head. */
static bool release_window(const void *image,size_t n,uint32_t load,uint32_t release) {
    uint32_t address=physical(release),base=physical(load);
    if(address<base || address-base>n || n-(address-base)<20u) return false;
    const uint8_t *p=(const uint8_t *)image+address-base;
    uint16_t op[10];for(unsigned i=0;i<10u;i++) op[i]=(uint16_t)(p[2u*i]|(uint16_t)p[2u*i+1u]<<8);
    if(op[0]!=0x0002u || (op[1]&0xff00u)!=0x9300u || op[2]!=0x4009u || op[3]!=0x4009u ||
       op[4]!=0xc90fu || op[5]!=0x6703u || op[6]!=0x0002u || op[7]!=0x2039u ||
       op[8]!=0xcbf0u || op[9]!=0x400eu) return false;
    uint32_t literal=address+6u+2u*(op[1]&255u);
    if(literal<base || literal-base>n-2u) return false;
    p=(const uint8_t *)image+literal-base;return p[0]==0x0fu && p[1]==0xffu;
}
int main(int argc,char **argv) {
    if(argc!=3) return 2;
    uint32_t stage_end=(uint32_t)strtoul(argv[2],NULL,16);
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    bool extent=kui_vmu_native_program_extent(image,(size_t)length,load,&selected);
    size_t n=extent?selected:(size_t)length;
    printf("{\"bytes\":%ld,\"extent\":%zu,\"extent_ok\":%s",length,n,tf(extent));
    struct kui_native_sdk_sci_family sci;
    printf(",\"sci\":%d",kui_native_sdk_sci_family_find(image,n,load,&sci));
    struct kui_vmu_native_discovery d;
    int dr=(int)kui_vmu_native_discover(image,n,load,&d);
    printf(",\"driver\":%d,\"driver_family\":%u",dr,dr==1?d.family:0u);
    struct kui_vmu_native_layout layout;
    bool lay=dr==1 && kui_vmu_native_layout_discover(image,n,&d,&layout);
    printf(",\"layout\":%s",tf(lay));
    struct kui_vmu_native_heap heap;
    int hr=(int)kui_vmu_native_heap_discover(image,n,load,&heap);
    printf(",\"heap\":%d,\"heap_family\":%u,\"slot\":%s",hr,hr==1?heap.family:0u,tf(hr==1 && heap.initializer_slot));
    bool call=false,release=false;struct kui_vmu_native_heap_call c;memset(&c,0,sizeof(c));
    if(hr==1) {
        call=heap.initializer_slot?kui_vmu_native_heap_call_discover(image,n,&heap,&c):
            (dr==1 && kui_vmu_native_heap_fixed_plan(image,n,d.image_sha256,&heap,&c,NULL));
        release=!((heap.initializer|heap.release)&3u) && release_window(image,n,load,heap.release);
    }
    printf(",\"call\":%s,\"release\":%s",tf(call),tf(release));
    if(call) printf(",\"call_pool\":[%u,%u]",c.entry_begin,c.entry_bytes);
    /* The record as K-UI builds it for the CD music reader. */
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    bool proof=false;
    bool ok=kui_vmu_native_resolution_cache_build_proof(image,n,load,wire,sizeof(wire),r,&marks,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof);
    printf(",\"record\":%s",tf(ok));
    if(ok) {
        const uint32_t lease=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES;
        bool small=r->heap.family!=KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot &&
            r->call.entry_bytes/4u<lease+32u;
        bool placed=r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA?
            kui_vmu_native_stage_arena_safe((uint32_t)n,STAGE,stage_end,r->call.entry_begin,r->call.entry_bytes):
            kui_vmu_native_stage_bottom_allocation_safe(&r->heap,(uint32_t)n,STAGE,stage_end,r->call.entry_begin,
                r->call.entry_bytes);
        printf(",\"proof\":%s,\"exit_family\":%u,\"record_heap\":%u,\"pool\":%u,\"pool_bytes\":%u,\"image_bytes\":%u,"
            "\"overlap\":%s,\"small\":%s,\"meets_stage\":%s,\"placed\":%s",tf(proof),r->exits.family,r->heap.family,
            r->call.entry_begin,r->call.entry_bytes,r->driver.image_bytes,tf(kui_vmu_native_pool_overlaps_program(r)),
            tf(small),tf(kui_vmu_native_pool_meets_stage(lease,r)),tf(placed));
    }
    printf("}\n");
    kui_sha256_prefix_free(&marks);free(r);free(image);
    return 0;
}
