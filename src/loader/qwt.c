/* SPDX-License-Identifier: GPL-3.0-only */
/* QWT3. Read-only CE3 observer for the exact Sno-Cross build admitted by QSK1.
 * The entire log is private to D9. Never use an SH virtual load on a CE stack.
 * A missed/stale physical alias yields unknown evidence. No timer changes. */
#include <stdint.h>
typedef uint32_t U;
#ifndef QWT_READ
#define QWT_READ(a) (*(volatile const U *)(uintptr_t)(a))
#endif
#define RD(p,n) QWT_READ((p)+(n))
#define BASE 0x8cf90000u
#define KD 0x8c155800u
#define GAME 0x8c15e9ecu
#define DEVICE 0x8c15e8b4u
#define NOW() RD(0xffd80024u,0)
struct key { U p,id,stack,top,first; };
struct info { U bits,generation,caller,object; };
struct row {
    U sample,lba,run,current,tid,idle,main,queue;
    struct info game[12];
    U dev[8];
};
struct site { U caller,handle,request,object,outer,sample; };
struct book {
    U magic,count,last,last_lba,partial,capped,ticks,worst;
    struct key keys[20];
    struct site sites[12][5];
    uint8_t work[112];
};
_Static_assert(sizeof(struct row)==256 && sizeof(struct book)==1984,"QWT3 packing");
_Static_assert(0x33000u + 109u*sizeof(struct row) == 0x39d00u,"QVA1 rollback boundary");
static int valid(U p,U n) {
    return !(p&3u) && p-0x8c010000u<=BASE-0x8c010000u-n;
}
static int high(U p) {return p>=0x8c300000u && valid(p,324);}
/* Map an aligned extent in one process-owned stack page. Cross-page
 * frames are left unattributed. SH P2 avoids caching a second P1 alias. */
static U page(U a,U n) {
    if(a-0x0c000000u>=0x02000000u || (a&3u) || (a&4095u)>4096u-n)return 0;
    U slot=RD(KD,0xb8);
    if(!valid(slot,2048))return 0;
    U b=RD(slot,4*((a>>16)&511));
    if(!valid(b,76) || !(RD(b,0)&32u))return 0;
    U pg=RD(b,12+4*((a>>12)&15)),p=0x80000000u|(pg&0x1ffff000u);
    if(!valid(p,4096) || !(pg&1u))return 0;
    return p|0x20000000u|(a&4095u);
}
/* SleepList contains relative tick budgets. 0 means unverified. */
static U queue(U target) {
    U p=RD(KD,0x7dcc),prev=0,total=0;
    for(U i=0;i<8 && high(p);i++) {
        if(RD(p,48)!=prev || (RD(p,0)&0xf00u)!=0xa00u)break;
        U n=RD(p,40);
        if(n>65534u-total)break;
        total+=n;
        if(p==target)return total+1;
        prev=p;p=RD(p,44);
    }
    return 0;
}
/* A fresh list may prepend a thread during setup. Keep identity by
 * thread pointer, ID and stack, never by a fixed offset in that list. */
