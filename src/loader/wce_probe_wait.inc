/* SPDX-License-Identifier: GPL-3.0-only */
/* Included by wce_probe_measure.inc. The stage checks this exact
 * Sno-Cross profile. The caller checks seed.flags bit 4 before entry. */
struct __attribute__((__may_alias__)) probe_wait_event {
    uint32_t ordinal,run,current,last_idle,main,main_info,worker,worker_info,budget;
};
struct __attribute__((__may_alias__)) probe_wait_log {
    uint32_t magic,count,age,unused[13];
    struct probe_wait_event row[64];
};
_Static_assert(offsetof(struct kui_wce_measure,counters)+sizeof(struct kui_wce_probe_counters)<=704u,
    "WCE wait metadata overlaps counters");
_Static_assert(offsetof(struct probe_wait_log,row)==64u && sizeof(struct probe_wait_event)==36u &&
    704u+sizeof(struct probe_wait_log)<=KUI_WCE_MEASURE_FAST_TABLES,"WCE wait table layout");

#define PW_READ(a) (*(volatile const uint32_t *)WCE_PROBE_RAM(a))
#define PW_PROC 0x8c15e9ecu /* KData + 0x8ee0 + 156 * 5 */
/* Exact measured profile. High-memory thread allocations only, below
 * the stage's pool. Never map virtual pointers or read through P2. */
static uint32_t __attribute__((noinline)) probe_wait_thread(uint32_t p) {
    if((p&3u) || p-0x8c300000u>0xc90000u-324u || PW_READ(p+16u)!=PW_PROC) return 0u;
    return p;
}

static void probe_wait_sample(struct kui_wce_measure *t,const struct kui_wce_measure_sample *s) {
    struct probe_wait_log *q=(void *)(t->page+704u);
    if(s->when&0x40u) {q->age=21u;return;}

    /* At the 20th unchanged sample retain a control. Also retain the first
     * scheduler hit at or after that point, coalescing coincident events. */
    uint32_t age=q->age;
    if(!age || --q->age>1u) return;
    uint32_t pc=s->pc;
    /* The continuous interval includes the scheduler's literal pools.
     * The offline analysis reports their PCs separately if encountered. */
    if(pc-0x8c01734cu<0x386u)
        q->age=0u;
    else { q->age=1u; if(age==1u) return; }

    if(PW_READ(PW_PROC+12u)!=0x0c000000u) return;
    struct probe_wait_event *r=(void *)(t->page+768u);r+=q->count&63u;
    r->ordinal=t->samples;
    r->run=PW_READ(0x8c15d564u);
    r->current=PW_READ(0x8c155894u);
    r->last_idle=PW_READ(0x8c15d520u);
    uint32_t m=probe_wait_thread(PW_READ(PW_PROC+52u));
    r->main=m;r->main_info=m?PW_READ(m):0u;

    /* Three bounded links. A changed title layout yields an unconfirmed
     * candidate. State + exact continuation + wait count gate the budget. */
    uint32_t p=PW_READ(PW_PROC+16u);
    for(unsigned j=3u;;--j) {
        p=probe_wait_thread(p);
        if(!p || !j) break;
        p=PW_READ(p+8u);
    }
    uint32_t info=p?PW_READ(p):0u;
    r->worker=p;r->worker_info=info;
    /* Keep a common base for three SH displacement loads. These are
     * register constraints only and emit no instructions or writes. */
    uint32_t l=p;
    __asm__("" : "+r"(l));
    l+=120u;
    __asm__("" : "+r"(l));
    r->budget=(info&0xf00u)==0xa00u && PW_READ(l+56u)==0x8c01a9aau &&
        PW_READ(l+44u)==4u ? PW_READ(l+32u) : 0u;
    q->magic=0x31545751u;
    ++q->count;
}
#undef PW_PROC
#undef PW_READ
