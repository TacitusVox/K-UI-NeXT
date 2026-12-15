/* SPDX-License-Identifier: GPL-3.0-only */
/* Group E study (docs/cdda-group-e-study.md): every gate of K-UI's CD music launch check on one program, each on
 * its own, built from K-UI 24e67e824a4c's src/core with games_retail.o's switches. It is round 3's bd_gates3.c
 * (docs/evidence/cdda-bd-round) brought to that tree: the pd 1.09 and pd 1.07 drivers, syMalloc 2.01 and 1.01,
 * the start-up rows, the zero tail, the call rows, the late rows. The record call is the launch check's own (the
 * builder with the rule bits, the data-word proof, the rows, D3, pd 1.09 and pd 1.07 asked). Beside it, each gate
 * alone, in production's order: the extent (and a zero-tail row's prefix), the SCI family (the stage's), the
 * driver and layout, the heap scans, the start-up call (the proof, a row, a plan), the release head, the early P2
 * start-up, the exits (the first pass, the rule pass, the proof passes, and the bare check), and K-UI's pool
 * refusals. Where the call is not proved, the pool, caller and stack the start-up model gives (the F-1 study's
 * model-base.jsonl, passed as arguments) stand in for it: the call gate is then "removed", and the gates after it
 * run on the model's call. Prints flags, numbers and addresses only, never program bytes.
 * usage: ge_gates STARTUP RULE_BITS(hex) LEASE(hex) [MODEL_R4 MODEL_R5 MODEL_PR MODEL_SP (hex)] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_sdk_sci_family.h"
#include "kui/native_sdk_sci_late.h"
#include "kui/native_top_stack.h"
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_window.h"
#include "kui/sha256_prefix.h"
static const char *tf(bool b) {return b?"true":"false";}
static uint32_t physical(uint32_t a) {return a&UINT32_C(0x1fffffff);}
/* vmu_native_resolution_cache.c's release_window at 24e67e82, copied. */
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
static void exits_json(const char *name,bool ok,const struct kui_vmu_native_exit *e) {
    printf(",\"%s\":%s",name,tf(ok));
    if(ok) printf(",\"%s_family\":%u",name,e->family);
}
/* K-UI's pool refusals (games_native_cache.inc at 24e67e82) on a resolution. */
static void pool_json(const char *name,uint32_t lease,const struct kui_vmu_native_resolution *r) {
    bool overlap=kui_vmu_native_pool_overlaps_program(r);
    bool small=r->heap.family!=KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot &&
        lease && r->call.entry_bytes/4u<lease+32u;
    bool stage=kui_vmu_native_pool_meets_stage(lease,r);
    bool ram=physical(r->call.entry_begin)>=UINT32_C(0x0c000000) &&
        (uint64_t)physical(r->call.entry_begin)+r->call.entry_bytes<=UINT32_C(0x0d000000);
    printf(",\"%s\":{\"begin\":\"%08x\",\"bytes\":\"%08x\",\"in_ram\":%s,\"overlap\":%s,\"small\":%s,\"meets_stage\":%s}",
        name,r->call.entry_begin,r->call.entry_bytes,tf(ram),tf(overlap),tf(small),tf(stage));
}
int main(int argc,char **argv) {
    if(argc!=4 && argc!=8) return 2;
    uint32_t rule_bits=(uint32_t)strtoul(argv[2],NULL,16),lease=(uint32_t)strtoul(argv[3],NULL,16);
    const bool model=argc==8;
    uint32_t m4=0,m5=0,mpr=0,msp=0;
    if(model) {m4=(uint32_t)strtoul(argv[4],NULL,16);m5=(uint32_t)strtoul(argv[5],NULL,16);
               mpr=(uint32_t)strtoul(argv[6],NULL,16);msp=(uint32_t)strtoul(argv[7],NULL,16);}
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    /* 1. The extent, and a listed zero tail's prefix where the extent is the whole file. */
    bool extent=kui_vmu_native_program_extent(image,(size_t)length,load,&selected);
    size_t n=extent?selected:(size_t)length,cut=0u;
    bool tail=extent && selected==(size_t)length && kui_vmu_native_heap_start_row_extent(image,n,load,&cut);
    if(tail) n=cut;
    printf("{\"bytes\":%ld,\"extent\":%zu,\"extent_ok\":%s,\"zero_tail_row\":%s",length,n,tf(extent),tf(tail));
    /* 2. The SDK SCI family (the stage's route; group F). */
    struct kui_native_sdk_sci_family sci;
    printf(",\"sci\":%d",kui_native_sdk_sci_family_find(image,n,load,&sci));
    /* 3. The driver and its layout, as discover() asks: the rules (D1 to D4), then pd 1.09, then pd 1.07. */
    struct kui_vmu_native_discovery d;memset(&d,0,sizeof d);
    int dr=(int)kui_vmu_native_discover(image,n,load,&d);
    struct kui_vmu_native_discovery d9,d7;memset(&d9,0,sizeof d9);memset(&d7,0,sizeof d7);
    int dr9=(int)kui_vmu_native_discover_pd109(image,n,load,&d9,NULL);
    int dr7=(int)kui_vmu_native_discover_pd107(image,n,load,&d7,NULL);
    printf(",\"driver\":%d,\"driver_pd109\":%d,\"driver_pd107\":%d",dr,dr9,dr7);
    struct kui_vmu_native_layout layout;
    bool lay_plain=dr==1 && kui_vmu_native_layout_discover(image,n,&d,&layout);
    struct kui_vmu_native_discovery rd;struct kui_vmu_native_layout rl;uint32_t rule=0u;const char *via="none";
    bool lay=kui_vmu_native_discover_layout_rules(image,n,load,&rd,&rl,NULL,
        KUI_VMU_NATIVE_LAYOUT_RULES_D12|KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED,&rule);
    if(lay) via="sdk";
    if(!lay && kui_vmu_native_discover_layout_pd109(image,n,load,&rd,&rl,NULL)) {lay=true;via="pd109";}
    if(!lay && kui_vmu_native_discover_layout_pd107(image,n,load,&rd,&rl,NULL,KUI_VMU_NATIVE_LAYOUT_RULES_D12,&rule))
        {lay=true;via="pd107";}
    if(lay) d=rd;
    else if(dr!=1 && dr9==1) d=d9;
    else if(dr!=1 && dr7==1) d=d7;
    const bool have_driver=lay || dr==1 || dr9==1 || dr7==1;
    printf(",\"layout_plain\":%s,\"layout\":%s,\"layout_via\":\"%s\",\"layout_rule\":%u,\"driver_family\":%u",
        tf(lay_plain),tf(lay),via,lay?rule:0u,have_driver?d.family:0u);
    /* 4. The heap: the plain scan, 2.01, 1.01, a reviewed second start; an arena plan where none is found. */
    struct kui_vmu_native_heap heap;memset(&heap,0,sizeof heap);
    int hr=(int)kui_vmu_native_heap_discover(image,n,load,&heap),hv=0,h1=0;
    struct kui_vmu_native_heap_call c;memset(&c,0,sizeof(c));
    bool reviewed=false;
    if(hr==KUI_VMU_NATIVE_HEAP_AMBIGUOUS && have_driver)
        reviewed=kui_vmu_native_heap_reviewed_reinit(image,n,load,d.image_sha256,&heap,&c);
    if(hr==KUI_VMU_NATIVE_HEAP_NONE) {
        struct kui_vmu_native_heap v;
        hv=(int)kui_vmu_native_heap_discover_v201(image,n,load,&v);
        if(hv==KUI_VMU_NATIVE_HEAP_FOUND) heap=v;
        else {h1=(int)kui_vmu_native_heap_discover_v101(image,n,load,&v);if(h1==KUI_VMU_NATIVE_HEAP_FOUND) heap=v;}
    }
    bool found=hr==1 || hv==1 || h1==1 || reviewed;
    printf(",\"heap_plain\":%d,\"heap_v201\":%d,\"heap_v101\":%d,\"heap_reviewed\":%s,\"heap\":%s,\"heap_family\":%u,"
        "\"slot\":%s",hr,hv,h1,tf(reviewed),tf(found),found?heap.family:0u,tf(found && heap.initializer_slot));
    /* 5. The start-up call: the proof, then a start-up row, or the fixed plan without a slot. */
    bool call=reviewed,row=false,release=false;
    if(found && !reviewed && have_driver) {
        if(heap.initializer_slot) {
            call=kui_vmu_native_heap_call_discover(image,n,&heap,&c);
            if(!call) row=call=kui_vmu_native_heap_start_row(image,n,d.image_sha256,&heap,&c);
        } else call=kui_vmu_native_heap_fixed_plan(image,n,d.image_sha256,&heap,&c,NULL);
    }
    if(found) {
        release=!(heap.initializer&3u) && (heap.release&3u)==KUI_VMU_NATIVE_HEAP_RELEASE_PHASE(heap.family) &&
            release_window(image,n,load,heap.release,
                KUI_VMU_NATIVE_HEAP_IS_V201(heap.family) || KUI_VMU_NATIVE_HEAP_IS_V101(heap.family)?0x6503u:0x6703u);
        printf(",\"initializer\":\"%08x\",\"release_at\":\"%08x\"",heap.initializer,heap.release);
    }
    printf(",\"call\":%s,\"call_row\":%s,\"release\":%s",tf(call),tf(row),tf(release));
    if(call) printf(",\"call_pool\":[\"%08x\",\"%08x\"],\"call_at\":\"%08x\"",c.entry_begin,c.entry_bytes,c.call);
    /* The call gate removed: the model's call in place of an unproved one. */
    bool model_call=false;
    if(!call && model && m5) {
        c.entry_begin=m4;c.entry_bytes=m5;c.call=mpr-4u;c.return_pr=mpr;model_call=true;
    }
    printf(",\"model_call\":%s",tf(model_call));
    /* 6. The early P2 start-up. */
    if(have_driver && d.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 && (call||model_call))
        printf(",\"early_p2\":%s",tf(kui_vmu_native_early_p2_calls_valid(image,n,&d,c.call,lay?rl.initializer_call:0u)));
    /* 7. The exits, the way the record builder runs them, where the three windows are known. */
    struct kui_vmu_native_exit e;
    printf(",\"exit_bare\":%s",tf(kui_vmu_native_exit_discover(image,n,load,&e)));
    if(have_driver && found) {
        const struct kui_vmu_native_patch_window windows[]={{d.submit,12u},{heap.initializer,12u},{heap.release,20u}};
        exits_json("exit_first",kui_vmu_native_exit_discover_guarded(image,n,load,windows,3u,&e),&e);
        exits_json("exit_rules",kui_vmu_native_exit_discover_rules(image,n,load,windows,3u,rule_bits,&e),&e);
        exits_json("exit_proof",kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,0u,&e),&e);
        exits_json("exit_proof_rules",kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,rule_bits,&e),&e);
        if(call||model_call) printf(",\"deferred\":%s",tf(kui_vmu_native_deferred_maple_startup(d.family,c.call,
            lay?rl.initializer_call:0u)));
    }
    /* 8. The pool refusals on the proved call, or on the model's; the stack rules on the model's stack. */
    if(found && (call||model_call)) {
        struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
        r->heap=heap;r->call=c;r->driver.load_address=load;r->driver.image_bytes=(uint32_t)n;
        pool_json(call?"pool_call":"pool_model",lease,r);
        free(r);
    }
    if(model) printf(",\"model_sp\":\"%08x\",\"owner_stack_ok\":%s,\"top_reserve_ok\":%s",msp,
        tf(kui_native_owner_stack_ok(msp,m4,m5)),tf(kui_native_top_stack_reserve_ok(msp,m4,m5)));
    /* 9. The record as the launch check builds it. */
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    bool proof=false;uint32_t layout_rule=0u;
    bool ok=kui_vmu_native_resolution_cache_build_heap(image,n,load,wire,sizeof(wire),r,&marks,
        rule_bits|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_START_ROWS|
        KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107,
        &proof,&layout_rule,true);
    printf(",\"record\":%s",tf(ok));
    if(ok) {
        printf(",\"record_exit_family\":%u,\"record_layout_rule\":%u,\"record_proof\":%s",r->exits.family,layout_rule,
            tf(proof));
        pool_json("pool_record",lease,r);
        printf(",\"late_row\":%s",tf(kui_native_sdk_sci_late_row(r->driver.image_sha256,r->driver.image_bytes)));
    }
    printf("}\n");
    kui_sha256_prefix_free(&marks);free(r);free(image);
    return 0;
}
