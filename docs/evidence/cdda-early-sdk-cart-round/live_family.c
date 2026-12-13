/* SPDX-License-Identifier: GPL-3.0-only */
/* Early SDK CART fix, check 2 (host only): early_family() on the start-up model's memory at the start-up call,
 * with the source it is built from (src/core/native_sdk_sci_route.c included whole and unchanged; build with the
 * stage's KUI_NATIVE_SCI_EARLY_LOOP=1). Prints JSON: its answer on the file and on the live image, and the live
 * image's roles: the plain handler, the nesting handler it proved (0 if none), and the one both templates name.
 * usage: live_family RAM_DUMP PROGRAM_FILE */
#include <stdio.h>
#include <stdlib.h>
#include "../../../src/core/native_sdk_sci_route.c"
#include "kui/vmu_native_program.h"
int main(int argc,char **argv){
    if(argc<3)return 2;
    const uint32_t load=0x8c010000u;
    unsigned char *ram=malloc(0x1000000u);FILE *f=fopen(argv[1],"rb");if(!f||fread(ram,1,0x1000000u,f)!=0x1000000u)return 2;fclose(f);
    unsigned char *file=malloc(0x1000000u);f=fopen(argv[2],"rb");if(!f)return 2;size_t bytes=fread(file,1,0x1000000u-0x10000u,f);fclose(f);
    size_t extent=bytes;if(!kui_vmu_native_program_extent(file,bytes,load,&extent))extent=bytes;
    struct early_family ef,el;memset(&ef,0,sizeof ef);memset(&el,0,sizeof el);
    int rf=early_family(file,extent,load,&ef),rl=early_family(ram+0x10000u,extent,load,&el);
    printf("{\"early_family_file\":%d,\"early_family_live\":%d,\"live_common\":\"%08x\",\"live_nesting\":\"%08x\","
        "\"live_selected\":\"%08x\",\"selected_is_nesting\":%s}\n",rf,rl,el.common,el.nesting,el.selected,
        rl==1&&el.nesting&&el.selected==el.nesting?"true":"false");
    return 0;
}
