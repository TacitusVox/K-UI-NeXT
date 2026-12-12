/* SPDX-License-Identifier: GPL-3.0-only */
/* Early-SDK study (docs/cdda-early-sdk-study.md), question 3: where a program would land if K-UI and the
 * reader knew its card-interrupt table and its controller driver. Production sources, unchanged: the heap
 * (the plain scan, then the 2.01 scan), its start-up call proof and release head as
 * docs/evidence/cdda-f1-study-2026-12-11/proto/rows_gates.c runs them; the exit check as the record builder
 * runs it, with the three windows the reader would patch: the early driver's 12-byte submit window (given on
 * the command line, from driver_survey.py), the allocator's initializer and its release head; and K-UI's three
 * pool rules and the stage placement on the pool. Where K-UI's call proof fails, a pool may be given on the
 * command line (the F-1 study's model call, model-base.jsonl) and the rules are worked out on it, marked
 * "model". Nothing here builds a record: the driver and layout parts are the study's design, not code.
 * Prints flags, numbers and addresses only, never program bytes.
 * usage: landing STARTUP SUBMIT(hex, 0 none) RULE_BITS(hex) STAGE_END(hex) [MODEL_BEGIN MODEL_BYTES (hex)] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_sdk_sci_family.h"
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_stage_placement.h"
#define STAGE UINT32_C(0x8ce00000)
static const char *tf(bool b) {return b?"true":"false";}
static uint32_t physical(uint32_t a) {return a&UINT32_C(0x1fffffff);}
/* vmu_native_resolution_cache.c's release_window, copied as rows_gates.c copies it. */
static bool release_window(const void *image,size_t n,uint32_t load,uint32_t release,uint16_t save) {
    uint32_t address=physical(release),base=physical(load);
    if(address<base || address-base>n || n-(address-base)<20u) return false;
    const uint8_t *p=(const uint8_t *)image+address-base;
    uint16_t op[10];for(unsigned i=0;i<10u;i++) op[i]=(uint16_t)(p[2u*i]|(uint16_t)p[2u*i+1u]<<8);
    if(op[0]!=0x0002u || (op[1]&0xff00u)!=0x9300u || op[2]!=0x4009u || op[3]!=0x4009u ||
       op[4]!=0xc90fu || op[5]!=save || op[6]!=0x0002u || op[7]!=0x2039u ||
       op[8]!=0xcbf0u || op[9]!=0x400eu) return false;
    uint32_t literal=address+6u+2u*(op[1]&255u);
    if(literal<base || literal-base>n-2u) return false;
    p=(const uint8_t *)image+literal-base;return p[0]==0x0fu && p[1]==0xffu;
}
static void pool_rules(const char *name,const struct kui_vmu_native_heap *heap,size_t n,uint32_t load,
    uint32_t begin,uint32_t bytes,uint32_t stage_end) {
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    r->heap=*heap;r->driver.load_address=load;r->driver.image_bytes=(uint32_t)n;
    r->call.entry_begin=begin;r->call.entry_bytes=bytes;
    const uint32_t lease=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES;
    bool small=r->heap.family!=KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot &&
        r->call.entry_bytes/4u<lease+32u;
    bool placed=r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA?
        kui_vmu_native_stage_arena_safe((uint32_t)n,STAGE,stage_end,begin,bytes):
        kui_vmu_native_stage_bottom_allocation_safe(&r->heap,(uint32_t)n,STAGE,stage_end,begin,bytes);
    printf(",\"%s\":{\"pool\":%u,\"pool_bytes\":%u,\"overlap\":%s,\"small\":%s,\"meets_stage\":%s,\"placed\":%s}",
        name,begin,bytes,tf(kui_vmu_native_pool_overlaps_program(r)),tf(small),
        tf(kui_vmu_native_pool_meets_stage(lease,r)),tf(placed));
    free(r);
}
int main(int argc,char **argv) {
    if(argc!=5 && argc!=7) return 2;
    uint32_t submit=(uint32_t)strtoul(argv[2],NULL,16),rule_bits=(uint32_t)strtoul(argv[3],NULL,16);
    uint32_t stage_end=(uint32_t)strtoul(argv[4],NULL,16);
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    bool extent=kui_vmu_native_program_extent(image,(size_t)length,load,&selected);
    size_t n=extent?selected:(size_t)length;
    printf("{\"bytes\":%ld,\"extent\":%zu,\"extent_ok\":%s",length,n,tf(extent));
    struct kui_native_sdk_sci_family sci;
    printf(",\"sci\":%d",kui_native_sdk_sci_family_find(image,n,load,&sci));
    struct kui_vmu_native_discovery d;memset(&d,0,sizeof d);
    printf(",\"driver\":%d",(int)kui_vmu_native_discover(image,n,load,&d));
    struct kui_vmu_native_heap heap;memset(&heap,0,sizeof heap);
    int hr=(int)kui_vmu_native_heap_discover(image,n,load,&heap),hv=0;
    if(hr==KUI_VMU_NATIVE_HEAP_NONE) {
        struct kui_vmu_native_heap v;
        hv=(int)kui_vmu_native_heap_discover_v201(image,n,load,&v);
        if(hv==KUI_VMU_NATIVE_HEAP_FOUND) heap=v;
    }
    bool found=hr==1 || hv==1;
    printf(",\"heap\":%d,\"heap_family\":%u,\"slot\":%s",found?1:hr,found?heap.family:0u,
        tf(found && heap.initializer_slot));
    bool call=false,release=false;struct kui_vmu_native_heap_call c;memset(&c,0,sizeof(c));
    if(found) {
        /* No driver record exists for these programs, so only the slot's proof can run (no fixed plan). */
        call=heap.initializer_slot && kui_vmu_native_heap_call_discover(image,n,&heap,&c);
        release=!((heap.initializer|heap.release)&3u) &&
            release_window(image,n,load,heap.release,KUI_VMU_NATIVE_HEAP_IS_V201(heap.family)?0x6503u:0x6703u);
        printf(",\"initializer\":%u,\"release_at\":%u",heap.initializer,heap.release);
    }
    printf(",\"call\":%s,\"release\":%s",tf(call),tf(release));
    if(call) printf(",\"call_pool\":[%u,%u],\"call_at\":%u,\"return_pr\":%u",c.entry_begin,c.entry_bytes,c.call,
        c.return_pr);
    if(found && submit) {
        const struct kui_vmu_native_patch_window windows[]={{submit,12u},{heap.initializer,12u},{heap.release,20u}};
        struct kui_vmu_native_exit e;memset(&e,0,sizeof e);
        bool first=kui_vmu_native_exit_discover_guarded(image,n,load,windows,3u,&e);
        bool rules=!first && kui_vmu_native_exit_discover_rules(image,n,load,windows,3u,rule_bits,&e);
        bool proof=!first && !rules && (kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,0u,&e) ||
            kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,rule_bits,&e));
        printf(",\"exit_first\":%s,\"exit_rules\":%s,\"exit_proof\":%s,\"exit_family\":%u",tf(first),tf(rules),
            tf(proof),(first||rules||proof)?e.family:0u);
        struct kui_vmu_native_exit bare;
        printf(",\"exit_bare\":%s",tf(kui_vmu_native_exit_discover(image,n,load,&bare)));
    }
    if(call) pool_rules("kui",&heap,n,load,c.entry_begin,c.entry_bytes,stage_end);
    if(found && argc==7)
        pool_rules("model",&heap,n,load,(uint32_t)strtoul(argv[5],NULL,16),(uint32_t)strtoul(argv[6],NULL,16),
            stage_end);
    printf("}\n");
    free(image);return 0;
}
