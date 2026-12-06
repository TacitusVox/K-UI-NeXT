/* Study tool (data-word proof): rule c's whole-body closure question for one program. The loader body
 * [EXEC, EXEC+SPAN) is split at its thunk into two windows, so the interior scanner refuses every encoded
 * branch and RAM word into the body except at its start and its thunk, as the closure does; the scanner runs
 * without and with the proof (dw_on given). Prints two answers. usage: dw_closure STARTUP EXEC SPAN THUNK DW_ON */
#include <stdio.h>
#include <stdlib.h>
#include "kui/vmu_native_patch.h"
extern unsigned dw_on;extern struct {unsigned v[18];} dw_stats;
int main(int argc,char**argv){
    if(argc!=6)return 2;
    FILE*f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long L=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char*p=malloc(L);if(fread(p,1,L,f)!=(size_t)L)return 2;fclose(f);
    unsigned long e=strtoul(argv[2],0,0),span=strtoul(argv[3],0,0),th=strtoul(argv[4],0,0);
    const uint32_t load=0x8c010000u;
    struct kui_vmu_native_patch_window w[2]={{load+(uint32_t)e,(uint32_t)th},{load+(uint32_t)(e+th),(uint32_t)(span-th)}};
    dw_on=0;int a=kui_vmu_native_patch_no_interiors(p,(size_t)L,load,w,2);
    dw_on=(unsigned)strtoul(argv[5],0,0);int b=kui_vmu_native_patch_no_interiors(p,(size_t)L,load,w,2);
    printf("{\"without\":%s,\"with\":%s,\"stats\":[",a?"true":"false",b?"true":"false");
    for(int i=0;i<18;i++)printf("%s%u",i?",":"",((unsigned*)&dw_stats)[i]);printf("]}\n");return 0;}
