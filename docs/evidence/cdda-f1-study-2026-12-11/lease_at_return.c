/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 study (host only): the installed CD music reader's lease transaction at the game's start-up heap call
 * (src/loader/vmu_native_heap_probe_stage.c: kui_vmu_observe_stage_install and native_allocate_bottom, its
 * reports 4, 5 and 6), with the production checks compiled with that stage's defines, on the start-up model's
 * memory. The model makes the three calls into the game's own allocator that the stage makes:
 *   A   the memory when the game's initializer has returned:
 *       bottom_fresh for the reader's lease, the owner-stack rule, preallocate, bottom_code_valid
 *   B1  after allocate(heap bytes - lease bytes - 64), the placeholder:   bottom_placeholder
 *   B2  after allocate(lease bytes):   bottom_allocated, lease_valid_with_release(placeholder) and its size,
 *       bottom_code_valid
 *   B3  after release(placeholder):    bottom_ready, lease_valid
 * With only A it prints the two sizes the calls need. Prints flags, sizes and addresses only.
 * usage: lease_at_return PROGRAM A BEGIN BYTES SP [B1 PLACEHOLDER B2 PAYLOAD B3]   (hex values) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_isolation.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_background.h"
#include "kui/native_top_stack.h"
#if !KUI_NATIVE_CURRENT_BOTTOM_HEAP
#error "build with the installed stage's defines (proto/stage_defs_host.txt)"
#endif
static unsigned char *ram;
static bool rd(void *context,uint32_t address,uint32_t *out){
    (void)context;uint32_t p=address&0x1fffffffu;
    if((address&3u)||p<0x0c000000u||p>0x0cfffffcu)return false;
    memcpy(out,ram+(p-0x0c000000u),4);return true;
}
static int load(const char *path){FILE *f=fopen(path,"rb");if(!f)return 0;size_t n=fread(ram,1,0x1000000u,f);fclose(f);return n==0x1000000u;}
#define B(x) ((x)?"true":"false")
int main(int argc,char **argv){
    if(argc<6)return 2;
    static unsigned char image[0xc00000];FILE *f=fopen(argv[1],"rb");if(!f)return 2;size_t n=fread(image,1,sizeof(image),f);fclose(f);
    struct kui_vmu_native_heap h;
    int found=kui_vmu_native_heap_discover(image,n,0x8c010000u,&h);
    ram=malloc(0x1000000u);if(!load(argv[2]))return 2;
    uint32_t r4=(uint32_t)strtoul(argv[3],0,16),r5=(uint32_t)strtoul(argv[4],0,16),sp=(uint32_t)strtoul(argv[5],0,16);
    uint32_t begin=(r4+31u)&~31u,bytes=r5&~31u;
    struct kui_vmu_native_heap_lease lease;memset(&lease,0,sizeof(lease));
    bool fresh=found==KUI_VMU_NATIVE_HEAP_FOUND&&
        kui_vmu_native_heap_bottom_fresh(&h,rd,NULL,begin,bytes,1u,KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,&lease);
    bool stack=kui_native_owner_stack_ok(sp,r4,r5);
    bool pre=fresh&&kui_vmu_native_heap_preallocate(&lease,rd,NULL,1u);
    bool code=found==KUI_VMU_NATIVE_HEAP_FOUND&&kui_vmu_native_heap_bottom_code_valid(&h,rd,NULL);
    printf("{\"heap_found\":%d,\"family\":%u,\"allocate\":\"%08x\",\"release\":\"%08x\",\"bottom_fresh\":%s,\"owner_stack\":%s,"
           "\"preallocate\":%s,\"bottom_code_valid\":%s,\"lease_bytes\":\"%08x\",\"placeholder_bytes\":\"%08x\"",
           found,h.family,h.allocate,h.release,B(fresh),B(stack),B(pre),B(code),lease.lease_bytes,
           fresh?lease.heap_bytes-lease.lease_bytes-64u:0u);
    if(argc>10&&fresh&&pre&&code){
        uint32_t temporary=(uint32_t)strtoul(argv[7],0,16),payload=(uint32_t)strtoul(argv[9],0,16),release_bytes=0u;
        if(!load(argv[6]))return 2;
        bool placeholder=kui_vmu_native_heap_bottom_placeholder(&lease,rd,NULL,1u,temporary);
        if(!load(argv[8]))return 2;
        bool allocated=placeholder&&kui_vmu_native_heap_bottom_allocated(&lease,rd,NULL,1u,payload);
        bool with_release=allocated&&kui_vmu_native_heap_lease_valid_with_release(&lease,rd,NULL,1u,temporary,&release_bytes);
        bool size=with_release&&release_bytes==lease.remaining*32u;
        bool code2=kui_vmu_native_heap_bottom_code_valid(&h,rd,NULL);
        if(!load(argv[10]))return 2;
        bool ready=size&&kui_vmu_native_heap_bottom_ready(&lease,rd,NULL,1u);
        bool valid=ready&&kui_vmu_native_heap_lease_valid(&lease,rd,NULL,1u);
        printf(",\"placeholder\":\"%08x\",\"bottom_placeholder\":%s,\"payload\":\"%08x\",\"bottom_allocated\":%s,"
               "\"lease_valid_with_release\":%s,\"release_size_right\":%s,\"bottom_code_valid_after\":%s,\"bottom_ready\":%s,"
               "\"lease_valid\":%s,\"lease_begin\":\"%08x\",\"lease_end\":\"%08x\"",temporary,B(placeholder),payload,B(allocated),
               B(with_release),B(size),B(code2),B(ready),B(valid),lease.begin,lease.payload+lease.lease_bytes);
    }
    printf("}\n");
    return 0;
}
