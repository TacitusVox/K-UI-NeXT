/* SPDX-License-Identifier: GPL-3.0-only */
/* Early SDK round 1, check 2 (docs/cdda-early-sdk-spec.md 5): the production
 * pd 1.09 discovery and layout on one of the owner's programs, read in place.
 * usage: pd109_run PROGRAM [MUTATION]
 * MUTATION (applied to a private copy, never written back):
 *   window  the window's last word (E500) changed at the one window found
 *   10ec    the 10EC literal at S+0xA0 changed
 *   server  a second server: the server's 0x60 bytes copied over a free
 *           0x60-byte run of zero words
 *   consumer the consumer's address written into a second aligned zero word
 * Prints one JSON line: the results, the record's roles and the layout's
 * fields. No program bytes are printed. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_program.h"
static const char *tf(bool v) {return v?"true":"false";}
static uint32_t u32(const uint8_t *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static void w32(uint8_t *p,uint32_t v) {p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
/* A free run of `bytes` zero bytes at a 4-aligned offset, at or after `from`. */
static long zeros(const uint8_t *p,size_t n,size_t bytes,size_t from) {
    for(size_t at=(from+3u)&~(size_t)3;at+bytes<=n;at+=4u) {
        size_t k=0;while(k<bytes && !p[at+k])k++;
        if(k==bytes)return (long)at;
        at+=k&~(size_t)3;
    }
    return -1;
}
int main(int argc,char **argv) {
    if(argc<2)return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length+16u);if(!image || fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    bool extent=kui_vmu_native_program_extent(image,(size_t)length,load,&selected);
    size_t n=extent?selected:(size_t)length;
    const char *mutation=argc>2?argv[2]:"";
    struct kui_vmu_native_discovery d;
    enum kui_vmu_native_discovery_result first=kui_vmu_native_discover_pd109(image,n,load,&d,NULL);
    printf("{\"bytes\":%ld,\"extent\":%zu,\"mutation\":\"%s\"",length,n,mutation);
    if(*mutation) {
        if(first!=KUI_VMU_NATIVE_RESOLVED) {printf(",\"applied\":false}\n");return 0;}
        const size_t s=(d.submit&0x1fffffffu)-(load&0x1fffffffu);
        bool applied=false;
        if(!strcmp(mutation,"window")) {image[s+10]^=1u;applied=true;}
        else if(!strcmp(mutation,"10ec")) {image[s+0xa0]^=1u;applied=true;}
        else if(!strcmp(mutation,"server")) {
            const size_t e=(d.completion_call&0x1fffffffu)-(load&0x1fffffffu)-0x38u;
            long at=zeros(image,n,0x64u,0u);
            if(at>=0) {memcpy(image+at+(e&2u),image+e,0x60u);applied=true;}
        } else if(!strcmp(mutation,"consumer")) {
            long at=zeros(image,n,4u,0u);
            if(at>=0) {w32(image+at,d.consumer);applied=true;}
        } else return 2;
        struct kui_vmu_native_discovery m;
        enum kui_vmu_native_discovery_result r=kui_vmu_native_discover_pd109(image,n,load,&m,NULL);
        struct kui_vmu_native_discovery ld;struct kui_vmu_native_layout ll;
        bool layout=kui_vmu_native_discover_layout_pd109(image,n,load,&ld,&ll,NULL);
        printf(",\"applied\":%s,\"result\":%d,\"layout\":%s}\n",tf(applied),(int)r,tf(layout));
        return 0;
    }
    printf(",\"discover\":%d",(int)first);
    if(first==KUI_VMU_NATIVE_RESOLVED)
        printf(",\"family\":%u,\"submit\":\"%08x\",\"resume\":\"%08x\",\"manager_cell\":\"%08x\",\"manager_initial\":\"%08x\","
               "\"lock_cell\":\"%08x\",\"completion_slot\":\"%08x\",\"completion_call\":\"%08x\",\"consumer\":\"%08x\","
               "\"gate\":\"%08x\",\"ready\":\"%08x\",\"gate_register\":%u,\"initializer\":\"%08x\"",
               d.family,d.submit,d.resume,d.manager_cell,d.manager_initial,d.lock_cell,d.completion_slot,
               d.completion_call,d.consumer,d.gate,d.ready,d.gate_register,d.initializer);
    struct kui_vmu_native_discovery ld;struct kui_vmu_native_layout l;
    bool layout=kui_vmu_native_discover_layout_pd109(image,n,load,&ld,&l,NULL);
    printf(",\"layout\":%s",tf(layout));
    if(layout) {
        printf(",\"same_driver\":%s",tf(first==KUI_VMU_NATIVE_RESOLVED && !memcmp(&ld,&d,sizeof(d))));
        printf(",\"layout_version\":\"%08x\",\"initializer\":\"%08x\",\"initializer_wrapper\":\"%08x\","
               "\"initializer_call\":\"%08x\",\"tx_base\":\"%08x\",\"rx_layout\":%u,\"rx_base\":\"%08x\",\"gun_flag\":\"%08x\","
               "\"timer1\":\"%08x\",\"timer2\":\"%08x\",\"inputs\":%u,\"input_array\":\"%08x\",\"index_array\":\"%08x\","
               "\"input0\":\"%08x\",\"index0\":\"%08x\"",
               l.version,l.initializer,l.initializer_wrapper,l.initializer_call,l.tx_base,l.rx_layout,l.rx_base,
               l.gun_flag,l.timer1_callback,l.timer2_callback,l.inputs,l.input_array,l.index_array,
               l.input_values[0],l.indices[0]);
    }
    if(first==KUI_VMU_NATIVE_RESOLVED) {
        /* The word literals in the entry and its constructor (spec 3.3:
         * today's offsets less 8): every MOV.W @(disp,PC) in the two. */
        const size_t e=(d.submit&0x1fffffffu)-(load&0x1fffffffu)-0x3d2u;
        printf(",\"entry_words\":[");
        for(size_t k=0,c=0;k<0x108u;k+=2u) {
            uint16_t op=(uint16_t)(image[e+k]|image[e+k+1]<<8);
            if((op&0xf000u)==0x9000u) {
                size_t lit=e+k+4u+2u*(op&255u);
                printf("%s\"%04x\"",c++?",":"",(unsigned)(image[lit]|image[lit+1]<<8));
            }
        }
        printf("]");
        /* The constructor: the entry's JSR @R3 literal at +0x70. */
        uint16_t op=(uint16_t)(image[e+0x70]|image[e+0x71]<<8);
        size_t lit=((e+0x70u+4u)&~(size_t)3)+4u*(op&255u);
        size_t c0=(u32(image+lit)&0x1fffffffu)-(load&0x1fffffffu);
        printf(",\"constructor\":\"%08x\",\"constructor_words\":[",u32(image+lit));
        for(size_t k=0,c=0;k<0xa0u && c0+k+2u<=n;k+=2u) {
            uint16_t o=(uint16_t)(image[c0+k]|image[c0+k+1]<<8);
            if((o&0xf000u)==0x9000u) {
                size_t at=c0+k+4u+2u*(o&255u);
                printf("%s\"%04x\"",c++?",":"",(unsigned)(image[at]|image[at+1]<<8));
            }
        }
        printf("]");
    }
    printf("}\n");
    free(image);return 0;
}
