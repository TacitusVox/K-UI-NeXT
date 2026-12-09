/* SPDX-License-Identifier: GPL-3.0-only */
/* E/F sizing study (host only): the launch check's gates other than the heap's start-up call. Includes
 * trial 1's allocator scanner (make_v2_trial.py's vmu_native_heap.c: the reviewed build, the direct build
 * and the trial build), so the allocator is taken even where its pointer slot is missing or its start-up
 * call is unproved or proved twice. Then the release head (MOV R0,R7 or R0,R5), the controller driver
 * with the layout rules, and the exit check as K-UI runs it (guarded; then rules 0x3f; then the data-word
 * proof with no rule and with the rules), over the submit, initializer and release windows. The deferred
 * maple start-up exception needs the call and is not applied. Prints flags and counts only.
 * build: cc -std=c11 -O2 $DEFS -I TRIAL_DIR -I include -I src/core after_call.c <core files but the heap>
 * usage: after_call STARTUP */
#include "vmu_native_heap.c"
#include <stdio.h>
#include <stdlib.h>
#include "kui/native_sdk_sci_family.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_patch.h"
static const char *tf(bool b) {return b?"true":"false";}
static bool release_head(const void *image,size_t n,uint32_t load,uint32_t release) {
    uint32_t address=phys(release),b=phys(load);
    if(address<b || address-b>n || n-(address-b)<20u) return false;
    const uint8_t *q=(const uint8_t *)image+address-b;
    uint16_t op[10];for(unsigned i=0;i<10u;i++) op[i]=(uint16_t)(q[2u*i]|(uint16_t)q[2u*i+1u]<<8);
    if(op[0]!=0x0002u || (op[1]&0xff00u)!=0x9300u || op[2]!=0x4009u || op[3]!=0x4009u ||
       op[4]!=0xc90fu || (op[5]!=0x6703u && op[5]!=0x6503u) || op[6]!=0x0002u || op[7]!=0x2039u ||
       op[8]!=0xcbf0u || op[9]!=0x400eu) return false;
    uint32_t lit=address+6u+2u*(op[1]&255u);
    if(lit<b || lit-b>n-2u) return false;
    q=(const uint8_t *)image+lit-b;return q[0]==0x0fu && q[1]==0xffu;
}
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    bool extent=kui_vmu_native_program_extent(image,(size_t)length,load,&selected);
    size_t n=extent?selected:(size_t)length;
    struct kui_vmu_native_discovery d;struct kui_vmu_native_layout l;uint32_t rule=0u;
    bool lay=kui_vmu_native_discover_layout_rules(image,n,load,&d,&l,NULL,true,&rule);
    const uint8_t *p=image;unsigned count=0;struct kui_vmu_native_heap found={0};
    for(size_t at=0;at<n && n-at>=0x1d0u;at+=2u) {
        uint16_t op=h16(p+at);
        bool dispatch=op==0x2fe6u && h16(p+at+2u)==0x6e53u;
        if(!dispatch && op!=0x741fu) continue;
        struct kui_vmu_native_heap h={0};
        if(dispatch) {
            if(!candidate(p,n,load,at,&h)) {memset(&h,0,sizeof(h));if(!v2_candidate(p,n,load,at,&h)) continue;}
        } else if(!direct_candidate(p,n,load,at,&h)) continue;
        if(!count) found=h;
        count++;
    }
    bool rel=count && !((found.initializer|found.release)&3u) && release_head(image,n,load,found.release);
    int exits=-1;
    if(count && lay) {
        const struct kui_vmu_native_patch_window windows[]={{d.submit,12u},{found.initializer,12u},{found.release,20u}};
        struct kui_vmu_native_exit e;
        if(kui_vmu_native_exit_discover_guarded(image,n,load,windows,3u,&e)) exits=1;
        else if(kui_vmu_native_exit_discover_rules(image,n,load,windows,3u,0x3fu,&e)) exits=2;
        else if(kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,0u,&e) ||
                kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,0x3fu,&e)) exits=3;
        else exits=0;
    }
    printf("{\"allocators\":%u,\"family\":%u,\"release\":%s,\"driver_layout\":%s,\"exits\":%d}\n",count,count?found.family:0u,tf(rel),tf(lay),exits);
    free(image);return 0;
}
