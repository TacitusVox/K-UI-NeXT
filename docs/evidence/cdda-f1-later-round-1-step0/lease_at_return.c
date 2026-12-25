/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds, round 1, step 0 (host only; docs/cdda-f1-later-round-1-spec.md 5): F-1's review, check 4
 * (the lease), for the four zero-tail programs. Round 4's step-0 lease_at_return.c (F-1's, with the heap and
 * the call from K-UI's record as the stage replays it, the placement first, the installer's allocator-code
 * test at the return and after each call), taught the prototype's zero-tail selection (spec 3.6: the replay,
 * the placement and the code test over the prefix the record names, only where the tail holds) and the top
 * window's reserve (spec 3.7: the installer's stack rule is the owner rule, or on a zero-tail launch
 * kui_native_top_stack_reserve_ok(); both printed). The model makes the three calls into the game's own
 * allocator that the stage makes:
 *   A   the memory when the game's initializer has returned;
 *   B1  after allocate(heap bytes - lease bytes - 64), the placeholder;
 *   B2  after allocate(lease bytes);
 *   B3  after release(placeholder).
 * Prints flags and addresses only.
 * usage: lease_at_return PROGRAM WIRE DIGEST STAGE_END A SP [B1 PLACEHOLDER B2 PAYLOAD B3]   (hex values) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_isolation.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_background.h"
