/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_TOY_WIRE_WHOSE
#define KUI_TOY_WIRE_WHOSE 0
#endif
/* Test 103 (PAGE): the built auxiliary and worker images and their fix-up
 * tables through the production loader (src/core/vmu_native_relocate.c),
 * with the arguments the stage gives it under the switch
 * (src/loader/vmu_native_readahead_stage.inc, vmu_native_passive_stage.inc),
 * at the link address and at leases two pages lower and two pages higher.
 *
 * usage: test native-ra-aux.bin native-ra-aux.reloc native-worker.bin native-worker.reloc
 *
 * Each time: the loader accepts; the header's words are the ones the stage
 * demands; the front page's routine names the header's visit entry; every
 * fixed-up word is the image's word moved with the lease and every other
 * word is the image's; nothing is written outside the bytes handed over. */
#include "kui/vmu_native_background.h"
#include "kui/vmu_native_relocate.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if(!(x)) { fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x); exit(1); } ++checks; } while(0)
static unsigned long checks;
#define GUARD 8192u
#define FILL 0xa5u
/* The worker's stack, the last bytes of its span: the compact Background
 * worker's KUI_VMU_NATIVE_PASSIVE_STACK_BYTES (include/kui/vmu_native_passive.h). */
#define WORKER_STACK UINT32_C(0xc00)

static uint8_t *file(const char *path,size_t *n) {
    FILE *f=fopen(path,"rb");
    if(!f) { perror(path); exit(1); }
    fseek(f,0,SEEK_END);long size=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *p=malloc((size_t)size+4u);
    if(!p || fread(p,1,(size_t)size,f)!=(size_t)size) { perror(path); exit(1); }
    fclose(f);*n=(size_t)size;return p;
}
static uint32_t word(const uint8_t *p,size_t at) {
    return (uint32_t)p[at]|(uint32_t)p[at+1]<<8|(uint32_t)p[at+2]<<16|(uint32_t)p[at+3]<<24;
}
/* One load: the loader's own call, then every word of the result. Returns
 * the loaded bytes (the caller frees), dest being its first byte. */
