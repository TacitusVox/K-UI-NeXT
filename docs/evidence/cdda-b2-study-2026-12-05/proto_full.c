/* Study tool (B2): the whole record path (discover, schema, encode, decode, replay) and K-UI's two pool rules, with
 * today's exit check first and then one second pass under the candidate rules, the result renumbered to the proposed
 * exit families 12-17. With -DB2_PROD it is the unchanged production code, for comparison. Prints flags, numbers,
 * offsets and digests only, never program bytes. usage: proto_full STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef B2_PROD
#define kui_vmu_native_exit_discover_guarded b2_inner_guarded
#include "vmu_native_exit.c"
#undef kui_vmu_native_exit_discover_guarded
bool kui_vmu_native_exit_discover_guarded(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,struct kui_vmu_native_exit *out);
static unsigned b2_rules,b2_used;
static void clear(void) {b2_reason=0;b2_pvr=b2_early=b2_loader_kind=b2_discounted=0;b2_wn=0;}
/* Rule bits: 1 PVR pair alone; 2 PVR pair with the ordinary loader; 4 early pair with the ordinary loader (64: held to
 * family 1's standard, no whole-body closure); 8 PVR pair, compact loader and the firmware check body; 16 one pool word
 * of the PVR loader's own closed body; 32 the ordinary loader's 0xffff fill. Exactly one rule may carry a result. */
bool kui_vmu_native_exit_discover_guarded(const void *image,size_t bytes,uint32_t load,
    const struct kui_vmu_native_patch_window *additional,size_t count,struct kui_vmu_native_exit *out) {
    b2_mode=0u;b2_used=0u;
    if(b2_inner_guarded(image,bytes,load,additional,count,out)) return true;
    if(!b2_rules) return false;
    struct kui_vmu_native_exit e;
    b2_mode=b2_rules;clear();
    bool ok=b2_inner_guarded(image,bytes,load,additional,count,&e);
    b2_mode=0u;
    if(!ok) return false;
    const uint8_t *p=image;unsigned rule=0u,family=0u;
    uint32_t loader=e.count>=3u?e.entries[2]-load:0u;
    if(b2_early) {
        if(b2_loader_kind==KUI_VMU_NATIVE_EXIT_FAMILY && e.family==KUI_VMU_NATIVE_EXIT_EARLY_COMPACT && e.count==3u &&
           !b2_discounted && !u16(p+loader+114u)) {rule=4u;family=KUI_VMU_NATIVE_EXIT_EARLY_LOADER;}
    } else if(e.family==KUI_VMU_NATIVE_EXIT_PAIR_ONLY && e.count==2u && b2_pvr && !b2_discounted) {
        rule=1u;family=KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY;
    } else if(e.family==103u && e.count==4u && b2_pvr && !b2_discounted) {
        rule=8u;family=KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE;
    } else if(e.family==KUI_VMU_NATIVE_EXIT_FAMILY && e.count==3u && b2_pvr && !b2_discounted && !u16(p+loader+114u)) {
        rule=2u;family=KUI_VMU_NATIVE_EXIT_PVR_PAIR_LOADER;
    } else if(e.family==KUI_VMU_NATIVE_EXIT_FAMILY && e.count==3u && !b2_pvr && !b2_discounted &&
              u16(p+loader+114u)==UINT16_C(0xffff)) {
        rule=32u;family=KUI_VMU_NATIVE_EXIT_FAMILY_FILL;
    } else if(e.family==KUI_VMU_NATIVE_EXIT_PVR_CLEAR && e.count==3u && b2_pvr && b2_discounted==1u &&
              !u16(p+loader+122u)) {
        rule=16u;family=KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL;
    }
    if(!rule || !(b2_rules&rule)) return false;
    e.family=family;*out=e;b2_used=rule;return true;
}
#else
#include "kui/vmu_native_exit.h"
static unsigned b2_rules,b2_used;
#endif
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
static bool pool_small(uint32_t lease,const struct kui_vmu_native_resolution *r) {   /* games_native_cache.inc */
    return r->heap.family!=KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot &&
        lease && lease<=UINT32_MAX-32u && r->call.entry_bytes/4u<lease+32u;
}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t bytes=(size_t)length,selected=0u;
    b2_rules=0u;
    bool extent=kui_vmu_native_program_extent(image,bytes,load,&selected);
    size_t n=extent?selected:bytes;
#ifdef B2_PROD
    static const unsigned rules[]={0u};
#elif defined(B2_SINGLE)
    /* Each rule's bit alone (4: rule c with the whole-body closure, 68: without), then all six both ways. */
    static const unsigned rules[]={0u,1u,2u,4u,68u,8u,16u,32u,63u,127u};
#else
    static const unsigned rules[]={0u,63u,127u};
#endif
    printf("{\"bytes\":%zu,\"extent\":%zu",bytes,n);
    for(unsigned v=0;v<sizeof(rules)/sizeof(rules[0]);v++) {
        static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
        struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r)),*back=calloc(1,sizeof(*back));
        uint8_t *digest=calloc(1,32),*kept=calloc(1,32);
        memset(wire,0,sizeof(wire));
        b2_rules=rules[v];
        bool ok=kui_vmu_native_resolution_cache_build(image,n,load,wire,sizeof(wire),r);
        unsigned used=b2_used;
        printf(",\"r%u\":{\"ok\":%s",rules[v],ok?"true":"false");
        if(ok) {
            bool dig=kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest);
            memcpy(kept,digest,32);
            bool replay=dig && kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),kept,back) &&
                !memcmp(back,r,sizeof(*r));
            b2_rules=0u;memset(back,0,sizeof(*back));
            bool replay0=dig && kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),kept,back) &&
                !memcmp(back,r,sizeof(*r));
            printf(",\"used\":%u,\"family\":%u,\"count\":%u,\"entries\":[",used,r->exits.family,r->exits.count);
            for(unsigned i=0;i<r->exits.count;i++) printf("%s%u",i?",":"",r->exits.entries[i]-load);
            printf("],\"thunk\":%u,\"kind\":%u,\"replay\":%s,\"replay0\":%s,\"digest\":\"",
                r->exits.exec_thunk && r->exits.family!=KUI_VMU_NATIVE_EXIT_TERMINAL_DISPATCH?r->exits.exec_thunk-load:0u,
                (unsigned)(wire[20]|wire[21]<<8|wire[22]<<16|(unsigned)wire[23]<<24),
                replay?"true":"false",replay0?"true":"false");
            for(unsigned i=0;i<32;i++) printf("%02x",kept[i]);
            printf("\",\"driver\":%u,\"heap\":%u,\"slot\":%s,\"tail\":%s,\"deferred\":%s,\"pool\":[%u,%u],"
                   "\"overlap\":%s,\"small\":%s",r->driver.family,r->heap.family,
                r->heap.initializer_slot?"true":"false",
                kui_vmu_native_heap_call_is_tail(&r->heap,&r->call)?"true":"false",
                kui_vmu_native_deferred_maple_startup(r->driver.family,r->call.call,r->layout.initializer_call)?"true":"false",
                r->call.entry_begin,r->call.entry_bytes,
                kui_vmu_native_pool_overlaps_program(r)?"true":"false",
                pool_small(UINT32_C(0x47000),r)?"true":"false");
        }
        printf("}");
        free(r);free(back);free(digest);free(kept);
    }
    printf("}\n");
    return 0;
}
