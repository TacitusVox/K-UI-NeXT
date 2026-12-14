/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds, round 1, step 0 (host only; docs/cdda-f1-later-round-1-spec.md 5): F-1's review, check 2 (the
 * record, with the budget plan) and check 5 (the live comparisons), for the four zero-tail programs. Round 4's
 * step-0 stage_check.c (F-1's proto/stage_replay.c with the CD music reader's pd 1.07 arms), taught the
 * prototype's zero-tail selection and the top window's reserve (spec 3.6, 3.7; proto.patch):
 *   - the selection, as native_zero_tail_select(): only where the extent proof gave the whole file, the image
 *     size the record names (wire bytes 24 to 27) less than the file, and kui_vmu_native_program_zero_tail() on
 *     the image with that prefix; then the executable size is the prefix for the replay and every check after it;
 *   - the stack rule: the owner rule as today, or, on a zero-tail launch, kui_native_top_stack_reserve_ok();
 *     both are printed (owner_stack, reserve_stack) and stack_rule is the installer's whole condition.
 * Everything else is round 4's (the replay's own tests, the release head, the placement, the coherence check,
 * the budget plan, the live comparisons). Compiled from the prototype tree with the CD music reader's stage
 * defines and KUI_NATIVE_ZERO_TAIL (stage_defs_host.txt). Prints flags and addresses only.
 * usage: stage_check STARTUP WIRE DIGEST STAGE_END(hex) SP(hex)
 * STAGE_REPLAY_LIVE=dump: the model's memory (16 MiB) where the live comparisons are made. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/vmu_native_heap_budget.h"
