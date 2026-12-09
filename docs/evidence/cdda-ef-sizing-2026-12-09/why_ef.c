/* SPDX-License-Identifier: GPL-3.0-only */
/* E/F sizing study (docs/cdda-ef-sizing-study.md): why the heap, its start-up call and the SCI family are
 * refused, per program, from the traced copies make_traced.py writes. For each load of the initializer's
 * slot: the register, the JSR after it, and the furthest the argument window got (the refusing source
 * line, its offset from the JSR and the opcode there). Prints lines, addresses and opcodes only, never
 * program bytes. usage: why_ef STARTUP */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "heap_traced.c"
#include "kui/native_sdk_sci_family.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_discovery.h"
#include "kui/sha256_prefix.h"
int trace_line; size_t trace_at; int trace_lines[64]; unsigned trace_n;
static void reset(void){trace_line=0;trace_at=0;trace_n=0;}
static void lines(const char *name){printf(",\"%s\":[",name);unsigned b=trace_n>8u?trace_n-8u:0u;for(unsigned i=b;i<trace_n;i++)printf("%s%d",i>b?",":"",trace_lines[i&63u]);printf("]");}
int main(int argc,char **argv){
    if(argc!=2)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long len=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *img=malloc((size_t)len);if(fread(img,1,(size_t)len,f)!=(size_t)len)return 2;fclose(f);
    const uint32_t load=0x8c010000u;size_t sel=0;bool ext=kui_vmu_native_program_extent(img,(size_t)len,load,&sel);
    size_t n=ext?sel:(size_t)len;
    printf("{\"n\":%zu",n);
    struct kui_native_sdk_sci_family sci;reset();
    int sr=kui_native_sdk_sci_family_find(img,n,load,&sci);
    printf(",\"sci\":%d",sr);lines("sci_trail");
    struct kui_vmu_native_heap h;reset();
    int hr=(int)kui_vmu_native_heap_discover(img,n,load,&h);
    printf(",\"heap\":%d",hr);lines("heap_trail");
    if(hr==1){
        printf(",\"family\":%u,\"init\":%u,\"slot\":%u,\"alloc\":%u,\"release\":%u,\"sentinel\":%u",h.family,h.initializer,h.initializer_slot,h.allocate,h.release,h.sentinel);
        /* every immutable word naming the initializer */
        printf(",\"refs\":[");unsigned nr=0;
        for(size_t at=0;at+4<=n;at+=4){uint32_t v=h32(img+at);if(span(v,2u)&&phys(v)==phys(h.initializer)){printf("%s%u",nr++?",":"",(unsigned)(load+at));}}
        printf("]");
        /* direct BSR/JSR-free callers: BSR whose destination is the initializer */
        printf(",\"bsr\":[");unsigned nb=0;
        for(size_t at=0;at+2<=n;at+=2){uint16_t op=h16(img+at);if((op>>12)==11u){int32_t d=(int32_t)((op&4095u)^2048u)-2048;uint32_t dest=load+(uint32_t)at+4u+2u*(uint32_t)d;if(dest==h.initializer)printf("%s%u",nb++?",":"",(unsigned)(load+at));}}
        printf("]");
        if(h.initializer_slot){
            /* per load of the slot and JSR after it: the furthest the argument window got */
            printf(",\"sites\":[");unsigned ns=0;
            for(size_t at=0;at<n && n-at>=6u;at+=2u){
                uint16_t op=h16(img+at);unsigned reg=(op>>8)&15u;uint32_t target;
                if((op&0xf000u)!=0xd000u || phys(((load+(uint32_t)at+4u)&~3u)+4u*(op&255u))!=phys(h.initializer_slot))continue;
                bool lit=literal(img,n,load,at,reg,&target);
                size_t jsr=0;for(size_t c=at+2u;c<=at+16u&&c+4<=n;c+=2u)if(h16(img+c)==(0x400bu|(reg<<8))){jsr=c;break;}
                printf("%s{\"load\":%u,\"reg\":%u,\"lit\":%d,\"jsr\":%u",ns++?",":"",(unsigned)(load+at),reg,lit&&target==h.initializer_target,jsr?(unsigned)(load+jsr):0u);
                if(jsr && reg<=3u){
                    size_t best_at=0;int best_line=0;size_t best_start=0;bool ok=false;uint32_t first=0,bytes=0;
                    size_t earliest=jsr<48u?0u:jsr-48u;
                    for(size_t start=earliest;start<=at;start+=2u){
                        reset();uint32_t gf,gb;
                        if(call_expression(img,n,&h,start,at,jsr,reg,&gf,&gb)){ok=true;first=gf;bytes=gb;best_start=start;break;}
                        size_t reach=trace_at?trace_at:start;
                        if(reach>=best_at){best_at=reach;best_line=trace_line;best_start=start;}
                    }
                    if(ok)printf(",\"expr\":1,\"first\":%u,\"bytes\":%u",first,bytes);
                    else printf(",\"expr\":0,\"fail_line\":%d,\"fail_at\":%d,\"fail_op\":%u,\"start\":%d",best_line,(int)((long)best_at-(long)jsr),(unsigned)h16(img+best_at),(int)((long)best_start-(long)jsr));
                }
                printf("}");
            }
            printf("]");
            struct kui_vmu_native_heap_call c;reset();
            int cr=call_discover(img,n,&h,&c REVIEWED_SKIP(0u));
            printf(",\"call\":%d",cr);lines("call_trail");
        }
    }
    printf("}\n");return 0;
}
