/* SPDX-License-Identifier: GPL-3.0-only */
/* CART diagnosis (host only): the stage's early-family route admission, step by step, on the start-up model's
 * memory at the start-up call. Production code: src/core/native_sdk_sci_route.c is included whole and unchanged,
 * so its static early_family() and live checks are the ones the stage compiles (build with the stage's
 * KUI_NATIVE_SCI_EARLY_LOOP=1). Prints JSON: the words of the program's extent where the model's memory differs
 * from the file (address, file word, live word), early_family() on the file and on the live image, and each live
 * comparison of kui_native_sdk_sci_route_discover's early path with the values it read.
 * usage: route_steps RAM_DUMP PROGRAM_FILE VBR SR   (the same arguments as the F-1 study's route_at_call) */
#include <stdio.h>
#include <stdlib.h>
/* ROUTE_C names another copy of the route source (the prototype, proto.py); unset, the production file. */
#ifndef ROUTE_C
#define ROUTE_C "../../../src/core/native_sdk_sci_route.c"
#endif
#include ROUTE_C
#include "kui/vmu_native_program.h"
static unsigned char *ram;
static bool rd(void *context,uint32_t address,uint32_t *out){
    (void)context;uint32_t p=address&0x1fffffffu;
    if(p<0x0c000000u||p>0x0cfffffcu)return false;
    memcpy(out,ram+(p-0x0c000000u),4);return true;
}
static void words(const char *name,uint32_t address,const uint8_t *expected,uint32_t bytes,int *first){
    unsigned bad=0;uint32_t first_at=0,want=0,got=0;
    for(uint32_t at=0;at<bytes;at+=4){uint32_t w=0;rd(NULL,address+at,&w);
        if(w!=u32(expected+at)){if(!bad){first_at=address+at;want=u32(expected+at);got=w;}++bad;}}
    printf("%s{\"check\":\"%s\",\"address\":\"%08x\",\"bytes\":%u,\"differing_words\":%u",*first?"":",",name,address,bytes,bad);
    if(bad)printf(",\"first\":\"%08x\",\"expected\":\"%08x\",\"live\":\"%08x\"",first_at,want,got);
    printf("}");*first=0;
}
int main(int argc,char **argv){
    if(argc<5)return 2;
    const uint32_t load=0x8c010000u;
    ram=malloc(0x1000000u);FILE *f=fopen(argv[1],"rb");if(!f||fread(ram,1,0x1000000u,f)!=0x1000000u)return 2;fclose(f);
    uint32_t vbr=(uint32_t)strtoul(argv[3],0,16),sr=(uint32_t)strtoul(argv[4],0,16)|0x400000f0u;
    unsigned char *file=malloc(0x1000000u);f=fopen(argv[2],"rb");if(!f)return 2;size_t bytes=fread(file,1,0x1000000u-0x10000u,f);fclose(f);
    size_t extent=bytes;if(!kui_vmu_native_program_extent(file,bytes,load,&extent))extent=bytes;
    const uint8_t *live=ram+0x10000u;
    printf("{\"extent\":%zu,\"differs\":[",extent);
    unsigned n=0;
    for(size_t at=0;at+4<=extent;at+=4)if(u32(live+at)!=u32(file+at)){
        if(n<64)printf("%s[\"%08x\",\"%08x\",\"%08x\"]",n?",":"",load+(uint32_t)at,u32(file+at),u32(live+at));++n;}
    printf("],\"differing_words\":%u",n);
    struct early_family ef,el;memset(&ef,0,sizeof ef);memset(&el,0,sizeof el);
    int rf=early_family(file,extent,load,&ef),rl=early_family(live,extent,load,&el);
    printf(",\"early_family_file\":%d,\"early_family_live\":%d",rf,rl);
    const struct early_family *e=rf==1?&ef:NULL;
    if(e){
        printf(",\"file_roles\":{\"stub\":\"%08x\",\"expevt\":\"%08x\",\"common\":\"%08x\",\"nesting\":\"%08x\",\"selected\":\"%08x\",\"original\":\"%08x\",\"event\":\"%08x\",\"default\":\"%08x\"}",
            e->stub,e->stub-EARLY_STUB_BYTES,e->common,e->nesting,e->selected,e->original,e->event,load+(uint32_t)e->default_at);
        printf(",\"live_checks\":[");int first=1;
        uint8_t stub[EARLY_STUB_BYTES];memcpy(stub,live+e->stub_at,sizeof stub);
        /* the INTEVT copy against the live template, scratch word skipped as the code does */
        unsigned bad=0;int fi=-1;uint32_t fw=0,fl=0;
        for(unsigned i=0;i<EARLY_STUB_BYTES/4u;i++){uint32_t w=0;if(i==EARLY_SCRATCH_WORD)continue;rd(NULL,vbr+0x600u+4u*i,&w);
            if(w!=u32(stub+4u*i)){if(fi<0){fi=(int)i;fw=u32(stub+4u*i);fl=w;}++bad;}}
        printf("{\"check\":\"intevt_copy_vs_live_template\",\"address\":\"%08x\",\"differing_words\":%u",vbr+0x600u,bad);
        if(bad)printf(",\"first_index\":%d,\"template\":\"%08x\",\"copy\":\"%08x\"",fi,fw,fl);printf("}");first=0;
        uint32_t cc=(e->selected&0x1fffffffu)|0x80000000u;bool nesting=e->selected!=e->common;
        words("common_code_vs_file",cc,file+(cc-load),nesting?EARLY_NESTING_BYTES:EARLY_COMMON_BYTES,&first);
        words("default_code_vs_file",load+(uint32_t)e->default_at,file+e->default_at,EARLY_DEFAULT_BYTES,&first);
        uint32_t eri=0,rxi=0;rd(NULL,vbr+0x25cu,&eri);rd(NULL,vbr+0x260u,&rxi);
        printf(",{\"check\":\"eri_rxi_eq_original\",\"eri\":\"%08x\",\"rxi\":\"%08x\",\"original\":\"%08x\",\"pass\":%s}]",eri,rxi,e->original,
            eri==e->original&&rxi==e->original?"true":"false");
        /* the template words in the live image against the file's */
        unsigned tb=0;for(unsigned i=0;i<EARLY_STUB_BYTES/4u;i++)tb+=u32(live+e->stub_at+4u*i)!=u32(file+e->stub_at+4u*i);
        unsigned xb=0;for(unsigned i=0;i<EARLY_STUB_BYTES/4u;i++)xb+=u32(live+e->stub_at-EARLY_STUB_BYTES+4u*i)!=u32(file+e->stub_at-EARLY_STUB_BYTES+4u*i);
        printf(",\"intevt_template_live_vs_file_words\":%u,\"expevt_template_live_vs_file_words\":%u",tb,xb);
        /* every differing word inside a part the route reads: the two templates, the plain and nesting handlers
         * with the event area to event+8, the default handler, and the 0x15A bytes from the install routine
         * to the initializer with the initializer's window */
        size_t parts[4][2]={{e->stub_at-EARLY_STUB_BYTES,2u*EARLY_STUB_BYTES},{e->stub_at+EARLY_STUB_BYTES,EARLY_EVENT_OFFSET+8u},
            {e->default_at,EARLY_DEFAULT_BYTES},{0,0}};
        for(size_t at=0;at+0x32u<=extent;at+=2)
            if(((u16(file+at)&0xff00u)==0x9600u&&u16(file+at+2)==0xe540u)||(u16(file+at)==0x9511u&&u16(file+at+2)==0x9411u))
                if(at>=EARLY_INSTALL_BEFORE_INIT){parts[3][0]=at-EARLY_INSTALL_BEFORE_INIT;parts[3][1]=EARLY_INSTALL_BEFORE_INIT+0x32u;}
        printf(",\"differs_in_route_parts\":[");unsigned m=0;
        for(unsigned k=0;k<4;k++)for(size_t at=parts[k][0]&~(size_t)3;at<parts[k][0]+parts[k][1]&&at+4<=extent;at+=4)
            if(u32(live+at)!=u32(file+at))printf("%s[\"%08x\",\"%08x\",\"%08x\"]",m++?",":"",load+(uint32_t)at,u32(file+at),u32(live+at));
        printf("]");
    }
    struct kui_native_sdk_sci_route_plan plan;
    int dl=kui_native_sdk_sci_route_discover(live,extent,load,vbr,sr,0x8c004100u,rd,NULL,&plan);
    int df=kui_native_sdk_sci_route_discover(file,extent,load,vbr,sr,0x8c004100u,rd,NULL,&plan);
    printf(",\"discover_live_image\":%d,\"discover_file_image\":%d}\n",dl,df);
    return 0;
}
