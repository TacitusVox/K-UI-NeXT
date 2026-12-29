/* SPDX-License-Identifier: GPL-3.0-only */
/* The record K-UI's builder makes for a program, with the flags of the pd 2.02 route.
 * usage: record PROGRAM FLAGS(hex) WIRE_OUT DIGEST_OUT */
#include "kui/hash.h"
#include "kui/sha256_prefix.h"
#include "kui/vmu_native_resolution_cache.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned char image[0xc00001];
static int put(const char *path,const void *data,size_t bytes) {
    FILE *f=fopen(path,"wb");
    return f && fwrite(data,1,bytes,f)==bytes && !fclose(f);
}
int main(int argc,char **argv) {
    if(argc!=5)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    const size_t n=fread(image,1,sizeof(image),f);fclose(f);
    struct kui_sha256_prefix marks={0};marks.source=image;marks.bytes=n;
    struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,image,n);kui_sha256_digest(&h,marks.whole);
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],digest[32];
    struct kui_vmu_native_resolution r;bool proof=false;uint32_t rule=0u;
    if(!kui_vmu_native_resolution_cache_build_heap(image,n,UINT32_C(0x8c010000),wire,sizeof(wire),&r,&marks,
        (uint32_t)strtoul(argv[2],NULL,16),&proof,&rule,true)) {puts("no record");return 1;}
    printf("driver family %u, heap %u, exits %u (%u), pool %08X + %08X, call %08X, return %08X, data-word proof %d, layout rule %u\n",
        r.driver.family,r.heap.family,r.exits.family,r.exits.count,r.call.entry_begin,r.call.entry_bytes,r.call.call,
        r.call.return_pr,proof,rule);
    return kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest) &&
        put(argv[3],wire,sizeof(wire)) && put(argv[4],digest,sizeof(digest))?0:1;
}
