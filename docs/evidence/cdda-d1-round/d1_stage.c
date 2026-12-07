/* Round D-1 (docs/cdda-groups-c-d-study.md, "Round D-1: the written spec"), host check 3: the stage's own
 * discovery as the reader builds it (KUI_ON_CONSOLE, no KUI_NATIVE_LAYOUT_RULES): the call the stage makes when
 * no record replays (src/loader/native_cold_discovery.inc, vmu_native_heap_probe_stage.c), over the program's
 * extent. Prints flags only. usage: d1_stage STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_program.h"
#if KUI_NATIVE_LAYOUT_RULES || !KUI_ON_CONSOLE
#error "The reader's build: KUI_ON_CONSOLE, without the layout rules"
#endif
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    size_t n=kui_vmu_native_program_extent(image,(size_t)length,load,&selected)?selected:(size_t)length;
    struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;
    int driver=(int)kui_vmu_native_discover(image,n,load,&d);
    bool layout=kui_vmu_native_discover_layout(image,n,load,&d,&l);
    printf("{\"extent\":%zu,\"driver\":%d,\"stage_layout\":%s}\n",n,driver,layout?"true":"false");
    free(image);return 0;
}
