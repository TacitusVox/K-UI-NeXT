/* SPDX-License-Identifier: GPL-3.0-only */
/* Host only. Writes the record K-UI's launch check builds for one program (1024 bytes, then the 32-byte pin),
 * from the K-UI tree it is compiled in; prints the pin. No program bytes are printed.
 * usage: trial_record PROGRAM RULES(hex) OUT */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/hash.h"
#include "kui/sha256_prefix.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
int main(int argc,char **argv) {
    if(argc!=4) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    fseek(f,0,SEEK_END);long l=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char *image=malloc((size_t)l+4u);
    if(!image || fread(image,1,(size_t)l,f)!=(size_t)l) return 2;
    fclose(f);
    size_t n=0;const uint32_t load=UINT32_C(0x8c010000);
    if(!kui_vmu_native_program_extent(image,(size_t)l,load,&n)) {puts("extent refused");return 1;}
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    static unsigned char wire[1024];unsigned char pin[32],whole[32];
    struct kui_sha256_prefix marks={0};kui_sha256_prefix_hash(&marks,image,n,whole);
    bool proof=false;uint32_t rule=0;
    bool ok=kui_vmu_native_resolution_cache_build_heap(image,n,load,wire,sizeof(wire),r,&marks,
        (uint32_t)strtoul(argv[2],NULL,16)|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_START_ROWS|
        KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107,
        &proof,&rule,true);
    if(!ok) {puts("record refused");return 1;}
    struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,wire,sizeof(wire));kui_sha256_digest(&h,pin);
    printf("record ");for(unsigned i=0;i<32u;i++) printf("%02x",pin[i]);
    printf(" exit family %u layout rule %u\n",r->exits.family,rule);
    f=fopen(argv[3],"wb");if(!f) return 2;
    fwrite(wire,1,sizeof(wire),f);fwrite(wire+992u,1,32u,f);fclose(f);return 0; /* the record carries its own pin */
}
