/* SPDX-License-Identifier: GPL-3.0-only */
/* The watch itself: which register was touched, which moment it is, and the
 * game's request list. Runs with exceptions blocked, so every address is
 * checked to be main memory first; all memory goes through the uncached
 * view, which is what the chip sees. */
#include "watch.h"
#define R32(a) (*(volatile uint32_t *)UINT32_C(a))
#define R16(a) (*(volatile uint16_t *)UINT32_C(a))
#define R8(a) (*(volatile uint8_t *)UINT32_C(a))
#define RAM(p) (*(volatile uint32_t *)((p)|UINT32_C(0xa0000000)))
#define DROP_LINE(p) __asm__ volatile("ocbi @%0"::"r"((p)|UINT32_C(0x80000000)):"memory")
#define MDSTAR (R32(0xa05f6c04)&UINT32_C(0x1fffffff))
#define MDST R32(0xa05f6c18)
#define BARA R32(0xff200000)
#define BAMRA R8(0xff200004)
#define BBRA R16(0xff200008)
#define BARB R32(0xff20000c)
#define BAMRB R8(0xff200010)
#define BBRB R16(0xff200014)
#define BRCR R16(0xff200020)
#define STBCR2 R8(0xffc00010)
#define MATCH_A 0x8000u
#define MATCH_B 0x4000u
#define DATA_ACCESS 0x002cu
#define FETCH 0x0014u

#define LAST UINT32_C(0x80000000)
#define NO_ANSWER UINT32_MAX
#define CONTROLLER 0x20u
#define SLOT 0x01u              /* the card slot every game looks at */
#define DECOY 0x10u             /* a slot no device has */
#define MAX_BYTES 0x3000u
#define STOPS_PER_FRAME 3000u
/* In hand-overs. */
#define TIME_AT 600u
#define ANNOUNCE_AT 1800u
#define DECOY_AT 3600u
#define ANNOUNCE_FOR 120u

struct watch_launch watch_launch;
struct watch_counts watch;
uint32_t watch_since;
static struct {uint32_t start,sum;uint8_t known,asked,decoy,checked;} list;
static enum {IDLE,READY,RUNNING} state;
static uint32_t frame_stops,last_line;
static uint8_t armed;

