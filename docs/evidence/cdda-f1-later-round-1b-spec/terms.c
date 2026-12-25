/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds round 1b (option C) study, host only: every term of the worker's first-submission proof on the
 * start-up model's memory, one by one, where the proof itself stops at its first refusal. Inputs as the
 * diagnosis's lockcheck.c (docs/evidence/cdda-f1-later-round-1/console-2026-12-14/diagnosis/): the program, K-UI's
 * record (1024-byte wire and 32-byte pin), a 16 MiB dump from 0C000000 and the lease payload. It replays the record
 * as the stage does (over the zero tail's prefix), binds the layout as kui_vmu_native_live_prepare() does
 * (kui_vmu_native_layout_bind_checked), then walks kui_vmu_native_runtime_check()'s terms in its order
 * (src/core/vmu_native_runtime.c) with the same boundary lockcheck.c gives (phase 0, the TX bank the manager names
 * as the source, the Maple registers as at an idle submission), and prints each term: what it reads, what it
 * expects, what the dump holds, and whether the term is set by the submission itself (the model reaches none).
 * Compiled like lockcheck.c, from a tree with the CD music reader's stage defines. Addresses and values only.
 * usage: terms STARTUP RECORD DUMP LEASE_PAYLOAD(hex) */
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
static uint8_t *slurp(const char *name,size_t *n) {
    FILE *f=fopen(name,"rb");if(!f)return NULL;fseek(f,0,SEEK_END);long l=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *p=malloc((size_t)l+1u);if(!p||fread(p,1,(size_t)l,f)!=(size_t)l)return NULL;fclose(f);*n=(size_t)l;return p;
}
static uint32_t le32(const uint8_t *q) {return (uint32_t)q[0]|(uint32_t)q[1]<<8|(uint32_t)q[2]<<16|(uint32_t)q[3]<<24;}
static const uint8_t *g_dump;static uint32_t g_source;
static bool dump_read(void *context,uint32_t a,unsigned width,uint32_t *v) {
    (void)context;uint32_t p=a&UINT32_C(0x1fffffff),area=a&UINT32_C(0xe0000000);
    if(width==4u && (a==UINT32_C(0xa05f6c04) || a==UINT32_C(0xa05f6c10) || a==UINT32_C(0xa05f6c14) || a==UINT32_C(0xa05f6c18))) {
        *v=a==UINT32_C(0xa05f6c04)?g_source:a==UINT32_C(0xa05f6c14)?1u:0u;return true;
    }
    if((width==1u || width==2u || width==4u) && (area==0u || area==UINT32_C(0x80000000) || area==UINT32_C(0xa0000000)) &&
       !(p&(width-1u)) && p>=UINT32_C(0x0c000000) && p+width<=UINT32_C(0x0d000000)) {
        const uint8_t *q=g_dump+(p-UINT32_C(0x0c000000));
        *v=width==1u?q[0]:width==2u?(uint32_t)(q[0]|q[1]<<8):le32(q);return true;
    }
    return false;
}
static unsigned held,failed,failed_model;
/* One term: its name, what it reads (or 0), the expected and actual values, whether it holds, and who sets it. */
static void term(const char *name,uint32_t at,uint32_t expected,uint32_t actual,bool holds,const char *set_by) {
    printf("{\"term\":\"%s\",\"at\":\"%08x\",\"expected\":\"%08x\",\"actual\":\"%08x\",\"holds\":%s,\"set_by\":\"%s\"}\n",
        name,at,expected,actual,holds?"true":"false",set_by);
    if(holds) ++held; else {++failed;if(strcmp(set_by,"submission")) ++failed_model;}
}
static uint32_t rd(uint32_t at,unsigned w) {uint32_t v=UINT32_MAX;if(!dump_read(NULL,at,w,&v)) v=UINT32_MAX;return v;}
static bool p2(uint32_t a) {return (a&UINT32_C(0xe0000000))==UINT32_C(0xa0000000);}
static uint32_t ph(uint32_t a) {return a&UINT32_C(0x1fffffff);}
static bool ramspan(uint32_t a,uint32_t bytes,unsigned al) {
    uint32_t area=a&UINT32_C(0xe0000000),p=ph(a);
    return (area==0u || area==UINT32_C(0x80000000) || area==UINT32_C(0xa0000000)) && bytes &&
        p>=UINT32_C(0x0c000000) && p<UINT32_C(0x0d000000) && bytes<=UINT32_C(0x0d000000)-p && !(p&(al-1u));
}
static bool ov(uint32_t a,uint32_t an,uint32_t b,uint32_t bn) {a=ph(a);b=ph(b);return an && bn && a<b+bn && b<a+an;}
int main(int argc,char **argv) {
    if(argc!=5) {fprintf(stderr,"usage: terms STARTUP RECORD DUMP LEASE_PAYLOAD\n");return 2;}
    size_t length,rn,dn;uint8_t *image=slurp(argv[1],&length),*rec=slurp(argv[2],&rn);g_dump=slurp(argv[3],&dn);
    if(!image || !rec || rn!=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES+32u || !g_dump || dn!=0x1000000u) return 2;
    const uint32_t load=UINT32_C(0x8c010000);size_t n=0u;
    if(!kui_vmu_native_program_extent(image,length,load,&n)) n=length;
    const uint32_t named=le32(rec+24);
    if(n==length && named<n && kui_vmu_native_program_zero_tail(image,n,load,named)) n=named;
    struct kui_vmu_native_resolution *r=calloc(1,sizeof(*r));
    if(!kui_vmu_native_resolution_cache_replay(image,n,load,rec,KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,
        rec+KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES,r)) {printf("{\"replay\":false}\n");return 1;}
    const struct kui_vmu_native_discovery *d=&r->driver;const struct kui_vmu_native_layout *l=&r->layout;
    uint32_t manager=rd(d->manager_cell,4u),lock=rd(d->lock_cell,4u);
    uint32_t tx=UINT32_MAX,rx=UINT32_MAX;
    if(ramspan(manager,0x1100u,4u)) {tx=rd(manager+0xfc4u,4u);rx=rd(manager+0xfc8u,4u);}
    g_source=tx&UINT32_C(0x1fffffff);
    uint32_t payload=(uint32_t)strtoul(argv[4],NULL,16),lease_p1=(payload&UINT32_C(0x1fffffff))|UINT32_C(0x80000000);
    struct kui_vmu_native_runtime_config c={.version=1u,.bytes=sizeof(c),.lease_address=lease_p1,
        .lease_bytes=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,.lease_header_bytes=32u,
        .required_lease_bytes=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES,.gun_flag=l->gun_flag,
        .timer1_callback=l->timer1_callback,.timer2_callback=l->timer2_callback,
        .rx_layout=l->rx_layout,.rx_base=l->rx_base};
    struct kui_vmu_native_layout_diagnostic diag;memset(&diag,0,sizeof(diag));
    struct kui_vmu_native_layout lc=*l;struct kui_vmu_native_discovery dc=*d;
    bool bound=kui_vmu_native_layout_bind_checked(&lc,&dc,dump_read,NULL,&c,&diag);
    printf("{\"driver_family\":%u,\"lock_pointer\":\"%08x\",\"layout_bind\":%s,\"layout_diagnostic\":\"%08x\"}\n",
        d->family,kui_vmu_native_lock_pointer(d),bound?"true":"false",bound?0u:0x10000u|diag.code);
    const uint32_t phase=0u,source=g_source,bank_bytes=KUI_VMU_NATIVE_TX_BANK_BYTES;
    /* The Maple registers: the hardware's, at the submission (not in the model). */
    term("maple a05f6c18 (DMA idle)",UINT32_C(0xa05f6c18),0u,rd(UINT32_C(0xa05f6c18),4u),rd(UINT32_C(0xa05f6c18),4u)==0u,"submission");
    term("maple a05f6c10",UINT32_C(0xa05f6c10),0u,rd(UINT32_C(0xa05f6c10),4u),rd(UINT32_C(0xa05f6c10),4u)==0u,"submission");
    term("maple a05f6c14",UINT32_C(0xa05f6c14),1u,rd(UINT32_C(0xa05f6c14),4u),rd(UINT32_C(0xa05f6c14),4u)==1u,"submission");
    term("maple a05f6c04 (DMA source)",UINT32_C(0xa05f6c04),source,rd(UINT32_C(0xa05f6c04),4u),rd(UINT32_C(0xa05f6c04),4u)==source,"submission");
    /* POINTER: the manager, the lock word, the lock in RAM. */
    term("manager cell = initial manager",d->manager_cell,d->manager_initial,manager,
        ramspan(manager,0x1100u,4u) && ph(manager)==ph(d->manager_initial),"init");
    term("lock cell = lock_pointer(family)",d->lock_cell,kui_vmu_native_lock_pointer(d),lock,
        lock==kui_vmu_native_lock_pointer(d) && ramspan(lock,1u,1u),"startup");
    /* POINTER: the TX and RX banks in P2 RAM. */
    term("manager+0xfc4 TX bank (P2 RAM)",manager+0xfc4u,l->tx_base,tx,p2(tx) && ramspan(tx,2u*bank_bytes,32u),"init");
    term("manager+0xfc8 RX base (P2 RAM)",manager+0xfc8u,l->rx_base,rx,p2(rx) &&
        ramspan(rx,c.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48?KUI_VMU_NATIVE_RX_SLOTS*KUI_VMU_NATIVE_RX_SLOT_BYTES:4u,32u) &&
        (c.rx_layout!=KUI_VMU_NATIVE_RX_EXPLICIT48 || rx==c.rx_base),"init");
    /* CONFLICT: the banks against each other, the lease guard, the manager, the lock, the gun flag and timers. */
    uint32_t rxb=c.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48?KUI_VMU_NATIVE_RX_SLOTS*KUI_VMU_NATIVE_RX_SLOT_BYTES:4u;
    uint32_t guard=lease_p1-32u,guard_bytes=KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES+32u;
    bool conflict=ov(tx,2u*bank_bytes,rx,rxb) || ov(tx,2u*bank_bytes,guard,guard_bytes) || ov(rx,rxb,guard,guard_bytes) ||
        ov(tx,2u*bank_bytes,manager,0x1100u) || ov(rx,rxb,manager,0x1100u) || ov(tx,2u*bank_bytes,d->lock_cell,5u) ||
        ov(rx,rxb,d->lock_cell,5u) || ov(tx,2u*bank_bytes,c.gun_flag,4u) || ov(tx,2u*bank_bytes,c.timer1_callback,4u) ||
        ov(tx,2u*bank_bytes,c.timer2_callback,4u) || ov(rx,rxb,c.gun_flag,4u) || ov(rx,rxb,c.timer1_callback,4u) ||
        ov(rx,rxb,c.timer2_callback,4u);
    term("TX/RX overlaps (none)",0u,0u,conflict?1u:0u,!conflict,"init");
    /* POINTER: the source is bank 0 or 1 (the source the submission names). */
    unsigned bank=ph(source)==ph(tx)?0u:ph(source)==ph(tx)+bank_bytes?1u:2u;
    term("source is TX bank 0 or 1",0u,0u,bank,bank<2u,"submission");
    if(bank>1u) bank=0u;
    term("manager+0x10a8 = TX bank 0",manager+0x10a8u,tx,rd(manager+0x10a8u,4u),rd(manager+0x10a8u,4u)==tx,"init");
    term("manager+0x10ac = TX bank 1",manager+0x10acu,tx+bank_bytes,rd(manager+0x10acu,4u),rd(manager+0x10acu,4u)==tx+bank_bytes,"init");
    term("manager+0x10b0 = source (P2)",manager+0x10b0u,ph(source)|UINT32_C(0xa0000000),rd(manager+0x10b0u,4u),
        rd(manager+0x10b0u,4u)==(ph(source)|UINT32_C(0xa0000000)),"submission");
    term("manager+0x10b4 = bank^phase",manager+0x10b4u,bank^phase,rd(manager+0x10b4u,4u),rd(manager+0x10b4u,4u)==(bank^phase),"submission");
    term("manager+0x10b8 = bank^phase",manager+0x10b8u,bank^phase,rd(manager+0x10b8u,4u),rd(manager+0x10b8u,4u)==(bank^phase),"submission");
    term("manager+0x10c4 = 0",manager+0x10c4u,0u,rd(manager+0x10c4u,4u),rd(manager+0x10c4u,4u)==0u,"init");
    term("manager+0xfc0 = phase?0:1",manager+0xfc0u,phase?0u:1u,rd(manager+0xfc0u,4u),rd(manager+0xfc0u,4u)==(phase?0u:1u),"submission");
    term("manager+0x10f4 = a05f6c00",manager+0x10f4u,UINT32_C(0xa05f6c00),rd(manager+0x10f4u,4u),rd(manager+0x10f4u,4u)==UINT32_C(0xa05f6c00),"init");
    term("lock byte = 0x80 (held by the server)",lock,0x80u,rd(lock,1u),rd(lock,1u)==0x80u,"submission");
    if(kui_vmu_native_has_gun(d->family))
        term("gun flag = 0",c.gun_flag,0u,rd(c.gun_flag,4u),rd(c.gun_flag,4u)==0u,"init");
    term("timer1 callback owned",c.timer1_callback,0u,rd(c.timer1_callback,4u),kui_vmu_native_timer_callback_owned(d,rd(c.timer1_callback,4u)),"init");
    term("timer2 callback owned",c.timer2_callback,0u,rd(c.timer2_callback,4u),kui_vmu_native_timer_callback_owned(d,rd(c.timer2_callback,4u)),"init");
    unsigned nonzero=0u,slots_held=0u;uint32_t first_bad=0u,first_bad_value=0u,first_bad_expected=0u;
    for(unsigned i=0;i<KUI_VMU_NATIVE_RX_SLOTS;i++) {
        uint32_t expected=c.rx_layout==KUI_VMU_NATIVE_RX_UNIFORM48?rx+i*KUI_VMU_NATIVE_RX_SLOT_BYTES:c.rx_slots[i];
        uint32_t v=rd(manager+0xfe8u+i*4u,4u);
        bool ok=v==expected && (!expected || (p2(expected) && ramspan(expected,KUI_VMU_NATIVE_RX_SLOT_BYTES,32u) &&
            !ov(expected,KUI_VMU_NATIVE_RX_SLOT_BYTES,guard,guard_bytes) && !ov(expected,KUI_VMU_NATIVE_RX_SLOT_BYTES,tx,2u*bank_bytes) &&
            !ov(expected,KUI_VMU_NATIVE_RX_SLOT_BYTES,manager,0x1100u) && !ov(expected,KUI_VMU_NATIVE_RX_SLOT_BYTES,d->lock_cell,5u)));
        if(ok) ++slots_held; else if(!first_bad) {first_bad=manager+0xfe8u+i*4u;first_bad_value=v;first_bad_expected=expected;}
        if(expected) ++nonzero;
    }
    term("RX slots manager+0xfe8.. (48, P2, no overlap)",first_bad?first_bad:manager+0xfe8u,first_bad?first_bad_expected:48u,
        first_bad?first_bad_value:slots_held,slots_held==KUI_VMU_NATIVE_RX_SLOTS,"init");
    term("RX slots nonzero",0u,1u,nonzero,nonzero>0u,"init");
    term("tx = layout tx_base (live_prepare)",0u,l->tx_base,tx,tx==l->tx_base,"init");
    term("rx = layout rx_base (live_prepare)",0u,l->rx_base,rx,rx==l->rx_base,"init");
    printf("{\"terms_held\":%u,\"terms_refused\":%u,\"refused_not_set_by_submission\":%u}\n",held,failed,failed_model);
    return 0;
}
