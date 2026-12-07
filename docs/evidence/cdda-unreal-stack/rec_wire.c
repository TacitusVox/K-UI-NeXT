/* UT stack fix (docs/cdda-unreal-stack.md, check 7): K-UI's record path (build_proof with round 1's rules and the
 * data-word bit, as docs/evidence/cdda-unreal-round-1/rec.c) on one program, writing the 1,024-byte record for
 * lease_ut.py. The owner's program is read in place; the record stays in scratch. usage: rec_wire STARTUP OUT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/sha256_prefix.h"
int main(int argc,char **argv) {
    if(argc!=3) return 2;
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
    bool proof=true;
    bool ok=kui_vmu_native_resolution_cache_build_proof(image,n,load,wire,sizeof(wire),r,&marks,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof);
    printf("bytes %ld extent %zu ok %d proof %d heap family %u layout %u begin %08x bytes %08x\n",length,n,ok,proof,
        r->heap.family,r->heap.layout,r->call.entry_begin,r->call.entry_bytes);
    if(!ok) return 1;
    FILE *out=fopen(argv[2],"wb");
    if(!out || fwrite(wire,1,sizeof(wire),out)!=sizeof(wire) || fclose(out)) return 1;
    return 0;
}