static U key(struct book *h,U i,U end,U p,U sample) {
    U id=RD(p,60);
    if(!id)return 20;
    for(;i<end;i++) {
        struct key *k=h->keys+i;
        if(!k->p) {
            k->p=p;k->id=id;k->stack=RD(p,28);k->top=RD(p,36);k->first=sample;
            return i;
        }
        if(k->p==p && k->id==id && k->stack==RD(p,28))return i;
    }
    return 20;
}
static void __attribute__((noinline)) game(struct row *r,U i,U p,struct book *h) {
    struct info *a=r->game+i;
    U gen=RD(p,76),bits=(RD(p,320)&255u)|(RD(p,0)&0xf00u);
    a->generation=gen;
    a->bits=0x8000u|bits;
    if((bits&0x700u)!=0x200u)return;
    U pc=RD(p,176),timeout=RD(p,152),mode=5;
    if(pc==0x8c01a9aau) {
        U n=RD(p,164),top=RD(p,24),ret=valid(top,8)?RD(top,4):0;
        mode=n==1 && ret==0x1e3879eu?1:n==4 && ret==0x1e3875au?2:4;
    } else if(pc==0x8c01ade2u)mode=3;
    if(mode==5)timeout=0;
    if(timeout>=65534u && timeout!=0xffffffffu)timeout=65534u;
    a->bits=0x8000u|bits|(mode<<12)|(timeout<<16);
    if(mode!=1 && mode!=2)return;
    if(mode==2)r->queue=((i+1)<<16)|queue(p);
    U sp=RD(p,172),base=RD(p,28);
    if((base&65535u) || RD(p,36)!=base+0xff00u || sp-base>0xfe7cu)return;
    U s=page(sp,132);
    if(!s)return;
    if(mode==2) {
        if(RD(s,84)==4 && !RD(s,92))a->caller=RD(s,100);
    } else {
        if(RD(s,88)!=sp+112)return;
        a->caller=RD(s,104);
    }
    U proxy=RD(p,52);
    if(mode==1 && proxy!=RD(p,148))return;
    U q=valid(proxy,32)?proxy:page(proxy,32);
    if(q && RD(q,24)==p && RD(q,28)==gen)a->object=RD(q,16);
    /* First occurrence of up to five single-wait signatures per thread.
     * The snapshot keeps the current kernel budget independently. */
    if(mode==1 && a->caller) {
        U handle=RD(s,112),request=RD(s,116);
        U outer=a->caller==0x01c07378u?RD(s,128):0;
        /* DDHAL's lock callback is waiting for outstanding render/flip
         * operations to drain. Match its own event in the same process.
         * Record one predicate per row. Bit 7 means a verified reading,
         * 127 clips large values or an incoherent counter difference. */
        if(a->caller==0x01d5132eu && request==1000u && handle && a->object) {
            U g=page(0x0dd69500u,68);
            if(g && handle==RD(g,64)) {
                U n=RD(g,0)-RD(g,4)+RD(g,8)-RD(g,12)+RD(g,16)-RD(g,20);
                h->work[h->count]=(uint8_t)(128u|(n<127u?n:127u));
            }
        }
        for(U j=0;j<5;j++) {
            struct site *z=&h->sites[i][j];
            if(!z->caller) {
                z->caller=a->caller;z->handle=handle;z->request=request;
                z->object=a->object;z->outer=outer;z->sample=r->sample;
                break;
            }
            if(z->caller==a->caller && z->handle==handle && z->outer==outer && z->request==request)break;
        }
    }
}
__attribute__((section(".entry"))) void qwt_entry(U *d,U sample) {
    U i=d[60/4];
    if(i>=768 || !d[56/4])return;
    U lba=d[0x3a000/4+i*8+2];
    if(lba!=521212u && lba!=521244u && lba!=521276u)return;
    struct book *h=(void *)(d+0x32800/4);
    if(h->magic!=0x33545751u || (h->last_lba==lba && sample-h->last<3))return;
    if(h->count>=109) {h->capped=1;return;}
    U start=NOW();
    struct row *r=(struct row *)(void *)(d+0x33000/4)+h->count;
    h->last=sample;h->last_lba=lba;
    r->sample=sample;r->lba=lba;r->run=RD(KD,0x7d64);r->current=RD(KD,0x94);
    r->tid=RD(KD,8);r->idle=RD(KD,0x7d20);r->main=RD(GAME,52);
    for(U first=0;first<20;first+=12) {
        U proc=first?DEVICE:GAME,end=first?20:12;
        if(RD(proc,12)!=(first?0x08000000u:0x0c000000u)) {++h->partial;continue;}
        U p=RD(proc,16),seen=0;
        for(U j=first;p && j<end;j++) {
            if(!high(p) || RD(p,16)!=proc)break;
            U k=key(h,first,end,p,sample);
            if(k>=end || (seen&(1u<<k)))break;
            seen|=1u<<k;
            if(first)r->dev[k-12]=(RD(p,0)&0xf00u)|(RD(p,320)&255u)|(RD(p,76)<<16)|0x8000u;
            else game(r,k,p,h);
            p=RD(p,8);
        }
        if(p || !seen)++h->partial;
    }
    U cost=start-NOW();
    h->ticks+=cost;
    if(cost>h->worst)h->worst=cost;
    ++h->count;
}
