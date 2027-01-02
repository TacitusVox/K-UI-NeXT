/* SPDX-License-Identifier: GPL-3.0-only */
/* DRAFT FOR SIZE ONLY. The debug unit as the trigger: both channels' order of
 * events is what part T1 of the console test has to show first. */
#include "lean.h"
#define MDSTAR (*(volatile uint32_t *)UINT32_C(0xa05f6c04))
#define MDST (*(volatile uint32_t *)UINT32_C(0xa05f6c18))
static uint8_t running;
void lean_trap(uint32_t next) {
    if(next==UINT32_C(0xa0000000)) { /* the game leaves: both watches off */
        *(volatile uint16_t *)UINT32_C(0xff200008)=0u;
        *(volatile uint16_t *)UINT32_C(0xff200014)=0u;
        return;
    }
    *(volatile uint16_t *)UINT32_C(0xff200020)&=UINT16_C(0x3fff); /* match flags */
    if(MDST&1u) {running=1u;return;}
    if(running) {running=0u;(void)lean_after();return;}
    uint16_t op=*(const volatile uint16_t *)(uintptr_t)(next-2u);
    bool store=(op>>12)==1u || (op&0xf00fu)==0x2002u || (op&0xf00fu)==0x0006u;
    if(store && lean_list.start!=MDSTAR) (void)lean_before();
}
