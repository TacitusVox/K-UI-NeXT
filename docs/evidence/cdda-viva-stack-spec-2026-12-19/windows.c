/* SPDX-License-Identifier: GPL-3.0-only */
/* Viva stack spec, host probe: the stack and parameter windows for Viva's
 * pool before and after the cut, against the repository's own headers.
 * Build: cc -std=c11 -I<repo>/include windows.c -o windows. Host only. */
#include <stdio.h>
#include <stdint.h>
#include "kui/native_top_stack.h"

/* retail_stage.c, kui_retail_stage_relay: the boot-stack test, as written. */
static int relay_admits(uint32_t frame) {
    uint32_t a = (frame & 0x1fffffffu) | 0x80000000u;
    return !((a & 3u) || a < KUI_RETAIL_BOOT2_ADDRESS || a > KUI_RETAIL_EXEC_ADDRESS - 21u * 4u);
}
/* retail_resident.c, the stop page: S20..S60 are read for this interval. */
static int page_reads_stack(uint32_t sp) {
    return !(sp & 3u) && sp - KUI_RETAIL_IP_ADDRESS <= KUI_RETAIL_RAM_END - KUI_RETAIL_IP_ADDRESS - 64u;
}
/* retail_resident.c, kui_retail_gd_init_prepared: guest() admits P1 parameters here. */
static int guest_admits(uint32_t a, uint32_t n) {
    return a >= KUI_RETAIL_IP_ADDRESS && a <= KUI_RETAIL_RAM_END - n;
}

int main(void) {
    const uint32_t begin = 0x8c20b4e0u, today = 0x00df4b20u, cut = 0x00de4b20u;
    printf("layout: IP window %08x-%08x, top window %08x-%08x, pool end allowed <= %08x\n",
        KUI_VMU_NATIVE_OWNER_STACK_LOW, KUI_VMU_NATIVE_OWNER_STACK_HIGH,
        KUI_VMU_NATIVE_TOP_STACK_LOW, KUI_VMU_NATIVE_TOP_STACK_HIGH, KUI_NATIVE_TOP_STACK_POOL_END);
    printf("pool: begin %08x; today %08x bytes ends %08x; cut %08x bytes ends %08x\n",
        begin, today, begin + today, cut, begin + cut);
    printf("top window depth from %08x to its low end: %u bytes\n",
        KUI_VMU_NATIVE_TOP_STACK_HIGH, KUI_VMU_NATIVE_TOP_STACK_HIGH - KUI_VMU_NATIVE_TOP_STACK_LOW);
    static const uint32_t sps[] = {0x8d000000u, 0x8cfffffcu, 0x8cfff000u, 0x8cff7400u, 0x8cff7000u,
        0x8cff0100u, 0x8cff00fcu, 0x8cff0000u, 0x8c00f400u, 0x8c0071c0u, 0xacfff000u, 0x0cfff000u};
    printf("\nsp        | owner ok (today) | owner ok (cut) | put-back window     | page reads stack\n");
    for (unsigned i = 0; i < sizeof sps / sizeof sps[0]; ++i) {
        uint32_t sp = sps[i];
        struct kui_native_stack_window w = kui_native_putback_window(sp);
        printf("%08x  | %d                | %d              | %08x-%08x   | %d\n",
            sp, kui_native_owner_stack_ok(sp, begin, today), kui_native_owner_stack_ok(sp, begin, cut),
            w.low, w.high, page_reads_stack(sp));
    }
    /* Depths from the study, rounded up to a word: the page's 33,344; the
     * deepest chain plus an interrupt, 35,850 -> 35,852; 36 KiB; the window. */
    static const uint32_t depths[] = {33344u, 35852u, 36864u, 65280u, 65284u};
    printf("\ndepth  | sp at that depth from 8D000000 | in the top window\n");
    for (unsigned i = 0; i < sizeof depths / sizeof depths[0]; ++i) {
        uint32_t sp = 0x8d000000u - depths[i];
        printf("%6u | %08x                       | %d\n", depths[i], sp,
            kui_native_stack_in(sp, KUI_VMU_NATIVE_TOP_STACK_LOW, KUI_VMU_NATIVE_TOP_STACK_HIGH));
    }
    printf("\nrelay boot-stack test (frame = r15 at entry - 84):\n");
    static const uint32_t r15s[] = {0x8c00f400u, 0x8d000000u};
    for (unsigned i = 0; i < 2; ++i)
        printf("  r15 %08x frame %08x admitted %d\n", r15s[i], r15s[i] - 84u, relay_admits(r15s[i] - 84u));
    printf("  admitted frames: %08x-%08x\n", KUI_RETAIL_BOOT2_ADDRESS, KUI_RETAIL_EXEC_ADDRESS - 84u);
    printf("\nGD parameters (16 bytes) at sp+4: today's page %08x admitted %d; at the top %08x admitted %d\n",
        0x8c0071c4u, guest_admits(0x8c0071c4u, 16u), 0x8cff8000u, guest_admits(0x8cff8000u, 16u));
    return 0;
}
