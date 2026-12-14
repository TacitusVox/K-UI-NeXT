/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds round 1, console result of 14 December 2026: the diagnosis of Vigilante 8's stop (fault code
 * 5). Host only. For one program and K-UI's record of it (the 1024-byte wire and its 32-byte pin, as
 * docs/evidence/cdda-f1-later-round-1-spec/dump_records.sh writes them):
 *   1. the stage's zero-tail selection and record replay, as the round's stage_check.c (step 0) does them;
 *   2. the record's controller driver: family, lock cell, manager cell, the Maple initializer and its call;
 *   3. the lock pointer the worker expects for that family (kui_vmu_native_lock_pointer) and the lock cell's
 *      word in the file;
 *   4. with a memory dump of the start-up model (16 MiB from 0C000000): the lock cell's and the manager cell's
 *      words there, then the worker's first-submission proof, kui_vmu_native_live_prepare() as live_boundary()
 *      calls it (phase 0, 12 bytes), with the stage's runtime configuration (vmu_native_passive_stage.inc) and a
 *      reader that records its last read as boundary_read() does. The Maple registers read as at an idle
 *      submission: 0xa05f6c18 = 0, 0xa05f6c10 = 0, 0xa05f6c14 = 1, 0xa05f6c04 = the TX bank the manager names.
 * Compiled from the delivered tree (e3690f64) with the CD music reader's stage defines and KUI_NATIVE_ZERO_TAIL
 * (docs/evidence/cdda-f1-later-round-1-step0/stage_defs_host.txt). Prints addresses, values and results only.
 * usage: lockcheck STARTUP RECORD [DUMP LEASE_PAYLOAD(hex)] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_program.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_layout.h"