#include "kui/native_top_stack.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_placement.h"
#if !KUI_NATIVE_CURRENT_BOTTOM_HEAP || !KUI_NATIVE_PD107 || !KUI_NATIVE_PD107_RAM_END || !KUI_NATIVE_ZERO_TAIL
#error "build with the CD music reader's stage defines and KUI_NATIVE_ZERO_TAIL (stage_defs_host.txt)"
#endif
static unsigned char *ram,*file;static size_t file_n;
/* The stage's native_read: P0, P1 or P2, aligned, main RAM only. */
static bool rd(void *context,uint32_t address,uint32_t *out){
    (void)context;uint32_t area=address&0xe0000000u,p=address&0x1fffffffu;
    if((area!=0u&&area!=0x80000000u&&area!=0xa0000000u)||(address&3u)||p<0x0c000000u||p>0x0cfffffcu)return false;
    memcpy(out,ram+(p-0x0c000000u),4);return true;
}
static int load(const char *path){FILE *f=fopen(path,"rb");if(!f)return 0;size_t n=fread(ram,1,0x1000000u,f);fclose(f);return n==0x1000000u;}
static unsigned char *slurp(const char *name,size_t *n){
    FILE *f=fopen(name,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);long l=ftell(f);fseek(f,0,SEEK_SET);
    unsigned char *p=malloc((size_t)l+1u);if(!p||fread(p,1,(size_t)l,f)!=(size_t)l)return NULL;fclose(f);*n=(size_t)l;return p;
}
static struct kui_vmu_native_heap h;
/* code_sha's span for this family, live against the file. */
static bool code_unchanged(void){
    uint32_t bytes=KUI_VMU_NATIVE_HEAP_IS_V101(h.family)||h.family==KUI_VMU_NATIVE_HEAP_DIRECT32?0x268u:
        h.family==KUI_VMU_NATIVE_HEAP_V201?0x270u:0x1d0u;
    uint32_t p=h.initializer&0x1fffffffu;
    return p>=0x0c010000u&&p-0x0c010000u+bytes<=file_n&&!memcmp(ram+(p-0x0c000000u),file+(p-0x0c010000u),bytes);
}
#define B(x) ((x)?"true":"false")
int main(int argc,char **argv){
    if(argc<7)return 2;
    size_t wn,dn;unsigned char *wire=slurp(argv[2],&wn),*digest=slurp(argv[3],&dn);
    file=slurp(argv[1],&file_n);
    if(!file||!wire||!digest||wn!=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES||dn!=32u)return 2;
    size_t n=0;if(!kui_vmu_native_program_extent(file,file_n,0x8c010000u,&n))n=file_n;
    /* native_zero_tail_select() */
    const uint32_t named=(uint32_t)wire[24]|(uint32_t)wire[25]<<8|(uint32_t)wire[26]<<16|(uint32_t)wire[27]<<24;
    bool tail=false;
    if(n==file_n&&named<n&&kui_vmu_native_program_zero_tail(file,n,0x8c010000u,named)){n=named;tail=true;}
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    if(!kui_vmu_native_resolution_cache_replay(file,n,0x8c010000u,wire,wn,digest,r)){printf("{\"stage_replay\":false}\n");return 1;}
    h=r->heap;
    uint32_t stage_end=(uint32_t)strtoul(argv[4],0,16),sp=(uint32_t)strtoul(argv[6],0,16);
    ram=malloc(0x1000000u);if(!load(argv[5]))return 2;
    uint32_t begin=KUI_VMU_NATIVE_HEAP_POOL_BEGIN(h.family,r->call.entry_begin),bytes=r->call.entry_bytes&~31u;
    /* POOL_SHORT=n (a control of this tool): the pool n bytes shorter than the call made it. */
    if(getenv("POOL_SHORT"))bytes-=(uint32_t)strtoul(getenv("POOL_SHORT"),0,0);
    bool placed=kui_vmu_native_stage_bottom_allocation_safe(&h,(uint32_t)n,0x8ce00000u,stage_end,begin,bytes);
    bool unchanged=code_unchanged();
    struct kui_vmu_native_heap_lease lease;memset(&lease,0,sizeof(lease));
    bool fresh=placed&&kui_vmu_native_heap_bottom_fresh(&h,rd,NULL,begin,bytes,1u,KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,&lease);
    uint32_t pool=KUI_VMU_NATIVE_HEAP_IS_V101(h.family)?r->call.entry_begin+32u:r->call.entry_begin;
    bool owner=kui_native_owner_stack_ok(sp,pool,r->call.entry_bytes);
    bool reserve=tail&&kui_native_top_stack_reserve_ok(sp,pool,r->call.entry_bytes),stack=owner||reserve;
    bool pre=fresh&&kui_vmu_native_heap_preallocate(&lease,rd,NULL,1u);
    bool budget=kui_vmu_native_heap_metadata_valid(&h)&&h.initializer_slot;
    bool code=kui_vmu_native_heap_bottom_code_valid(&h,rd,NULL);
    printf("{\"zero_tail\":%s,\"executable\":%zu,\"owner_stack_today\":%s,\"reserve_stack\":%s,\"family\":%u,\"allocate\":\"%08x\",\"release\":\"%08x\",\"pool\":\"%08x\",\"pool_bytes\":\"%08x\",\"placed\":%s,"
           "\"code_unchanged_at_return\":%s,\"bottom_fresh\":%s,\"owner_stack\":%s,\"preallocate\":%s,\"empty_budget_plan\":%s,"
           "\"bottom_code_valid\":%s,\"lease_bytes\":\"%08x\",\"placeholder_bytes\":\"%08x\"",
           B(tail),n,B(owner),B(reserve),h.family,h.allocate,h.release,begin,bytes,B(placed),B(unchanged),B(fresh),B(stack),B(pre),B(budget),B(code),
           lease.lease_bytes,fresh?lease.heap_bytes-lease.lease_bytes-64u:0u);
    if(argc>11&&fresh&&pre&&code){
        uint32_t temporary=(uint32_t)strtoul(argv[8],0,16),payload=(uint32_t)strtoul(argv[10],0,16),release_bytes=0u;
        if(!load(argv[7]))return 2;
        bool u1=code_unchanged();
        bool placeholder=kui_vmu_native_heap_bottom_placeholder(&lease,rd,NULL,1u,temporary);
        if(!load(argv[9]))return 2;
        bool u2=code_unchanged();
        bool allocated=placeholder&&kui_vmu_native_heap_bottom_allocated(&lease,rd,NULL,1u,payload);
        bool with_release=allocated&&kui_vmu_native_heap_lease_valid_with_release(&lease,rd,NULL,1u,temporary,&release_bytes);
        bool size=with_release&&release_bytes==lease.remaining*32u;
        bool code2=kui_vmu_native_heap_bottom_code_valid(&h,rd,NULL);
        if(!load(argv[11]))return 2;
        bool u3=code_unchanged();
        bool ready=size&&kui_vmu_native_heap_bottom_ready(&lease,rd,NULL,1u);
        bool valid=ready&&kui_vmu_native_heap_lease_valid(&lease,rd,NULL,1u);
        printf(",\"placeholder\":\"%08x\",\"bottom_placeholder\":%s,\"payload\":\"%08x\",\"bottom_allocated\":%s,"
               "\"lease_valid_with_release\":%s,\"release_size_right\":%s,\"bottom_code_valid_after\":%s,\"bottom_ready\":%s,"
               "\"lease_valid\":%s,\"code_unchanged_after_calls\":[%s,%s,%s],\"lease_begin\":\"%08x\",\"lease_end\":\"%08x\"",
               temporary,B(placeholder),payload,B(allocated),B(with_release),B(size),B(code2),B(ready),B(valid),
               B(u1),B(u2),B(u3),lease.begin,lease.payload+lease.lease_bytes);
    }
    printf("}\n");
    return 0;
}
