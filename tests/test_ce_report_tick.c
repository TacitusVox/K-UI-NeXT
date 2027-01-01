/* SPDX-License-Identifier: GPL-3.0-only */
/* KUI_CE_REPORT_TICK (docs/wince-report-any-time.md): the hold seen from
 * Windows CE's timer, by a live game's answers and by the console's own
 * question when the game has stopped, and the rows it adds. The save itself
 * is tests/test_ce_report.c's. Main memory and the Maple bus are modelled. */
#define KUI_CE_REPORT_HOST_TEST 1
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t ram[0x1000000];
static uint32_t ce_words[4];static int mmu;
#define KERNEL_WORD(i) ce_words[i]
#define mmu_on() (mmu!=0)
#define ce_map() MAP
#define MAP 0x8c300000u
#define OWN 0x0cf00000u
#define PHYSICAL(p) ((void)(p),OWN-28u)
#define TICK_ENTRY 0x8cfb0000u
#include "../src/loader/armada_ce_stream_report.c"

static struct {uint32_t star,tsel,en,st,msys,range,ist,iml[3];unsigned mine,game,busy;} m;
static uint32_t pad;static bool plugged;static unsigned unanswered;
static uint32_t ended;static struct kui_retail_async_region region;
static uint32_t w(uint32_t at) {uint32_t v;at&=0xffffffu;assert(!(at&3u));memcpy(&v,ram+at,4);return v;}
static void p(uint32_t at,uint32_t v) {at&=0xffffffu;assert(!(at&3u));memcpy(ram+at,&v,4);}
static void transfer(void) { /* one frame, as both the game and the console ask */
    uint32_t at=m.star,to=w(at+4u);
    assert(w(at)==0x80000001u && w(at+8u)==0x01002009u && w(at+12u)==0x01000000u);
    if(at==OWN) {
        m.mine++;
        assert(!m.tsel && m.en && !(m.iml[0]&0x1000u) && !(m.iml[1]&0x1000u) && !(m.iml[2]&0x1000u));
        if(unanswered && !(m.msys==0xc3500000u && m.range==0x6155407fu)) return;
    } else m.game++;
    if(plugged) {p(to,0x03200008u);p(to+4u,0x01000000u);p(to+8u,pad);p(to+12u,0x80808080u);}
    else p(to,0xffffffffu);
    m.ist|=0x1000u;
}
uint32_t kui_ce_report_test_read(uint32_t at,unsigned width) {
    switch(at) {
    case 0xa05f6c04u:return m.star;case 0xa05f6c10u:return m.tsel;case 0xa05f6c14u:return m.en;
    case 0xa05f6c18u:if(m.busy) {m.busy--;return 1u;} if(m.st==2u) {if(!m.en) m.st=0u;return m.st!=0u;} if(m.st) {m.st=0;transfer();} return 0u;
    case 0xa05f6900u:return m.ist;
    case 0xa05f6910u:case 0xa05f6920u:case 0xa05f6930u:return m.iml[(at-0xa05f6910u)/16u];
    case 0xac0000e0u:return 0x8c009004u;case 0x8c009004u:return 0x6043u;case 0x8c009006u:return 0x8801u;
    }
    uint32_t a=at&0x1fffffffu;
    assert((at>>29==4u || at>>29==5u) && a>=0x0c000000u && a<0x0d000000u && !(at&(width-1u)));
    uint32_t v=0;memcpy(&v,ram+(a&0xffffffu),width);return v;
}
static uint32_t byte_written;static unsigned marks;
void kui_ce_report_test_write(uint32_t at,uint32_t v,unsigned width) {
    switch(at) {
    case 0xa05f6c04u:m.star=v;return;case 0xa05f6c10u:m.tsel=v;return;case 0xa05f6c14u:m.en=v;return;
    case 0xa05f6c18u:assert(v==1u && !m.st);m.st=1u;m.busy=3u;return;
    case 0xa05f6c80u:m.msys=v;return;case 0xa05f6c8cu:m.range=v;return;
    case 0xa05f6900u:m.ist&=~v;return;
    case 0xa05f6910u:case 0xa05f6920u:case 0xa05f6930u:m.iml[(at-0xa05f6910u)/16u]=v;return;
    }
    if(width==1u) {byte_written=at;marks++;ram[at&0xffffffu]=(uint8_t)v;return;}
    assert(width==4u);
    if(at>=0xacf00000u && at<0xacf02000u) {p(at,v);return;}
    assert(ce_words[3] && at==ce_words[3]+0x80u && "a word the tick must not write");p(at,v);
}
void kui_ce_report_test_delay(unsigned n) {assert(n);}
const struct kui_ce_report_seed *kui_ce_report_test_seed(void) {return NULL;}
void kui_ce_report_test_end(uint32_t at) {ended=at;}
const struct kui_retail_async_region *kui_armada_ce_stream_transport_region(void) {return &region;}
bool kui_sci_sd_healthy(void) {return true;}
void kui_sci_sd_release(void) {}
enum kui_loader_sd_result kui_sci_sd_acquire(void) {return KUI_LOADER_SD_UNSUPPORTED;}
const struct kui_loader_sd_bus *kui_sci_sd_bus(void) {return NULL;}
void kui_armada_ce_stream_underrun_snapshot_core(struct kui_armada_ce_stream_underrun_snapshot *o) {memset(o,0,sizeof(*o));}

