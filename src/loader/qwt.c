/* SPDX-License-Identifier: GPL-3.0-only */
/* QWT2, isolated D9 watchdog helper for the US Sno-Cross movie.
 * Run only on our own IRQ stack. No guest writes or indirect virtual reads.
 * Never follow a thread out of P1, the supported process or a bounded list. */
#include <stdint.h>
typedef uint32_t U;
#ifndef QWT_READ
#define QWT_READ(p) (*(volatile const U *)(uintptr_t)(p))
#endif
#define RD(p,n) QWT_READ((p)+(n))
#define GAME 0x8c15e9ecu
#define DEVICE 0x8c15e8b4u
#define KD 0x8c155800u
#define BASE 0x8cf90000u

struct snap {
    U sample,kind,run,current,tid,idle,process,main;
    U previous[4],thread[20];
};
struct key {
    U address,id,owner,stack,top,first,sp,pc;
};
struct logbook {
    U magic,count,used,change,post,groups,capped,incomplete;
    U previous[4],hint[20],taken,ticks,worst,reserved[13];
    struct snap pre;
};
_Static_assert(sizeof(struct logbook)==320 && sizeof(struct snap)==128 && sizeof(struct key)==32,"QWT2 offsets");
static int high(U p,U n) {
    return !(p&3u) && p-0x8c300000u<=BASE-0x8c300000u-n;
}
static U identity(struct logbook *h,struct key *keys,U pos,U p,U owner,U sample) {
    U k=h->hint[pos],id=RD(p,60);
    if(!id || h->used>31u)return 0;
    if(k && k<=h->used && keys[k].address==p && keys[k].id==id && keys[k].owner==owner)return k;
    for(k=1;k<=h->used;k++) {
        if(keys[k].address==p && keys[k].id==id && keys[k].owner==owner)break;
    }
    if(k>31u)return 0;
    if(k>h->used) {
        struct key *q=keys+k;
        q->address=p;q->id=id;q->owner=owner;
        q->stack=RD(p,28);q->top=RD(p,36);q->first=sample;
        q->sp=0;q->pc=0;
        h->used=k;
    }
    h->hint[pos]=k;
    return k;
}
/* Low byte is the kernel accounting tick accumulator modulo 256.
 * Bits 8..11 preserve wInfo state and sleep bit. 12..14 identify the
 * blocked continuation. Budget codes 1022/1023 mean clipped/infinite.
 * Bits 25..26 identify the current process context, 27..31 the dictionary. */
static U state(U p,U k) {
    U info=RD(p,0)&0xf00u,ctx=RD(p,12),mode=0,budget=0;
    if((info&0x700u)==0x200u) {
        U pc=RD(p,176);
        mode=5;
        if(pc==0x8c01a9aau) {
            U count=RD(p,164),top=RD(p,24);
            U ret=high(top,8)?RD(top,4):0;
            mode=count==1 && ret==0x01e3879eu?1:count==4 && ret==0x01e3875au?2:4;
        } else if(pc==0x8c01ade2u)mode=3;
        if(mode<5) {
            U b=RD(p,152);
            budget=b==0xffffffffu?1023u:b>=1022u?1022u:b;
        }
    }
    U context=ctx==GAME?1:ctx==DEVICE?2:3;
    return (RD(p,320)&255u)|info|(mode<<12)|(budget<<15)|(context<<25)|(k<<27);
}
/* SleepList uses relative delays. Require an intact, armed prefix
 * through this exact game wait. Never follow more than eight links.
 * One plus the queued sum, zero if unavailable. The timer interrupt
 * may not have charged the current tick yet. This is not elapsed time. */
static U queued(U target) {
    U p=RD(KD,0x7dcc),prev=0,total=0;
    for(U i=0;i<8 && high(p,324);i++) {
        if(RD(p,48)!=prev || (RD(p,0)&0xf00u)!=0xa00u)break;
        U part=RD(p,40);
        if(part>65534u-total)break;
        total+=part;
        if(p==target)return total+1;
        prev=p;p=RD(p,44);
    }
    return 0;
}
#ifndef QWT_TIMER
#define QWT_TIMER() (*(volatile const U *)(uintptr_t)0xffd80024u)
#endif
static void __attribute__((noinline)) snapshot(U *d,struct snap *out,U sample,U kind) {
    struct logbook *h=(void *)(d+704/4);
    struct key *keys=(void *)(d+0x34c00/4);
    U start=QWT_TIMER();
    out->sample=sample;out->kind=kind;
    out->run=RD(KD,0x7d64);out->current=RD(KD,0x94);out->tid=RD(KD,8);
    out->idle=RD(KD,0x7d20);out->process=RD(KD,0x90);out->main=RD(GAME,52);
    for(U i=0;i<4;i++)out->previous[i]=h->previous[(sample+i)&3];
    for(U i=0;i<20;i++)out->thread[i]=0;
    for(U first=0;first<20;first+=12) {
        U owner=first?DEVICE:GAME,limit=first?20:12;
        if(RD(owner,12)!=(first?0x08000000u:0x0c000000u)) {++h->incomplete;continue;}
        U p=RD(owner,16),seen=0;
        for(U j=first;p && j<limit;j++) {
            if(!high(p,324) || RD(p,16)!=owner)break;
            U k=identity(h,keys,j,p,owner,sample);
            if(!k || (seen&(1u<<k)))break;
            seen|=1u<<k;
            out->thread[j]=state(p,k);
            U mode=(out->thread[j]>>12)&7u;
            /* First validated wait stack. A position alone is not identity. */
            if((mode==1 || mode==2) && !keys[k].pc) {
                keys[k].sp=RD(p,172);keys[k].pc=RD(p,176);
            }
            if(!first && mode==2 && out->kind==kind)
                out->kind|=(k<<8)|(queued(p)<<16);
            p=RD(p,8);
        }
        if(p || !seen)++h->incomplete;
    }
    U elapsed=start-QWT_TIMER();
    h->ticks+=elapsed;
    if(elapsed>h->worst)h->worst=elapsed;
    ++h->taken;
}
static struct snap *next(U *d,struct logbook *h) {
    U n=h->count++;
    /* Preserve early stalls even when a long session wraps. */
    return (struct snap *)(void *)(d+0x35000/4)+(n<32?n:32+((n-32)&127u));
}
__attribute__((section(".entry"))) void qwt_entry(U *d,U sample,U changed) {
    struct logbook *h=(void *)(d+704/4);
    U i=d[60/4];
    if(i>=768 || !d[56/4] || d[0x3a000/4+i*8+2]-521020u>=8836u) {
        h->change=0;h->post=0;return;
    }
    U age=sample-h->change;
    if(h->post==sample) {
        snapshot(d,next(d,h),sample,4);
        h->post=0;
    }
    if(changed) {
        if(h->change && age>22) {
            snapshot(d,next(d,h),sample,3);
            h->post=sample+2;
        }
        h->change=sample;
    } else if(h->change) {
        if(age==12)snapshot(d,&h->pre,sample,1);
        if(age==22) {
            U *dst=(void *)next(d,h),*src=(void *)&h->pre;
            for(U j=0;j<32;j++)dst[j]=src[j];
            ++h->groups;
        }
        if(age>=22 && age<=212 && (age-22)%5==0)snapshot(d,next(d,h),sample,2);
        if(age==213)++h->capped;
    }
    h->previous[sample&3]=RD(KD,8);
}
