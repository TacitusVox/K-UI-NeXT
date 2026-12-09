/* SPDX-License-Identifier: GPL-3.0-only */
/* E/F sizing study (host only): for each immutable word naming the allocator's initializer, today's
 * start-up call proof run on that slot alone: its result and, where proved, the call's address and the
 * pool's begin and size. Uses trial 1's scanner (make_v2_trial.py), built as after_call.c is.
 * Prints addresses only. usage: e4_calls STARTUP */
#include "vmu_native_heap.c"
#include <stdio.h>
#include <stdlib.h>
#include "kui/vmu_native_program.h"
int main(int argc,char **argv) {
    if(argc!=2) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    bool extent=kui_vmu_native_program_extent(image,(size_t)length,load,&selected);
    size_t n=extent?selected:(size_t)length;
    const uint8_t *p=image;struct kui_vmu_native_heap found={0};unsigned count=0;
    for(size_t at=0;at<n && n-at>=0x1d0u;at+=2u) {
        uint16_t op=h16(p+at);bool dispatch=op==0x2fe6u && h16(p+at+2u)==0x6e53u;
        if(!dispatch && op!=0x741fu) continue;
        struct kui_vmu_native_heap h={0};
        if(dispatch) {if(!candidate(p,n,load,at,&h)) {memset(&h,0,sizeof(h));if(!v2_candidate(p,n,load,at,&h)) continue;}}
        else if(!direct_candidate(p,n,load,at,&h)) continue;
        if(!count) found=h;
        count++;
    }
    printf("{\"allocators\":%u,\"family\":%u,\"init\":%u,\"calls\":[",count,found.family,found.initializer);
    bool first=true;
    for(size_t at=0;count && at<n && n-at>=4u;at+=4u) {
        uint32_t value=h32(p+at);
        if(!span(value,2u) || phys(value)!=phys(found.initializer)) continue;
        struct kui_vmu_native_heap trial=found;struct kui_vmu_native_heap_call call;memset(&call,0,sizeof(call));
        trial.initializer_slot=load+(uint32_t)at;trial.initializer_target=value;
        int r=call_discover(image,n,&trial,&call REVIEWED_SKIP(0u));
        printf("%s{\"slot\":%u,\"result\":%d,\"load\":%u,\"call\":%u,\"begin\":%u,\"bytes\":%u}",first?"":",",
            trial.initializer_slot,r,call.load,call.call,call.entry_begin,call.entry_bytes);
        first=false;
    }
    printf("]}\n");free(image);return 0;
}
