/* SPDX-License-Identifier: GPL-3.0-only */
/* Stunt GP (E) study: the pinned launch record, proved on the host with K-UI's and the reader's own functions. Compiled around
 * the production vmu_native_resolution_cache.c (K-UI's switches), as ../cdda-b2-seven-games-study/records.c is.
 *   original   the program as the disc has it
 *   edited     a copy with the memory-fit row's six halfwords and the port-split row's one (what runs on the console)
 *   proof copy the edited copy with one more halfword, 8C03EA56 made a no-op, so that K-UI's ordinary layout rule accepts
 *              the controller call. It never runs anywhere; it only lets today's rule read the call's two buffers.
 * 1. Two refusals, one behind the other: neither the call's shape alone nor the raise alone gives a record.
 *    The record comes from the proof copy. Its driver, allocator, start-up call and exits must be what the same functions
 *    find in the ORIGINAL program; only the pool (the raise) and the send buffer (the move) may differ.
 * 2. The record with the original's SHA-256 is encoded and replayed on the original (the stage's own call), and must not
 *    replay on either copy.
 * 3. K-UI's three pool rules and the stage's own, on the record's pool and on the pool the original asks for.
 * 4. With RAM images from the start-up model (model.sh) at the first controller transfer: the reader's own live check
 *    (kui_vmu_native_live_prepare, then the warm check) with the record, and with the original program's two buffers.
 * Prints addresses, sizes, hashes and answers only, never program bytes.
 * usage: record_proof PROGRAM [FIT_RAM ORIGINAL_RAM LEASE_PAYLOAD(hex)]
 *        record_proof --row PROGRAM      the row for src/apps/games_native_large_rows.inc, nothing else */
