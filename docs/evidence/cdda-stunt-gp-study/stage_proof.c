/* SPDX-License-Identifier: GPL-3.0-only */
/* Stunt GP (E) study: the checks that the reader's start-up stage and its worker's start make after the record has been
 * replayed, run with their own code on this program. RAM is mapped at the console's addresses, as
 * tests/test_vmu_native_sdk_coherence_install.c does it.
 * 1. At the launch, the program as the disc has it: the pinned record replays, and the check of the controller library's
 *    entry (native_sdk_coherence_after_image_proof) passes.
 * 2. At the pool's start-up, with the rows applied, on the four memory states of the reader's allocation that the start-up
 *    model leaves (model.sh): every check of kui_vmu_observe_stage_install and native_allocate_bottom, in their order.
 * 3. The reader's start: its list of protected ranges (protect_sdk, vmu_native_passive.c) against the pool and the lease, its
 *    preparation of the library's entry, and the stage's redirection of it, which may change one literal only.
 * Prints addresses, sizes and answers only, never program bytes.
 * usage: stage_proof PROGRAM HOOK_RAM_PREFIX PLACEHOLDER(hex) PAYLOAD(hex) STACK(hex) */
#define _GNU_SOURCE
#include "kui/vmu_native_passive.h"
#include "kui/vmu_native_patch.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_heap_budget.h"
#include "kui/vmu_native_lifetime.h"
#include "kui/native_top_stack.h"
#include "kui/hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#if !KUI_VMU_NATIVE_PERSISTENT_PROBE || !KUI_VMU_NATIVE_READONLY_PROBE || !KUI_VMU_NATIVE_CACHED_CODE
#error "the CD music reader's stage has all three (build.sh)"
#endif
#define NATIVE_LOW_HEAP_HOOK UINT32_C(0x8c004200)
#define LEASE UINT32_C(0x47000)
/* a place inside the reader's own memory for the worker's stand-in table and state */
#define DEST UINT32_C(0xac245460)
#define BYTES UINT32_C(0x4000)
static uint32_t exec_bytes;
static struct kui_vmu_native_discovery native_driver;
static struct kui_vmu_native_layout passive_layout;
static struct kui_vmu_native_heap native_heap;
static struct kui_vmu_native_heap_call native_call;
static struct kui_vmu_native_exit native_exits;
static uint32_t published_begin,published_end;static unsigned publishes;
static uint32_t native_word(uint32_t at) {return *(const volatile uint32_t *)(uintptr_t)at;}
static bool passive_entry(uint32_t at,uint32_t dest,uint32_t bytes) {
    dest-=UINT32_C(0x20000000);return !(at&1u) && at>=dest+80u && at<dest+bytes;
}
static void kui_native_passive_publish(uint32_t begin,uint32_t end) {published_begin=begin;published_end=end;++publishes;}
#include "vmu_native_sdk_coherence_stage.inc"
#include "vmu_native_sdk_coherence.h"
struct native_large_row {uint32_t bytes,crc;uint8_t sha256[32],digest[32],wire[1024];};
static const struct native_large_row rows[]={
#include "large-row.inc"
};
#define row rows[0]
static int bad;
static void check(const char *what,bool ok) {printf("  %-88s %s\n",what,ok?"yes":"NO");if(!ok)bad=1;}
static uint8_t *memory;
static bool reads(void *context,uint32_t a,uint32_t *v) {
    (void)context;uint32_t p=a&UINT32_C(0x1fffffff);
    if((p&3u) || p<UINT32_C(0x0c000000) || p>UINT32_C(0x0cfffffc)) return false;
    memcpy(v,memory+(p-UINT32_C(0x0c000000)),4u);return true;
}
static void state(const char *prefix,const char *ending) {
    char path[1024];snprintf(path,sizeof path,"%s%s",prefix,ending);FILE *f=fopen(path,"rb");
    if(!f || fread(memory,1,1u<<24,f)!=1u<<24) {perror(path);exit(3);}
    fclose(f);
}
int main(int argc,char **argv) {
    if(argc!=6) return 2;
    const uint32_t temporary=(uint32_t)strtoul(argv[3],NULL,16),payload=(uint32_t)strtoul(argv[4],NULL,16),sp=(uint32_t)strtoul(argv[5],NULL,16);
    int fd=memfd_create("ram",0);if(fd<0 || ftruncate(fd,1<<24)) return 3;
    for(unsigned i=0;i<3u;i++) {
        static const uint32_t at[3]={0x8c000000u,0xac000000u,0x0c000000u};
        void *p=mmap((void *)(uintptr_t)at[i],1u<<24,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_FIXED_NOREPLACE,fd,0);
        if(p!=(void *)(uintptr_t)at[i]) {perror("mmap");return 3;}
    }
    memory=(uint8_t *)(uintptr_t)UINT32_C(0x8c000000);
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    exec_bytes=(uint32_t)fread(memory+0x10000u,1,4u<<20,f);fclose(f);
    printf("1. at the launch, on the program as the disc has it\n");
    static struct kui_vmu_native_resolution r;
    check("the pinned record replays",exec_bytes==row.bytes && kui_vmu_native_resolution_cache_replay(memory+0x10000u,exec_bytes,
        KUI_RETAIL_EXEC_ADDRESS,row.wire,sizeof row.wire,row.digest,&r));
    if(bad) return 1;
    native_driver=r.driver;passive_layout=r.layout;native_heap=r.heap;native_call=r.call;native_exits=r.exits;
    uint32_t slot=0u;
    check("the controller library's entry is the reviewed one",native_sdk_coherence_window_valid());
    check("so is the way its wrapper calls it, and the call's literal lies clear of the record's ranges",native_sdk_coherence_slot(&slot));
    check("the stage's check says yes",native_sdk_coherence_after_image_proof());
    printf("  library entry %08X, wrapper %08X, the literal that will be redirected %08X\n",(unsigned)passive_layout.initializer,
        (unsigned)passive_layout.initializer_wrapper,(unsigned)slot);
    printf("2. at the pool's start-up, with the rows applied (memory from the model)\n");
    struct kui_vmu_native_heap_lease lease;
    const uint32_t begin=native_call.entry_begin,bytes=native_call.entry_bytes;
    state(argv[2],"");
    check("the pool's own words name the record's pool, one free block",kui_vmu_native_heap_bottom_fresh(&native_heap,reads,NULL,begin,
        bytes,1u,LEASE,&lease));
    check("the caller's stack is where the reader accepts one",kui_native_owner_stack_ok(sp,begin,bytes));
    check("the free block takes the reader's memory",kui_vmu_native_heap_preallocate(&lease,reads,NULL,1u));
    struct kui_vmu_native_heap_budget budget;
    const int plan=kui_vmu_native_heap_budget_prepare(memory+0x10000u,exec_bytes,&native_heap,&native_call,reads,NULL,LEASE+32u,&budget);
    check("no private-pool plan applies, and none is half matched",plan==KUI_VMU_NATIVE_HEAP_BUDGET_NONE && !budget.reserve_address);
    check("the allocator's code is the reviewed one",kui_vmu_native_heap_bottom_code_valid(&native_heap,reads,NULL));
    printf("  stack %08X, borrowed %08X, reader's memory %08X\n",(unsigned)sp,(unsigned)temporary,(unsigned)payload);
    state(argv[2],".1");
    check("after the first allocation (the borrowed rest)",kui_vmu_native_heap_bottom_placeholder(&lease,reads,NULL,1u,temporary));
    state(argv[2],".2");uint32_t release=0u;
    check("after the second (the reader's memory)",kui_vmu_native_heap_bottom_allocated(&lease,reads,NULL,1u,payload));
    check("the borrowed rest may be given back",kui_vmu_native_heap_lease_valid_with_release(&lease,reads,NULL,1u,temporary,&release) &&
        release==lease.remaining*32u);
    state(argv[2],".3");
    check("after it is given back",kui_vmu_native_heap_bottom_ready(&lease,reads,NULL,1u) && kui_vmu_native_heap_lease_valid(&lease,reads,NULL,1u));
    printf("3. the reader's start\n");
    static struct kui_vmu_native_passive_config c;
    c.version=1u;c.bytes=sizeof c;c.driver=native_driver;c.layout=passive_layout;c.lease=lease;c.tx_base=passive_layout.tx_base;c.exits=native_exits;
    /* protect_sdk's list, in its order */
    static struct kui_vmu_native_lifetime_range range[KUI_VMU_NATIVE_LIFETIME_RANGES];size_t count=0u;
    #define RANGE(at,size) range[count++]=(struct kui_vmu_native_lifetime_range){(at),(size)}
    RANGE(c.driver.load_address,c.driver.image_bytes);RANGE(c.tx_base,2u*KUI_NATIVE_TX_STRIDE(c.layout.inputs));
    RANGE(c.driver.manager_initial,0x1100u);RANGE(c.driver.manager_cell,4u);RANGE(c.driver.lock_cell,5u);RANGE(c.driver.completion_slot,4u);
    RANGE(c.layout.rx_base,4u);RANGE(c.layout.input_array,c.layout.inputs*4u);RANGE(c.layout.index_array,c.layout.inputs*4u);
    RANGE(c.layout.gun_flag,4u);RANGE(c.layout.timer1_callback,4u);RANGE(c.layout.timer2_callback,4u);
    for(unsigned i=0;i<KUI_VMU_NATIVE_RX_SLOTS;i++) if(c.layout.rx_slots[i]) RANGE(c.layout.rx_slots[i],1024u);
    static struct kui_vmu_native_lifetime_plan life;
    check("its protected ranges are accepted",kui_vmu_native_lifetime_prepare(&life,&lease,reads,NULL,1u,range,count));
    check("and none of them lies in the game's pool",life.count==0u);
    printf("  ranges %zu, of them in the pool %u\n",count,(unsigned)life.count);
    check("it prepares the library's entry",kui_vmu_native_sdk_coherence_prepare(&c)==1);
    /* The stand-in for the worker's export table, as the repository's own test makes it. */
    uint32_t *table=(void *)(uintptr_t)(DEST+0x80u),*words=(void *)(uintptr_t)(DEST+BYTES);
    const uint32_t t[10]={UINT32_C(0x4b545231),2u,40u,DEST-0x20000000u+0x100u,DEST-0x20000000u+0x200u,DEST-0x20000000u+0x300u,
        DEST-0x20000000u+0x400u,DEST+0x500u,DEST+0x600u,DEST+BYTES};
    memcpy(table,t,sizeof t);for(unsigned i=0;i<12u;i++) words[i]=kui_vmu_native_sdk_coherence_state[i];
    const struct kui_vmu_native_passive_exports e={.trace_exports=DEST+0x80u,.bss_begin=DEST+BYTES,.bss_end=DEST+BYTES+0x100u,.stack_bottom=DEST+0x10000u};
    static uint8_t before[4u<<20];memcpy(before,memory+0x10000u,exec_bytes);
    check("the stage redirects it",native_sdk_coherence_install(&e,DEST,BYTES)==1 && publishes==1u);
    size_t changed=0u,first=0u;for(size_t i=0;i<exec_bytes;i+=4u) if(memcmp(before+i,memory+0x10000u+i,4u)) {if(!changed++) first=i;}
    check("one word of the program changes, that literal",changed==1u && KUI_RETAIL_EXEC_ADDRESS+first==slot && published_begin==slot && published_end==slot+4u);
    printf("%s\n",bad?"A CHECK FAILED":"every check passed");return bad;
}
