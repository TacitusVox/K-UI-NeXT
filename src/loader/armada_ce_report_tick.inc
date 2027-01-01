/* SPDX-License-Identifier: GPL-3.0-only */
/* KUI_CE_REPORT_TICK (docs/wince-report-any-time.md): the hold is seen and the
 * report saved whatever the game does, from Windows CE's own timer interrupt.
 * Included by armada_ce_stream_report.c only in that build.
 *
 * Windows CE calls the handler of each interrupt from its table (KData+0x404,
 * by INTEVT/8), with exceptions blocked and on the interrupted stack. From the
 * first visit of the reader's bus with that table in use, the timer's entry
 * leads here first and then to the handler it held, with every register that
 * handler is called with. Here: P1 and P2 addresses only, its own stack.
 *
 * A game that has stopped also stops asking its controller, and its last
 * answer then stays in memory for ever. Only when nothing has asked for two
 * and a half seconds does the console ask port A itself. */
#ifndef KUI_CE_REPORT_HOST_TEST
#define KERNEL_WORD(i) rd32(UINT32_C(0x8c008324)+4u*(i)) /* kui_retail_ce_kernel, pinned */
#define mmu_on() ((rd32(UINT32_C(0xff000010))&1u)!=0u)
#define PHYSICAL(p) ((uint32_t)(uintptr_t)(p)&UINT32_C(0x1fffffff))
#endif
#define TIMER_ENTRY 0x80u          /* INTEVT 0x400, TMU0 */
#define KDATA_MS 0x88u
#define KDATA_PROCESS 0x90u
#define KDATA_THREAD 0x94u
#define KDATA_PROCESSES 0x300u
#define KDATA_PAGE 0x304u
#define KDATA_FREE 0x310u
#define KDATA_MODULES 0x324u
#define KDATA_TOTAL 0x32cu
#define CE_BEGIN UINT32_C(0x8c010000)
#define CE_END ((uint32_t)KUI_ARMADA_CE_EXCERPT_POOL_BEGIN)

#define MAPLE_HARDWARE UINT32_C(0xa05f6c10) /* MDTSEL */
#define MAPLE_ENABLE UINT32_C(0xa05f6c14)   /* MDEN */
#define MAPLE_START UINT32_C(0xa05f6c18)    /* MDST */
#define MAPLE_SPEED UINT32_C(0xa05f6c80)    /* MSYS */
#define MAPLE_RANGE UINT32_C(0xa05f6c8c)    /* MDAPRO */
#define EVENTS UINT32_C(0xa05f6900)         /* ISTNRM */
#define EVENT_MASK UINT32_C(0xa05f6910)     /* IML2NRM, then IML4NRM and IML6NRM */
#define MAPLE_DONE UINT32_C(0x1000)
#define MARK_MS 1000u
#define SILENT_MS 2500u
#define ASK_MS 50u

static struct {
    uint32_t kdata,original,installs;
    uint32_t lowest,ended_pc,ended_sr,ended_ms,samples,sampled,pc[8];
} tick;
static struct {
    uint32_t list,controls,started,alive,asked,marked,silent;
    uint8_t begun,mark,asking;
} life;
/* Port A's condition, asked as a game asks it; the answer's buffer after it.
 * Both are written and read through P2 only. */
static uint32_t bus_memory[7u+8u+256u]; /* the linked image keeps 4-byte alignment */

static bool in_ce(uint32_t at) {return !(at&3u) && at>=CE_BEGIN && at<CE_END-256u;}

