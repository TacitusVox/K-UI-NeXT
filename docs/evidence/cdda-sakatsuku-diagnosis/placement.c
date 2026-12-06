/* Sakatsuku diagnosis (docs/cdda-sakatsuku-diagnosis.md). For one program: K-UI's record, built as K-UI f7ed1419c4bc
 * builds it (round 1's rules, then the data-word proof), the word the initializer slot holds in the loaded file, and
 * the CD music reader's own placement checks (src/core/vmu_native_stage_placement.c, compiled with the reader's
 * 0x47000-byte lease) against the reader's stage memory. Prints addresses, sizes and results only, never program
 * bytes. usage: placement STARTUP STAGE_BEGIN STAGE_END (hexadecimal) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/sha256_prefix.h"
_Static_assert(KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES==UINT32_C(0x47000),"the CD music reader's lease");
static int yes(bool b) {return b?'y':'n';}
int main(int argc,char **argv) {
    if(argc!=4) return 2;
    uint32_t stage=(uint32_t)strtoul(argv[2],NULL,16),stage_end=(uint32_t)strtoul(argv[3],NULL,16);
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
    bool proof=false;
    bool ok=kui_vmu_native_resolution_cache_build_proof(image,n,load,wire,sizeof(wire),r,&marks,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof);
    printf("file %ld bytes, program extent %zu (0x%zx), ends %08x\n",length,n,n,(unsigned)(load+n));
    printf("record %c, through the data-word proof %c\n",yes(ok),yes(proof));
    if(!ok) return 1;
    const struct kui_vmu_native_heap *h=&r->heap;const struct kui_vmu_native_heap_call *c=&r->call;
    printf("driver: family %u, SDK submit %08x\n",r->driver.family,r->driver.submit);
    printf("heap: family %u, layout %u, initializer %08x, slot %08x, target %08x, allocate %08x, release %08x\n",
        h->family,h->layout,h->initializer,h->initializer_slot,h->initializer_target,h->allocate,h->release);
    printf("heap: dispatch cell %08x, table %08x, sentinel %08x, cursor %08x, begin cell %08x, bytes cell %08x\n",
        h->dispatch_cell,h->dispatch_table,h->sentinel,h->cursor_cell,h->begin_cell,h->bytes_cell);
    printf("call: load %08x, call %08x, return %08x, pool begin %08x, bytes %08x (pool ends %08x)\n",
        c->load,c->call,c->return_pr,c->entry_begin,c->entry_bytes,c->entry_begin+c->entry_bytes);
    uint32_t at=h->initializer_slot-load,word=0u;
    if(h->initializer_slot>=load && at+4u<=n)
        word=(uint32_t)image[at]|(uint32_t)image[at+1]<<8|(uint32_t)image[at+2]<<16|(uint32_t)image[at+3]<<24;
    printf("slot %08x in the file (offset 0x%x) holds the record's target: %c\n",h->initializer_slot,at,
        yes(word==h->initializer_target));
    printf("K-UI: pool overlaps the program %c; pool too small for the lease %c\n",
        yes(kui_vmu_native_pool_overlaps_program(r)),
        yes(c->entry_bytes/4u<KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES+32u));
    uint32_t lease_end=c->entry_begin+KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES+64u;
    printf("reader stage %08x..%08x; bottom lease with its headers %08x..%08x\n",stage,stage_end,c->entry_begin,lease_end);
    printf("reader, bottom lease (the CD music reader's): allocation safe %c\n",
        yes(kui_vmu_native_stage_bottom_allocation_safe(h,(uint32_t)n,stage,stage_end,c->entry_begin,c->entry_bytes)));
    printf("reader, tail lease: allocation safe %c\n",
        yes(kui_vmu_native_stage_allocation_safe(h,(uint32_t)n,stage,stage_end,c->entry_begin,c->entry_bytes)));
    printf("the same, stage ending at the pool's start %08x: bottom %c, tail %c\n",c->entry_begin,
        yes(kui_vmu_native_stage_bottom_allocation_safe(h,(uint32_t)n,stage,c->entry_begin,c->entry_begin,c->entry_bytes)),
        yes(kui_vmu_native_stage_allocation_safe(h,(uint32_t)n,stage,c->entry_begin,c->entry_begin,c->entry_bytes)));
    printf("the same, stage ending 32 bytes past it: bottom %c\n",
        yes(kui_vmu_native_stage_bottom_allocation_safe(h,(uint32_t)n,stage,c->entry_begin+32u,c->entry_begin,c->entry_bytes)));
    kui_sha256_prefix_free(&marks);free(r);free(image);
    return 0;
}
