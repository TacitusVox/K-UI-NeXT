/* SPDX-License-Identifier: GPL-3.0-only */
/* The measuring session (KUI_WCE_PROBE=3; docs/wince-measuring-run.md),
 * included by wce_probe_reader.inc: what a Windows CE game waits for.
 *
 * The CPU's watchdog, in interval mode, interrupts every 5.2 ms through one
 * more entry of CE's own handler table. Each time the reader keeps the
 * interrupted address, the process, whether a read is open and whether the
 * picture shown has changed. At each SCI interrupt that finds lost bytes it
 * keeps the interrupted address and the DMA state. Every read request is
 * timed. All of it goes into the pool the stage took from the top of CE's RAM,
 * whose address the seed carries; the reader's own reading does not change.
 *
 * Time is TMU2, which CE starts once as a free-running clock (Pphi/4, 80 ns)
 * and never reloads. It is only read. */
#ifndef WCE_PROBE_REG8
#define WCE_PROBE_REG8(address) (*(volatile const uint8_t *)(uintptr_t)(address))
#endif
#ifndef WCE_PROBE_REG16
#define WCE_PROBE_REG16(address) (*(volatile const uint16_t *)(uintptr_t)(address))
#endif
#ifndef WCE_PROBE_SET16
#define WCE_PROBE_SET16(address,value) (*(volatile uint16_t *)(uintptr_t)(address)=(uint16_t)(value))
#endif
#ifndef WCE_PROBE_ENTRY
#define WCE_PROBE_ENTRY(address) (*(volatile uint32_t *)(uintptr_t)(address))
#endif
#ifndef WCE_PROBE_VBR
#define WCE_PROBE_VBR() probe_vbr()
static inline uint32_t probe_vbr(void) {uint32_t v;__asm__ __volatile__("stc vbr,%0":"=r"(v));return v;}
#endif
#ifndef WCE_PROBE_SPC
#define WCE_PROBE_SPC() probe_spc()
static inline uint32_t probe_spc(void) {uint32_t v;__asm__ __volatile__("stc spc,%0":"=r"(v));return v;}
#endif
#ifndef WCE_PROBE_MEASURE
#define WCE_PROBE_MEASURE ((struct kui_wce_measure *)(uintptr_t)kui_wce_probe_seed.reserved)
#endif
#define PROBE_TSTR 0xffd80004u
#define PROBE_TCNT2 0xffd80024u
#define PROBE_WTCNT 0xffc00008u
#define PROBE_WTCSR 0xffc0000cu
#define PROBE_IPRB 0xffd00008u
#define PROBE_WTCSR_ON 0x87u          /* TME, interval mode, the slowest clock: 5.2 ms */
#define PROBE_ITI_EVENT 0x560u
#define PROBE_ITI_ENTRY 0xacu         /* the event's word in CE's table: INTEVT / 8 */
#define PROBE_BOOT_AREA(address) (((address)&0x1fffffffu)-0x0c00e000u<0x2000u)

extern volatile uint32_t kui_retail_hook_caller[2];
extern void kui_retail_ce_isr(void);
static struct kui_wce_measure *probe_measure_on; /* the pool, once it is the reader's */
static uint32_t probe_pc,probe_dma,probe_losses; /* the SCI interrupt under way */

static uint32_t probe_ms(void) {
    uint32_t at=kui_retail_ce_kernel[2];
    return at?*(volatile const uint32_t *)WCE_PROBE_RAM(at+4u):0u;
}
/* 80 ns ticks, counting up. Without a running TMU2, CE's millisecond count. */
uint32_t kui_wce_probe_clock(void) {
    return (WCE_PROBE_REG8(PROBE_TSTR)&4u)?~WCE_PROBE_REG(PROBE_TCNT2):probe_ms()*12500u;
}
/* The watchdog's entry in CE's handler table, its interrupt level and its
 * start, checked at each GD call (interrupts masked). Only while the reader
 * is reached through that table itself, and only over a handler of CE's. */
static void probe_arm(struct kui_wce_measure *t) {
    uint32_t table=kui_retail_ce_kernel[3],isr=(uint32_t)(uintptr_t)kui_retail_ce_isr;
    if(!e.isr || !table) return;
    uint32_t was=WCE_PROBE_ENTRY(table+PROBE_ITI_ENTRY);
    if(was!=isr) {
        if((was&0xff000000u)!=0x8c000000u) return;
        t->entry_was=was;WCE_PROBE_ENTRY(table+PROBE_ITI_ENTRY)=isr;
    }
    uint16_t level=WCE_PROBE_REG16(PROBE_IPRB);
    if((level&0xf000u)!=0x1000u) WCE_PROBE_SET16(PROBE_IPRB,(level&0x0fffu)|0x1000u);
    if(!(WCE_PROBE_REG8(PROBE_WTCSR)&0x80u)) {
        WCE_PROBE_SET16(PROBE_WTCNT,0x5a00u);
        WCE_PROBE_SET16(PROBE_WTCSR,0xa500u|PROBE_WTCSR_ON);
        ++t->starts;
    }
}
/* The pool, once CE runs, for a session the stage prepared: bootstrap 2 is
 * over (its VBR and boot stack are not in use, CE's MMU is on), so the relay
 * has checked that the pool was still zero. */
