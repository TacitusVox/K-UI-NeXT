/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 study (host only): the reader stage's SDK SCI route admission (its phase 0xA), as the stage calls it
 * at the game's start-up heap call, run on the start-up model's memory at that call. Production code:
 * src/core/native_sdk_sci_route.c, unchanged. The image is the live program in the model's RAM, as the stage
 * reads it, over the program's extent (the stage cuts its image to kui_vmu_native_program_extent's answer before
 * its hooks run); the digest is the file's over that extent; the callback is a stand-in inside the range the
 * code checks (it is range-checked and carried into the plan, nothing else).
 * usage: route_at_call RAM_DUMP PROGRAM_FILE VBR SR   (hex VBR and SR as the model had them) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_sdk_sci_route.h"
#include "kui/hash.h"
#include "kui/vmu_native_program.h"
static unsigned char *ram;
static bool rd(void *context,uint32_t address,uint32_t *out){
    (void)context;uint32_t p=address&0x1fffffffu;
    if(p<0x0c000000u||p>0x0cfffffcu)return false;
    memcpy(out,ram+(p-0x0c000000u),4);return true;
}
int main(int argc,char **argv){
    if(argc<5)return 2;
    ram=malloc(0x1000000u);FILE *f=fopen(argv[1],"rb");if(!f||fread(ram,1,0x1000000u,f)!=0x1000000u)return 2;fclose(f);
    uint32_t vbr=(uint32_t)strtoul(argv[3],0,16),sr=(uint32_t)strtoul(argv[4],0,16);
    unsigned char *file=malloc(0x1000000u);f=fopen(argv[2],"rb");if(!f)return 2;size_t bytes=fread(file,1,0x1000000u-0x10000u,f);fclose(f);
    size_t extent=bytes;bool extent_ok=kui_vmu_native_program_extent(file,bytes,0x8c010000u,&extent);if(!extent_ok)extent=bytes;
    uint8_t digest[32];struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,file,extent);kui_sha256_digest(&h,digest);
    /* The stage runs this bind with interrupts masked: MD and IMASK 15 are its own state. */
    uint32_t stage_sr=sr|0x400000f0u;
    const uint32_t callback=0x8c004100u;
    struct kui_native_sdk_sci_route_plan plan;
    int exact=kui_native_sdk_sci_route_admit(ram+0x10000u,extent,0x8c010000u,digest,vbr,stage_sr,callback,rd,NULL,&plan);
    int result=exact,structural=0;
    if(exact==0){structural=1;result=kui_native_sdk_sci_route_discover(ram+0x10000u,extent,0x8c010000u,vbr,stage_sr,callback,rd,NULL,&plan);}
    /* The same structural discovery on the file's own bytes with the same live reads: -1 here and 1 above
     * would mean the program changed its own code before the call. */
    printf("{\"result\":%d,\"structural\":%d,\"extent\":%zu,\"extent_ok\":%s,\"vbr\":\"%08x\",\"plan_vbr\":\"%08x\",\"common\":\"%08x\",\"eri_slot\":\"%08x\",\"previous\":\"%08x\","
           "\"live_image_equals_file\":%s}\n",result,structural,extent,extent_ok?"true":"false",vbr,plan.vbr,plan.common,plan.eri_slot,plan.previous,
           memcmp(ram+0x10000u,file,extent)?"false":"true");
    return 0;
}
