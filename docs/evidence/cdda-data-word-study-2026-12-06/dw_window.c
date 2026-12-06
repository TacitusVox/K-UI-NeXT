/* Study tool (data-word proof): the interior scanner alone on given windows, without and with the proof.
 * usage: dw_window STARTUP DW_ON BEGIN BYTES [BEGIN BYTES ...]   (offsets in the program file) */
#include <stdio.h>
#include <stdlib.h>
#include "kui/vmu_native_patch.h"
extern unsigned dw_on;extern struct {unsigned v[18];} dw_stats;
int main(int argc,char**argv){
    if(argc<5||(argc-3)%2||argc>3+18)return 2;
    FILE*f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long L=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char*p=malloc(L);if(fread(p,1,L,f)!=(size_t)L)return 2;fclose(f);
    const uint32_t load=0x8c010000u;struct kui_vmu_native_patch_window w[9];size_t c=0;
    for(int i=3;i<argc;i+=2)w[c++]=(struct kui_vmu_native_patch_window){load+(uint32_t)strtoul(argv[i],0,0),(uint32_t)strtoul(argv[i+1],0,0)};
    dw_on=0;int a=kui_vmu_native_patch_no_interiors(p,(size_t)L,load,w,c);
    dw_on=(unsigned)strtoul(argv[2],0,0);int b=kui_vmu_native_patch_no_interiors(p,(size_t)L,load,w,c);
    printf("{\"without\":%s,\"with\":%s,\"stats\":[",a?"true":"false",b?"true":"false");
    for(int i=0;i<18;i++)printf("%s%u",i?",":"",dw_stats.v[i]);printf("]}\n");return 0;}
