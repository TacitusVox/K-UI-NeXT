/* SPDX-License-Identifier: GPL-3.0-only */
/* S5 spec (docs/cdda-s5-cached-route-bind-spec.md 3.5), host only. What the route discovery's live-read
 * callback touches at the heap call. Runs the stage's own discovery (src/core/native_sdk_sci_route.c, built
 * with the stage's early-family flags) and the image-only finder (src/core/native_sdk_sci_family.c) on a dump
 * of the start-up model's RAM at the heap call (EMU_CCR model, EMU_DUMPAT), with the image the live program
 * in that RAM over EXTENT bytes, as the stage reads it. The callback is the stage's native_read
 * (vmu_native_heap_probe_stage.c:416-421) over the dump, and it logs every call: the address, its area, its
 * 32-byte line, and whether an earlier call in the same run read the same line (only such a repeat could see a
 * line filled earlier in a cached scope instead of RAM as it is then).
 * Prints addresses, counts and results only; nothing of a program's bytes.
 * usage: live_reads DUMP EXTENT VBR SR   (hex VBR and SR) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_sdk_sci_route.h"
#include "kui/native_sdk_sci_family.h"
#define RAM_BYTES 0x1000000u
#define LOAD 0x8c010000u
static unsigned char *ram;
static uint32_t log_at[4096];static unsigned log_n,refused,repeats,outside_p1;
static bool native_read(void *context,uint32_t address,uint32_t *out){
    (void)context;uint32_t area=address&0xe0000000u,p=address&0x1fffffffu;
    if((area!=0u && area!=0x80000000u && area!=0xa0000000u) || (address&3u) || p<0x0c000000u || p>0x0cfffffcu){++refused;return false;}
    for(unsigned i=0;i<log_n&&i<4096u;i++)if((log_at[i]&0x1fffffe0u)==(p&~31u)){++repeats;break;}
    if(area!=0x80000000u)++outside_p1;
    if(log_n<4096u)log_at[log_n]=address;++log_n;
    memcpy(out,ram+(p-0x0c000000u),4);return true;
}
int main(int argc,char **argv){
    if(argc!=5)return 2;
    ram=malloc(RAM_BYTES);FILE *f=fopen(argv[1],"rb");if(!ram||!f||fread(ram,1,RAM_BYTES,f)!=RAM_BYTES)return 2;fclose(f);
    size_t extent=(size_t)strtoul(argv[2],0,0);uint32_t vbr=(uint32_t)strtoul(argv[3],0,16),sr=(uint32_t)strtoul(argv[4],0,16);
    if(!extent||extent>RAM_BYTES-0x10000u)return 2;
    const unsigned char *image=ram+0x10000u;
    struct kui_native_sdk_sci_route_plan plan;
    int d=kui_native_sdk_sci_route_discover(image,extent,LOAD,vbr,sr,UINT32_C(0x8c004000),native_read,NULL,&plan);
    unsigned reads=log_n;
    struct kui_native_sdk_sci_family fam;int k=kui_native_sdk_sci_family_find(image,extent,LOAD,&fam);
    printf("{\"discover\":%d,\"finder\":%d,\"live_reads\":%u,\"refused_reads\":%u,\"repeated_lines\":%u,\"reads_not_p1\":%u,"
           "\"finder_reads\":%u,\"vbr\":\"%08x\",\"addresses\":[",d,k,reads,refused,repeats,outside_p1,log_n-reads,vbr);
    for(unsigned i=0;i<reads&&i<64u;i++)printf("%s\"%08x\"",i?",":"",log_at[i]);
    printf("]}\n");return 0;
}
