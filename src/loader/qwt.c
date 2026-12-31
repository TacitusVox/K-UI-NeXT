/* SPDX-License-Identifier: GPL-3.0-only */
/* QVA7. Read-only CE3 observer for the exact Sno-Cross build admitted by QSK1.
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
struct info { U bits,generation,caller; };
struct row {
    U sample,lba,audio[5],queue;
    struct info game[12];
    U clock[20];
};
struct site { U caller,handle,request,object,outer,sample; };
struct book {
    U magic,count,last,last_lba,partial,capped,ticks,worst;
    struct key keys[20];
    struct site sites[12][5];
    uint8_t work[112];
    U address,eligible,adjusted,seen,count7;
};
_Static_assert(sizeof(struct row)==256 && sizeof(struct book)==2004,"QWT3 packing");
_Static_assert(0x33000u + 64u*sizeof(struct row) == 0x37000u,"QVA7 wake log boundary");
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
    if((base&65535u) || RD(p,36)!=base+0xff00u || sp-base>(mode==2?0xfe1cu:0xfe7cu))return;
    U s=page(sp,mode==2?228:132);
    if(!s)return;
    if(mode==2) {
        if(RD(s,84)==4 && !RD(s,92))a->caller=RD(s,100);
    } else {
        if(RD(s,88)!=sp+112)return;
        a->caller=RD(s,104);
    }
    if(mode==2 && a->caller==0x01c5e2c4u && RD(s,88)==sp+212u &&
       RD(s,140)==0x37564151u)h->address=sp+140u;
    if(mode==2 && a->caller==0x01c5e2c4u && RD(s,88)==sp+212u &&
       !RD(s,184) && (!RD(s,192) ||
        (RD(s,192)==0x7fffffffu && RD(s,188)==0xffffffffu))) {
        r->clock[10]=RD(s,180);
        r->clock[11]=RD(s,188);
        r->clock[12]=RD(s,116);
        r->clock[13]=RD(s,224);
        U req=RD(s,96);
        r->clock[0]|=1u|((req<65535u?req:65535u)<<16);
    }
    U object=0;
    U proxy=RD(p,52);
    if(mode==1 && proxy!=RD(p,148))return;
    U q=valid(proxy,32)?proxy:page(proxy,32);
    if(q && RD(q,24)==p && RD(q,28)==gen)object=RD(q,16);
    /* First occurrence of up to five single-wait signatures per thread.
     * The snapshot keeps the current kernel budget independently. */
    if(mode==1 && a->caller) {
        U handle=RD(s,112),request=RD(s,116);
        if(a->caller==0x01cba392u && request==0xffffffffu && handle && object) {
            r->clock[16]=handle;
            r->clock[17]=object;
            r->clock[0]|=2u;
        }
        U outer=a->caller==0x01c07378u?RD(s,128):0;
        /* DDHAL's lock callback is waiting for outstanding render/flip
         * operations to drain. Match its own event in the same process.
         * Record one predicate per row. Bit 7 means a verified reading,
         * 127 clips large values or an incoherent counter difference. */
        if(a->caller==0x01d5132eu && request==1000u && handle && object) {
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
                z->object=object;z->outer=outer;z->sample=r->sample;
                break;
            }
            if(z->caller==a->caller && z->handle==handle && z->outer==outer && z->request==request)break;
        }
    }
}
/* Low CE pointers are data, never dereferenced directly. Check the
 * extent in the game process then sample only the uncached physical page.
 * Some fields can be stale or unavailable. Never write any CE object. */
