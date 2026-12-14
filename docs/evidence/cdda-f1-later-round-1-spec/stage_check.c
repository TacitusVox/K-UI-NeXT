/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds, round 1 spec (the zero tail and the top stack), host only; stage_check.sh and stage426.sh
 * build and run it. What the reader's stage does with a record K-UI's launch check wrote, from the stage's own
 * sources compiled with the CD music reader's switches, in the stage's order: the extent proof; the zero-tail
 * selection (the prototype's native_zero_tail_select) where the tree has KUI_NATIVE_ZERO_TAIL; the record
 * replay; the release head (readonly_release_replay_valid, the same words); the SDK coherence
 * (src/loader/vmu_native_sdk_coherence_stage.inc itself, on the image mapped at its load address); the bottom
 * placement against the stage; then the installers' stack rule as today and with the prototype's zero-tail
 * reserve, for the stack pointer the start-up model gave at the call (0: not modelled, left out). Not run here:
 * the budget plan, the lease transaction, the live comparisons (step 0 of the spec). Prints flags and addresses
 * only, never program bytes.
 * usage: stage_check 1ST_READ.BIN RECORD(1024 bytes, then the 32-byte pin) SP(hex) STAGE_END(hex) */
#define _GNU_SOURCE
#define KUI_VMU_NATIVE_PERSISTENT_PROBE 1
#define KUI_VMU_NATIVE_READONLY_PROBE 1
#define KUI_VMU_NATIVE_CACHED_CODE 1
#include "kui/vmu_native_passive.h"
#include "kui/vmu_native_patch.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/native_top_stack.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#define KUI_RETAIL_EXEC_ADDRESS UINT32_C(0x8c010000)
#define NATIVE_LOW_HEAP_HOOK UINT32_C(0x8c004200)
static uint32_t exec_bytes;
static struct kui_vmu_native_discovery native_driver;
static struct kui_vmu_native_layout passive_layout;
static struct kui_vmu_native_heap native_heap;
static struct kui_vmu_native_heap_call native_call;
static struct kui_vmu_native_exit native_exits;
static uint32_t native_word(uint32_t at) {return *(const uint32_t *)(uintptr_t)at;}
static bool passive_entry(uint32_t at,uint32_t dest,uint32_t bytes) {(void)at;(void)dest;(void)bytes;return false;}
static void kui_native_passive_publish(uint32_t begin,uint32_t end) {(void)begin;(void)end;abort();}
#include "src/loader/vmu_native_sdk_coherence_stage.inc"
static bool release_head(void) { /* vmu_native_passive_stage.inc, readonly_release_replay_valid */
    uint32_t address=native_heap.release|0x80000000u;
    const uint16_t *op=(const void *)(uintptr_t)address;
#if KUI_NATIVE_PD107
    const uint16_t save=native_heap.family==KUI_VMU_NATIVE_HEAP_V201 ||
        native_heap.family==KUI_VMU_NATIVE_HEAP_V101?0x6503u:0x6703u;
#else
    const uint16_t save=native_heap.family==KUI_VMU_NATIVE_HEAP_V201?0x6503u:0x6703u;
#endif
    if(op[0]!=0x0002u || (op[1]&0xff00u)!=0x9300u || op[2]!=0x4009u ||
       op[3]!=0x4009u || op[4]!=0xc90fu || op[5]!=save ||
       op[6]!=0x0002u || op[7]!=0x2039u || op[8]!=0xcbf0u || op[9]!=0x400eu) return false;
    uint32_t literal=address+6u+2u*(op[1]&255u);
    return literal>=KUI_RETAIL_EXEC_ADDRESS && literal-KUI_RETAIL_EXEC_ADDRESS<=exec_bytes-2u &&
        *(const uint16_t *)(uintptr_t)literal==0xff0fu;
}
static const char *tf(bool b) {return b?"true":"false";}
static void map_ram(uint32_t at) {
    void *p=mmap((void *)(uintptr_t)at,0xff0000u,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    if(p!=(void *)(uintptr_t)at) exit(3);
}
int main(int argc,char **argv) {
    if(argc!=5)return 2;
    FILE *p=fopen(argv[1],"rb");if(!p)return 2;
    fseek(p,0,SEEK_END);long length=ftell(p);fseek(p,0,SEEK_SET);
    unsigned char *boot=malloc((size_t)length);
    if(!boot || fread(boot,1,(size_t)length,p)!=(size_t)length)return 2;
    fclose(p);
    unsigned char rec[1056];p=fopen(argv[2],"rb");
    if(!p || fread(rec,1,sizeof(rec),p)!=sizeof(rec))return 2;
    fclose(p);
    const uint32_t sp=(uint32_t)strtoul(argv[3],NULL,16),stage_end=(uint32_t)strtoul(argv[4],NULL,16);
    map_ram(KUI_RETAIL_EXEC_ADDRESS);map_ram(KUI_RETAIL_EXEC_ADDRESS|UINT32_C(0x20000000));
    memcpy((void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,boot,(size_t)length);
    memcpy((void *)(uintptr_t)(KUI_RETAIL_EXEC_ADDRESS|UINT32_C(0x20000000)),boot,(size_t)length);
    const uint32_t load=KUI_RETAIL_EXEC_ADDRESS;size_t n=0;
    bool extent=kui_vmu_native_program_extent(boot,(size_t)length,load,&n);
    bool tail=false;
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    const uint32_t named=(uint32_t)rec[24]|(uint32_t)rec[25]<<8|(uint32_t)rec[26]<<16|(uint32_t)rec[27]<<24;
    if(extent && n==(size_t)length && named<n && kui_vmu_native_program_zero_tail(boot,n,load,named)) {n=named;tail=true;}
#endif
    struct kui_vmu_native_resolution out;
    bool ok=extent && kui_vmu_native_resolution_cache_replay(boot,n,load,rec,1024u,rec+1024,&out);
    printf("{\"source\":%ld,\"extent\":%zu,\"zero_tail\":%s,\"replay\":%s",length,n,tf(tail),tf(ok));
    if(ok) {
        exec_bytes=(uint32_t)n;native_driver=out.driver;passive_layout=out.layout;native_heap=out.heap;
        native_call=out.call;native_exits=out.exits;
        uint32_t begin=KUI_VMU_NATIVE_HEAP_POOL_BEGIN(out.heap.family,out.call.entry_begin);
#if KUI_NATIVE_PD107
        uint32_t named_begin=KUI_VMU_NATIVE_HEAP_IS_V101(out.heap.family)?out.call.entry_begin+32u:out.call.entry_begin;
#else
        uint32_t named_begin=out.call.entry_begin;
#endif
        bool placed=kui_vmu_native_stage_bottom_allocation_safe(&out.heap,(uint32_t)n,UINT32_C(0x8ce00000),stage_end,
            named_begin,out.call.entry_bytes);
        printf(",\"driver\":%u,\"heap\":\"%u/%u\",\"exit\":%u,\"call\":[\"%08X\",\"%08X\",\"%08X\"],"
               "\"pool\":[\"%08X\",%u],\"pool_end\":\"%08X\",\"release_head\":%s,\"coherence\":%s,\"placed\":%s",
            (unsigned)out.driver.family,(unsigned)out.heap.family,(unsigned)out.heap.layout,(unsigned)out.exits.family,
            (unsigned)out.call.load,(unsigned)out.call.call,(unsigned)out.call.return_pr,(unsigned)begin,
            (unsigned)(out.call.entry_bytes&~31u),(unsigned)(begin+(out.call.entry_bytes&~31u)),tf(release_head()),
            tf(native_sdk_coherence_after_image_proof()),tf(placed));
        if(sp) {
            bool today=kui_native_owner_stack_ok(sp,named_begin,out.call.entry_bytes),reserve=false;
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
            reserve=tail && kui_native_top_stack_reserve_ok(sp,named_begin,out.call.entry_bytes);
#endif
            printf(",\"sp\":\"%08X\",\"stack_today\":%s,\"stack_reserve\":%s",(unsigned)sp,tf(today),tf(reserve));
        }
    }
    printf("}\n");
    return ok?0:1;
}
