/* Option A2 (docs/cdda-sakatsuku-diagnosis.md): the sweep of ../cdda-sakatsuku-diagnosis/sweep.c with one more
 * field, "meets_window", K-UI's own kui_vmu_native_pool_meets_stage for the compact lease. The original text follows.
 * Sakatsuku diagnosis, the sweep (docs/cdda-sakatsuku-diagnosis.md). For one program, one JSON line: K-UI's record
 * for the installed New reader (no exit rule) and for the CD music reader (round 1's rules, then the data-word proof),
 * K-UI's two pool checks, and each reader's own placement check against its stage (stage begin and two stage ends
 * given). Addresses, sizes and results only, never program bytes. usage: sweep STARTUP NEW_END CDDA_END (hex) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/sha256_prefix.h"
#include "kui/vmu_native_stage_window.h"
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x47000),"both readers' lease");
#define STAGE UINT32_C(0x8ce00000)
static const char *tf(bool b) {return b?"true":"false";}
static bool placed(const struct kui_vmu_native_resolution *r,uint32_t n,uint32_t end) {
    if(r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA)
        return kui_vmu_native_stage_arena_safe(n,STAGE,end,r->call.entry_begin,r->call.entry_bytes);
    return kui_vmu_native_stage_bottom_allocation_safe(&r->heap,n,STAGE,end,r->call.entry_begin,r->call.entry_bytes);
}
static void one(const char *name,bool ok,bool proof,const struct kui_vmu_native_resolution *r,uint32_t n,uint32_t end) {
    printf(",\"%s\":{\"ok\":%s",name,tf(ok));
    if(ok) {
        bool small=r->heap.family!=KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot &&
            r->call.entry_bytes/4u<KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES+32u;
        printf(",\"proof\":%s,\"exit_family\":%u,\"heap_family\":%u,\"pool\":%u,\"pool_bytes\":%u,\"overlaps_program\":%s,"
            "\"small\":%s,\"placed\":%s",tf(proof),r->exits.family,r->heap.family,r->call.entry_begin,r->call.entry_bytes,
            tf(kui_vmu_native_pool_overlaps_program(r)),tf(small),tf(placed(r,n,end)));
        printf(",\"meets_window\":%s",tf(kui_vmu_native_pool_meets_stage(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,r)));
    }
    printf("}");
}
int main(int argc,char **argv) {
    if(argc!=4) return 2;
    uint32_t new_end=(uint32_t)strtoul(argv[2],NULL,16),cdda_end=(uint32_t)strtoul(argv[3],NULL,16);
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    size_t n=kui_vmu_native_program_extent(image,(size_t)length,load,&selected)?selected:(size_t)length;
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    printf("{\"bytes\":%ld,\"extent\":%zu",length,n);
    bool ok=kui_vmu_native_resolution_cache_build_prefixed(image,n,load,wire,sizeof(wire),r,&marks);
    one("new",ok,false,r,(uint32_t)n,new_end);
    bool proof=false;memset(r,0,sizeof(*r));memset(wire,0,sizeof(wire));
    ok=kui_vmu_native_resolution_cache_build_proof(image,n,load,wire,sizeof(wire),r,&marks,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof);
    one("cdda",ok,proof,r,(uint32_t)n,cdda_end);
    printf("}\n");
    kui_sha256_prefix_free(&marks);free(r);free(image);
    return 0;
}
