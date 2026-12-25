/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1's later kinds, round 3 (the late route bind), host only. The stage's SDK SCI route admission (its phase
 * 0xA: src/core/native_sdk_sci_route.c, unchanged), the image-only family proof (src/core/native_sdk_sci_family.c,
 * unchanged) and this study's late rule, run on dumps of the start-up model's RAM at chosen steps. The image is
 * the live program in the model's RAM, as the stage reads it, over EXTENT bytes (0: kui_vmu_native_program_extent's
 * answer; a zero-tail row's prefix otherwise); the digest is the file's over that extent; the callback is a
 * stand-in inside the range the code checks.
 *
 * The late rule is the prototype's own text (proto.patch: include/kui/native_sdk_sci_late.h,
 * kui_native_sdk_sci_late_rule and kui_native_sdk_sci_late_mark), as the auxiliary's front page would run it
 * (spec 3.5): with the record the stage would write at the FIRST dump (the heap call: the family proof's roles and
 * the mark of the source vector's fixed words in the image then), on the memory of the dump at hand. late_rule is
 * its result: 0 it holds; else the refusal (1 a record word, 2 a fixed word of the live copy differs from the
 * image's, with the word in bits 8 up, 3 the common word, 4 the mark). entries_default: both serial entries hold
 * the family's default, which the front page asks before the rule.
 *
 * Prints addresses, counts and results only; nothing of a program's bytes.
 * usage: late_probe PROGRAM_FILE EXTENT NAME=DUMP:VBR:SR [NAME=DUMP:VBR:SR ...]   (hex VBR and SR) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_sdk_sci_route.h"
#include "kui/native_sdk_sci_family.h"
#include "kui/hash.h"
#include "kui/vmu_native_program.h"
#define RAM_BYTES 0x1000000u
#define LOAD 0x8c010000u
static unsigned char *ram;
static bool rd(void *context,uint32_t address,uint32_t *out){
    (void)context;uint32_t p=address&0x1fffffffu;
    if(p<0x0c000000u||p>0x0cfffffcu)return false;
    memcpy(out,ram+(p-0x0c000000u),4);return true;
}
static uint32_t w(uint32_t address){uint32_t v=0;rd(NULL,address,&v);return v;}
/* The model's RAM read as the front page reads the game's memory: one 32-bit word. */
#define KUI_NATIVE_SDK_SCI_LATE_WORD(address) w(address)
#include "kui/native_sdk_sci_late.h"
int main(int argc,char **argv){
    if(argc<4)return 2;
    unsigned char *file=malloc(RAM_BYTES);FILE *f=fopen(argv[1],"rb");if(!f||!file)return 2;
    size_t bytes=fread(file,1,RAM_BYTES-0x10000u,f);fclose(f);
    size_t extent=(size_t)strtoul(argv[2],0,0);bool extent_ok=true;
    if(!extent){extent=bytes;extent_ok=kui_vmu_native_program_extent(file,bytes,LOAD,&extent);if(!extent_ok)extent=bytes;}
    if(extent>bytes)return 2;
    uint8_t digest[32];struct kui_sha256 h;kui_sha256_init(&h);kui_sha256_update(&h,file,extent);kui_sha256_digest(&h,digest);
    struct kui_native_sdk_sci_family on_file,first;memset(&first,0,sizeof(first));
    uint32_t record[KUI_NATIVE_SDK_SCI_LATE_WORDS];memset(record,0,sizeof(record));
    int file_family=kui_native_sdk_sci_family_find(file,extent,LOAD,&on_file);
    printf("{\"file_bytes\":%zu,\"extent\":%zu,\"extent_ok\":%s,\"file_family\":%d,\"vector\":\"%08x\",\"normal\":\"%08x\",\"fpu\":\"%08x\","
           "\"original\":\"%08x\",\"early\":%s,\"points\":{",bytes,extent,extent_ok?"true":"false",file_family,on_file.vector,
           on_file.normal,on_file.fpu,on_file.original,
           file_family==1&&(on_file.normal&0x1fffffffu)==(on_file.vector&0x1fffffffu)+0x34u?"true":"false");
    ram=malloc(RAM_BYTES);unsigned char *prev=malloc(RAM_BYTES);if(!ram||!prev)return 2;
    for(int a=3;a<argc;a++){
        char name[32],path[1000];unsigned vbr_in,sr_in;
        char *eq=strchr(argv[a],'='),*c2=strrchr(argv[a],':');if(!eq||!c2)return 2;
        *c2=0;char *c1=strrchr(argv[a],':');if(!c1)return 2;*c1=0;
        snprintf(name,sizeof(name),"%.*s",(int)(eq-argv[a]),argv[a]);snprintf(path,sizeof(path),"%s",eq+1);
        vbr_in=(unsigned)strtoul(c1+1,0,16);sr_in=(unsigned)strtoul(c2+1,0,16);
        if(a>3)memcpy(prev,ram,RAM_BYTES);
        f=fopen(path,"rb");if(!f||fread(ram,1,RAM_BYTES,f)!=RAM_BYTES)return 2;fclose(f);
        const uint32_t vbr=vbr_in,stage_sr=sr_in|0x400000f0u,callback=0x8c004100u;
        struct kui_native_sdk_sci_family here;struct kui_native_sdk_sci_route_plan plan;
        int family=kui_native_sdk_sci_family_find(ram+0x10000u,extent,LOAD,&here);
        if(a==3){
            first=here;
            /* the record as the stage would write it at the heap call */
            record[KUI_NATIVE_SDK_SCI_LATE_VECTOR]=first.vector;record[KUI_NATIVE_SDK_SCI_LATE_NORMAL]=first.normal;
            record[KUI_NATIVE_SDK_SCI_LATE_FPU]=first.fpu;record[KUI_NATIVE_SDK_SCI_LATE_ORIGINAL]=first.original;
            record[KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD]=KUI_NATIVE_SDK_SCI_LATE_MAGIC;
            record[KUI_NATIVE_SDK_SCI_LATE_MARK]=family==1?kui_native_sdk_sci_late_mark(first.vector,
                kui_native_sdk_sci_late_early(first.vector,first.normal)):0u;
        }
        int exact=kui_native_sdk_sci_route_admit(ram+0x10000u,extent,LOAD,digest,vbr,stage_sr,callback,rd,NULL,&plan);
        int discover=exact;
        if(exact==0)discover=kui_native_sdk_sci_route_discover(ram+0x10000u,extent,LOAD,vbr,stage_sr,callback,rd,NULL,&plan);
        /* how much of the image differs from the file here, and whether the template's words changed since the dump before */
        size_t differ=0,first_at=0,last_at=0;
        for(size_t i=0;i<extent;i++)if(ram[0x10000u+i]!=file[i]){if(!differ)first_at=i;last_at=i;++differ;}
        unsigned template_changed=0;
        if(a>3&&family==1)for(unsigned i=0;i<24u;i++)
            if(memcmp(ram+(here.vector-0x8c000000u)+4u*i,prev+(here.vector-0x8c000000u)+4u*i,4))template_changed|=1u<<i;
        const uint32_t rule=first.vector?kui_native_sdk_sci_late_rule(record,vbr,first.original,LOAD,0xc00000u):0xffu;
        const bool entries=first.vector&&w(vbr+0x25cu)==first.original&&w(vbr+0x260u)==first.original;
        const bool early_first=kui_native_sdk_sci_late_early(first.vector,first.normal);
        uint32_t live_mark=KUI_NATIVE_SDK_SCI_LATE_MAGIC;
        for(unsigned i=0;i<(early_first?13u:24u);i++)
            if(i!=(early_first?11u:20u)&&i!=(early_first?12u:22u))live_mark=kui_native_sdk_sci_late_mix(live_mark,w(vbr+0x600u+4u*i));
        printf("%s\"%s\":{\"vbr\":\"%08x\",\"sr\":\"%08x\",\"family\":%d,\"roles_equal_first\":%s,\"admit\":%d,\"discover\":%d,"
               "\"plan_previous\":\"%08x\",\"plan_common\":\"%08x\",\"late_rule\":%u,\"entries_default\":%s,\"record_mark\":\"%08x\",\"live_mark\":\"%08x\",\"eri\":\"%08x\",\"rxi\":\"%08x\","
               "\"live_common\":\"%08x\",\"image_common\":\"%08x\",\"image_bytes_differing_from_file\":%zu,"
               "\"first_differing\":\"%08x\",\"last_differing\":\"%08x\",\"template_words_changed_mask\":\"%06x\"}",
               a>3?",":"",name,vbr,sr_in,family,memcmp(&here,&first,sizeof(here))?"false":"true",exact,discover,
               discover==1?plan.previous:0u,discover==1?plan.common:0u,rule,entries?"true":"false",record[KUI_NATIVE_SDK_SCI_LATE_MARK],live_mark,w(vbr+0x25cu),w(vbr+0x260u),
               first.vector?w(vbr+0x600u+4u*((first.normal&0x1fffffffu)==(first.vector&0x1fffffffu)+0x34u?12u:22u)):0u,
               first.vector?w(first.vector+4u*((first.normal&0x1fffffffu)==(first.vector&0x1fffffffu)+0x34u?12u:22u)):0u,
               differ,differ?LOAD+(uint32_t)first_at:0u,differ?LOAD+(uint32_t)last_at:0u,template_changed);
    }
    printf("}}\n");
    return 0;
}