static enum pad ask_pad(void) {
    const uint32_t request=(PHYSICAL(bus_memory)+31u)&~31u,reply=request+32u;
    uint32_t to=request|P2,from=reply|P2;
    /* A transfer that never ended is given up: it kept its flag for all of
     * the silence. */
    wr32(MAPLE_ENABLE,0u);
    for(unsigned n=0;n<2000u && (rd32(MAPLE_START)&1u);n++) settle(200u);
    if(rd32(MAPLE_START)&1u) return PAD_UNKNOWN;
    uint32_t list=rd32(MAPLE_LIST),hardware=rd32(MAPLE_HARDWARE),before=rd32(EVENTS)&MAPLE_DONE,mask[3];
    for(unsigned i=0;i<3u;i++) {
        mask[i]=rd32(EVENT_MASK+16u*i);wr32(EVENT_MASK+16u*i,mask[i]&~MAPLE_DONE);
    }
    wr32(to,UINT32_C(0x80000001));wr32(to+4u,reply);
    wr32(to+8u,UINT32_C(0x01002009));wr32(to+12u,CONTROLLER);
    for(unsigned i=0;i<4u;i++) wr32(from+4u*i,UINT32_MAX);
    if(life.silent==8u) { /* unanswered so far: the bus as the BIOS sets it */
        wr32(MAPLE_SPEED,UINT32_C(0xc3500000));wr32(MAPLE_RANGE,UINT32_C(0x6155407f));
    }
    wr32(MAPLE_HARDWARE,0u);wr32(MAPLE_LIST,request);
    wr32(MAPLE_ENABLE,1u);wr32(MAPLE_START,1u);
    for(unsigned n=0;n<2000u;n++) { /* about half a millisecond; four at most */
        settle(200u);
        if(!(rd32(MAPLE_START)&1u)) break;
    }
    /* The port stays on, as every game leaves it. */
    if(!before) wr32(EVENTS,MAPLE_DONE);
    wr32(MAPLE_LIST,list);wr32(MAPLE_HARDWARE,hardware);
    for(unsigned i=0;i<3u;i++) wr32(EVENT_MASK+16u*i,mask[i]);
    life.list=list;life.started=0u;
    uint32_t controls;
    enum pad found=pad_answer(reply,&controls);
    life.silent=found==PAD_UNKNOWN?life.silent+(life.silent<9u):0u;
    return found;
}
/* The game's own answer while it asks; else the console's own. */
static enum pad pad_now(uint32_t now) {
    uint32_t answer=0u,controls=0u,list=rd32(MAPLE_LIST),started=rd32(MAPLE_START)&1u;
    enum pad found=pad_look(&answer,&controls);
    bool alive=!life.begun || list!=life.list || started!=life.started ||
        (answer && controls!=life.controls);
    life.begun=1u;life.list=list;life.started=started;
    if(answer) life.controls=controls;
    /* Nothing else shows it: the last byte of the answer, the second stick's
     * place, which a controller always sends as 80, is changed by one. The
     * next answer puts it back. */
    if(life.marked) {
        if(answer!=life.marked || rd8((answer+15u)|P2)!=life.mark) {alive=true;life.marked=0u;}
    } else if(answer && !alive && now-life.alive>=MARK_MS) {
        life.mark=rd8((answer+15u)|P2)^1u;wr8((answer+15u)|P2,life.mark);life.marked=answer;
    }
    if(alive) {life.alive=now;life.asking=0u;life.silent=0u;}
    if(now-life.alive<SILENT_MS) return found;
    if(life.asking && now-life.asked<ASK_MS) return PAD_UNKNOWN;
    life.asking=1u;life.asked=now;
    return ask_pad();
}

/* R4, R5: the interrupted PC and SR. */
void kui_ce_report_tick_visit(uint32_t pc,uint32_t sr) __attribute__((used));
void kui_ce_report_tick_visit(uint32_t pc,uint32_t sr) {
    uint32_t now=rd32(tick.kdata+KDATA_MS),free=rd32(tick.kdata+KDATA_FREE);
    if(free<tick.lowest) tick.lowest=free;
    if(now-tick.sampled>=256u) {tick.sampled=now;tick.pc[tick.samples++&7u]=pc;}
    if(!hold.done) {tick.ended_pc=pc;tick.ended_sr=sr;tick.ended_ms=now;}
    visit(now);
}
#ifndef KUI_CE_REPORT_HOST_TEST
extern void kui_ce_report_tick(void);
uint32_t kui_ce_report_original,kui_ce_report_stack_left;
uint32_t kui_ce_report_stack[384];
/* As kui_retail_ce_isr (retail_resident.S): R0 to R3 are free, R15 is the
 * interrupted thread's and no address of this moment's. */
