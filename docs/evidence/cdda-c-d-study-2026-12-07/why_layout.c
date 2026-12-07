/* C/D study tool: where the layout proof stops for one program (max line reached
 * in each path of a traced copy of vmu_native_layout.c). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
extern int kui_dbg_v,kui_dbg_u,kui_dbg_l;extern unsigned kui_dbg_found_u,kui_dbg_rx,kui_dbg_tx,kui_dbg_upper_u,kui_dbg_upper_v,kui_dbg_wrap_u,kui_dbg_wrap_v;
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char *p=malloc((size_t)n);if(fread(p,1,(size_t)n,f)!=(size_t)n) return 2;fclose(f);
    struct kui_vmu_native_discovery d;memset(&d,0,sizeof d);
    int r=(int)kui_vmu_native_discover(p,(size_t)n,0x8c010000u,&d);
    printf("{\"driver\":%d",r);
    if(r==1) {
        struct kui_vmu_native_layout l;
        bool ok=kui_vmu_native_layout_discover(p,(size_t)n,&d,&l);
        printf(",\"family\":%u,\"initializer\":%u,\"layout\":%s,\"v\":%d,\"u\":%d,\"l\":%d",d.family,d.initializer,ok?"true":"false",kui_dbg_v,kui_dbg_u,kui_dbg_l);
        printf(",\"upper_u\":%u,\"upper_v\":%u,\"wrap_u\":%u,\"wrap_v\":%u,\"lock\":%u",kui_dbg_upper_u,kui_dbg_upper_v,kui_dbg_wrap_u,kui_dbg_wrap_v,d.lock_cell);
        printf(",\"found_u\":%u,\"rx\":%u,\"tx\":%u",kui_dbg_found_u,kui_dbg_rx,kui_dbg_tx);
    }
    printf("}\n");
    return 0;
}