static bool probe_seed_ok(const struct kui_wce_probe_seed *s);
static struct kui_wce_measure *probe_measure(void) {
    if(probe_measure_on) return probe_measure_on;
    if(kui_wce_probe_seed.magic!=KUI_WCE_PROBE_SEED_MAGIC || !kui_wce_probe_seed.reserved ||
       !(WCE_PROBE_REG(0xff000010u)&1u) || PROBE_BOOT_AREA(WCE_PROBE_VBR()) ||
       PROBE_BOOT_AREA(kui_retail_hook_caller[1]) || !probe_seed_ok(&kui_wce_probe_seed)) return NULL;
    struct kui_wce_measure *t=WCE_PROBE_MEASURE;
    t->magic=KUI_WCE_MEASURE_MAGIC;t->version=1u;t->bytes=sizeof(*t);
    t->tstr=WCE_PROBE_REG8(PROBE_TSTR);t->tcr2=WCE_PROBE_REG16(0xffd80028u);
    t->first_ms=probe_ms();t->first=kui_wce_probe_clock();
    t->shown=WCE_PROBE_REG(0xa05f8050u);
    probe_losses=R.shared.stream.stats.overruns; /* those of CE's own start are not this record's */
#if KUI_CE_FAST_CHECK
    kui_sci_stream_fast_room((uint16_t *)(void *)(t->page+KUI_WCE_MEASURE_FAST_TABLES));
#endif
    probe_measure_on=t;
    return t;
}
static void probe_add(uint32_t *total,uint32_t *wraps,uint32_t ticks) {
    *total+=ticks;
    if(*total<ticks) ++*wraps;
}
static void probe_time_end(struct kui_wce_measure *t,uint32_t flags) {
    struct kui_wce_measure_request *q=&t->request[t->current];
    q->ended=kui_wce_probe_clock();
    q->call_ticks=t->call_ticks-t->snap[0];q->irq_ticks=t->irq_ticks-t->snap[1];
    q->overruns=(uint16_t)(R.shared.stream.stats.overruns-t->snap[2]);
    q->slow_blocks=(uint16_t)(R.shared.stream.stats.slow_blocks-t->snap[3]);
    q->flags|=(uint8_t)flags;t->open=0u;
}
static void probe_time_check(struct kui_wce_measure *t) {
    if(!t->open || (R.shared.service.pending && R.shared.service.token==t->token)) return;
    probe_time_end(t,KUI_WCE_PROBE_TIME_ENDED|(R.shared.service.token!=t->token?KUI_WCE_PROBE_TIME_REPLACED:
        R.shared.service.status!=KUI_GD_COMPLETED?KUI_WCE_PROBE_TIME_FAILED:0u));
}
#if KUI_WCE_SKIP
int kui_wce_skip(uint32_t dest,uint32_t begin,uint32_t n) {
    extern int qsk_entry(uint32_t,uint32_t,uint32_t);
    if(probe_measure_on==(void *)0x8cf90000u && kui_wce_probe_seed.flags==525u &&
       *(volatile const uint32_t *)0x8cf902c0u==0x314b5351u)
        return qsk_entry(dest,begin,n);
    return 0;
}
#endif
static void probe_time_begin(uint32_t command) {
    struct kui_wce_measure *t=probe_measure();
    if(!t) return;
    if(t->open) probe_time_end(t,KUI_WCE_PROBE_TIME_REPLACED);
    uint32_t i=t->requests?t->current+1u:0u;
    if(i>=KUI_WCE_MEASURE_REQUESTS) i=0u;
    struct kui_wce_measure_request *q=&t->request[i];
    uint32_t sectors=R.shared.service.count;
    memset(q,0,sizeof(*q));
    q->issued=kui_wce_probe_clock();q->lba=R.shared.service.lba;
    q->sectors=(uint16_t)(sectors>UINT16_MAX?UINT16_MAX:sectors);q->command=(uint8_t)command;
    t->snap[0]=t->call_ticks;t->snap[1]=t->irq_ticks;
    t->snap[2]=R.shared.stream.stats.overruns;t->snap[3]=R.shared.stream.stats.slow_blocks;
    t->token=R.shared.service.token;t->current=i;t->open=1u;++t->requests;
#if KUI_WCE_SKIP
    if(q->lba-521020u<8836u) (void)kui_wce_skip(0u,q->lba,0u);
#endif
}
/* Lost bytes counted since the last look: at `pc`, 0 when a GD call found
 * them (it received with interrupts masked, or finished a reception). */
