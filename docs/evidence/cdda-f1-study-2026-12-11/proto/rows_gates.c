/* F-1 study (host only): docs/evidence/cdda-bd-round/bd_gates3.c with two changes: built with -DF1_ROWS=1 it asks
 * the record builder for the reviewed start-up pool rows (the prototype's flag 0x10000000), and with a fifth
 * argument it writes the record and its digest to PREFIX.wire and PREFIX.digest. */
/* SPDX-License-Identifier: GPL-3.0-only */
/* Round 3 (docs/evidence/cdda-bd-round): docs/evidence/cdda-groups-b-d-after-e1/bd_gates2.c with one change.
 * Built with -DBD_UNALIGNED=1 it asks for layout rule D3's pass as K-UI's launch check does for a reader that
 * publishes bit 30: the layout passes D12|UNALIGNED, and the record call's rules with
 * KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED. Without it, it is bd_gates2 (D2 and D1 only).
 * Its layout_rule numbers are production's: 1 D2, 2 D1, 3 D3, 4 D4 (the study's prototype printed 136 for D3
 * and 140 or 132 for D4). */
/* Groups B and D after rule E1 (docs/cdda-groups-b-d-after-e1-study.md): every gate of K-UI's CD music launch
 * check on one program, the reader's replay of the record and the stage placement (round D-1's d1_gates.c
 * method). Built from the production sources (K-UI 2ef39f4e2f3c's src/core) it is the production check; built
 * from make_bd_proto.py's copies it is the study's prototype. The record call is the launch check's own:
 * build_heap with the rule bits given, the data-word proof's bit and the 2.01 scan asked for (the combined reader
 * publishing bit 31, Virtual VMU Off). Beside the record, each gate on its own: the SDK SCI family, the driver and
 * its layout (the layout rules asked for), the heap (the plain scan, then the 2.01 scan where the plain one finds
 * none), its start-up call and release head, and the exit check run the way the record builder runs it, with the
 * submit, initializer and release windows: the first pass, the second pass with the rule bits, the data-word
 * proof with no rule and with the rules. Prints flags, numbers and addresses only, never program bytes.
 * usage: bd_gates2 STARTUP RULE_BITS(hex) STAGE_END(hex)   (0x3f: round 1's six rules; 0x40 g, 0x80 h, 0x100 i,
 * 0x200 j: the study's rules; STAGE_END: the reader's stage end, 8ced4d28 for E1's 36d3b303a1cd) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_sdk_sci_family.h"
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_heap.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_stage_placement.h"
#define STAGE UINT32_C(0x8ce00000)
#ifndef F1_ROWS
#define F1_ROWS 0
#endif
#ifndef BD_UNALIGNED
#define BD_UNALIGNED 0
#endif
extern unsigned kui_proto_data_words;
#include "kui/sha256_prefix.h"
static const char *tf(bool b) {return b?"true":"false";}
static uint32_t physical(uint32_t a) {return a&UINT32_C(0x1fffffff);}
/* vmu_native_resolution_cache.c's release_window, copied, with E1's save word. */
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
    if(ok) printf(",\"%s_family\":%u,\"%s_entries\":[%u,%u,%u,%u],\"%s_thunk\":%u",name,e->family,name,
        e->entries[0],e->entries[1],e->entries[2],e->entries[3],name,e->exec_thunk);
}
int main(int argc,char **argv) {
    if(argc!=4 && argc!=5) return 2;
    uint32_t rule_bits=(uint32_t)strtoul(argv[2],NULL,16),stage_end=(uint32_t)strtoul(argv[3],NULL,16);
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
    int dr=(int)kui_vmu_native_discover(image,n,load,&d);
    printf(",\"driver\":%d,\"driver_family\":%u",dr,dr==1?d.family:0u);
    if(dr==1) printf(",\"submit\":%u,\"driver_initializer\":%u",d.submit,d.initializer);
    struct kui_vmu_native_layout layout;
    bool lay=dr==1 && kui_vmu_native_layout_discover(image,n,&d,&layout);
    printf(",\"layout\":%s",tf(lay));
    struct kui_vmu_native_discovery rd;struct kui_vmu_native_layout rl;uint32_t found_rule=0u;
    bool rule_lay=kui_vmu_native_discover_layout_rules(image,n,load,&rd,&rl,NULL,
        KUI_VMU_NATIVE_LAYOUT_RULES_D12|(BD_UNALIGNED?KUI_VMU_NATIVE_LAYOUT_RULES_UNALIGNED:0u),&found_rule);
    printf(",\"rule_layout\":%s,\"rule_layout_rule\":%u",tf(rule_lay),found_rule);
    struct kui_vmu_native_heap heap;memset(&heap,0,sizeof heap);
    int hr=(int)kui_vmu_native_heap_discover(image,n,load,&heap),hv=0;
    if(hr==KUI_VMU_NATIVE_HEAP_NONE) {
        struct kui_vmu_native_heap v;
        hv=(int)kui_vmu_native_heap_discover_v201(image,n,load,&v);
        if(hv==KUI_VMU_NATIVE_HEAP_FOUND) heap=v;
    }
    bool found=hr==1 || hv==1;
    printf(",\"heap_plain\":%d,\"heap_v201\":%d,\"heap\":%d,\"heap_family\":%u,\"slot\":%s",hr,hv,found?1:hr,
        found?heap.family:0u,tf(found && heap.initializer_slot));
    bool call=false,release=false;struct kui_vmu_native_heap_call c;memset(&c,0,sizeof(c));
    if(found) {
        call=heap.initializer_slot?kui_vmu_native_heap_call_discover(image,n,&heap,&c):
            (dr==1 && kui_vmu_native_heap_fixed_plan(image,n,d.image_sha256,&heap,&c,NULL));
        release=!((heap.initializer|heap.release)&3u) &&
            release_window(image,n,load,heap.release,KUI_VMU_NATIVE_HEAP_IS_V201(heap.family)?0x6503u:0x6703u);
        printf(",\"initializer\":%u,\"release_at\":%u",heap.initializer,heap.release);
    }
    printf(",\"call\":%s,\"release\":%s",tf(call),tf(release));
    if(call) printf(",\"call_pool\":[%u,%u],\"call_at\":%u",c.entry_begin,c.entry_bytes,c.call);
    /* The exit check as the record builder runs it, where its three windows are known. */
    if(dr==1 && found) {
        const struct kui_vmu_native_patch_window windows[]={{d.submit,12u},{heap.initializer,12u},{heap.release,20u}};
        struct kui_vmu_native_exit e;
        bool first=kui_vmu_native_exit_discover_guarded(image,n,load,windows,3u,&e);
        exits_json("exit_first",first,&e);
        bool second=kui_vmu_native_exit_discover_rules(image,n,load,windows,3u,rule_bits,&e);
        exits_json("exit_rules",second,&e);
        bool proof0=kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,0u,&e);
        exits_json("exit_proof",proof0,&e);
        bool proofr=kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,rule_bits,&e);
        exits_json("exit_proof_rules",proofr,&e);
        /* The bare check, without the hook windows: what the exit code alone gives. */
        bool bare=kui_vmu_native_exit_discover(image,n,load,&e);
        exits_json("exit_bare",bare,&e);
        printf(",\"deferred\":%s",tf(kui_vmu_native_deferred_maple_startup(d.family,c.call,
            rule_lay?rl.initializer_call:0u)));
    }
    /* The record as K-UI's launch check builds it for the CD music reader. */
    static uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    struct kui_sha256_prefix marks={0};uint8_t whole[32];
    kui_sha256_prefix_hash(&marks,image,n,whole);
    bool proof=false;uint32_t layout_rule=0u;
    kui_proto_data_words=0u;
    bool ok=kui_vmu_native_resolution_cache_build_heap(image,n,load,wire,sizeof(wire),r,&marks,
        rule_bits|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|
        (BD_UNALIGNED?KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED:0u)|
        (F1_ROWS?UINT32_C(0x10000000):0u),&proof,&layout_rule,true);
    printf(",\"record\":%s,\"layout_rule\":%u",tf(ok),layout_rule);
    if(ok) {
        uint8_t digest[32];
        bool dig=kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),digest);
        printf(",\"digest\":\"");
        for(unsigned i=0;i<32u;i++) printf("%02x",dig?digest[i]:0u);
        printf("\"");
        printf(",\"record_call\":[%u,%u,%u]",r->call.load,r->call.call,r->call.return_pr);
        if(argc==5) {char name[1024];
            snprintf(name,sizeof name,"%s.wire",argv[4]);FILE *o=fopen(name,"wb");if(!o||fwrite(wire,1,sizeof wire,o)!=sizeof wire)return 3;fclose(o);
            snprintf(name,sizeof name,"%s.digest",argv[4]);o=fopen(name,"wb");if(!o||fwrite(digest,1,32,o)!=32)return 3;fclose(o);}
        static uint8_t again[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
        struct kui_vmu_native_resolution *back=calloc(1,sizeof(*back));
        bool replay=dig && kui_vmu_native_resolution_cache_replay(image,n,load,wire,sizeof(wire),digest,back) &&
            !memcmp(back,r,sizeof(*back));
        bool encode=replay && kui_vmu_native_resolution_cache_encode(back,again,sizeof(again)) &&
            !memcmp(again,wire,sizeof(wire));
        free(back);
        bool placed=r->heap.family==KUI_VMU_NATIVE_HEAP_ARENA?
            kui_vmu_native_stage_arena_safe((uint32_t)n,STAGE,stage_end,r->call.entry_begin,r->call.entry_bytes):
            kui_vmu_native_stage_bottom_allocation_safe(&r->heap,(uint32_t)n,STAGE,stage_end,r->call.entry_begin,
                r->call.entry_bytes);
        printf(",\"replay\":%s,\"encode\":%s,\"placed\":%s,\"data_words\":%u,\"exit_entries\":[%u,%u,%u,%u]",
            tf(replay),tf(encode),tf(placed),kui_proto_data_words,r->exits.entries[0],r->exits.entries[1],
            r->exits.entries[2],r->exits.entries[3]);
        const uint32_t lease=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES;
        bool small=r->heap.family!=KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot &&
            r->call.entry_bytes/4u<lease+32u;
        printf(",\"proof\":%s,\"exit_family\":%u,\"record_heap\":%u,\"pool\":%u,\"pool_bytes\":%u,\"image_bytes\":%u,"
            "\"overlap\":%s,\"small\":%s,\"meets_stage\":%s",tf(proof),r->exits.family,r->heap.family,
            r->call.entry_begin,r->call.entry_bytes,r->driver.image_bytes,tf(kui_vmu_native_pool_overlaps_program(r)),
            tf(small),tf(kui_vmu_native_pool_meets_stage(lease,r)));
    }
    printf("}\n");
    kui_sha256_prefix_free(&marks);free(r);free(image);
    return 0;
}