#include "kui/vmu_native_runtime.h"
#include "kui/vmu_native_live.h"
#include "kui/vmu_native_discovery.h"
#include "kui/vmu_native_background.h"
#if !KUI_NATIVE_PD107 || !KUI_NATIVE_ZERO_TAIL
#error "build with the CD music reader's stage defines and KUI_NATIVE_ZERO_TAIL"
#endif
static uint8_t *slurp(const char *name,size_t *n) {
    FILE *f=fopen(name,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);long l=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *p=malloc((size_t)l+1u);if(!p||fread(p,1,(size_t)l,f)!=(size_t)l)return NULL;fclose(f);*n=(size_t)l;return p;
}
static uint32_t le32(const uint8_t *q) {return (uint32_t)q[0]|(uint32_t)q[1]<<8|(uint32_t)q[2]<<16|(uint32_t)q[3]<<24;}
static const uint8_t *g_dump;static uint32_t g_source;
static uint32_t last_at,last_value;static int last_ok;static unsigned reads;
/* read_value()'s admission (RAM aliases, or the four Maple words), then boundary_read()'s record of the last read. */
static bool dump_read(void *context,uint32_t a,unsigned width,uint32_t *v) {
    (void)context;bool ok=false;uint32_t p=a&UINT32_C(0x1fffffff),area=a&UINT32_C(0xe0000000);
    if(width==4u && (a==UINT32_C(0xa05f6c04) || a==UINT32_C(0xa05f6c10) || a==UINT32_C(0xa05f6c14) || a==UINT32_C(0xa05f6c18))) {
        *v=a==UINT32_C(0xa05f6c04)?g_source:a==UINT32_C(0xa05f6c14)?1u:0u;ok=true;
    } else if((width==1u || width==2u || width==4u) && (area==0u || area==UINT32_C(0x80000000) || area==UINT32_C(0xa0000000)) &&
              !(p&(width-1u)) && p>=UINT32_C(0x0c000000) && p+width<=UINT32_C(0x0d000000)) {
        const uint8_t *q=g_dump+(p-UINT32_C(0x0c000000));
        *v=width==1u?q[0]:width==2u?(uint32_t)(q[0]|q[1]<<8):le32(q);ok=true;
    }
    ++reads;last_at=a;last_value=ok?*v:UINT32_MAX;last_ok=ok;return ok;
}
int main(int argc,char **argv) {
    if(argc!=3 && argc!=5) {fprintf(stderr,"usage: lockcheck STARTUP RECORD [DUMP LEASE_PAYLOAD]\n");return 2;}
    size_t length,rn;uint8_t *image=slurp(argv[1],&length),*rec=slurp(argv[2],&rn);
    if(!image || !rec || rn!=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES+32u) return 2;
    const uint32_t load=UINT32_C(0x8c010000);size_t n=0u;
    if(!kui_vmu_native_program_extent(image,length,load,&n)) n=length;
    const uint32_t named=le32(rec+24);bool tail=false;
    if(n==length && named<n && kui_vmu_native_program_zero_tail(image,n,load,named)) {n=named;tail=true;}
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    bool replay=kui_vmu_native_resolution_cache_replay(image,n,load,rec,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,
        rec+KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,r);
    printf("{\"source\":%zu,\"zero_tail\":%s,\"executable\":%zu,\"replay\":%s",length,tail?"true":"false",n,replay?"true":"false");
    if(!replay) {printf("}\n");return 1;}
    const struct kui_vmu_native_discovery *d=&r->driver;const struct kui_vmu_native_layout *l=&r->layout;
    uint32_t expected=kui_vmu_native_lock_pointer(d);
    uint32_t lf=(d->lock_cell&UINT32_C(0x1fffffff))-UINT32_C(0x0c010000);
    printf(",\"driver_family\":%u,\"cached_lock\":%s,\"lock_cell\":\"%08x\",\"lock_expected\":\"%08x\",\"lock_in_file\":\"%08x\","
           "\"manager_cell\":\"%08x\",\"manager_initial\":\"%08x\",\"driver_initializer\":\"%08x\",\"submit\":\"%08x\","
           "\"completion_call\":\"%08x\",\"layout_initializer\":\"%08x\",\"layout_wrapper\":\"%08x\",\"layout_call\":\"%08x\","
           "\"tx_base\":\"%08x\",\"rx_layout\":%u,\"heap_call\":\"%08x\"",
        d->family,kui_vmu_native_cached_lock(d->family)?"true":"false",d->lock_cell,expected,
        lf+4u<=n?le32(image+lf):0u,d->manager_cell,d->manager_initial,d->initializer,d->submit,d->completion_call,
        l->initializer,l->initializer_wrapper,l->initializer_call,l->tx_base,l->rx_layout,r->call.call);
    if(argc==5) {
        size_t dn;g_dump=slurp(argv[3],&dn);if(!g_dump || dn!=0x1000000u) return 2;
        uint32_t payload=(uint32_t)strtoul(argv[4],NULL,16);
        uint32_t lock_live=le32(g_dump+(d->lock_cell&UINT32_C(0x1fffffff))-UINT32_C(0x0c000000));
        uint32_t manager_live=le32(g_dump+(d->manager_cell&UINT32_C(0x1fffffff))-UINT32_C(0x0c000000));
        /* The first submission names bank 0: the TX base the manager holds (manager+0xfc4, less pd 1.09's shift). */
        uint32_t m=manager_live&UINT32_C(0x1fffffff),tx=0u;
        if(m>=UINT32_C(0x0c000000) && m<UINT32_C(0x0cfff000))
            tx=le32(g_dump+m-UINT32_C(0x0c000000)+0xfc4u-kui_vmu_native_manager_shift(d->family));
        g_source=tx&UINT32_C(0x1fffffff);
        printf(",\"dump\":{\"lock_cell_word\":\"%08x\",\"lock_matches_family\":%s,\"manager_cell_word\":\"%08x\","
               "\"manager_matches\":%s,\"tx_bank0\":\"%08x\"}",lock_live,lock_live==expected?"true":"false",manager_live,
            (manager_live&UINT32_C(0x1fffffff))==(d->manager_initial&UINT32_C(0x1fffffff))?"true":"false",g_source);
        /* The stage's runtime configuration for the worker (vmu_native_passive_stage.inc, cfg.runtime). */
        uint32_t lease_p1=(payload&UINT32_C(0x1fffffff))|UINT32_C(0x80000000);
        struct kui_vmu_native_runtime_config c={.version=1u,.bytes=sizeof(c),.lease_address=lease_p1,
            .lease_bytes=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,.lease_header_bytes=32u,
            .required_lease_bytes=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,.gun_flag=l->gun_flag,
            .timer1_callback=l->timer1_callback,.timer2_callback=l->timer2_callback,
            .rx_layout=l->rx_layout,.rx_base=l->rx_base};
        /* live_boundary(f,0,state.source,12): the worker runs at IMASK 15; the game's SR as the submit hook saves it. */
        struct kui_vmu_native_runtime_boundary b={0u,UINT32_C(0x700000f0),UINT32_C(0x600000f0),d->submit,g_source,g_source,12u};
        struct kui_vmu_native_live plan;memset(&plan,0,sizeof(plan));
        struct kui_vmu_native_runtime_snapshot snap;memset(&snap,0,sizeof(snap));
        struct kui_vmu_native_layout_diagnostic diag;memset(&diag,0,sizeof(diag));
        struct kui_vmu_native_layout lc=*l;struct kui_vmu_native_discovery dc=*d;
        reads=0u;
        int rr=kui_vmu_native_live_prepare(&plan,&lc,&dc,&c,&b,dump_read,NULL,&snap,&diag);
        /* What the page would show (live_boundary): a layout diagnostic's four words, or runtime_result with
         * boundary_read's last address and value and the expectation FFFFFFFF (unknown). */
        if(rr==KUI_VMU_NATIVE_RUNTIME_INVALID && diag.code)
            printf(",\"first_submission\":{\"live_prepare\":%d,\"reads\":%u,\"page\":{\"at\":\"%08x\",\"value\":\"%08x\","
                   "\"expect\":\"%08x\",\"result\":\"%08x\"}}",rr,reads,diag.address,diag.value,diag.expected,0x10000u|diag.code);
        else
            printf(",\"first_submission\":{\"live_prepare\":%d,\"reads\":%u,\"page\":{\"at\":\"%08x\",\"value\":\"%08x\","
                   "\"expect\":\"ffffffff\",\"result\":\"%08x\"}}",rr,reads,last_at,last_value,(uint32_t)rr);
    }
    printf("}\n");return 0;
}