static bool ram(uint32_t p,uint32_t bytes) {
    return !(p&3u) && p>=UINT32_C(0x0c000000) && p<=UINT32_C(0x0d000000)-bytes;
}
/* One request at a time: its control word, reply address and header. */
struct request {uint32_t at,port,to,rx,header_at,header;};
/* 1: a request. 0: the end. -1: not understood. */
static int next(uint32_t start,uint32_t *at,struct request *q) {
    for(;;) {
        uint32_t p=*at;
        if(p&1u) return 0;
        if(p-start>=MAX_BYTES || !ram(p,12u)) return -1;
        uint32_t control=RAM(p),words=control&255u;
        if((control&0x700u)==0x700u) {          /* NOP: one word */
            *at=control&LAST?1u:p+4u;
            continue;
        }
        q->at=p;q->port=(control>>16)&3u;q->rx=RAM(p+4u)&UINT32_C(0x1fffffff);q->header_at=p+8u;
        if((control&0x700u) || (q->rx&31u) || !ram(q->rx,1024u) || !ram(p+8u,4u+words*4u)) return -1;
        q->header=RAM(p+8u);q->to=(q->header>>8)&255u;
        if(q->header>>24!=words) return -1;
        *at=control&LAST?1u:p+12u+words*4u;
        return 1;
    }
}
/* The whole list is read before anything is changed. */
static bool survey(uint32_t start) {
    struct request q;uint32_t at=start,sum=0u;int got;
    list.asked=0u;
    while((got=next(start,&at,&q))>0) {
        sum=(sum<<5|sum>>27)^q.header^q.rx;
        if(q.port) continue;
        if(q.to==SLOT) {
            list.asked++;
            if((q.header&255u)==0x0cu) watch.writes++;
        } else if(q.to==DECOY) return false;
    }
    list.sum=sum;
    return got==0;
}
static uint32_t sum_now(uint32_t start) {
    struct request q;uint32_t at=start,sum=0u;int got;
    while((got=next(start,&at,&q))>0) {
        uint32_t header=q.header;
        if(!q.port && q.to==DECOY) header^=(SLOT^DECOY)<<8;
        sum=(sum<<5|sum>>27)^header^q.rx;
        /* Our number must still be there: the chip has read this memory. */
        if(list.decoy && !q.port && q.to==SLOT) return ~list.sum;
    }
    return got?~list.sum:sum;
}
static void put_back(void) {
    struct request q;uint32_t at=list.start;
    if(!list.decoy) return;
    list.decoy=0u;
    while(next(list.start,&at,&q)>0)
        if(!q.port && q.to==DECOY) {
            RAM(q.header_at)=q.header^((SLOT^DECOY)<<8);
            watch.back++;
        }
}
/* The list's address was just written and the chip is not running yet. */
static void before(void) {
    watch.starts++;
    list.start=MDSTAR;list.decoy=0u;list.checked=0u;
    list.known=survey(list.start);
    if(!list.known) {watch.odd++;return;}
    watch.asked+=list.asked;
    if(list.asked && watch.handed>=DECOY_AT && !watch.real) {
        struct request q;uint32_t at=list.start;
        list.decoy=1u;
        while(next(list.start,&at,&q)>0)
            if(!q.port && q.to==SLOT) {
                RAM(q.header_at)=q.header^((SLOT^DECOY)<<8);
                watch.readdressed++;
            }
    }
}
static uint32_t line(void) {return R32(0xa05f810c)&0x3ffu;}
/* Two samples each: no card asked, the announced slot, the changed slot. */
static void sample(void) {
    uint16_t *slot;
    if(list.decoy) slot=watch.time[2];
    else if(list.asked) slot=watch.time[1];
    else if(watch.handed>=TIME_AT) slot=watch.time[0];
    else return;
    if(slot[0]) {if(slot[1]) return;slot++;}
    uint32_t lines=0u,from=line(),budget=20000u;
    while((MDST&1u) && --budget) {
        uint32_t now=line();
        if(now!=from) {lines++;from=now;}
    }
    *slot=budget?(uint16_t)(lines+1u):0xffffu;
}
static void running(void) {
    if(state==IDLE) {
        watch.no_address++;
        list.start=MDSTAR;list.decoy=0u;list.known=0u;
    }
    state=RUNNING;
    if(!list.known) return;
    if(!list.checked) {
        list.checked=1u;
        if(sum_now(list.start)!=list.sum) watch.changed++;
    }
    if(MDST&1u) sample();
}
static void word_seen(uint32_t *row,uint32_t reply) {
    if(!*row || *row==NO_ANSWER) *row=reply;
}
/* The chip has finished: the answers are in memory. */
static void after(void) {
    struct request q;uint32_t at=list.start;
    watch.handed++;
    if(MDSTAR!=list.start) watch.moved++;
    bool announce=!watch.real && !watch.writes &&
        ((watch.handed>=ANNOUNCE_AT && watch.handed<ANNOUNCE_AT+ANNOUNCE_FOR) ||
         (watch.handed>=DECOY_AT && watch.handed<DECOY_AT+ANNOUNCE_FOR));
    while(next(list.start,&at,&q)>0) {
        uint32_t reply=RAM(q.rx);
        if(q.port) {
            if((q.to&0x3fu)==CONTROLLER) word_seen(&watch.empty,reply);
        } else if(q.to==SLOT) word_seen(&watch.announced,reply);
        else if(q.to==DECOY) word_seen(&watch.nobody,reply);
        else if(q.to==CONTROLLER && reply!=NO_ANSWER && (reply&255u)-5u<4u) {
            uint32_t units=(reply>>16)&0x1fu;
            if(units) watch.real|=units;
            else if(announce && !watch.real) {
                RAM(q.rx)=reply|SLOT<<16;DROP_LINE(q.rx);
            }
        }
    }
    put_back();
}

enum {UNSURE,READ,WRITE};
/* Which register the instruction before the stop touched. A store leaves its
 * address registers as they were (or already counted down), so its address
 * can be worked out again. */
static unsigned touched(const struct watch_frame *f,uint32_t *offset,uint32_t *value) {
    const uint32_t *low=f->ssr&UINT32_C(0x20000000)?f->r:f->bank;
    uint32_t pc=(f->spc-2u)&UINT32_C(0x1fffffff);
#define REG(n) ((n)<8u?low[n]:f->r[n])
    if(pc<UINT32_C(0x0c000000) || pc>=UINT32_C(0x0d000000)) return UNSURE;
    uint32_t op=*(volatile uint16_t *)(pc|UINT32_C(0xa0000000));
    unsigned n=(op>>8)&15u,m=(op>>4)&15u,d=op&15u,kind=WRITE,to=n,from=m;
    uint32_t at;
    switch(op>>12) {
    case 0: /* @(R0,Rn) */
        if((d&12u)==4u && (d&3u)<3u) at=REG(n)+low[0];
        else if(d>=12u && d<15u) {kind=READ;to=m;from=n;at=REG(m)+low[0];}
        else return UNSURE;
        break;
    case 1: at=REG(n)+d*4u;break;
    case 2:
        if(d>6u || d==3u) return UNSURE;
        at=REG(n);break;
    case 5: kind=READ;to=m;from=n;at=REG(m)+d*4u;break;
    case 6:
        if(d>6u || d==3u) return UNSURE;
        kind=READ;to=m;from=n;at=REG(m);
        if(d>=4u) at-=1u<<(d-4u);
        break;
    case 8:
        from=0u;to=m;
        if(n==0u || n==1u) at=REG(m)+(d<<n);
        else if(n==4u || n==5u) {kind=READ;at=REG(m)+(d<<(n-4u));}
        else return UNSURE;
        break;
    case 12:
        from=0u;to=16u;
        if(n<3u) at=f->gbr+((op&255u)<<n);
        else if(n>=4u && n<7u) {kind=READ;at=f->gbr+((op&255u)<<(n-4u));}
        else return UNSURE;
        break;
    default: return UNSURE;
    }
    *offset=0u;*value=0u;
    /* A load into its own address register has lost the address. */
    if(kind==READ && from==to) return READ;
    if((at&UINT32_C(0xfffffc00))!=UINT32_C(0xa05f6c00)) return UNSURE;
    *offset=at&0x3ffu;
    if(kind==WRITE) *value=REG(from);
    return kind;
}
void watch_data_off(void) {BBRA=0u;}
static void flags_off(void) {BRCR=0x0001u;}

