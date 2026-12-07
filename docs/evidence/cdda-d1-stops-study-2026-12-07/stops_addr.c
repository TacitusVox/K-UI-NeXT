/* Stops study (docs/cdda-d1-stops-study.md): for one startup program, the addresses the corpus counter needs, as
 * K-UI's own proofs find them in the D-1 source (switch KUI_NATIVE_LAYOUT_RULES on): the controller driver, its
 * layout with the rules, the heap proof and its call, and whether K-UI builds a record. Prints addresses and
 * flags only, never program bytes. usage: stops_addr STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/sha256_prefix.h"
static const char *tf(bool b) {return b?"true":"false";}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    bool extent=kui_vmu_native_program_extent(image,(size_t)length,load,&selected);
    size_t n=extent?selected:(size_t)length;
    printf("{\"bytes\":%ld,\"extent\":%zu",length,n);
    struct kui_vmu_native_discovery d;memset(&d,0,sizeof(d));
    int dr=(int)kui_vmu_native_discover(image,n,load,&d);
    printf(",\"driver\":%d",dr);
    if(dr==1) printf(",\"family\":%u,\"submit\":%u,\"resume\":%u,\"drv_init\":%u,\"manager\":%u,\"consumer\":%u,"
        "\"gate\":%u,\"ready\":%u,\"completion_call\":%u,\"completion_slot\":%u",d.family,d.submit,d.resume,
        d.initializer,d.manager_cell,d.consumer,d.gate,d.ready,d.completion_call,d.completion_slot);
    struct kui_vmu_native_discovery rd;struct kui_vmu_native_layout rl;uint32_t rule=0u;
    memset(&rd,0,sizeof(rd));memset(&rl,0,sizeof(rl));
    bool lay=dr==1 && kui_vmu_native_discover_layout_rules(image,n,load,&rd,&rl,NULL,true,&rule);
    printf(",\"layout\":%s,\"layout_rule\":%u",tf(lay),rule);
    if(lay) printf(",\"lay_init\":%u,\"lay_wrapper\":%u,\"lay_call\":%u",rl.initializer,rl.initializer_wrapper,
        rl.initializer_call);
    struct kui_vmu_native_heap heap;memset(&heap,0,sizeof(heap));
    int hr=(int)kui_vmu_native_heap_discover(image,n,load,&heap);
    printf(",\"heap\":%d",hr);
    if(hr==1) {
        printf(",\"heap_family\":%u,\"heap_init\":%u,\"heap_slot\":%u,\"heap_target\":%u,\"heap_alloc\":%u,"
            "\"heap_release\":%u",heap.family,heap.initializer,heap.initializer_slot,heap.initializer_target,
            heap.allocate,heap.release);
        struct kui_vmu_native_heap_call c;memset(&c,0,sizeof(c));
        bool call=heap.initializer_slot?kui_vmu_native_heap_call_discover(image,n,&heap,&c):
            (dr==1 && kui_vmu_native_heap_fixed_plan(image,n,d.image_sha256,&heap,&c,NULL));
        printf(",\"call\":%s",tf(call));
        if(call) printf(",\"call_load\":%u,\"call_at\":%u,\"call_pr\":%u,\"pool\":%u,\"pool_bytes\":%u",c.load,c.call,
            c.return_pr,c.entry_begin,c.entry_bytes);
    }
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    bool proof=false;uint32_t layout_rule=0u;
    bool ok=kui_vmu_native_resolution_cache_build_layout(image,n,load,wire,sizeof(wire),r,&marks,
        0x3fu|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF,&proof,&layout_rule);
    printf(",\"record\":%s",tf(ok));
    if(ok) printf(",\"rec_heap_init\":%u,\"rec_slot\":%u,\"rec_call\":%u,\"rec_pool\":%u,\"rec_pool_bytes\":%u,"
        "\"rec_exit_family\":%u,\"rec_lay_call\":%u",r->heap.initializer,r->heap.initializer_slot,r->call.call,
        r->call.entry_begin,r->call.entry_bytes,r->exits.family,r->layout.initializer_call);
    printf("}\n");
    kui_sha256_prefix_free(&marks);free(r);free(image);
    return 0;
}
