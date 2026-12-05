/* Study tool (B2): what each candidate exit rule would admit. Includes the scratch prototype (make_proto.py) of the
 * production exit check. Prints flags, step codes and offsets only, never program bytes. usage: proto STARTUP */
#include "vmu_native_exit.c"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_heap.h"
#include <stdio.h>
#include <stdlib.h>
static void show(bool ok,const struct kui_vmu_native_exit *e,const uint8_t *image,size_t n,uint32_t load) {
    printf("{\"ok\":%s,\"reason\":%d,\"family\":%u,\"count\":%u,\"entries\":[",ok?"true":"false",ok?0:b2_reason,e->family,e->count);
    for(unsigned i=0;i<e->count;i++) printf("%s%u",i?",":"",e->entries[i]-load);
    printf("],\"thunk\":%u,\"pvr\":%u,\"early\":%u,\"loader\":%u,\"discounted\":%u,\"windows\":[",
        e->exec_thunk?e->exec_thunk-load:0u,b2_pvr,b2_early,b2_loader_kind,b2_discounted);
    for(unsigned i=0;i<b2_wn;i++)
        printf("%s[%u,%u,%s]",i?",":"",b2_w[i].begin-load,b2_w[i].bytes,
            kui_vmu_native_patch_no_interiors(image,n,load,&b2_w[i],1u)?"true":"false");
    printf("]}");
}
static void clear(void) {b2_reason=0;b2_pvr=b2_early=b2_loader_kind=b2_discounted=0;b2_wn=0;}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t bytes=(size_t)length,selected=0u;
    bool extent=kui_vmu_native_program_extent(image,bytes,load,&selected);
    size_t n=extent?selected:bytes;
    struct kui_vmu_native_discovery driver={0};struct kui_vmu_native_heap heap={0};
    int dr=kui_vmu_native_discover(image,n,load,&driver),hr=kui_vmu_native_heap_discover(image,n,load,&heap);
    static const unsigned masks[]={0u,1u,2u,4u,8u,16u,32u,68u,31u,63u,127u};
    printf("{\"hooks\":%s",dr==KUI_VMU_NATIVE_RESOLVED && hr==KUI_VMU_NATIVE_HEAP_FOUND?"true":"false");
    for(unsigned m=0;m<sizeof(masks)/sizeof(masks[0]);m++) {
        struct kui_vmu_native_exit e={0},g={0};
        b2_mode=masks[m];clear();bool plain=kui_vmu_native_exit_discover(image,n,load,&e);
        printf(",\"plain%u\":",masks[m]);show(plain,&e,image,n,load);
        if(dr==KUI_VMU_NATIVE_RESOLVED && hr==KUI_VMU_NATIVE_HEAP_FOUND) {
            const struct kui_vmu_native_patch_window w[3]={{driver.submit,12u},{heap.initializer,12u},{heap.release,20u}};
            clear();bool guarded=kui_vmu_native_exit_discover_guarded(image,n,load,w,3u,&g);
            printf(",\"guarded%u\":",masks[m]);show(guarded,&g,image,n,load);
        }
    }
    printf("}\n");
    return 0;
}
