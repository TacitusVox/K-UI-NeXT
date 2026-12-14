/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds, round 1, step 0 (host only; docs/cdda-f1-later-round-1-spec.md 5): F-1's review, check 3
 * (the start order). The F-1 study's route_at_call.c, taught the prototype's zero-tail selection (spec 3.6):
 * given the record (WIRE), the image is cut to the prefix it names where the extent proof gave the whole file
 * and kui_vmu_native_program_zero_tail() holds, as the stage's relay cuts exec_bytes before its hooks run.
 * The rest is the study's: the reader stage's SDK SCI route admission (its phase 0xA), as the stage calls it
 * at the game's start-up heap call, on the start-up model's memory at that call. Production code:
 * src/core/native_sdk_sci_route.c, unchanged. The image is the live program in the model's RAM over the
 * executable; the digest is the file's over it; the callback is a stand-in inside the range the code checks.
 * usage: route_at_call RAM_DUMP PROGRAM_FILE VBR SR WIRE   (hex VBR and SR as the model had them) */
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
    if(argc<6)return 2;
    ram=malloc(0x1000000u);FILE *f=fopen(argv[1],"rb");if(!f||fread(ram,1,0x1000000u,f)!=0x1000000u)return 2;fclose(f);
    uint32_t vbr=(uint32_t)strtoul(argv[3],0,16),sr=(uint32_t)strtoul(argv[4],0,16);
    unsigned char *file=malloc(0x1000000u);f=fopen(argv[2],"rb");if(!f)return 2;size_t bytes=fread(file,1,0x1000000u-0x10000u,f);fclose(f);
    size_t extent=bytes;bool extent_ok=kui_vmu_native_program_extent(file,bytes,0x8c010000u,&extent);if(!extent_ok)extent=bytes;
    unsigned char wire[28];f=fopen(argv[5],"rb");if(!f||fread(wire,1,sizeof wire,f)!=sizeof wire)return 2;fclose(f);
    const uint32_t named=(uint32_t)wire[24]|(uint32_t)wire[25]<<8|(uint32_t)wire[26]<<16|(uint32_t)wire[27]<<24;
    bool tail=false;
    if(extent==bytes&&named<extent&&kui_vmu_native_program_zero_tail(file,bytes,0x8c010000u,named)){extent=named;tail=true;}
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
    printf("{\"zero_tail\":%s,\"result\":%d,\"structural\":%d,\"extent\":%zu,\"extent_ok\":%s,\"vbr\":\"%08x\",\"plan_vbr\":\"%08x\",\"common\":\"%08x\",\"eri_slot\":\"%08x\",\"previous\":\"%08x\","
           "\"live_image_equals_file\":%s}\n",tail?"true":"false",result,structural,extent,extent_ok?"true":"false",vbr,plan.vbr,plan.common,plan.eri_slot,plan.previous,
           memcmp(ram+0x10000u,file,extent)?"false":"true");
    return 0;
}