uint32_t watch_stop(struct watch_frame *f) {
    uint32_t at=f->spc&UINT32_C(0x1fffffff);
    if(at<0x400u && (BRCR&MATCH_B)) {
        /* It would stop again at the same instruction: switched off first. */
        BBRA=0u;BBRB=0u;flags_off();
        return 1u;
    }
    uint32_t offset=0u,value=0u;
    unsigned kind=touched(f,&offset,&value);
    bool busy=(MDST&1u)!=0u;
    if(watch.stops<16u) /* register, 1 read 2 write 0 unsure, chip running */
        watch.order[watch.stops]=(uint16_t)(offset<<8|kind<<4|busy);
    watch.stops++;
    if(kind==UNSURE) watch.unsure++;
    uint32_t now=line();
    if(now<last_line) frame_stops=0u;
    last_line=now;
    if(++frame_stops>watch.most) watch.most=frame_stops;
    if(frame_stops>STOPS_PER_FRAME) {
        /* A loop on the chip that never ends: leave the game alone. */
        for(uint32_t budget=100000u;(MDST&1u) && --budget;) {}
        if(state!=IDLE) put_back();
        watch.flood=1u;BBRA=0u;flags_off();
        return 0u;
    }
    if(kind==WRITE && offset==0x04u) {
        if(!watch.stop_at[0]) watch.stop_at[0]=f->spc;
        if(busy) watch.late++;
        else {
            /* Finished and read by the game without a stop in between. */
            if(state==RUNNING) {watch.lost++;put_back();}
            else if(state==READY) {watch.again++;put_back();}
            before();state=READY;
        }
    } else if(busy || (kind==WRITE && offset==0x18u && (value&1u))) {
        if(state!=RUNNING) {
            if(!watch.stop_at[1]) watch.stop_at[1]=f->spc;
            running();
        }
    } else if(state==RUNNING) {
        if(!watch.stop_at[2]) watch.stop_at[2]=f->spc;
        after();state=IDLE;
    }
    flags_off(); /* last: our own looks at the chip set them again */
    return 0u;
}
/* The console's clock, behind the sound chip's bus: read twice in a run. */
uint32_t watch_seconds(void) {
    for(unsigned i=0u;i<4096u && (R32(0xa05f688c)&0x30u);i++) {}
    return (R32(0xa0710000)&0xffffu)<<16|(R32(0xa0710004)&0xffffu);
}
static uint32_t mask(void) {
    uint32_t sr;__asm__ volatile("stc sr,%0":"=r"(sr));
    uint32_t off=sr|UINT32_C(0x100000f0);
    __asm__ volatile("ldc %0,sr"::"r"(off):"memory");
    return sr;
}
/* At every disc call, before K-UI's reader takes it. */
void watch_gd(void) {
    uint32_t sr=mask();
    if(!armed) {
        armed=1u;watch_since=watch_seconds();
        STBCR2&=(uint8_t)~1u;(void)STBCR2;(void)STBCR2; /* the unit has a clock */
        if((BBRA&0x7fu) || (BBRB&0x7fu) || (BRCR&0x04ffu)) watch.in_use=1u;
        else {
            watch_set_dbr();
            BRCR=0x0001u;
            BARA=UINT32_C(0xa05f6c00);BAMRA=0x05u;
            BARB=UINT32_C(0xa0000000);BAMRB=0x05u;
            BBRA=DATA_ACCESS;BBRB=FETCH;
            for(unsigned i=0u;i<8u;i++) __asm__ volatile("nop;nop");
        }
    } else if(!watch.in_use && (BRCR&MATCH_A)) {
        watch.masked++;flags_off(); /* an access while exceptions were blocked */
    }
    __asm__ volatile("ldc %0,sr"::"r"(sr):"memory");
}
void watch_menu(uint32_t function) {
    uint8_t *n=&watch.menu[function==0u?0u:function==2u?1u:function==3u?2u:3u];
    if(*n<255u) ++*n;
}
