/* SPDX-License-Identifier: GPL-3.0-only */
/* Early SDK round 1, check 5 (docs/cdda-early-sdk-spec.md 5): the stage's
 * install checks and patch (src/loader/vmu_native_passive_stage.inc, 8,1,
 * 9,3, the patch and 9,4) on one of the owner's programs, read in place.
 * The driver comes from the production discovery (pd 1.09's for family 4,
 * today's for families 1 to 3); the patch from the production encoder. The
 * stage's word arrays are copied here; check5.sh greps them in the stage.
 * The hook address is a stand-in (an even P1 address in the stage's area).
 * usage: install_run PROGRAM
 * Prints one JSON line: the family, submit, the checks and the patch
 * halfwords (the patch is the reader's own code, no program bytes). */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_patch.h"
#include "kui/vmu_native_program.h"
static uint16_t h(const uint8_t *p) {return (uint16_t)(p[0]|p[1]<<8);}
int main(int argc,char **argv) {
    if(argc<2)return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length+16u);if(!image || fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000),hook=UINT32_C(0x8ced5100);size_t selected=0u;
    size_t n=kui_vmu_native_program_extent(image,(size_t)length,load,&selected)?selected:(size_t)length;
    struct kui_vmu_native_discovery d;
    int r=kui_vmu_native_discover_pd109(image,n,load,&d,NULL);
    if(r!=KUI_VMU_NATIVE_RESOLVED) r=kui_vmu_native_discover(image,n,load,&d);
    printf("{\"discover\":%d",r);
    if(r!=KUI_VMU_NATIVE_RESOLVED) {printf("}\n");return 0;}
    const bool pd109=kui_vmu_native_pd109(d.family);
    const uint8_t *s=image+((d.submit&0x1fffffffu)-(load&0x1fffffffu));
    /* 8, 1 */
    const bool aligned=(d.submit&3u)==(pd109?2u:0u);
    /* 9, 3 */
    static const uint16_t original[6]={0x9028u,0x63e2u,0x023eu,0x12c6u,0x9029u,0x63e2u};
    static const uint16_t pd109_words[6]={0x904eu,0x63e2u,0x023eu,0x12d6u,0x904fu,0xe500u};
    bool words=true;
    for(unsigned i=0;i<6u;i++) words=words && h(s+2u*i)==(pd109?pd109_words:original)[i];
    if(pd109) words=words && h(s+0xa0u)==0x10ecu && h(s+0xaau)==0x0fd0u;
    /* The patch: the encoder for family 4, today's array for 1 to 3. */
    uint16_t patch[6]={0xd001u,0x402bu,0x0009u,0x0009u,(uint16_t)hook,(uint16_t)(hook>>16)};
    bool encoded=!pd109 || kui_vmu_native_patch_encode(d.submit,hook,patch);
    /* What the patch loads: MOV.L @(1,PC),R0 at S reads ((S+4)&~3)+4. */
    uint8_t copy[12];memcpy(copy,s,12u);
    for(unsigned i=0;i<6u;i++) {copy[2*i]=(uint8_t)patch[i];copy[2*i+1]=(uint8_t)(patch[i]>>8);}
    /* 9, 4: today's verify, the copy reads back as the patch. */
    bool verify=true;for(unsigned i=0;i<6u;i++) verify=verify && h(copy+2u*i)==patch[i];
    uint32_t lit=((d.submit+4u)&~3u)+4u-d.submit;
    uint32_t loaded=(uint32_t)h(copy+lit)|(uint32_t)h(copy+lit+2u)<<16;
    printf(",\"family\":%u,\"submit\":\"%08x\",\"aligned\":%s,\"words\":%s,\"encoded\":%s,\"verify\":%s,"
           "\"patch\":[\"%04x\",\"%04x\",\"%04x\",\"%04x\",\"%04x\",\"%04x\"],\"literal_at\":%u,\"loads_hook\":%s}\n",
           d.family,d.submit,aligned?"true":"false",words?"true":"false",encoded?"true":"false",verify?"true":"false",
           patch[0],patch[1],patch[2],patch[3],patch[4],patch[5],(unsigned)lit,loaded==hook?"true":"false");
    free(image);return 0;
}
