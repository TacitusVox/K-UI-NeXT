/* SPDX-License-Identifier: GPL-3.0-only */
/* The record K-UI's builder makes for RELEASE.BIN with round B1's route, replayed by the same codec; for record.sh.
 * usage: record PROGRAM FLAGS(hex) STATE_OUT
 *   STATE_OUT: the replayed record as the reader's stage holds it (struct kui_vmu_native_resolution). It names addresses
 *   and the program's SHA-256 and holds no byte of the program. */
#include "kui/hash.h"
#include "kui/sha256_prefix.h"
#include "kui/vmu_native_resolution_cache.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define LOAD UINT32_C(0x8c010000)
static unsigned char image[0xc00001];
int main(int argc,char **argv) {
    if(argc!=4)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    const size_t n=fread(image,1,sizeof(image),f);fclose(f);
    struct kui_sha256_prefix marks={0};marks.source=image;marks.bytes=n;
    struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,image,n);kui_sha256_digest(&h,marks.whole);
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],digest[32];
    static struct kui_vmu_native_resolution r,back;bool proof=false;uint32_t rule=0u;
    const uint32_t flags=(uint32_t)strtoul(argv[2],NULL,16);
    if(!kui_vmu_native_resolution_cache_build_heap(image,n,LOAD,wire,sizeof(wire),&r,&marks,flags,&proof,&rule,true)) {
        puts("no record");return 1;
    }
    printf("driver family %u, submit %08X, heap family %u, exits %u (%u), arena %08X + %08X, call %08X, literal %08X,"
        " return %08X, data-word proof %d, layout rule %u\n",r.driver.family,r.driver.submit,r.heap.family,r.exits.family,
        r.exits.count,r.call.entry_begin,r.call.entry_bytes,r.call.call,r.heap.initializer_slot,r.call.return_pr,proof,rule);
    if(!kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest) ||
       !kui_vmu_native_resolution_cache_replay(image,n,LOAD,wire,sizeof(wire),digest,&back) ||
       memcmp(&r,&back,sizeof(r))) {puts("the record does not replay");return 1;}
    f=fopen(argv[3],"wb");
    if(!f || fwrite(&back,1,sizeof(back),f)!=sizeof(back) || fclose(f))return 1;
    printf("replayed: the same %zu bytes\n",sizeof(back));return 0;
}