__asm__(
    "    .section .text.kui_ce_report_tick,\"ax\"\n"
    "    .align 2\n"
    "    .global _kui_ce_report_tick\n"
    "_kui_ce_report_tick:\n"
    "    mov.l 1f,r0\n"
    "    mov.l r15,@r0\n"
    "    mov.l 2f,r15\n"
    "    mov.l r4,@-r15\n"
    "    mov.l r5,@-r15\n"
    "    mov.l r6,@-r15\n"
    "    mov.l r7,@-r15\n"
    "    sts.l pr,@-r15\n"
    "    sts.l mach,@-r15\n"
    "    sts.l macl,@-r15\n"
    "    stc spc,r4\n"
    "    stc ssr,r5\n"
    "    mov.l 3f,r0\n"
    "    jsr @r0\n"
    "    nop\n"
    "    lds.l @r15+,macl\n"
    "    lds.l @r15+,mach\n"
    "    lds.l @r15+,pr\n"
    "    mov.l @r15+,r7\n"
    "    mov.l @r15+,r6\n"
    "    mov.l @r15+,r5\n"
    "    mov.l @r15+,r4\n"
    "    mov.l 1f,r0\n"
    "    mov.l @r0,r15\n"
    "    mov.l 4f,r1\n"
    "    mov.l @r1,r1\n"
    "    jmp @r1\n"
    "    nop\n"
    "    .align 2\n"
    "1:  .long _kui_ce_report_stack_left\n"
    "2:  .long _kui_ce_report_stack+1536\n"
    "3:  .long _kui_ce_report_tick_visit\n"
    "4:  .long _kui_ce_report_original\n"
    "    .text\n");
#define TICK_ENTRY ((uint32_t)(uintptr_t)kui_ce_report_tick)
#endif
/* From every visit of the reader's bus, interrupts masked. */
void kui_ce_report_attend(void) {
    uint32_t pending=KERNEL_WORD(0u),kdata=pending-0x340u,table=KERNEL_WORD(3u);
    if(!mmu_on() || !in_ce(pending) || !in_ce(kdata) || table!=kdata+0x404u ||
       KERNEL_WORD(2u)!=kdata+0x84u) return;
    uint32_t was=rd32(table+TIMER_ENTRY);
    if(was==TICK_ENTRY) return;
    if((was&1u) || was<CE_BEGIN || was>=CE_END) return;
    if(!tick.installs) {tick.lowest=rd32(kdata+KDATA_FREE);tick.sampled=rd32(kdata+KDATA_MS);}
    tick.kdata=kdata;tick.original=was;++tick.installs;
#ifndef KUI_CE_REPORT_HOST_TEST
    kui_ce_report_original=was;
    __asm__ __volatile__("" : : : "memory");
#endif
    wr32(table+TIMER_ENTRY,TICK_ENTRY);
}

/* ---- the rows it adds ---- */
/* K: the PC and SR at the end, the process and thread it was in, the free
 * pages then, the fewest seen and all there are, and the milliseconds.
 * I: the PC every quarter of a second, the newest first.
 * L: each program library loaded from the disc, its base and its name's first
 *    eight letters.
 * T: each thread: its process, its first word (state), where it waits, where
 *    it called Windows CE from, and its return address. */
static void tick_rows_first(void) {
    if(!tick.installs) return;
    const uint32_t k[8]={tick.ended_pc,tick.ended_sr,rd32(tick.kdata+KDATA_PROCESS),
        rd32(tick.kdata+KDATA_THREAD),rd32(tick.kdata+KDATA_FREE),tick.lowest,
        rd32(tick.kdata+KDATA_TOTAL),tick.ended_ms};
    row("K",k,8u);
    uint32_t pc[8];
    for(unsigned i=0;i<8u;i++) pc[i]=tick.pc[(tick.samples-1u-i)&7u];
    row("I",pc,8u);
}
static void tick_rows_last(void) {
    if(!tick.installs || rd32(tick.kdata+KDATA_PAGE)!=4096u) return;
    uint32_t array=rd32(tick.kdata+KDATA_PROCESSES);
    if(!in_ce(array) || !in_ce(array+32u*0x9cu)) return;
    unsigned left=32u;
    for(unsigned slot=32u;slot--;) {
        uint32_t process=array+0x9cu*slot;
        if(rd32(process+12u)!=(uint32_t)(slot+1u)<<25) continue;
        for(uint32_t thread=rd32(process+16u);in_ce(thread) && left;thread=rd32(thread+8u)) {
            uint32_t call=rd32(thread+0x18u);
            const uint32_t t[5]={slot,rd32(thread),rd32(thread+0xb0u),in_ce(call)?rd32(call+4u):0u,
                rd32(thread+0x5cu)};
            --left;row("T",t,5u);
        }
    }
    left=96u;
    for(uint32_t node=rd32(tick.kdata+KDATA_MODULES);in_ce(node) && left--;node=rd32(node+4u)) {
        if(rd32(node)!=node) break;
        if((rd32(node+100u)&255u)==3u) continue; /* in Windows CE's own image */
        uint32_t name=rd32(node+8u);
        const uint32_t l[3]={rd32(node+80u),in_ce(name)?rd32(name):0u,in_ce(name)?rd32(name+4u):0u};
        row("L",l,3u);
    }
}