static uint8_t *load_once(const uint8_t *image,size_t n,const uint8_t *table,size_t bytes,
                          uint32_t span,uint32_t load,uint32_t base) {
    uint8_t *raw=malloc(GUARD+span+GUARD),*dest=raw+GUARD;
    CHECK(raw!=NULL);
    memset(raw,FILL,GUARD+span+GUARD);
    CHECK(kui_vmu_native_relocate(image,n,table,bytes,dest,span,load)==KUI_VMU_NATIVE_RELOCATED);
    for(size_t i=0;i<GUARD;i++) CHECK(raw[i]==FILL && dest[span+i]==FILL);
    /* The loader writes the image's bytes and no more: the stage clears
     * what lies behind them. */
    for(size_t i=n;i<span;i++) CHECK(dest[i]==FILL);
    uint32_t count=word(table,28u),next=0;
    for(size_t at=0;at+4u<=n;at+=4u) {
        if(next<count && word(table,72u+8u*next)==at) {
            uint32_t linked=word(table,76u+8u*next);
            CHECK(word(image,at)==linked);
            /* The word keeps its area (cached or uncached) and its place in the part. */
            CHECK(word(dest,at)==(linked&UINT32_C(0xe0000000))+(load&UINT32_C(0x1fffffff))+
                (linked&UINT32_C(0x1fffffff))-(base&UINT32_C(0x1fffffff)));
            ++next;
        } else CHECK(word(dest,at)==word(image,at));
    }
    CHECK(next==count);
    return raw;
}
static void auxiliary(const uint8_t *image,size_t n,const uint8_t *table,size_t bytes,uint32_t lease) {
    const uint32_t front=KUI_NATIVE_RA_AUX_FRONT_BYTES;
    /* The stage's step 1. */
    CHECK(n>=front+UINT32_C(0x1002) && n<=front+KUI_NATIVE_RA_AUX_IMAGE_BYTES);
    CHECK(bytes>=KUI_VMU_NATIVE_RELOCATE_HEADER_BYTES);
    CHECK(word(table,20u)==KUI_NATIVE_RA_AUX_SPAN+front && word(table,24u)==UINT32_C(0x8c421000)-front);
    /* Step 3: to dest-front, span+front, address load-front. */
    uint32_t load=lease+KUI_NATIVE_RA_AUX_OFFSET,p2=UINT32_C(0x20000000);
    uint8_t *raw=load_once(image,n,table,bytes,KUI_NATIVE_RA_AUX_SPAN+front,load-front,UINT32_C(0x8c421000)-front);
    const uint8_t *page=raw+GUARD,*e=page+front;
    /* Step 4: bytes counts from the header; then the stage's checks of it. */
    uint32_t counted=(uint32_t)n-front;
    uint32_t visit=word(e,12u),init=word(e,16u),context=word(e,20u);
    CHECK(word(e,0u)==UINT32_C(0x4b524131) && word(e,4u)==1u && word(e,8u)==64u);
    CHECK(!(visit&1u) && visit>=load+UINT32_C(0x1000) && visit<load+counted);
    CHECK(!(init&1u) && init>=load+UINT32_C(0x1000) && init<load+counted);
    CHECK(word(e,24u)==load+counted && !(context&31u));
    CHECK(context>=load+p2+64u && context<=load+p2+UINT32_C(0x1000));
    CHECK(word(e,28u)==lease+p2+KUI_NATIVE_RA_STACK_OFFSET);
    CHECK(word(e,32u)==lease+p2+KUI_NATIVE_RA_STACK_END && word(e,36u)==word(e,32u));
    /* Step 6's answer: the routine at the front page's first byte loads the
     * word at its byte 8 and hands it back; it must be the visit entry. */
    CHECK(word(page,0u)==UINT32_C(0x2502d001) && word(page,4u)==UINT32_C(0xe000000b));
    CHECK(word(page,8u)==visit);
#if KUI_TOY_WIRE_WHOSE
    /* Test 104: the timer's routines lie behind the probe, and zeros behind
     * their last byte. A place of the table that lies in the page is the
     * probe's one word or lies in that code; a fixed-up word that names an
     * address in the page (a call into it from the main code) names one in
     * that code. Each was checked word for word above. */
    size_t used=front;
    while(used>12u && !page[used-1u]) --used;
    CHECK(used>12u && used<=front);
    const uint32_t page_link=UINT32_C(0x8c421000)-front;
    uint32_t places=0,calls=0,count=word(table,28u);
    for(uint32_t i=0;i<count;i++) {
        const uint32_t place=word(table,72u+8u*i),linked=word(table,76u+8u*i);
        if(place<front) {
            CHECK(place==8u || (place>=12u && place+4u<=((used+3u)&~(size_t)3u)));
            ++places;
        }
        if(linked>=page_link && linked<page_link+front) {
            CHECK(!(linked&1u) && linked>=page_link+12u && linked<page_link+used);
            ++calls;
        }
    }
    CHECK(places>=1u && calls>=1u);
    printf("  auxiliary at lease 0x%08x: front page 0x%08x, header 0x%08x, visit 0x%08x, probe's word 0x%08x, "
        "%u bytes of the page used, %u fixed-up words in it, %u words that name its code\n",
        (unsigned)lease,(unsigned)(load-front),(unsigned)load,(unsigned)visit,(unsigned)word(page,8u),
        (unsigned)used,(unsigned)places,(unsigned)calls);
#else
    for(size_t i=12u;i<front;i++) CHECK(page[i]==0u);
    printf("  auxiliary at lease 0x%08x: front page 0x%08x, header 0x%08x, visit 0x%08x, probe's word 0x%08x\n",
        (unsigned)lease,(unsigned)(load-front),(unsigned)load,(unsigned)visit,(unsigned)word(page,8u));
#endif
    free(raw);
}
static void worker(const uint8_t *image,size_t n,const uint8_t *table,size_t bytes,uint32_t lease) {
    const uint32_t span=KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES,p2=UINT32_C(0x20000000);
    CHECK(span==UINT32_C(0x11000) && n>=80u && n<span-WORKER_STACK);
    CHECK(word(table,20u)==span && word(table,24u)==UINT32_C(0x8c100000));
    uint8_t *raw=load_once(image,n,table,bytes,span,lease,UINT32_C(0x8c100000));
    const uint8_t *e=raw+GUARD;
    /* bss_begin, bss_end, stack_bottom, stack_top, memory_end of the exports. */
    CHECK(word(e,28u)==lease+p2+n && word(e,32u)>=word(e,28u) && word(e,32u)<=word(e,36u));
    CHECK(word(e,36u)==lease+p2+span-WORKER_STACK);
    CHECK(word(e,40u)==lease+p2+span && word(e,44u)==lease+p2+span);
    printf("  worker at lease 0x%08x: state ends 0x%08x, stack 0x%08x to 0x%08x, %u bytes between\n",
        (unsigned)lease,(unsigned)word(e,32u),(unsigned)word(e,36u),(unsigned)word(e,40u),
        (unsigned)(word(e,36u)-word(e,32u)));
    free(raw);
}
int main(int argc,char **argv) {
    if(argc!=5) { fprintf(stderr,"usage: %s aux.bin aux.reloc worker.bin worker.reloc\n",argv[0]); return 2; }
    size_t an,at,wn,wt;
    uint8_t *aux=file(argv[1],&an),*aux_table=file(argv[2],&at);
    uint8_t *work=file(argv[3],&wn),*work_table=file(argv[4],&wt);
    /* The auxiliary's header is linked at 0x8c421000: a lease at 0x8c40e000.
     * The worker is linked at 0x8c100000: a lease there. */
    const uint32_t aux_link=UINT32_C(0x8c421000)-KUI_NATIVE_RA_AUX_OFFSET,worker_link=UINT32_C(0x8c100000);
    static const int32_t moves[3]={0,-0x2000,0x2000};
    for(unsigned i=0;i<3u;i++) auxiliary(aux,an,aux_table,at,aux_link+(uint32_t)moves[i]);
    for(unsigned i=0;i<3u;i++) worker(work,wn,work_table,wt,worker_link+(uint32_t)moves[i]);
    /* A lease the allocator could give: the worker and the auxiliary of one lease. */
    auxiliary(aux,an,aux_table,at,UINT32_C(0x8cf00020)&~UINT32_C(31));
    worker(work,wn,work_table,wt,UINT32_C(0x8cf00020)&~UINT32_C(31));
    printf("PASS Test 103 PAGE images through the production loader: %lu checks\n",checks);
    return 0;
}
