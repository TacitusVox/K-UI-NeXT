/* SPDX-License-Identifier: GPL-3.0-only */
/* QFP1. Only the exact US Sno-Cross stage profile with seed bit 5.
 * Use the interleaved uncached VRAM window. No byte loads or PVR writes.
 * Pack observations into sample.when bits 7..11. Round the clock down
 * to 4096 TMU2 ticks (0.32768 ms). The PC and bits 0..6 are unchanged. */
struct __attribute__((__may_alias__)) probe_frame_log {
    uint32_t magic,valid,base,writer;
    uint32_t words[8];
};
_Static_assert(offsetof(struct kui_wce_measure,counters)+sizeof(struct kui_wce_probe_counters)<=704u &&
    704u+sizeof(struct probe_frame_log)<=KUI_WCE_MEASURE_FAST_TABLES,"QFP1 measurement page");

static uint32_t __attribute__((noinline)) probe_frame_row(uint32_t addr,uint32_t *p) {
    /* UYVY pairs beginning at x = 50,124,194,266. */
    static const uint8_t index[]={25,62,97,133};
    uint32_t diff=0;
    for(unsigned i=0;i<4;i++) {
        uint32_t v=WCE_PROBE_REG(addr+4u*index[i]);
        diff|=v^p[i];p[i]=v;
    }
    return diff!=0u;
}

static void probe_frame_sample(struct kui_wce_measure *t,struct kui_wce_measure_sample *s) {
    struct probe_frame_log *q=(void *)(t->page+704u);
    uint32_t writer=WCE_PROBE_REG(0xa05f8060u);
    uint32_t bits=writer!=q->writer?0x800u:0u;
    q->writer=writer;
    q->magic=0x31504651u; /* QFP1 */
    uint32_t base=WCE_PROBE_REG(0xa05f8148u);
    /* 512x240 UYVY. The full contiguous image must fit in 8 MiB. */
    if(base<=0x7c4000u && !(base&7u) &&
       (WCE_PROBE_REG(0xa05f814cu)&0x01013f3fu)==0x00000e1fu) {
        uint32_t count=WCE_PROBE_REG(0xa05f8150u);
        uint32_t addr=0xa4000000u+base;
        uint32_t top=probe_frame_row(addr+84u*1024u,q->words);
        uint32_t low=probe_frame_row(addr+180u*1024u,q->words+4);
        if(q->base!=addr) {
            q->base=addr;bits|=0x600u;
        } else {
            bits|=(top<<7)|(low<<8)|(count==480u?0x400u:count?0x200u:0u);
        }
        ++q->valid;
    } else {
        q->base=0u;bits|=0x600u;
    }
    s->when=(s->when&~0xf80u)|bits;
}

static void probe_frame_end(struct kui_wce_measure *t) {
    struct probe_frame_log *q=(void *)(t->page+704u);
    memset(q->words,0,sizeof(q->words));
}
