/* SPDX-License-Identifier: GPL-3.0-only */
/* Cleopatra Fortune study. For every program of the list on standard input (156 must be given as REF):
 *  - K-UI's own launch-record builder is run twice, with the prototypes off and on; any difference is printed;
 *  - where the pd 2.02 driver's parts stand, each gate of a launch record is answered with K-UI's own functions.
 * Prints ids, addresses, families and answers only, never program bytes.
 * usage: gates REF RULE_BITS(hex) < "ID<TAB>PATH" lines */
#include "vmu_native_resolution_cache.c"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/native_sdk_sci_family.h"
#include "kui/vmu_native_program.h"
#include "kui/hash.h"
#include "proto.h"
#include <stdio.h>
#include <stdlib.h>
static uint8_t image[16u<<20],reference[16u<<20];
static const char *yes(bool b) {return b?"yes":"no";}
static size_t get(const char *path,uint8_t *to) {FILE *f=fopen(path,"rb");if(!f)exit(3);size_t n=fread(to,1,16u<<20,f);fclose(f);return n;}
static uint32_t at_word(uint32_t a) {const uint8_t *p=image+(physical(a)-physical(CLEO_BASE));return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24;}
static unsigned words_of(size_t n,uint32_t a) {unsigned c=0;for(size_t i=0;i+4u<=n;i+=4u) if(physical(at_word(CLEO_BASE+(uint32_t)i))==physical(a)) c++;return c;}
static bool same(uint32_t a,uint32_t b) {return a==b;}
int main(int argc,char **argv) {
    if(argc!=3) return 2;
    const uint32_t bits=(uint32_t)strtoul(argv[2],NULL,16),load=CLEO_BASE;
    cleo_ref=reference;cleo_ref_bytes=get(argv[1],reference);
    char line[4096];unsigned calls=0,read=0,today=0,moved=0,pairs_all=0,parts_all=0;
    while(fgets(line,sizeof(line),stdin)) {
        char *tab=strchr(line,'\t');if(!tab) continue;*tab=0;char *path=tab+1;path[strcspn(path,"\n")]=0;
        size_t length=get(path,image),n=0u;read++;
        bool extent=kui_vmu_native_program_extent(image,length,load,&n);if(!extent) n=length;
        static struct kui_vmu_native_resolution r[2];bool ok[2],proof[2];uint32_t lr[2];
        for(cleo_on=0;cleo_on<2;cleo_on++) {
            proof[cleo_on]=false;lr[cleo_on]=0;
            ok[cleo_on]=discover(image,n,load,&r[cleo_on],NULL,bits|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|
                KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107|KUI_VMU_NATIVE_RESOLUTION_START_ROWS|
                KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED,&proof[cleo_on],&lr[cleo_on],true);
        }
        today+=ok[0];
        /* the call proof alone, off and on, for every program with one allocator */
        struct kui_vmu_native_heap one_heap;struct kui_vmu_native_heap_call was={0},is={0};
        if(kui_vmu_native_heap_discover(image,n,load,&one_heap)==KUI_VMU_NATIVE_HEAP_FOUND && one_heap.initializer_slot) {
            cleo_on=0;bool a=kui_vmu_native_heap_call_discover(image,n,&one_heap,&was);
            cleo_on=1;bool b=kui_vmu_native_heap_call_discover(image,n,&one_heap,&is);
            if(a!=b || (a && memcmp(&was,&is,sizeof(is)))) {
                calls++;printf("%s CALL PROOF %d -> %d call %08X pool %08X-%08X\n",line,a,b,(unsigned)is.call,(unsigned)is.entry_begin,(unsigned)(is.entry_begin+is.entry_bytes));
            }
        }
        if(ok[0]!=ok[1] || (ok[0] && memcmp(&r[0],&r[1],sizeof(r[0])))) {moved++;printf("%s RECORD MOVED %d -> %d\n",line,ok[0],ok[1]);}
        cleo_on=1;unsigned pairs=0;uint32_t pair=0,c;
        for(size_t at=0;at+0x74u<=n;at+=4u) if(cleo_exit_pair(image,n,at,&c)) {pairs++;pair=load+(uint32_t)at;}
        pairs_all+=pairs!=0u;
        size_t dma=cleo_only(image,n,0x8c029db8,0x8c02a03e),server=cleo_only(image,n,0x8c01b4d4,0x8c01b6fc);
        size_t gate=cleo_only(image,n,0x8c02a04c,0x8c02a0ac),ready=cleo_only(image,n,0x8c02a0bc,0x8c02a0d4);
        size_t consumer=cleo_only(image,n,0x8c02a0d8,0x8c02a176),init=cleo_only(image,n,0x8c029834,0x8c02998c);
        size_t wrap=cleo_only(image,n,0x8c01b05c,0x8c01b0c4),api=cleo_only(image,n,0x8c01264c,0x8c012718);
        size_t timer=cleo_only(image,n,0x8c014158,0x8c014316),root=cleo_only(image,n,0x8c03b4a4,0x8c03b4fc);
        bool parts=dma!=SIZE_MAX && server!=SIZE_MAX && gate!=SIZE_MAX && ready!=SIZE_MAX && consumer!=SIZE_MAX &&
            init!=SIZE_MAX && wrap!=SIZE_MAX && api!=SIZE_MAX && timer!=SIZE_MAX;
        if(!parts) {if(pairs) printf("%s exit pair %08X without the driver\n",line,(unsigned)pair);continue;}
        parts_all++;
        /* the driver, each address bound to the others by the program's own literals */
        uint32_t cell=cleo_lit(image,dma,0x8c029db8,0x8c029f32),submit=load+(uint32_t)dma+0x17au;
        uint32_t lock=cleo_lit(image,gate,0x8c02a04c,0x8c02a07e);
#define L(part,first,at) cleo_lit(image,part,first,at)
        bool bound=same(L(gate,0x8c02a04c,0x8c02a050),cell) && same(L(ready,0x8c02a0bc,0x8c02a0bc),cell) &&
            same(L(init,0x8c029834,0x8c02983e),L(init,0x8c029834,0x8c02983e)) && same(L(server,0x8c01b4d4,0x8c01b4fe),cell) &&
            physical(L(server,0x8c01b4d4,0x8c01b4f2))==physical(load+(uint32_t)gate) &&
            physical(L(server,0x8c01b4d4,0x8c01b536))==physical(load+(uint32_t)consumer) &&
            physical(L(server,0x8c01b4d4,0x8c01b56c))==physical(load+(uint32_t)ready) &&
            same(L(ready,0x8c02a0bc,0x8c02a0c6),lock) && same(L(wrap,0x8c01b05c,0x8c01b078),lock) &&
            physical(L(wrap,0x8c01b05c,0x8c01b08e))==physical(load+(uint32_t)init) &&
            physical(L(api,0x8c01264c,0x8c012692))==physical(load+(uint32_t)wrap) &&
            physical(at_word(lock))==physical(lock+4u);
        uint32_t gun=L(server,0x8c01b4d4,0x8c01b592);
        bool one=words_of(n,load+(uint32_t)gate)==1u && words_of(n,load+(uint32_t)consumer)==1u && words_of(n,load+(uint32_t)ready)==1u;
        printf("%s size %zu extent %zu%s\n  driver: submit %08X server %08X completion call %08X slot %08X | manager cell %08X lock cell %08X gun flag %08X | parts bound %s, each callback named by one word %s\n",
            line,length,n,extent?"":" (no extent proof)",(unsigned)submit,(unsigned)(load+server),(unsigned)(load+server+0x64u),
            (unsigned)(((load+server+0x62u+4u)&~3u)+4u*(image[server+0x62u])),(unsigned)cell,(unsigned)lock,(unsigned)gun,yes(bound),yes(one));
        printf("  timers: TMU1 callback %08X argument %08X, TMU2 callback %08X argument %08X\n",(unsigned)L(timer,0x8c014158,0x8c014184),
            (unsigned)L(timer,0x8c014158,0x8c014188),(unsigned)L(timer,0x8c014158,0x8c0142c8),(unsigned)L(timer,0x8c014158,0x8c0142c6));
        if(root!=SIZE_MAX) {
            uint32_t rx=L(root,0x8c03b4a4,0x8c03b4ee)&~31u,tx=L(root,0x8c03b4a4,0x8c03b4f0)&~31u;
            printf("  controller start call %08X (%s) buffers RX %08X-%08X TX %08X-%08X, %s the file's end %08X\n",(unsigned)(load+root+0x54u),
                physical(L(root,0x8c03b4a4,0x8c03b4f2))==physical(load+(uint32_t)api)?"its one target":"OTHER TARGET",(unsigned)rx,
                (unsigned)(rx+0xc000u),(unsigned)tx,(unsigned)(tx+0x6000u),rx>=load+n && tx>=load+n?"both after":"NOT AFTER",(unsigned)(load+n));
        } else printf("  controller start call: another start-up form\n");
        struct kui_vmu_native_heap heap;int plain=(int)kui_vmu_native_heap_discover(image,n,load,&heap);
        int v201=plain==KUI_VMU_NATIVE_HEAP_NONE?(int)kui_vmu_native_heap_discover_v201(image,n,load,&heap):-1;
        printf("  heap: plain scan %d, syMalloc 2.01 scan %d",plain,v201);
        if(plain!=KUI_VMU_NATIVE_HEAP_FOUND && v201!=KUI_VMU_NATIVE_HEAP_FOUND) {printf("\n");continue;}
        printf(", family %u",(unsigned)heap.family);
        struct kui_vmu_native_heap_call call[2]={{0},{0}};bool got[2];
        for(cleo_on=0;cleo_on<2;cleo_on++) got[cleo_on]=heap.initializer_slot && kui_vmu_native_heap_call_discover(image,n,&heap,&call[cleo_on]);
        cleo_on=0;struct kui_vmu_native_heap_call row={0};uint8_t sha[32];struct kui_sha256 hs;
        kui_sha256_init(&hs);kui_sha256_update(&hs,image,n);kui_sha256_digest(&hs,sha);
        bool rowed=kui_vmu_native_heap_start_row(image,n,sha,&heap,&row);
        cleo_on=1;
        printf(" initializer %08X slot %08X release %08X (head %s) | start-up call: today %s, with NEG %s, by a start row %s",(unsigned)heap.initializer,
            (unsigned)heap.initializer_slot,(unsigned)heap.release,yes(release_window(image,n,load,heap.release,KUI_VMU_NATIVE_HEAP_IS_V201(heap.family)?0x6503u:0x6703u)),yes(got[0]),yes(got[1]),rowed?(got[1] && !memcmp(&row,&call[1],sizeof(row))?"yes, the same":"yes, ANOTHER"):"no");
        if(got[1]) {
            static struct kui_vmu_native_resolution q;memset(&q,0,sizeof(q));q.heap=heap;q.call=call[1];q.driver.load_address=load;q.driver.image_bytes=(uint32_t)n;
            const uint32_t begin=call[1].entry_begin,bytes=call[1].entry_bytes,lease=UINT32_C(0x47000);
            printf(" at %08X\n  pool %08X-%08X (%u bytes) lease %u: quarter rule %s, clear of the stage window %s, over the program %s, placement %s",
                (unsigned)call[1].call,(unsigned)begin,(unsigned)(begin+bytes),(unsigned)bytes,(unsigned)lease,
                bytes/4u<lease+32u?"FAILS":"met",yes(!kui_vmu_native_pool_meets_stage(lease,&q)),yes(kui_vmu_native_pool_overlaps_program(&q)),
                yes(kui_vmu_native_stage_bottom_allocation_safe(&heap,(uint32_t)n,UINT32_C(0x8ce00000),UINT32_C(0x8cf00000),begin,bytes)));
        }
        printf("\n");
        const struct kui_vmu_native_patch_window windows[]={{submit,12u},{heap.initializer,12u},{heap.release,20u}};
        for(cleo_on=0;cleo_on<2;cleo_on++) {
            struct kui_vmu_native_exit e;memset(&e,0,sizeof(e));const char *by="none";
            if(kui_vmu_native_exit_discover_guarded(image,n,load,windows,3u,&e)) by="today's pass";
            else if(kui_vmu_native_exit_discover_rules(image,n,load,windows,3u,bits,&e)) by="the rule pass";
            else if(kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,0u,&e) ||
                kui_vmu_native_exit_discover_proof(image,n,load,windows,3u,bits,&e)) by="the data-word pass";
            else memset(&e,0,sizeof(e));
            printf("  exits %s: %s family %u count %u entries %08X %08X %08X %08X\n",cleo_on?"with the pair":"today",by,(unsigned)e.family,
                (unsigned)e.count,(unsigned)e.entries[0],(unsigned)e.entries[1],(unsigned)e.entries[2],(unsigned)e.entries[3]);
        }
        cleo_on=1;
        if(pairs) {
            struct kui_vmu_native_patch_window five[5]={{pair,12u},{pair+58u,12u},windows[0],windows[1],windows[2]};
            printf("  pair places %u; interior scan of the five windows: plain %s, with data words %s\n",pairs,
                yes(kui_vmu_native_patch_no_interiors(image,n,load,five,5u)),yes(kui_vmu_native_patch_no_interiors_islands(image,n,load,five,5u)));
        }
        struct kui_native_sdk_sci_family fam;memset(&fam,0,sizeof(fam));int family=kui_native_sdk_sci_family_find(image,n,load,&fam);
        printf("  serial family %d vector %08X\n",family,(unsigned)fam.vector);
    }
    printf("programs %u, records today %u, records moved by the prototypes %u, call proofs changed %u, programs with the exit pair %u, with the whole driver %u\n",
        read,today,moved,calls,pairs_all,parts_all);
    return 0;
}
