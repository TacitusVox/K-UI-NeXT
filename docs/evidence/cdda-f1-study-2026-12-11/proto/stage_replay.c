/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 study (host only): what the installed CD music reader's stage does with a record K-UI hands it, run from
 * the production sources compiled with that stage's own defines (the reader's build log). In the stage's order
 * (src/loader/vmu_native_passive_stage.inc, native_resolution_replay): the replay with the record's digest, the
 * release head, and the bottom placement against the stage; then the installer's stack rule for the stack
 * pointer the start-up model gives, and the private-pool budget plan with a reader that sees the program only.
 * Prints flags and addresses only.
 * usage: stage_replay STARTUP WIRE DIGEST STAGE_END(hex) SP(hex) [WRAPPER_SHIFT]
 * STAGE_REPLAY_LIVE=dump (opt-in): the start-up model's memory when the game's first start-up heap call has
 * returned (emu.c's EMU_DUMP). Adds the live comparisons the stage's installer makes there before it patches
 * (its reports 3 and 9): the allocator's code, the release head, the exit entries and the submit head as at
 * load, and the controller's completion slot still holding its consumer.
 * WRAPPER_SHIFT (a control of this tool): the coherence check runs with the record's wrapper address moved by
 * that many bytes, and must then refuse. */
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
#define STAGE UINT32_C(0x8ce00000)
static const uint8_t *g_image;static size_t g_n;
static bool image_read(void *context,uint32_t address,uint32_t *out) {
    (void)context;uint32_t p=address&UINT32_C(0x1fffffff);
    if((address&3u) || p<UINT32_C(0x0c010000) || p-UINT32_C(0x0c010000)>g_n || g_n-(p-UINT32_C(0x0c010000))<4u) return false;
    const uint8_t *q=g_image+(p-UINT32_C(0x0c010000));
    *out=(uint32_t)q[0]|(uint32_t)q[1]<<8|(uint32_t)q[2]<<16|(uint32_t)q[3]<<24;return true;
}
static const char *tf(bool b) {return b?"true":"false";}
/* The stage's SDK coherence check (native_sdk_coherence_after_image_proof), unchanged but for where it reads:
 * coherence_host.inc is make_coherence_host.py's copy, whose reads of the game's RAM go to the program file.
 * At that point of a launch the RAM at 8C010000 holds the program as loaded. */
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
#include "coherence_host.inc"
static uint8_t *slurp(const char *name,size_t *n) {
    FILE *f=fopen(name,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);long l=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *p=malloc((size_t)l+1u);if(!p||fread(p,1,(size_t)l,f)!=(size_t)l)return NULL;fclose(f);*n=(size_t)l;return p;
}
int main(int argc,char **argv) {
    if(argc!=6 && argc!=7) return 2;
    size_t length,wn,dn;uint8_t *image=slurp(argv[1],&length),*wire=slurp(argv[2],&wn),*digest=slurp(argv[3],&dn);
    if(!image||!wire||!digest||wn!=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES||dn!=32u) return 2;
    uint32_t stage_end=(uint32_t)strtoul(argv[4],NULL,16),sp=(uint32_t)strtoul(argv[5],NULL,16);
    const uint32_t load=UINT32_C(0x8c010000);size_t n=0u;
    if(!kui_vmu_native_program_extent(image,length,load,&n)) n=length;
    g_image=image;g_n=n;
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    bool replay=kui_vmu_native_resolution_cache_replay(image,n,load,wire,wn,digest,r);
    printf("{\"stage_replay\":%s",tf(replay));
    if(replay) {
        /* readonly_release_replay_valid(): the release head in the program. */
        uint32_t at=(r->heap.release&UINT32_C(0x1fffffff))-UINT32_C(0x0c010000);bool head=false;
        if(at<=n && n-at>=20u) {
            uint16_t op[10];for(unsigned i=0;i<10u;i++) op[i]=(uint16_t)(image[at+2u*i]|(uint16_t)image[at+2u*i+1u]<<8);
            head=op[0]==0x0002u && (op[1]&0xff00u)==0x9300u && op[2]==0x4009u && op[3]==0x4009u && op[4]==0xc90fu &&
                op[5]==0x6703u && op[6]==0x0002u && op[7]==0x2039u && op[8]==0xcbf0u && op[9]==0x400eu;
        }
        bool placed=kui_vmu_native_stage_bottom_allocation_safe(&r->heap,(uint32_t)n,STAGE,stage_end,
            r->call.entry_begin,r->call.entry_bytes);
        bool stack=kui_native_owner_stack_ok(sp,r->call.entry_begin,r->call.entry_bytes);
        printf(",\"release_head\":%s,\"aligned_entries\":%s,\"placed\":%s,\"owner_stack\":%s,\"tail_call\":%s,"
               "\"driver_family\":%u,\"heap_family\":%u,\"exit_family\":%u,\"call\":[%u,%u,%u],\"pool\":[%u,%u]",
            tf(head),tf(!((r->heap.initializer|r->heap.release)&3u)),tf(placed),tf(stack),
            tf(kui_vmu_native_heap_call_is_tail(&r->heap,&r->call)),r->driver.family,r->heap.family,r->exits.family,
            r->call.load,r->call.call,r->call.return_pr,r->call.entry_begin,r->call.entry_bytes);
        native_driver=r->driver;passive_layout=r->layout;native_heap=r->heap;native_exits=r->exits;exec_bytes=(uint32_t)n;
        if(argc==7) passive_layout.initializer_wrapper+=(uint32_t)strtoul(argv[6],NULL,0);
        bool coherent=native_sdk_coherence_after_image_proof();
        printf(",\"coherence\":%s,\"coherence_skipped_by_family\":%s,\"unmapped_reads\":%u",tf(coherent),
            tf(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_V1),g_unmapped);
        if(r->heap.family==KUI_VMU_NATIVE_HEAP_TAIL32) {
            struct kui_vmu_native_heap_budget budget;
            int b=(int)kui_vmu_native_heap_budget_prepare(image,n,&r->heap,&r->call,image_read,NULL,
                KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES+32u,&budget);
            printf(",\"budget\":%d",b);
        }
        if(getenv("STAGE_REPLAY_LIVE")) {
            size_t ln;uint8_t *live=slurp(getenv("STAGE_REPLAY_LIVE"),&ln);if(!live||ln!=0x1000000u) return 2;
#define LIVE(a) (live+((a)&UINT32_C(0x1fffffff))-UINT32_C(0x0c000000))
#define FILEP(a) (image+((a)&UINT32_C(0x1fffffff))-UINT32_C(0x0c010000))
            uint32_t code=r->heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32?0x268u:0x1d0u;
            bool heap_code=!memcmp(LIVE(r->heap.initializer),FILEP(r->heap.initializer),code);
            bool release=!memcmp(LIVE(r->heap.release),FILEP(r->heap.release),20u);
            bool exits=true;for(unsigned i=0;i<r->exits.count;i++) exits&=!memcmp(LIVE(r->exits.entries[i]),FILEP(r->exits.entries[i]),12u);
            static const uint16_t original[6]={0x9028u,0x63e2u,0x023eu,0x12c6u,0x9029u,0x63e2u};
            bool submit=!memcmp(LIVE(r->driver.submit),original,sizeof(original));
            uint32_t slot;memcpy(&slot,LIVE(r->driver.completion_slot),4u);
            printf(",\"live\":{\"heap_code\":%s,\"release_head\":%s,\"exit_entries\":%s,\"submit_head\":%s,\"completion_slot\":%s}",
                tf(heap_code),tf(release),tf(exits),tf(submit),tf(slot==r->driver.consumer));
        }
    }
    printf("}\n");return 0;
}
