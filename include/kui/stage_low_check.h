/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_STAGE_LOW_CHECK_H
#define KUI_STAGE_LOW_CHECK_H
#include <stdint.h>
/* docs/cdda-kanon-monaco-diagnosis.md ("Monaco: the start-up stack reaches
 * the low reader"). The stage copies the low reader's linked bytes just
 * before bootstrap 2 and compares them at the heap hook. This is the
 * comparison, shared with its host test. Changed words less than
 * KUI_STAGE_LOW_RUN_GAP bytes apart join one run; the first
 * KUI_STAGE_LOW_RUNS runs are kept, every run is counted. */
#define KUI_STAGE_LOW_RUN_GAP 32u
#define KUI_STAGE_LOW_RUNS 4u
struct kui_stage_low_result {
    uint32_t changed,runs,first,last;
    uint32_t run_begin[KUI_STAGE_LOW_RUNS],run_end[KUI_STAGE_LOW_RUNS];
};
/* now: the live words; before: the copy; base: the address of word 0.
 * first, last and the run bounds are word addresses (both ends inclusive). */
static inline void kui_stage_low_compare(const volatile uint32_t *now,
        const uint32_t *before,uint32_t words,uint32_t base,
        struct kui_stage_low_result *r) {
    r->changed=r->runs=r->first=r->last=0;
    for(uint32_t i=0;i<KUI_STAGE_LOW_RUNS;++i)r->run_begin[i]=r->run_end[i]=0;
    for(uint32_t i=0;i<words;++i) {
        if(now[i]==before[i])continue;
        uint32_t at=base+i*4u;
        if(!r->changed || at-(r->last+4u)>=KUI_STAGE_LOW_RUN_GAP) {
            if(r->runs<KUI_STAGE_LOW_RUNS)r->run_begin[r->runs]=at;
            ++r->runs;
        }
        if(!r->changed)r->first=at;
        r->last=at;++r->changed;
        if(r->runs<=KUI_STAGE_LOW_RUNS)r->run_end[r->runs-1u]=at;
    }
}
#endif
