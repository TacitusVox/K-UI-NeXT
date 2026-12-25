/* SPDX-License-Identifier: GPL-3.0-only */
/* pd 1.07 study (docs/cdda-early-sdk-pd107-study.md), question 4: where each pd 1.07 program would land with
 * the study's designs. It runs K-UI's production gates as the early-SDK study's landing.c does
 * (docs/evidence/cdda-early-sdk-2026-12-12/landing.c), with three differences, each the design's:
 *  - the allocator: a syMalloc 1.01 descriptor (working family 7, layout 4) built from the initializer given on
 *    the command line, its cells decoded from the initializer's own literals, checked by the production
 *    metadata() and start-up proof of heap_design.c, the copy of src/core/vmu_native_heap.c that
 *    design_heap.py writes with the design's three allocator assumptions (included whole below);
 *  - release's head at 2 mod 4, as 1.01 has it: today's builder refuses any release not at 0 mod 4; the head's
 *    words are checked by today's release_window() with syMalloc 2.01's save word 6503 (1.01's head is 2.01's);
 *  - the pool: 1.01 places its heap at R4+32 (the initializer adds 32 and rounds down), with R5 bytes, so the
 *    three pool rules, the RAM span and the stage placement are run on that pool, and also on the call's R4
 *    and R5 as today's code would read them, and on 1.01's pool cut at the end of RAM (the design's RAM-end
 *    tolerance, a later round's question: where R4+R5 is RAM's end, 1.01's pool ends 32 bytes past it). The placement runs with a DIRECT32 stand-in for family 7: the
 *    same cells, no dispatch cell or table (the design adds family 7 to DIRECT32's line).
 * The driver is not built here: the submit window comes from drv107.py and the layout parts from layout107.c.
 * The exits use the three windows the reader patches: the pd 1.07 submit window (12), the initializer (12)
 * and release's head (20). Today's exit check knows no pd 1.07 exit pair, so the design's pair (exit107.py)
 * is also put to the production immutable-image scan: its two 12-byte entry windows (FIRST and FIRST+18)
 * with the three hook windows, all five in one pass, plain and with the literal island proof, and each window
 * alone, so a refusal names its window. The census of vector and boot loads is exit107.py's.
 * Prints flags, numbers and addresses only, never program bytes.
 * usage: landing107 PROGRAM SUBMIT INITIALIZER RULE_BITS STAGE_END FIRST   (hex; FIRST 0 where none) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "heap_design.c"
#include "kui/native_sdk_sci_family.h"
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_stage_placement.h"
#define STAGE UINT32_C(0x8ce00000)
#define FAMILY_V101 7u
#define LAYOUT_V101 4u
static const char *tf(bool b) {return b?"true":"false";}
/* vmu_native_resolution_cache.c's release_window, copied as the early-SDK study's landing.c copies it. */
static bool release_window(const void *image,size_t n,uint32_t load,uint32_t release,uint16_t save) {
    uint32_t address=phys(release),base=phys(load);
    if(address<base || address-base>n || n-(address-base)<20u) return false;
    const uint8_t *p=(const uint8_t *)image+address-base;
    uint16_t op[10];for(unsigned i=0;i<10u;i++) op[i]=(uint16_t)(p[2u*i]|(uint16_t)p[2u*i+1u]<<8);
    if(op[0]!=0x0002u || (op[1]&0xff00u)!=0x9300u || op[2]!=0x4009u || op[3]!=0x4009u ||
       op[4]!=0xc90fu || op[5]!=save || op[6]!=0x0002u || op[7]!=0x2039u ||
       op[8]!=0xcbf0u || op[9]!=0x400eu) return false;
    uint32_t lit=address+6u+2u*(op[1]&255u);
    if(lit<base || lit-base>n-2u) return false;
    p=(const uint8_t *)image+lit-base;return p[0]==0x0fu && p[1]==0xffu;
}
static void pool_rules(const char *name,const struct kui_vmu_native_heap *heap,size_t n,uint32_t load,
    uint32_t begin,uint32_t bytes,uint32_t stage_end) {
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    r->heap=*heap;r->driver.load_address=load;r->driver.image_bytes=(uint32_t)n;
    r->call.entry_begin=begin;r->call.entry_bytes=bytes;
    const uint32_t lease=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES;
    bool small=r->heap.initializer_slot && r->call.entry_bytes/4u<lease+32u;
    struct kui_vmu_native_heap stand_in=*heap;
    stand_in.family=KUI_VMU_NATIVE_HEAP_DIRECT32;stand_in.layout=KUI_VMU_NATIVE_HEAP_DIRECT;
    bool placed=kui_vmu_native_stage_bottom_allocation_safe(&stand_in,(uint32_t)n,STAGE,stage_end,begin,bytes);
    printf(",\"%s\":{\"pool\":%u,\"pool_bytes\":%u,\"in_ram\":%s,\"overlap\":%s,\"small\":%s,\"meets_stage\":%s,"
        "\"placed\":%s}",name,begin,bytes,tf(span(begin,bytes)),tf(kui_vmu_native_pool_overlaps_program(r)),
        tf(small),tf(kui_vmu_native_pool_meets_stage(lease,r)),tf(placed));
    free(r);
}
int main(int argc,char **argv) {
    if(argc!=7) return 2;
    uint32_t submit=(uint32_t)strtoul(argv[2],NULL,16),init=(uint32_t)strtoul(argv[3],NULL,16);
    uint32_t rule_bits=(uint32_t)strtoul(argv[4],NULL,16),stage_end=(uint32_t)strtoul(argv[5],NULL,16);
    uint32_t first_exit=(uint32_t)strtoul(argv[6],NULL,16);
    FILE *file=fopen(argv[1],"rb");if(!file)return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *image=malloc((size_t)length);if(!image||fread(image,1,(size_t)length,file)!=(size_t)length)return 2;
    fclose(file);
    const uint32_t load=UINT32_C(0x8c010000);size_t selected=0u;
    bool extent=kui_vmu_native_program_extent(image,(size_t)length,load,&selected);
    size_t n=extent?selected:(size_t)length;
    printf("{\"bytes\":%ld,\"extent\":%zu,\"extent_ok\":%s,\"lease\":%u",length,n,tf(extent),
        (unsigned)KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES);
    struct kui_native_sdk_sci_family sci;
    printf(",\"sci_today\":%d",kui_native_sdk_sci_family_find(image,n,load,&sci));
    struct kui_vmu_native_discovery d;memset(&d,0,sizeof d);
    printf(",\"driver_today\":%d",(int)kui_vmu_native_discover(image,n,load,&d));
    struct kui_vmu_native_heap today;memset(&today,0,sizeof today);
    int hr=(int)kui_vmu_native_heap_discover(image,n,load,&today),hv=0;
    if(hr==KUI_VMU_NATIVE_HEAP_NONE) hv=(int)kui_vmu_native_heap_discover_v201(image,n,load,&today);
    printf(",\"heap_today\":%d,\"heap_v201_today\":%d",hr,hv);
    /* The 1.01 descriptor. */
    struct kui_vmu_native_heap h;memset(&h,0,sizeof h);
    size_t at=(size_t)(phys(init)-phys(load));
    bool cells=at<n && n-at>=0x268u &&
        literal(image,n,load,at+0x04u,2u,&h.begin_copy_cell) && literal(image,n,load,at+0x08u,1u,&h.bytes_cell) &&
        literal(image,n,load,at+0x0cu,6u,&h.begin_cell) && literal(image,n,load,at+0x14u,4u,&h.sentinel) &&
        literal(image,n,load,at+0x18u,2u,&h.cursor_cell);
    unsigned slots=0u;size_t slot=0u;
    for(size_t i=0;i+4u<=n;i+=4u) if(phys(h32(image+i))==phys(init) && span(h32(image+i),2u)) {slots++;slot=i;}
    h.version=KUI_VMU_NATIVE_HEAP_VERSION;h.bytes=sizeof h;h.family=FAMILY_V101;h.layout=LAYOUT_V101;
    h.image_bytes=(uint32_t)n;h.load=load;h.initializer=init;h.allocate=init+0xaau;h.release=init+0x166u;
    if(slots==1u) {h.initializer_slot=load+(uint32_t)slot;h.initializer_target=h32(image+slot);}
    bool meta=cells && metadata(&h);
    printf(",\"cells\":%s,\"slots\":%u,\"metadata\":%s,\"initializer\":%u,\"release_at\":%u,"
        "\"initializer_mod4\":%u,\"release_mod4\":%u",tf(cells),slots,tf(meta),h.initializer,h.release,
        h.initializer&3u,h.release&3u);
    struct kui_vmu_native_heap_call c;memset(&c,0,sizeof c);
    bool call=meta && h.initializer_slot && kui_vmu_native_heap_call_discover(image,n,&h,&c);
    bool release=meta && !(h.initializer&3u) && (h.release&3u)==2u &&
        release_window(image,n,load,h.release,0x6503u);
    printf(",\"call\":%s,\"release\":%s",tf(call),tf(release));
    if(call) printf(",\"call_pool\":[%u,%u],\"call_at\":%u,\"return_pr\":%u",c.entry_begin,c.entry_bytes,c.call,
        c.return_pr);
    if(meta && submit) {
        const struct kui_vmu_native_patch_window windows[]={{submit,12u},{h.initializer,12u},{h.release,20u}};
        struct kui_vmu_native_exit e;memset(&e,0,sizeof e);
        bool first=kui_vmu_native_exit_discover_guarded(image,n,load,windows,3u,&e);
        bool rules=!first && kui_vmu_native_exit_discover_rules(image,n,load,windows,3u,rule_bits,&e);
        bool proof=!first && !rules && (kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,0u,&e) ||
            kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,rule_bits,&e));
        printf(",\"exit_first\":%s,\"exit_rules\":%s,\"exit_proof\":%s,\"exit_family\":%u",tf(first),tf(rules),
            tf(proof),(first||rules||proof)?e.family:0u);
        if(first_exit) {
            const struct kui_vmu_native_patch_window five[]={{first_exit,12u},{first_exit+18u,12u},
                {submit,12u},{h.initializer,12u},{h.release,20u}};
            bool plain=kui_vmu_native_patch_no_interiors(image,n,load,five,5u);
            bool islands=kui_vmu_native_patch_no_interiors_islands(image,n,load,five,5u);
            printf(",\"pair_scan\":%s,\"pair_scan_islands\":%s,\"pair_scan_each\":[",tf(plain),tf(islands));
            for(unsigned i=0;i<5u;i++)
                printf("%s[%s,%s]",i?",":"",tf(kui_vmu_native_patch_no_interiors(image,n,load,five+i,1u)),
                    tf(kui_vmu_native_patch_no_interiors_islands(image,n,load,five+i,1u)));
            printf("]");
        }
    }
    if(call) {
        pool_rules("as_call",&h,n,load,c.entry_begin,c.entry_bytes,stage_end);
        const uint32_t begin=(c.entry_begin+32u)&~UINT32_C(31);
        pool_rules("as_heap",&h,n,load,begin,c.entry_bytes,stage_end);
        const uint32_t ram_end=(begin&UINT32_C(0xe0000000))|UINT32_C(0x0d000000);
        if(begin<ram_end && c.entry_bytes>ram_end-begin) {
            printf(",\"past_ram_end\":%u",c.entry_bytes-(ram_end-begin));
            pool_rules("as_heap_to_ram_end",&h,n,load,begin,ram_end-begin,stage_end);
        }
    }
    printf("}\n");
    free(image);return 0;
}