#define _POSIX_C_SOURCE 200809L
#include "vmu_native_resolution_cache.c"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_stage_placement.h"
#include "kui/vmu_native_live.h"
#include "kui/vmu_native_program.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "kui/core.h"
#define LOAD UINT32_C(0x8c010000)
#define LEASE UINT32_C(0x47000)
struct edit {uint32_t offset;uint16_t expected,replacement;};
static const struct edit fit[]={
    {0x02c7e8,0x500c,0xf0bc},{0x02c7ea,0x8c0d,0x8c23}, /* the pool's end-word literal, to the word below */
    {0x22f0bc,0xf3e4,0x5420},{0x22f0be,0x8c23,0x8c24}, /* that word: a constant of dead code, now the pool's new start */
    {0x02eb04,0xe64c,0xf400},{0x02eb06,0x8c19,0x8c23}, /* the send buffer's address, to the room below the pool */
};
static const struct edit port[]={{0x050538,0xe540,0xe53e}};
static const struct edit shape[]={{0x02ea56,0x7f04,0x0009}}; /* proof copy only */
static int bad;
static void check(const char *what,bool ok) {printf("  %-74s %s\n",what,ok?"yes":"NO");if(!ok)bad=1;}
static bool apply(uint8_t *p,size_t n,const struct edit *e,unsigned c) {
    for(unsigned i=0;i<c;i++) if(e[i].offset>n-2u || (p[e[i].offset]|p[e[i].offset+1u]<<8)!=e[i].expected) return false;
    for(unsigned i=0;i<c;i++) {p[e[i].offset]=(uint8_t)e[i].replacement;p[e[i].offset+1u]=(uint8_t)(e[i].replacement>>8);}
    return true;
}
struct ram {uint8_t *m;uint32_t source;};
static bool reads(void *context,uint32_t a,unsigned width,uint32_t *v) {
    const struct ram *r=context;
    if(a==UINT32_C(0xa05f6c18) || a==UINT32_C(0xa05f6c10)) {*v=0u;return true;}
    if(a==UINT32_C(0xa05f6c14)) {*v=1u;return true;}
    if(a==UINT32_C(0xa05f6c04)) {*v=r->source;return true;}
    uint32_t p=a&UINT32_C(0x1fffffff);
    if(p<UINT32_C(0x0c000000) || p>UINT32_C(0x0d000000)-width || (width!=1u && width!=4u) || (width==4u && (p&3u))) return false;
    p-=UINT32_C(0x0c000000);*v=width==1u?r->m[p]:get32(r->m+p);return true;
}
static const char *bind_name(uint32_t c) {return c==KUI_VMU_LAYOUT_BIND_BUFFER_CONFLICT?"BUFFER_CONFLICT":c?"another":"none";}
static int live(const char *name,const char *path,const struct kui_vmu_native_resolution *r,uint32_t payload) {
    static uint8_t m[1u<<24];FILE *f=fopen(path,"rb");if(!f || fread(m,1,sizeof m,f)!=sizeof m) return -99;fclose(f);
    struct ram ram={m,0u};uint32_t manager=0u,at=0u;
    if(!reads(&ram,r->driver.manager_cell,4u,&manager) || !reads(&ram,manager+0x10b0u,4u,&at)) return -98;
    ram.source=at&UINT32_C(0x1fffffff);
    struct kui_vmu_native_runtime_config c={.version=1u,.bytes=sizeof(c),.lease_address=payload,.lease_bytes=LEASE,
        .lease_header_bytes=32u,.required_lease_bytes=LEASE,.gun_flag=r->layout.gun_flag,.timer1_callback=r->layout.timer1_callback,
        .timer2_callback=r->layout.timer2_callback,.rx_layout=r->layout.rx_layout,.rx_base=r->layout.rx_base};
    /* the submit runs masked; the lock's byte is taken by the server just before (TAS) */
    const struct kui_vmu_native_runtime_boundary b={KUI_VMU_NATIVE_BEFORE_SUBMIT,UINT32_C(0x400000f0),UINT32_C(0x600000f1),0u,
        ram.source,ram.source,12u};
    struct kui_vmu_native_live plan;struct kui_vmu_native_runtime_snapshot s;struct kui_vmu_native_layout_diagnostic d={0};
    memset(&plan,0,sizeof plan);
    int a=kui_vmu_native_live_prepare(&plan,&r->layout,&r->driver,&c,&b,reads,&ram,&s,&d);
    printf("  %s: transfer list at %08X; first check %d (0 = valid), layout refusal %u (%s) at %08X",name,(unsigned)at,a,
        (unsigned)d.code,bind_name(d.code),(unsigned)d.address);
    if(a==KUI_VMU_NATIVE_RUNTIME_VALID) {
        int w=kui_vmu_native_live_check(&plan,&r->driver,&b,reads,&ram,&s);
        printf("; warm check %d; send %08X receive %08X bank %u slots %u",w,(unsigned)s.tx_base,(unsigned)s.rx_base,(unsigned)s.bank,
            (unsigned)s.rx_slots_nonzero);
        if(w) a=w;
    }
    printf("\n");return a;
}
static void hex(const uint8_t *p,char out[65]) {for(unsigned i=0;i<32u;i++) sprintf(out+2*i,"%02x",p[i]);}
int main(int argc,char **argv) {
    const bool row=argc==3 && !strcmp(argv[1],"--row");
    FILE *text=NULL;
    if(row) {
        /* the checks' text is dropped; a failed check still gives no row */
        argv++;argc--;fflush(stdout);text=fdopen(dup(1),"w");if(!text || !freopen("/dev/null","w",stdout)) return 2;
    }
    if(argc!=2 && argc!=5) return 2;
    static uint8_t original[4u<<20],edited[4u<<20],proof[4u<<20];
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;const size_t n=fread(original,1,sizeof original,f);fclose(f);
    uint8_t sha[32];char h[65];hash(original,n,sha);hex(sha,h);
    printf("program %zu bytes, SHA-256 %s\n",n,h);
    memcpy(edited,original,n);
    check("every expected halfword of the memory-fit row is there",apply(edited,n,fit,6u));
    check("and the port-split row's",apply(edited,n,port,1u));
    memcpy(proof,edited,n);check("the proof copy's one halfword is there",apply(proof,n,shape,1u));
    const uint32_t all=UINT32_C(0x37ff)|KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF|KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED|
        KUI_VMU_NATIVE_RESOLUTION_START_ROWS|KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK|KUI_VMU_NATIVE_RESOLUTION_PD107;
    struct kui_vmu_native_resolution r,none;bool through=false;uint32_t rule=0u;
    size_t extent=0u;bool whole=kui_vmu_native_program_extent(original,n,LOAD,&extent);
    printf("K-UI's program extent: %s, %zu bytes\n",whole?"found":"not proved",whole?extent:n);
    printf("1. the record\n");
    check("today's K-UI makes no record of the original",!discover(original,n,LOAD,&none,NULL,all,&through,&rule,true));
    check("nor of the edited copy (the controller call's shape)",!discover(edited,n,LOAD,&none,NULL,all,&through,&rule,true));
    static uint8_t alone[4u<<20];memcpy(alone,original,n);
    check("nor with the call's shape alone made acceptable (the two buffers overlap)",apply(alone,n,shape,1u) &&
        !discover(alone,n,LOAD,&none,NULL,all,&through,&rule,true));
    check("nor with the pool raised as well, the send buffer left where it is",apply(alone,n,fit,4u) &&
        !discover(alone,n,LOAD,&none,NULL,all,&through,&rule,true));
    through=false;rule=0u;
    const bool made=discover(proof,n,LOAD,&r,NULL,all,&through,&rule,true);
    check("it makes one of the proof copy",made);if(!made) return 1;
    printf("  layout version %u; layout rule %u, through the proof pass %s, exits family %u count %u, record kind %u\n",(unsigned)r.layout.version,(unsigned)rule,through?"yes":"no",
        (unsigned)r.exits.family,(unsigned)r.exits.count,(unsigned)kind(&r));
    struct kui_vmu_native_discovery d;struct kui_vmu_native_heap heap;struct kui_vmu_native_heap_call call;struct kui_vmu_native_exit e;
    memset(&d,0,sizeof d);memset(&heap,0,sizeof heap);memset(&call,0,sizeof call);memset(&e,0,sizeof e);
    check("the original's controller driver is found",kui_vmu_native_discover(original,n,LOAD,&d)==1);
    struct kui_vmu_native_discovery same=r.driver;memcpy(same.image_sha256,d.image_sha256,32u);
    check("and is the record's, but for the image hash",!memcmp(&same,&d,sizeof d));
    check("the original's allocator is the record's",kui_vmu_native_heap_discover(original,n,LOAD,&heap)==KUI_VMU_NATIVE_HEAP_FOUND &&
        !memcmp(&heap,&r.heap,sizeof heap));
    check("the original's start-up call is found",kui_vmu_native_heap_call_discover(original,n,&heap,&call));
    check("same load, call and return",call.load==r.call.load && call.call==r.call.call && call.return_pr==r.call.return_pr);
    const struct kui_vmu_native_patch_window w[3]={{d.submit,12u},{heap.initializer,12u},{heap.release,20u}};
    check("the original's exits are the record's",kui_vmu_native_exit_discover_guarded(original,n,LOAD,w,3u,&e) && !memcmp(&e,&r.exits,sizeof e));
    printf("  pool the original asks for %08X+%08X, the record's %08X+%08X\n",(unsigned)call.entry_begin,(unsigned)call.entry_bytes,
        (unsigned)r.call.entry_begin,(unsigned)r.call.entry_bytes);
    check("the record's pool is the start-up's arithmetic from 8C245420",
        r.call.entry_begin==UINT32_C(0x8c245440) && r.call.entry_bytes==UINT32_C(0x8d000000)-UINT32_C(0x8c245440));
    printf("  controller call %08X, wrapper %08X, receive %08X (raw %08X), send %08X (raw %08X)\n",(unsigned)r.layout.initializer_call,
        (unsigned)r.layout.initializer_wrapper,(unsigned)r.layout.rx_base,(unsigned)r.layout.input_values[0],
        (unsigned)r.layout.tx_base,(unsigned)r.layout.indices[0]);
    printf("  the reader reads them again at %08X and %08X\n",(unsigned)r.layout.input_array,(unsigned)r.layout.index_array);
    const uint32_t rx=r.layout.rx_base&0x1fffffffu,tx=r.layout.tx_base&0x1fffffffu;
    check("receive (C000) ends inside the game's own two buffers (8C1A466C)",rx>=0x0c19862cu && rx+0xc000u<=0x0c1a466cu);
    check("send (6000) starts past the file and ends below the pool's first word",tx>=0x0c010000u+n && tx+0x6000u<=0x0c245420u);
    printf("2. the pinned form\n");
    memcpy(r.driver.image_sha256,sha,32u);
    uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES],pin[32];struct kui_vmu_native_resolution back;
    const bool encoded=kui_vmu_native_resolution_cache_encode(&r,wire,sizeof wire) &&
        kui_vmu_native_resolution_cache_record_digest(wire,sizeof wire,pin);
    check("encodes",encoded);if(!encoded) return 1;
    hex(pin,h);printf("  record digest %s\n",h);
    check("replays on the original (the stage's call), equal",kui_vmu_native_resolution_cache_replay(original,n,LOAD,wire,sizeof wire,pin,&back) &&
        !memcmp(&back,&r,sizeof r));
    check("does not replay on the edited copy",!kui_vmu_native_resolution_cache_replay(edited,n,LOAD,wire,sizeof wire,pin,&back));
    check("nor on the proof copy",!kui_vmu_native_resolution_cache_replay(proof,n,LOAD,wire,sizeof wire,pin,&back));
    if(row) {
        if(bad) return 1;
        fflush(stdout);
        #define printf(...) fprintf(text,__VA_ARGS__)
        printf("    /* T22904D 50 V1.001 E */\n    {%zuu,0x%08xu,\n     {\n",n,(unsigned)kui_crc32(0u,original,n));
        for(size_t i=0;i<32u;i++)printf("%s0x%02x%s",i%16u?"":"      ",sha[i],i==31u?"},\n     {\n":(i%16u==15u?",\n":","));
        for(size_t i=0;i<32u;i++)printf("%s0x%02x%s",i%16u?"":"      ",pin[i],i==31u?"},\n     {\n":(i%16u==15u?",\n":","));
        for(size_t i=0;i<sizeof wire;i++)printf("%s0x%02x%s",i%16u?"":"      ",wire[i],i+1u==sizeof wire?"}},\n":(i%16u==15u?",\n":","));
        #undef printf
        fclose(text);return 0;
    }
    printf("3. the pool rules, with the reader's %u-byte memory\n",(unsigned)LEASE);
    struct kui_vmu_native_resolution old=r;old.call=call;
    check("the original's pool lies over the program (K-UI: POOL_OVERLAP)",kui_vmu_native_pool_overlaps_program(&old));
    check("the stage refuses it too",!kui_vmu_native_stage_bottom_allocation_safe(&old.heap,(uint32_t)n,UINT32_C(0x8ce00000),
        UINT32_C(0x8cf00000),old.call.entry_begin,old.call.entry_bytes));
    check("the record's pool does not",!kui_vmu_native_pool_overlaps_program(&r));
    check("the stage takes it",kui_vmu_native_stage_bottom_allocation_safe(&r.heap,(uint32_t)n,UINT32_C(0x8ce00000),
        UINT32_C(0x8cf00000),r.call.entry_begin,r.call.entry_bytes));
    check("it is large enough (a quarter covers the reader's memory)",r.call.entry_bytes/4u>=LEASE+32u);
    check("its bottom is clear of the stage",!kui_vmu_native_pool_meets_stage(LEASE,&r));
    if(argc==5) {
        printf("4. the reader's own check at the first controller transfer (RAM from the start-up model)\n");
        const uint32_t payload=(uint32_t)strtoul(argv[4],NULL,16);
        check("with the record, on the edited program: valid",live("edited",argv[2],&r,payload)==KUI_VMU_NATIVE_RUNTIME_VALID);
        struct kui_vmu_native_resolution o=r;o.layout.indices[0]=UINT32_C(0x8c19e64c);o.layout.tx_base=UINT32_C(0xac19e660);
        check("with the game's own two buffers: refused (the reader would stop)",
            live("original",argv[3],&o,payload)!=KUI_VMU_NATIVE_RUNTIME_VALID);
    }
    printf("%s\n",bad?"A CHECK FAILED":"every check passed");return bad;
}
