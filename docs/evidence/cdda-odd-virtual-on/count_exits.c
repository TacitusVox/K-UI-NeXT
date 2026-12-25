/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's exit passes on each program, in the builder's order, with the windows of a fixed arena (the submit alone) and,
 * where the SDK pool is found, with today's pool windows. The new pass (h) is asked everywhere the others refuse.
 * usage: count_exits RULE_BITS(hex) < "ID<TAB>PATH" lines. Prints families and answers only. */
#include "vmu_native_resolution_cache.c"
#include <stdio.h>
#include <stdlib.h>
static void ask(const uint8_t *p,size_t n,const struct kui_vmu_native_patch_window *w,size_t c,uint32_t bits,
    const uint8_t sha[32],char *o) {
    const uint32_t load=UINT32_C(0x8c010000);struct kui_vmu_native_exit e;
    if(kui_vmu_native_exit_discover_guarded(p,n,load,w,c,&e)) {sprintf(o,"today:%u",(unsigned)e.family);return;}
    if(kui_vmu_native_exit_discover_rules(p,n,load,w,c,bits,&e)) {sprintf(o,"rules:%u",(unsigned)e.family);return;}
    if(kui_vmu_native_exit_discover_proof(p,n,load,w,c,0u,&e)) {sprintf(o,"proof:%u",(unsigned)e.family);return;}
    if(kui_vmu_native_exit_discover_proof(p,n,load,w,c,bits,&e)) {sprintf(o,"proof+rules:%u",(unsigned)e.family);return;}
    if(kui_vmu_native_exit_discover_pair(p,n,load,w,c,bits,sha,&e)) {sprintf(o,"pair:%u",(unsigned)e.family);return;}
#if KUI_NATIVE_ISLAND_HALF
    if(kui_vmu_native_exit_discover_half(p,n,load,w,c,0u,&e)) {sprintf(o,"HALF:%u",(unsigned)e.family);return;}
    if(kui_vmu_native_exit_discover_half(p,n,load,w,c,bits,&e)) {sprintf(o,"HALF+rules:%u",(unsigned)e.family);return;}
#endif
    strcpy(o,"refused");
}
int main(int argc,char **argv) {
    const uint32_t bits=(uint32_t)strtoul(argv[1],NULL,16),load=UINT32_C(0x8c010000);(void)argc;
    static uint8_t image[16u<<20];char line[4096];
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;char *path=tab+1;path[strcspn(path,"\n")]=0;
        FILE *f=fopen(path,"rb");if(!f) return 3;
        size_t length=fread(image,1,sizeof(image),f),n=0u;fclose(f);
        if(!kui_vmu_native_program_extent(image,length,load,&n)) {printf("%s\tno extent\n",line);continue;}
        struct kui_vmu_native_resolution r;memset(&r,0,sizeof(r));uint32_t rule=0u;char a[32],b[32]="-",c[32];
        bool layout=kui_vmu_native_discover_layout_rules(image,n,load,&r.driver,&r.layout,NULL,
            KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED,&rule);
        struct kui_vmu_native_patch_window w[3]={{r.driver.submit,12u}};
        ask(image,n,w,layout?1u:0u,bits,r.driver.image_sha256,a);
        if(layout && kui_vmu_native_heap_discover(image,n,load,&r.heap)==1 && r.heap.initializer) {
            w[1]=(struct kui_vmu_native_patch_window){r.heap.initializer,12u};
            w[2]=(struct kui_vmu_native_patch_window){r.heap.release,20u};
            ask(image,n,w,3u,bits,r.driver.image_sha256,b);
        }
        ask(image,n,NULL,0u,bits,r.driver.image_sha256,c);
        printf("%s\tlayout %u\tarena %s\tpool %s\texits alone %s\n",line,(unsigned)layout,a,b,c);
    }
    return 0;
}
