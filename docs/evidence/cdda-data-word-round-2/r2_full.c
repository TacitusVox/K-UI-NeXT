/* Round 2 check (docs/cdda-data-word-proof.md, "Host checks", the owner's programs): K-UI's record path with the
 * production code as K-UI builds it, round 1's six rules, then the same call with the data-word proof's bit, as
 * K-UI's launch check makes it. Each record is replayed as the reader replays it. Prints flags, numbers, offsets
 * and digests only, never program bytes. usage: r2_full STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/sha256_prefix.h"
static void record(const char *name,bool ok,bool proof,const uint8_t *image,size_t n,uint32_t load,
    const uint8_t *wire,const struct kui_vmu_native_resolution *r) {
    printf(",\"%s\":{\"ok\":%s,\"proof\":%s",name,ok?"true":"false",proof?"true":"false");
    if(ok) {
        uint8_t digest[32];struct kui_vmu_native_resolution back;
        bool dig=kui_vmu_native_resolution_cache_record_digest(wire,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,digest);
        bool replay=dig && kui_vmu_native_resolution_cache_replay(image,n,load,wire,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,
            digest,&back) && !memcmp(&back,r,sizeof(back));
        printf(",\"family\":%u,\"count\":%u,\"entries\":[",r->exits.family,r->exits.count);
        for(unsigned i=0;i<r->exits.count;i++) printf("%s%u",i?",":"",r->exits.entries[i]-load);
        printf("],\"kind\":%u,\"replay\":%s,\"deferred\":%s,\"digest\":\"",
            (unsigned)(wire[20]|wire[21]<<8|wire[22]<<16|(unsigned)wire[23]<<24),replay?"true":"false",
            kui_vmu_native_deferred_maple_startup(r->driver.family,r->call.call,r->layout.initializer_call)?"true":"false");
        for(unsigned i=0;i<32;i++) printf("%02x",digest[i]);
        printf("\"");
    }
    printf("}");
}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    size_t n=kui_vmu_native_program_extent(image,(size_t)length,load,&selected)?selected:(size_t)length;
    printf("{\"bytes\":%ld,\"extent\":%zu",length,n);
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    memset(wire,0,sizeof(wire));
    bool ok=kui_vmu_native_resolution_cache_build_rules(image,n,load,wire,sizeof(wire),r,&marks,0x3fu);
    record("rules",ok,false,image,n,load,wire,r);
    bool proof=true;memset(wire,0,sizeof(wire));memset(r,0,sizeof(*r));
    ok=kui_vmu_native_resolution_cache_build_proof(image,n,load,wire,sizeof(wire),r,&marks,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof);
    record("proof",ok,proof,image,n,load,wire,r);
    kui_sha256_prefix_free(&marks);free(r);free(image);
    printf("}\n");
    return 0;
}