#define KD 0x8c139800u
#define OLD 0x8c0aa000u
#define HELD_PAD 0xfffff9f9u
#define LIST 0x0c200000u
#define ANSWER 0x0c201000u
static void fresh(void) {
    memset(ram,0,sizeof(ram));memset(&m,0,sizeof(m));memset(&tick,0,sizeof(tick));memset(&life,0,sizeof(life));memset(&hold,0,sizeof(hold));
    memset(&region,0,sizeof(region));
    ce_words[0]=KD+0x340u;ce_words[1]=KD+0x2a8u;ce_words[2]=KD+0x84u;ce_words[3]=KD+0x404u;mmu=1;ended=0;marks=0;unanswered=0;
    p(ce_words[3]+0x80u,OLD);p(KD+0x310u,500u);p(KD+0x304u,4096u);p(KD+0x32cu,3000u);
    m.star=LIST;m.en=1u;m.iml[1]=0x1008u;plugged=true;pad=0xffffffffu;
    p(LIST,0x80000001u);p(LIST+4u,ANSWER);p(LIST+8u,0x01002009u);p(LIST+12u,0x01000000u);
}
static uint32_t clock_ms;
/* `length` ms of CE's timer; the game asks every `frame` ms, or never. Returns
 * the time at which the game ended, or 0. */
