/* SPDX-License-Identifier: GPL-3.0-only */
/* Shutokou Battle trial (cause 7): the launch record that the planned K-UI builds, and its replay by the code the reader's
 * stage links. usage: replay build PROGRAM WIRE   (K-UI's switches, KUI_NATIVE_TWIN_START=1)
 *                     replay check PROGRAM WIRE   (the reader stage's switches)
 * Prints addresses, families and answers only. */
#include "vmu_native_resolution_cache.c"
#include "kui/sha256_prefix.h"
#include <stdio.h>
#include <stdlib.h>
static void hex(const char *name,const uint8_t *p) {
    printf("%s ",name);for(unsigned i=0;i<32u;i++) printf("%02x",p[i]);printf("\n");
}
static void show(const struct kui_vmu_native_resolution *r) {
    printf("driver family %u submit %08X resume %08X | heap family %u slot %08X initializer %08X release %08X | "
           "call %08X load %08X return %08X pool %08X+%08X | exits family %u count %u\n",
        (unsigned)r->driver.family,(unsigned)r->driver.submit,(unsigned)r->driver.resume,(unsigned)r->heap.family,
        (unsigned)r->heap.initializer_slot,(unsigned)r->heap.initializer_target,(unsigned)r->heap.release,
        (unsigned)r->call.call,(unsigned)r->call.load,(unsigned)r->call.return_pr,(unsigned)r->call.entry_begin,
        (unsigned)r->call.entry_bytes,(unsigned)r->exits.family,(unsigned)r->exits.count);
}
int main(int argc,char **argv) {
    static uint8_t image[16u<<20],wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],digest[32],want[32];
    if(argc!=4) return 2;
    FILE *f=fopen(argv[2],"rb");if(!f) return 3;
    const size_t n=fread(image,1,sizeof(image),f);fclose(f);
    struct kui_vmu_native_resolution r;
#if KUI_NATIVE_EXIT_RULES && KUI_NATIVE_EARLY_SDK_DISCOVERY
    if(!strcmp(argv[1],"build")) {
        const uint32_t rules=(uint32_t)strtoul(getenv("RULES"),NULL,0);
        struct kui_sha256_prefix source={0};kui_sha256_prefix_hash(&source,image,n,digest);
        bool proof=false;uint32_t rule=0u;
        if(!kui_vmu_native_resolution_cache_build_heap(image,n,UINT32_C(0x8c010000),wire,sizeof(wire),&r,&source,rules,
           &proof,&rule,false)) {printf("no record\n");return 1;}
        f=fopen(argv[3],"wb");if(!f || fwrite(wire,1,sizeof(wire),f)!=sizeof(wire)) return 3;fclose(f);
        hash(wire,sizeof(wire),digest);hex("record's bytes, SHA-256:",digest);show(&r);return 0;
    }
#endif
    f=fopen(argv[3],"rb");if(!f || fread(wire,1,sizeof(wire),f)!=sizeof(wire)) return 3;fclose(f);
    memcpy(want,wire+CACHE_DIGEST_OFFSET,32u);
    if(!kui_vmu_native_resolution_cache_replay(image,n,UINT32_C(0x8c010000),wire,sizeof(wire),want,&r)) {
        printf("replay: refused\n");return 1;
    }
    printf("replay: accepted\n");show(&r);
    /* one changed byte of the program, or of the record, must be refused */
    image[0x278]^=1u;
    printf("one changed program byte: %s\n",kui_vmu_native_resolution_cache_replay(image,n,UINT32_C(0x8c010000),wire,
        sizeof(wire),want,&r)?"ACCEPTED":"refused");
    image[0x278]^=1u;wire[40]^=1u;
    printf("one changed record byte: %s\n",kui_vmu_native_resolution_cache_replay(image,n,UINT32_C(0x8c010000),wire,
        sizeof(wire),want,&r)?"ACCEPTED":"refused");
    return 0;
}