static void probe_lost(struct kui_wce_measure *t,uint32_t now,uint32_t pc,uint32_t state) {
    uint32_t n=R.shared.stream.stats.overruns-probe_losses;
    if(!n) return;
    probe_losses+=n;
    uint32_t i=t->loss_at;
    struct kui_wce_measure_loss *l=&t->loss[i];
#if KUI_WCE_QWT3
    if(++i>=(kui_wce_probe_seed.flags==525u?256u:KUI_WCE_MEASURE_LOSSES))i=0u;
#else
    if(++i>=KUI_WCE_MEASURE_LOSSES) i=0u;
#endif
    t->loss_at=i;t->losses+=n;
    l->when=now;l->pc=pc;l->state=state|(n>255u?255u:n)<<24;
}
void kui_wce_probe_time_call(uint32_t started) {
    struct kui_wce_measure *t=probe_measure();
    if(!t) return;
    probe_arm(t);
    uint32_t now=kui_wce_probe_clock();
    probe_add(&t->call_ticks,&t->call_wraps,now-started);
    if(t->open) probe_sat16(&t->request[t->current].calls);
    probe_lost(t,now,0u,0u);
    probe_time_check(t);
}
/* Entering any interrupt the reader takes. The watchdog's is answered here
 * (true): its flag cleared, one sample kept. For the SCI's, the interrupted
 * address and the DMA channels as they stand are kept for its end. */
bool kui_wce_probe_irq_begin(void) {
    uint32_t pc=WCE_PROBE_SPC();
    if(WCE_PROBE_REG(0xff000028u)!=PROBE_ITI_EVENT) {
        /* As they stand before the reader acts on it: channel 1's bytes left,
         * channel 2 enabled and ended, the clock, and the graphics DMA's end
         * pending (ISTNRM bit 19; CE may have answered it already). */
        uint32_t two=WCE_PROBE_REG(0xffa0002cu);
        probe_pc=pc;
        probe_dma=(WCE_PROBE_REG(0xffa00018u)&0xfffu)|(two&3u)<<12|(WCE_PROBE_REG8(0xffe00004u)?1u<<14:0u)|
            (WCE_PROBE_REG(0xa05f6900u)>>19&1u)<<15;
        return false;
    }
    (void)WCE_PROBE_REG8(PROBE_WTCSR); /* read, then written with its flag clear */
    WCE_PROBE_SET16(PROBE_WTCSR,0xa500u|PROBE_WTCSR_ON);
    struct kui_wce_measure *t=probe_measure_on;
    if(!t) return true;
    uint32_t now=kui_wce_probe_clock(),shown=WCE_PROBE_REG(0xa05f8050u),i=t->sample_at;
    struct kui_wce_measure_sample *s=&t->sample[i];
    if(++i>=KUI_WCE_MEASURE_SAMPLES) i=0u;
    t->sample_at=i;++t->samples;
    s->pc=pc;
    s->when=(now&~0xffu)|(WCE_PROBE_REG(0xff000000u)&0x1fu)|(t->open?0x20u:0u);
    if(shown!=t->shown) {t->shown=shown;++t->pictures;s->when|=0x40u;}
#if KUI_WCE_QWT3
    if((uintptr_t)t==0x8cf90000u && kui_wce_probe_seed.flags==525u &&
       *(volatile const uint32_t *)0x8cf902c0u==0x314b5351u) {
        extern void qwt_entry(uint32_t *,uint32_t);
        qwt_entry((uint32_t *)(void *)t,t->samples);
    }
#endif
    t->sample_ticks+=kui_wce_probe_clock()-now;
    return true;
}
void kui_wce_probe_time_irq(uint32_t started) {
    struct kui_wce_measure *t=probe_measure_on;
    if(!t) return;
    uint32_t now=kui_wce_probe_clock();
    probe_add(&t->irq_ticks,&t->irq_wraps,now-started);
    probe_lost(t,started,probe_pc,probe_dma);
    probe_time_check(t);
}
/* The end of the session, before anything else changes. */
static void probe_measure_end(void) {
    WCE_PROBE_SET16(PROBE_WTCSR,0xa500u); /* the watchdog never outlives the game */
    struct kui_wce_measure *t=probe_measure_on;
    if(!t) return;
    t->end_ms=probe_ms();t->end=kui_wce_probe_clock();
    t->blocks[0]=e.stats.irq_blocks;t->blocks[1]=e.stats.call_blocks;
    t->lost_all=R.shared.stream.stats.overruns;t->slow_all=R.shared.stream.stats.slow_blocks;
}