static U __attribute__((noinline)) low(U va,U n) {
    if(va-0x10000u>=0x1ff0000u)return 0;
    return page(0x0c000000u+va,n);
}
static void __attribute__((noinline)) timing(struct row *r) {
    U *t=r->clock;
    U tick=RD(KD,0x88);
    t[1]=tick;
    U down=RD(0xffd8000cu,0);
    if(down<312500u && RD(0x8c15fba0u,0)==312500u && RD(0x8c15fba0u,4)==5u && tick==RD(KD,0x88)) {
        t[1]+=((312500u-down)*5u)>>16;
        t[0]|=4u;
    }
    U root=low(0x01c70bc0u,4);
    if(!root)return;
    U va=RD(root,0),o=low(va,0x25c);
    if(!o || RD(o,0)!=0x01bf5d68u || RD(o,4)!=va ||
       RD(o,28) || RD(o,0x258)!=333333u)return;
    /* Audio can start before the first picture. The one known preroll
     * sentinel has no usable PTS. Keep the clock and backend observations. */
    U hi=RD(o,0x9c),lo=RD(o,0x98);
    if(hi) {
        if(hi!=0xff800000u || lo!=1u)return;
        t[0]|=0x8000u;
    }
    t[3]=lo;
    t[4]=RD(o,24);
    U slot=RD(o,0x1bc);
    t[0]|=8u;
    U surf=low(0x01c9b348u,0x84);
    if(surf && slot<=2u && slot==RD(surf,0) && RD(o,0x1c0) &&
       RD(o,0x1c0)==RD(surf,0x78))t[0]|=16u|(slot<<12);
    U iface=RD(o,20),c=low(iface-12,148);
    if(!c || RD(c,0)!=0x01bf3c5cu || RD(c,12)!=0x01bf3c70u || RD(c,44))return;
    t[6]=RD(c,40);
    t[7]=RD(c,48);
    t[8]=RD(c,56);
    if(!RD(c,60))t[0]|=2048u;
    /* Never call DirectSound from a watchdog interrupt. Sample the cached
     * play cursor retained by the verified WaveOut backend, with wraps.
     * P2 can lag a dirty user mapping. Preserve the last sync position too. */
    if(RD(c,96)==t[4] && !RD(c,100) && RD(c,144) && !RD(c,140)){
        t[0]|=16384u;
        t[2]=RD(c,136);
    }
    U av=RD(c,88),a=low(av,112);
    if(a && RD(a,0)==0x01bf3af0u && RD(a,4)==av && RD(a,108)==iface-12){
        U bv=RD(a,88),out=low(bv,172);
        if(out && RD(out,0)==0x01bf3998u && RD(out,8)==av &&
           RD(out,116)==176448u && RD(out,168)==176448u && RD(out,164)<176448u) {
            /* The writer pair can land in a different CE page from the
             * play cursor. Verify both mappings before marking the row. */
            U writer=low(bv+196u,8);
            if(writer) {
                r->audio[0]=RD(out,128);
                r->audio[1]=RD(out,132);
                r->audio[2]=RD(writer,0);
                r->audio[3]=RD(writer,4);
                r->audio[4]=RD(out,56);
                t[5]=RD(out,160)*176448u+RD(out,164);
                t[9]=RD(out,124);
                t[0]|=1024u;
            }
        }
    }
    t[0]|=32u;
    U qva=RD(c,84),q=low(qva,104);
    if(!q || RD(q,0)!=0x01bf1a40u)return;
    t[14]=RD(q,76);
    t[15]=RD(q,100);
    t[0]|=64u;
    if((t[0]&1u) && t[13]==t[15]){
        U g=low(t[12],68);
        if(g && RD(g,20)==iface && RD(g,48)==iface-12 && RD(g,52)==qva) {
            t[12]=RD(g,36);
            t[13]=RD(g,40);
            t[0]|=128u;
        }
    }
    if(!t[14]){
        if(RD(q,8)==qva+40 && RD(q,48)==0xffffffffu && RD(q,52)==0x7fffffffu)t[0]|=512u;
        return;
    }
    U head=low(RD(q,8),32);
    if(!head || RD(head,12) || RD(head,28))return;
    t[18]=RD(head,8);
    t[19]=RD(head,24);
    t[0]|=256u;
}
/* QVA7. Observe an independently identified worker stack at watchdog time.
 * Stack pages are never modified by the observer. P2 reads can be stale.
 * Six words per completed observation, retaining the most recent 256. */
struct trace7 { U sample,number,due,start,stop,observed; };
_Static_assert(0x37000+256*sizeof(struct trace7)==0x38800,"wake log end");
static void __attribute__((noinline)) wake(struct book *h,U sample) {
    U p=page(h->address,32);
    if(!p || RD(p,0)!=0x37564151u)return;
    U seq=RD(p,8),eligible=RD(p,4);
    if(seq>eligible || eligible>65535u)return;
    if(eligible>h->eligible)h->eligible=eligible;
    if(seq>h->adjusted)h->adjusted=seq;
    if(seq<=h->seen)return;
    U req=RD(p,16),result=RD(p,28);
    if(req-26u>39u || result>0x102u)return;
    struct trace7 *r=(struct trace7 *)(BASE+0x37000u)+(h->count7&255u);
    r->sample=sample;r->number=seq|(req<<16)|(result<<23);
    r->due=RD(p,12);r->start=RD(p,20);r->stop=RD(p,24);
    r->observed=RD(KD,0x88);
    h->seen=seq;++h->count7;
}

__attribute__((section(".entry"))) void qwt_entry(U *d,U sample) {
    U i=d[60/4];
    if(i>=768 || !d[56/4])return;
    U lba=d[0x3a000/4+i*8+2];
    struct book *h=(void *)(d+0x32800/4);
    if(h->magic!=0x33545751u)return;
    if(h->address && lba-521020u<8836u)wake(h,sample);
    if(lba-521052u>224u || ((lba-521052u)&31u))return;
    
    if((h->last_lba==lba && sample-h->last<(lba<521212u?3u:6u)))return;
    if(h->count>=64) {h->capped=1;return;}
    U start=NOW();
    struct row *r=(struct row *)(void *)(d+0x33000/4)+h->count;
    h->last=sample;h->last_lba=lba;
    r->sample=sample;r->lba=lba;
    if(RD(GAME,12)!=0x0c000000u)++h->partial;
    else {
        U p=RD(GAME,16),seen=0;
        for(U j=0;p && j<12;j++) {
            if(!high(p) || RD(p,16)!=GAME)break;
            U k=key(h,0,12,p,sample);
            if(k>=12 || (seen&(1u<<k)))break;
            seen|=1u<<k;
            game(r,k,p,h);
            p=RD(p,8);
        }
        if(p || !seen)++h->partial;
        else timing(r);
    }
    U cost=start-NOW();
    h->ticks+=cost;
    if(cost>h->worst)h->worst=cost;
    ++h->count;
}
