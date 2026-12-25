/* SPDX-License-Identifier: GPL-3.0-only */
/* Looney Tunes round A, step 0: the layout and exit K-UI's checks find on a program, with the scratch rules D13
 * and E2 compiled in or not (build_probe.sh). Prints addresses only: the layout rule pass (D12 and unaligned bits)
 * and its fields, then the bare exit check and the rules call (0x37FF, as ge_gates). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_exit.h"
int main(int argc,char **argv) {
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char *img=malloc(n);if(fread(img,1,n,f)!=(size_t)n) return 2;fclose(f);
    const uint32_t load=0x8c010000u;
    struct kui_vmu_native_discovery rd;struct kui_vmu_native_layout rl;uint32_t rule=0;
    memset(&rd,0,sizeof rd);memset(&rl,0,sizeof rl);
    bool lay=kui_vmu_native_discover_layout_rules(img,n,load,&rd,&rl,NULL,
        KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED,&rule);
    printf("bytes %ld layout %s rule %u",n,lay?"found":"refused",rule);
    if(lay) printf(" initializer %08x wrapper %08x call %08x rx_slot %08x tx_slot %08x rx %08x tx %08x rx_base %08x tx_base %08x",
        rl.initializer,rl.initializer_wrapper,rl.initializer_call,rl.input_array,rl.index_array,
        rl.input_values[0],rl.indices[0],rl.rx_base,rl.tx_base);
    printf("\n");
    struct kui_vmu_native_exit e;memset(&e,0,sizeof e);
    bool ex=kui_vmu_native_exit_discover(img,n,load,&e);
    printf("exit_bare %s",ex?"found":"refused");
    if(ex) printf(" family %u",e.family);
    printf("\n");
    memset(&e,0,sizeof e);
    bool er=kui_vmu_native_exit_discover_rules(img,n,load,NULL,0,0x37ffu,&e);
    printf("exit_rules %s",er?"found":"refused");
    if(er) printf(" family %u count %u entries %08x %08x %08x %08x bios_vector_literal %08x cleanup %08x image_bytes %u",
        e.family,e.count,e.entries[0],e.entries[1],e.entries[2],e.entries[3],e.bios_vector_literal,e.cleanup,e.image_bytes);
    printf("\n");
    free(img);return 0;
}
