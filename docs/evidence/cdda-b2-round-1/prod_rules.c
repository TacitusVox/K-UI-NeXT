/* Round 1 check (B2): the production record builder with K-UI's second pass, over one startup program.
 * The whole record path (build with the given rule bits, digest, replay) for rule sets: none, each rule's bit
 * alone, and all six. Prints flags, numbers, offsets and digests only, never program bytes.
 * usage: prod_rules STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/sha256_prefix.h"
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t bytes=(size_t)length,selected=0u;
    bool extent=kui_vmu_native_program_extent(image,bytes,load,&selected);
    size_t n=extent?selected:bytes;
    /* As K-UI's launch check: the whole file hashed once, the record built over the program's extent. */
    static struct kui_sha256_prefix source;uint8_t whole[32];
    kui_sha256_prefix_hash(&source,image,bytes,whole);
    static const unsigned rules[]={0u,1u,2u,4u,8u,16u,32u,63u};
    printf("{\"bytes\":%zu,\"extent\":%zu",bytes,n);
    for(unsigned v=0;v<sizeof(rules)/sizeof(rules[0]);v++) {
        static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
        struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r)),*back=calloc(1,sizeof(*back));
        uint8_t *digest=calloc(1,32);
        memset(wire,0,sizeof(wire));
        bool ok=kui_vmu_native_resolution_cache_build_rules(image,n,load,wire,sizeof(wire),r,&source,rules[v]);
        printf(",\"r%u\":{\"ok\":%s",rules[v],ok?"true":"false");
        if(ok) {
            bool dig=kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest);
            bool replay=dig && kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),digest,back) &&
                !memcmp(back,r,sizeof(*r));
            printf(",\"family\":%u,\"count\":%u,\"entries\":[",r->exits.family,r->exits.count);
            for(unsigned i=0;i<r->exits.count;i++) printf("%s%u",i?",":"",r->exits.entries[i]-load);
            printf("],\"thunk\":%u,\"kind\":%u,\"replay\":%s,\"digest\":\"",
                r->exits.exec_thunk && r->exits.family!=KUI_VMU_NATIVE_EXIT_TERMINAL_DISPATCH?r->exits.exec_thunk-load:0u,
                (unsigned)(wire[20]|wire[21]<<8|wire[22]<<16|(unsigned)wire[23]<<24),replay?"true":"false");
            for(unsigned i=0;i<32;i++) printf("%02x",digest[i]);
            printf("\",\"deferred\":%s",
                kui_vmu_native_deferred_maple_startup(r->driver.family,r->call.call,r->layout.initializer_call)?"true":"false");
        }
        printf("}");
        free(r);free(back);free(digest);
    }
    printf("}\n");
    return 0;
}
