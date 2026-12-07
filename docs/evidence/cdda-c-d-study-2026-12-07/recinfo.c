/* C/D study: the record's heap and call fields for one program (addresses only). usage: recinfo STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/sha256_prefix.h"
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long L=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *im=malloc((size_t)L);if(fread(im,1,(size_t)L,f)!=(size_t)L)return 2;fclose(f);
    const uint32_t load=UINT32_C(0x8c010000);size_t sel=0;
    size_t n=kui_vmu_native_program_extent(im,(size_t)L,load,&sel)?sel:(size_t)L;
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));struct kui_sha256_prefix m={0};uint8_t w[32];
    kui_sha256_prefix_hash(&m,im,n,w);bool proof=false;
    bool ok=kui_vmu_native_resolution_cache_build_proof(im,n,load,wire,sizeof(wire),r,&m,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof);
    if(!ok){puts("no record");return 1;}
    printf("heap family %u layout %u initializer %08X slot %08X target %08X allocate %08X release %08X\n",
        r->heap.family,r->heap.layout,r->heap.initializer,r->heap.initializer_slot,r->heap.initializer_target,
        r->heap.allocate,r->heap.release);
    printf("cells: dispatch %08X table %08X sentinel %08X cursor %08X begin %08X bytes %08X begin_copy %08X\n",
        r->heap.dispatch_cell,r->heap.dispatch_table,r->heap.sentinel,r->heap.cursor_cell,r->heap.begin_cell,
        r->heap.bytes_cell,r->heap.begin_copy_cell);
    printf("call load %08X call %08X return %08X pool %08X bytes %u\n",r->call.load,r->call.call,r->call.return_pr,
        r->call.entry_begin,r->call.entry_bytes);
    printf("driver family %u submit %08X  layout initializer_call %08X\n",r->driver.family,r->driver.submit,
        r->layout.initializer_call);
    return 0;
}
