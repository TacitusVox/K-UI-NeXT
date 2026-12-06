/* Study tool (data-word proof): K-UI's whole record path with round 1's six rules, as K-UI f178e0bc09d5 runs it,
 * then (only where that fails) the same path again with the literal island proof behind the interior scanner;
 * each result is replayed as the reader replays it, with the proof off. Prints flags, numbers, offsets and digests
 * only, never program bytes. usage: dw_full STARTUP VARIANT... (variant: the proof's dw_on value, 0 = none) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/sha256_prefix.h"
extern unsigned dw_on;
extern struct dw_stats {unsigned calls,proved,scans,nodes,max_bytes,max_nodes,halfwords,mova,transfer[5],cycles;
    unsigned fail_shape,fail_pointer,fail_read,fail_branch,fail_unread,fail_limit,fail_window;} dw_stats;
static bool pool_small(uint32_t lease,const struct kui_vmu_native_resolution *r) {   /* games_native_cache.inc */
    return r->heap.family!=KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot &&
        lease && lease<=UINT32_MAX-32u && r->call.entry_bytes/4u<lease+32u;
}
static bool build(const uint8_t *image,size_t n,uint32_t load,uint8_t *wire,struct kui_vmu_native_resolution *r) {
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    bool ok=kui_vmu_native_resolution_cache_build_rules(image,n,load,wire,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,r,&marks,0x3fu);
    kui_sha256_prefix_free(&marks);return ok;
}
int main(int argc,char **argv) {
    if(argc<3) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t bytes=(size_t)length,selected=0u;
    dw_on=0u;
    bool extent=kui_vmu_native_program_extent(image,bytes,load,&selected);
    size_t n=extent?selected:bytes;
    printf("{\"bytes\":%zu,\"extent\":%zu",bytes,n);
    for(int v=2;v<argc;v++) {
        unsigned variant=(unsigned)strtoul(argv[v],0,0);
        static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
        struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r)),*back=calloc(1,sizeof(*back));
        uint8_t digest[32];
        memset(wire,0,sizeof(wire));memset(&dw_stats,0,sizeof(dw_stats));
        dw_on=0u;
        bool ok=build(image,n,load,wire,r),proof=false;
        if(!ok && variant) {
            dw_on=variant;memset(r,0,sizeof(*r));memset(wire,0,sizeof(wire));
            ok=proof=build(image,n,load,wire,r);
            dw_on=0u;
        }
        printf(",\"v%u\":{\"ok\":%s,\"proof\":%s,\"calls\":%u,\"proved\":%u,\"scans\":%u,\"fail\":[%u,%u,%u,%u,%u,%u,%u]",
            variant,ok?"true":"false",proof?"true":"false",dw_stats.calls,dw_stats.proved,dw_stats.scans,
            dw_stats.fail_shape,dw_stats.fail_pointer,dw_stats.fail_read,dw_stats.fail_branch,dw_stats.fail_unread,
            dw_stats.fail_limit,dw_stats.fail_window);
        if(dw_stats.proved)
            printf(",\"nodes\":%u,\"max_nodes\":%u,\"max_bytes\":%u,\"halfword_islands\":%u,\"mova\":%u,\"cycles\":%u,"
                   "\"transfer\":[%u,%u,%u,%u,%u]",dw_stats.nodes,dw_stats.max_nodes,dw_stats.max_bytes,
                   dw_stats.halfwords,dw_stats.mova,dw_stats.cycles,dw_stats.transfer[0],dw_stats.transfer[1],
                   dw_stats.transfer[2],dw_stats.transfer[3],dw_stats.transfer[4]);
        if(ok) {
            bool dig=kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest);
            bool replay=dig && kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),digest,back) &&
                !memcmp(back,r,sizeof(*r));
            printf(",\"family\":%u,\"count\":%u,\"entries\":[",r->exits.family,r->exits.count);
            for(unsigned i=0;i<r->exits.count;i++) printf("%s%u",i?",":"",r->exits.entries[i]-load);
            printf("],\"kind\":%u,\"replay\":%s,\"digest\":\"",
                (unsigned)(wire[20]|wire[21]<<8|wire[22]<<16|(unsigned)wire[23]<<24),replay?"true":"false");
            for(unsigned i=0;i<32;i++) printf("%02x",digest[i]);
            printf("\",\"driver\":%u,\"heap\":%u,\"slot\":%s,\"deferred\":%s,\"pool\":[%u,%u],\"overlap\":%s,\"small\":%s,"
                   "\"windows\":[%u,%u,%u]",r->driver.family,r->heap.family,r->heap.initializer_slot?"true":"false",
                kui_vmu_native_deferred_maple_startup(r->driver.family,r->call.call,r->layout.initializer_call)?"true":"false",
                r->call.entry_begin,r->call.entry_bytes,
                kui_vmu_native_pool_overlaps_program(r)?"true":"false",pool_small(UINT32_C(0x47000),r)?"true":"false",
                r->driver.submit-load,r->heap.initializer?r->heap.initializer-load:0u,r->heap.release?r->heap.release-load:0u);
        }
        printf("}");
        free(r);free(back);
    }
    printf("}\n");
    return 0;
}