static uint32_t run(uint32_t length,uint32_t frame_ms) {
    for(uint32_t t=1;t<=length;t++) {
        clock_ms++;p(KD+0x88u,clock_ms);
        if(frame_ms && !(t%frame_ms)) {assert(m.star==LIST);transfer();m.ist&=~0x1000u;} /* between two ticks: MDST never seen */
        kui_ce_report_tick_visit(0x1000u+t,0x40000000u);
        assert(m.star==LIST && m.iml[1]==0x1008u && !m.iml[0] && !m.iml[2] && m.en==1u && !m.tsel && !m.ist);
        if(ended) return t;
    }
    return 0u;
}
static void attend(void) {
    fresh();
    /* Not before CE has its memory and its table, nor over a strange word. */
    mmu=0;kui_ce_report_attend();assert(!tick.installs);mmu=1;
    static const uint32_t bad[]={0u,0x8c0aa001u,0x0001a000u,0xac0aa000u,0x8cf80000u,0x8c00a000u};
    for(unsigned i=0;i<6u;i++) {p(ce_words[3]+0x80u,bad[i]);kui_ce_report_attend();assert(!tick.installs && w(ce_words[3]+0x80u)==bad[i]);}
    uint32_t keep=ce_words[2];ce_words[2]+=4u;p(ce_words[3]+0x80u,OLD);kui_ce_report_attend();assert(!tick.installs);ce_words[2]=keep;
    kui_ce_report_attend();assert(tick.installs==1u && tick.original==OLD && w(ce_words[3]+0x80u)==TICK_ENTRY);
    kui_ce_report_attend();assert(tick.installs==1u && tick.original==OLD);
    /* CE puts another handler there: that one is led to from then on. */
    p(ce_words[3]+0x80u,OLD+0x100u);kui_ce_report_attend();assert(tick.installs==2u && tick.original==OLD+0x100u);
}
int main(void) {
    attend();
    /* A live game: held for three seconds, seen in its own answers alone. */
    for(unsigned start=0;start<2u;start++) {
        fresh();clock_ms=start?0xfffffc00u:5000u;kui_ce_report_attend();assert(!run(4000u,17u));
        pad=HELD_PAD;uint32_t at=run(4000u,17u);assert(at>=3000u && at<=3060u && !m.mine && ended==0x8c009004u);
    }
    /* Left alone for a minute, its pad untouched: never ended, never asked by
     * the console; the byte marked is put back by the next answer. */
    fresh();kui_ce_report_attend();assert(!run(60000u,33u) && !m.mine && marks && marks<=61u && byte_written==(0xa0000000u|(ANSWER+15u)));
    /* The game stops, its last answer an open pad: the console asks. */
    pad=HELD_PAD;
    {uint32_t at=run(8000u,0u);assert(at>=4400u && at<=6200u && m.mine);}
    /* It stops while the hold is down and then it is let go: no end. */
    fresh();kui_ce_report_attend();pad=HELD_PAD;assert(!run(1000u,17u));pad=0xffffffffu;
    /* the old answer still says held, but it is soon no hold */
    assert(!run(9000u,0u) && m.mine);
    /* A game that never asked: nothing where MDSTAR leads. */
    fresh();kui_ce_report_attend();p(LIST,0u);p(LIST+8u,0xffffffffu);pad=HELD_PAD;
    {uint32_t at=run(9000u,0u);assert(at>=4400u && at<=6200u);}
    /* The bus not as it must be: put right once, then it answers. */
    fresh();kui_ce_report_attend();unanswered=1u;pad=HELD_PAD;{uint32_t at=run(9000u,0u);assert(at && m.msys==0xc3500000u);}
    /* No controller at all. */
    fresh();kui_ce_report_attend();plugged=false;assert(!run(9000u,0u));
    /* A transfer that never ends is given up. */
    fresh();kui_ce_report_attend();m.st=2u;pad=HELD_PAD;assert(run(9000u,0u));
    /* The game goes on after a long silence: nothing of it is changed. */
    fresh();kui_ce_report_attend();assert(!run(4000u,0u) && m.mine);unsigned mine=m.mine;
    assert(!run(20000u,17u) && m.mine==mine);
    /* A read under way: a second at most. */
    fresh();kui_ce_report_attend();pad=HELD_PAD;region.shared.service.pending=1u;{uint32_t at=run(9000u,17u);assert(at>=4000u && at<=4060u);}
    /* The worker's look is off once the timer's is in place. */
    kui_ce_report_visit(1u);assert(hold.looked!=1u);
    /* A timer that never comes: the worker saves as before, and never asks. */
    fresh();kui_ce_report_attend();assert(tick.installs);
    for(uint32_t t=1;t<20000u;t+=10u) kui_ce_report_visit(t);
    assert(!ended && !m.mine && !marks);pad=HELD_PAD;transfer();
    for(uint32_t t=20000u;t<24000u && !ended;t+=10u) kui_ce_report_visit(t);
    assert(ended && !m.mine);

    /* The rows. */
    fresh();kui_ce_report_attend();clock_ms=0x9000u;p(KD+0x310u,321u);assert(!run(600u,17u));p(KD+0x310u,400u);assert(!run(1u,17u));
    uint32_t array=KD+0x8ee0u;p(KD+0x300u,array);p(KD+0x90u,array+0x9cu);p(KD+0x94u,0x8ce00000u);
    for(uint32_t i=0;i<2u;i++) {ram[(array+0x9cu*i)&0xffffffu]=(uint8_t)i;p(array+0x9cu*i+12u,(i+1u)<<25);p(array+0x9cu*i+16u,0x8ce00000u+0x1000u*i);}
    /* Threads 1 and 2 are process 1's: one waits in Windows CE, its stack at
     * virtual 2FF00 in physical page C500000; its program's page is at 20000. */
    for(uint32_t i=0;i<3u;i++) {uint32_t t=0x8ce00000u+0x1000u*i;p(t,0x10u+i);p(t+0xb0u,i==1u?0x8c020000u:0x100u+i);p(t+0xacu,i==1u?0x2ff00u:0u);}
    p(MAP+4u*2u,0x8c301000u);p(0x8c301000u+4u*2u,0x8c302000u);p(0x8c302000u+12u+4u*15u,0x0c500001u);p(0x8c302000u+12u,0x0c501001u);
    p(0x8c501010u,0x400b0009u);p(0x8c501020u,0x0009410bu);p(0x8c501030u,0xb1230009u);p(0x8c501040u,0x00090009u);
    p(0x8c500f00u,0x8c020000u);p(0x8c500f04u,0x20044u);p(0x8c500f08u,0x20016u);p(0x8c500f0cu,0x20024u);p(0x8c500f10u,0x20025u);p(0x8c500f14u,0x20036u);p(0x8c500f18u,0x20016u);
    p(0x8ce01008u,0x8ce02000u);p(0x8ce02008u,0x8ce02004u); /* then a chain that leads to no thread */
    p(KD+0x324u,0x8ce10000u);
    for(uint32_t i=0;i<3u;i++) {uint32_t n=0x8ce10000u+0x1000u*i;p(n,n);p(n+4u,i<2u?n+0x1000u:0u);p(n+100u,i==1u?3u:2u);p(n+80u,0x10000000u*(i+1u));p(n+8u,n+0x200u);memcpy(ram+((n+0x200u)&0xffffffu),"DCMOVIE.DLL",12);}
    static struct kui_armada_ce_excerpt_entry_snapshot shot;
    compose(&shot);text[1023]=0;
    static const char *const rows[]={"\nK 1001 40000000 8C1","\nT 1 11 0 20016 20024 20036\n","\nT 0 10 100\n","\nT 1 12 102\n","\nL 10000000 4F4D4344 2E454956\n","\nL 30000000 4F4D4344 2E454956\n"," 190 141 BB8 9259\n","\nU 0 0 0 0 0\n"};
    for(unsigned i=0;i<8u;i++) if(!strstr((char *)text,rows[i])) {printf("FAIL %s in\n%s\n",rows[i],text);return 1;}
    assert(!strstr((char *)text,"\nL 20000000"));
    /* Memory full of anything: it ends, and stays inside. */
    srand(3);
    for(unsigned n=0;n<400u;n++) {
        for(unsigned i=0;i<200u;i++) p(0x8c139800u+4u*((unsigned)rand()%0x2900u),0x8c100000u+4u*((unsigned)rand()%0x3c0000u));
        p(KD+0x304u,4096u);p(KD+0x300u,array);compose(&shot);
    }
    puts("PASS WinCE report at any time: the timer's look, the console's own question, the rows");
    return 0;
}
