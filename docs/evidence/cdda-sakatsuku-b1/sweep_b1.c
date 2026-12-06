/* B1 build round (docs/cdda-sakatsuku-option-b.md). For one program, one JSON line: K-UI's record for the CD music
 * reader (round 1's rules, then the data-word proof), as ../cdda-a2/sweep_a2.c builds it, and then K-UI's own
 * stage-window check (include/kui/vmu_native_stage_window.h) three ways: A2's whole window; the window end K-UI
 * reads from the B1 module's bytes; the window end it reads from the installed module's bytes. Last, the B1
 * reader's own bottom placement check with the stage ending at the live limit. Addresses, sizes and results only,
 * never program bytes. usage: sweep_b1 STARTUP B1_MODULE INSTALLED_MODULE STAGE_END (hex) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/sha256_prefix.h"
#include "kui/vmu_native_stage_window.h"
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x47000),"the CD music reader's lease");
#define STAGE UINT32_C(0x8ce00000)
#define LEASE KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES
static const char *tf(bool b) {return b?"true":"false";}
static uint8_t *load_file(const char *path,size_t *bytes) {
    FILE *file=fopen(path,"rb");if(!file)return NULL;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *data=malloc((size_t)length);
    if(!data||fread(data,1,(size_t)length,file)!=(size_t)length){fclose(file);free(data);return NULL;}
    fclose(file);*bytes=(size_t)length;return data;
}
int main(int argc,char **argv) {
    if(argc!=5) return 2;
    size_t length=0,b1_bytes=0,old_bytes=0;
    uint8_t *image=load_file(argv[1],&length),*b1=load_file(argv[2],&b1_bytes),*old=load_file(argv[3],&old_bytes);
    if(!image||!b1||!old||b1_bytes<64u||old_bytes<64u) return 2;
    const uint32_t stage_end=(uint32_t)strtoul(argv[4],NULL,16);
    /* A module file is the 64-byte runtime envelope, then the payload K-UI reads. */
    const uint8_t *b1_payload=b1+64u,*old_payload=old+64u;
    const size_t b1_payload_bytes=b1_bytes-64u,old_payload_bytes=old_bytes-64u;
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    size_t n=kui_vmu_native_program_extent(image,length,load,&selected)?selected:length;
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    bool proof=false;
    bool ok=kui_vmu_native_resolution_cache_build_proof(image,n,load,wire,sizeof(wire),r,&marks,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof);
    printf("{\"bytes\":%zu,\"extent\":%zu,\"cdda\":{\"ok\":%s",length,n,tf(ok));
    if(ok) {
        bool small=r->heap.family!=KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot &&
            r->call.entry_bytes/4u<LEASE+32u;
        const uint32_t b1_end=kui_vmu_native_stage_window_end(b1_payload,b1_payload_bytes,r);
        const uint32_t old_end=kui_vmu_native_stage_window_end(old_payload,old_payload_bytes,r);
        bool placed=r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA?
            kui_vmu_native_stage_arena_safe((uint32_t)n,STAGE,stage_end,r->call.entry_begin,r->call.entry_bytes):
            kui_vmu_native_stage_bottom_allocation_safe(&r->heap,(uint32_t)n,STAGE,stage_end,r->call.entry_begin,
                r->call.entry_bytes);
        printf(",\"proof\":%s,\"heap_family\":%u,\"pool\":%u,\"pool_bytes\":%u,\"overlaps_program\":%s,\"small\":%s",
            tf(proof),r->heap.family,r->call.entry_begin,r->call.entry_bytes,
            tf(kui_vmu_native_pool_overlaps_program(r)),tf(small));
        printf(",\"meets_window\":%s,\"b1_window_end\":%u,\"meets_b1\":%s,\"installed_window_end\":%u,"
            "\"meets_installed\":%s,\"placed_b1_stage\":%s",
            tf(kui_vmu_native_pool_meets_stage(LEASE,r)),b1_end,tf(kui_vmu_native_pool_meets_stage_window(LEASE,r,b1_end)),
            old_end,tf(kui_vmu_native_pool_meets_stage_window(LEASE,r,old_end)),tf(placed));
    }
    printf("}}\n");
    kui_sha256_prefix_free(&marks);free(r);free(image);free(b1);free(old);
    return 0;
}
