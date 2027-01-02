/* SPDX-License-Identifier: GPL-3.0-only */
/* File-backed Quartz only. The resident calls this routine on a fully
 * placed physical piece of its admitted 248-sector stream before DMA_END.
 * No card accesses, counters, timer hooks or page tables in this helper. */
#include <stdint.h>
#include "qvu_apply.c"

#define FIRST 0x45000u
#define LAST  0x6da00u
#define TOTAL (248u*2048u)
#define STATE ((volatile uint32_t *)QVU_STATE_ADDR)
#define UNDO ((volatile struct qvu_backup *)(QVU_UNDO_ADDR|0x20000000u))
enum { CLEAN=0, INSTALLED=1, INACTIVE=2, FAILED=3 };
_Static_assert(QVU_UNDO_ADDR+sizeof(*UNDO)<=QVU_SPACE_END,"Quartz rollback outside pool");
int __attribute__((section(".entry"))) qsk_entry(uint32_t dest,uint32_t begin,
                                                uint32_t n,uint32_t lba) {
    const volatile struct qvu_binding *plan=(const volatile void *)QVU_BIND_ADDR;
    if(!n || begin>=TOTAL || n>TOTAL-begin)return 1;
    if(begin>=LAST || begin+n<=FIRST)return 0;
    uint32_t state=*STATE;
    if(state==INACTIVE)return 0;
    if(state!=CLEAN && state!=INSTALLED)return 1;
    /* Do not splice a transfer from pieces. A partial or stale copy can
     * fall back before any success. After success never mix both images. */
    if(lba>=45000u && lba==plan->lba && begin<=FIRST && begin+n>=LAST &&
       !((dest|begin|n)&3u) && dest>=0x8c010000u && dest<=QVU_RAM_LIMIT-n) {
        volatile uint8_t *w=(volatile uint8_t *)((dest+(FIRST-begin))|0x20000000u);
        enum qvu_result rc=qvu_apply(w,FIRST,LAST-FIRST,UNDO,plan);
        if(rc==QVU_APPLIED) { *STATE=INSTALLED;return 0; }
        if(rc==QVU_DISCARD) { *STATE=FAILED;return 1; }
    }
    *STATE=state==CLEAN?INACTIVE:FAILED;
    return state!=CLEAN;
}