#include "kui/vmu_native_background.h"
#include "kui/retail_loader_layout.h"
#include "kui/native_top_stack.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_runtime.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_discovery.h"
#if !KUI_NATIVE_PD107 || !KUI_NATIVE_PD107_RAM_END || !KUI_NATIVE_ZERO_TAIL
#error "build with the CD music reader's stage defines and KUI_NATIVE_ZERO_TAIL (stage_defs_host.txt)"
#endif
#define STAGE UINT32_C(0x8ce00000)
static const uint8_t *g_image;static size_t g_n;
static bool image_read(void *context,uint32_t address,uint32_t *out) {
    (void)context;uint32_t p=address&UINT32_C(0x1fffffff);
    if((address&3u) || p<UINT32_C(0x0c010000) || p-UINT32_C(0x0c010000)>g_n || g_n-(p-UINT32_C(0x0c010000))<4u) return false;
    const uint8_t *q=g_image+(p-UINT32_C(0x0c010000));
    *out=(uint32_t)q[0]|(uint32_t)q[1]<<8|(uint32_t)q[2]<<16|(uint32_t)q[3]<<24;return true;
}
static const char *tf(bool b) {return b?"true":"false";}
static struct kui_vmu_native_discovery native_driver;
static struct kui_vmu_native_layout passive_layout;
static struct kui_vmu_native_heap native_heap;
static struct kui_vmu_native_exit native_exits;
static uint32_t exec_bytes;static unsigned g_unmapped;static uint8_t g_zero[0x2000];
static uintptr_t host_map(uint32_t address) {
    uint32_t p=address&UINT32_C(0x1fffffff);
    if(p<UINT32_C(0x0c010000) || p-UINT32_C(0x0c010000)>=g_n) {g_unmapped++;return (uintptr_t)g_zero;}
    return (uintptr_t)(g_image+(p-UINT32_C(0x0c010000)));
}
static uint32_t native_word(uint32_t address) {
    const uint8_t *q=(const void *)host_map(address);
    return (uint32_t)q[0]|(uint32_t)q[1]<<8|(uint32_t)q[2]<<16|(uint32_t)q[3]<<24;
}
/* The stage's SDK coherence check, unchanged but for where it reads (F-1's make_coherence_host.py on 98e7183e). */
#include "coherence_host.inc"
static uint8_t *slurp(const char *name,size_t *n) {
    FILE *f=fopen(name,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);long l=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *p=malloc((size_t)l+1u);if(!p||fread(p,1,(size_t)l,f)!=(size_t)l)return NULL;fclose(f);*n=(size_t)l;return p;
}
static uint16_t h16(const uint8_t *p) {return (uint16_t)(p[0]|(uint16_t)p[1]<<8);}
int main(int argc,char **argv) {
    if(argc!=6) return 2;
    size_t length,wn,dn;uint8_t *image=slurp(argv[1],&length),*wire=slurp(argv[2],&wn),*digest=slurp(argv[3],&dn);
    if(!image||!wire||!digest||wn!=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES||dn!=32u) return 2;
    uint32_t stage_end=(uint32_t)strtoul(argv[4],NULL,16),sp=(uint32_t)strtoul(argv[5],NULL,16);
    const uint32_t load=UINT32_C(0x8c010000);size_t n=0u;
    if(!kui_vmu_native_program_extent(image,length,load,&n)) n=length;
    /* native_zero_tail_select(): the record names fewer bytes than the whole file, and the tail holds. */
    const uint32_t named=(uint32_t)wire[24]|(uint32_t)wire[25]<<8|(uint32_t)wire[26]<<16|(uint32_t)wire[27]<<24;
    bool tail=false;
    if(n==length && named<n && kui_vmu_native_program_zero_tail(image,n,load,named)) {n=named;tail=true;}
    g_image=image;g_n=n;
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    bool replay=kui_vmu_native_resolution_cache_replay(image,n,load,wire,wn,digest,r);
    printf("{\"source\":%zu,\"zero_tail\":%s,\"executable\":%zu,\"stage_replay\":%s",length,tf(tail),n,tf(replay));
    if(replay) {
        const struct kui_vmu_native_heap *h=&r->heap;
        bool v101=KUI_VMU_NATIVE_HEAP_IS_V101(h->family);
        /* native_resolution_replay(): the entries' phases, then readonly_release_replay_valid(). */
        bool phases=!(h->initializer&3u) && (h->release&3u)==KUI_VMU_NATIVE_HEAP_RELEASE_PHASE(h->family);
        const uint16_t save=h->family==KUI_VMU_NATIVE_HEAP_V201 || v101?0x6503u:0x6703u;
        uint32_t at=(h->release&UINT32_C(0x1fffffff))-UINT32_C(0x0c010000);bool head=false;
        if(at<=n && n-at>=20u) {
            uint16_t op[10];for(unsigned i=0;i<10u;i++) op[i]=h16(image+at+2u*i);
            head=op[0]==0x0002u && (op[1]&0xff00u)==0x9300u && op[2]==0x4009u && op[3]==0x4009u && op[4]==0xc90fu &&
                op[5]==save && op[6]==0x0002u && op[7]==0x2039u && op[8]==0xcbf0u && op[9]==0x400eu;
        }
        uint32_t pool=v101?r->call.entry_begin+32u:r->call.entry_begin;   /* NATIVE_CALL_POOL_BEGIN */
        bool placed=kui_vmu_native_stage_bottom_allocation_safe(h,(uint32_t)n,STAGE,stage_end,pool,r->call.entry_bytes);
        bool stack=kui_native_owner_stack_ok(sp,pool,r->call.entry_bytes);
        bool reserve=tail && kui_native_top_stack_reserve_ok(sp,pool,r->call.entry_bytes);
        printf(",\"owner_stack\":%s,\"reserve_stack\":%s,\"stack_rule\":%s",tf(stack),tf(reserve),tf(stack||reserve));
        printf(",\"entry_phases\":%s,\"release_head\":%s,\"placed\":%s,\"tail_call\":%s,"
               "\"driver_family\":%u,\"heap_family\":%u,\"heap_layout\":%u,\"exit_family\":%u,"
               "\"call\":[\"%08x\",\"%08x\",\"%08x\"],\"r4_r5\":[\"%08x\",\"%08x\"],\"pool\":\"%08x\"",
            tf(phases),tf(head),tf(placed),tf(kui_vmu_native_heap_call_is_tail(h,&r->call)),
            r->driver.family,h->family,h->layout,r->exits.family,
            r->call.load,r->call.call,r->call.return_pr,r->call.entry_begin,r->call.entry_bytes,pool);
        native_driver=r->driver;passive_layout=r->layout;native_heap=r->heap;native_exits=r->exits;exec_bytes=(uint32_t)n;
        bool coherent=native_sdk_coherence_after_image_proof();
        /* pd 1.07 (family 5) keeps the lock's cached pointer: the stage's check returns at once
         * (kui_vmu_native_cached_lock, families 2, 4 and 5). */
        printf(",\"coherence\":%s,\"coherence_skipped_by_family\":%s,\"unmapped_reads\":%u",tf(coherent),
            tf(kui_vmu_native_cached_lock(r->driver.family)),g_unmapped);
        /* native_budget_prepare(): 1.35, 2.01 and 1.01 take the empty plan once metadata and slot hold. */
        if(h->family==KUI_VMU_NATIVE_HEAP_DIRECT32 || KUI_VMU_NATIVE_HEAP_IS_V201(h->family) || v101)
            printf(",\"budget\":%d",kui_vmu_native_heap_metadata_valid(h) && h->initializer_slot?0:-1);
        else {
            struct kui_vmu_native_heap_budget budget;
            int b=(int)kui_vmu_native_heap_budget_prepare(image,n,h,&r->call,image_read,NULL,
                KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES+32u,&budget);
            printf(",\"budget\":%d",b);
        }
        if(getenv("STAGE_REPLAY_LIVE")) {
            size_t ln;uint8_t *live=slurp(getenv("STAGE_REPLAY_LIVE"),&ln);if(!live||ln!=0x1000000u) return 2;
#define LIVE(a) (live+((a)&UINT32_C(0x1fffffff))-UINT32_C(0x0c000000))
#define FILEP(a) (image+((a)&UINT32_C(0x1fffffff))-UINT32_C(0x0c010000))
            uint32_t code=h->family==KUI_VMU_NATIVE_HEAP_V201?0x270u:
                (v101 || h->family==KUI_VMU_NATIVE_HEAP_DIRECT32)?0x268u:0x1d0u;
            bool heap_code=!memcmp(LIVE(h->initializer),FILEP(h->initializer),code);
            bool windows=!memcmp(LIVE(h->initializer),FILEP(h->initializer),12u) &&
                !memcmp(LIVE(h->release),FILEP(h->release),20u);
            bool exits=true;for(unsigned i=0;i<r->exits.count;i++) exits&=!memcmp(LIVE(r->exits.entries[i]),FILEP(r->exits.entries[i]),12u);
            static const uint16_t pd107[8]={0x63e2u,0x9050u,0x023eu,0x12d6u,0xe500u,0x63e2u,0x9050u,0x0356u};
            bool submit;
            if(kui_vmu_native_pd107(r->driver.family)) {
                const uint8_t *w=LIVE(r->driver.submit);
                submit=!memcmp(w,pd107,sizeof(pd107)) && h16(w+0xa6u)==0x10ecu && h16(w+0xb0u)==0x0fd0u;
            } else {
                static const uint16_t original[6]={0x9028u,0x63e2u,0x023eu,0x12c6u,0x9029u,0x63e2u};
                submit=!memcmp(LIVE(r->driver.submit),original,sizeof(original));
            }
            uint32_t slot;memcpy(&slot,LIVE(r->driver.completion_slot),4u);
            printf(",\"live\":{\"heap_code\":%s,\"release_head\":%s,\"exit_entries\":%s,\"submit_head\":%s,\"completion_slot\":%s},"
                   "\"live_code_bytes\":\"%x\",\"exit_count\":%u",
                tf(heap_code),tf(windows),tf(exits),tf(submit),tf(slot==r->driver.consumer),code,(unsigned)r->exits.count);
        }
    }
    printf("}\n");return 0;
}
