/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_VIVA_STACK_H
#define KUI_NATIVE_VIVA_STACK_H
/* docs/cdda-viva-stack-spec.md: Viva Rock Vegas (Europe, T-45003D50,
 * V1.002) with its stack at the top of RAM, in trial reader V′ and K-UI
 * under KUI_NATIVE_VIVA_STACK.
 * - Bootstrap 2's r15 literal (IP offset 0x60BC, 8C00F400) becomes
 *   8D000000. The stage writes it in its RAM copy of IP.BIN before
 *   bootstrap 2, only when the memory-fit row for this program matched.
 * - The relay's entry frame then lies at 8D000000 - 84. The relay admits
 *   that one address, and only after the stage's own write.
 * - The pool's RAM-end literal (memory-fit row) becomes 0CFF0000, so the
 *   pool, which starts at 8C20B4E0, ends at 8CFF0000 and holds 0x00DE4B20
 *   bytes: the start row's pool size with the switch.
 * Shared with the host test (tests/test_native_viva_stack.py). */
#include <stdbool.h>
#include <stdint.h>
#include "kui/retail_loader_layout.h"

#define KUI_NATIVE_VIVA_STACK_IP_OFFSET 0x60bcu
#define KUI_NATIVE_VIVA_STACK_OLD_R15 UINT32_C(0x8c00f400)
#define KUI_NATIVE_VIVA_STACK_NEW_R15 ((uint32_t)KUI_RETAIL_RAM_END)
/* The trampoline's 21-word frame on the new r15. */
#define KUI_NATIVE_VIVA_STACK_FRAME (((uint32_t)KUI_RETAIL_RAM_END)-21u*4u)
#define KUI_NATIVE_VIVA_STACK_POOL_BEGIN UINT32_C(0x8c20b4e0)
#define KUI_NATIVE_VIVA_STACK_POOL_BYTES UINT32_C(0x00de4b20)
/* The program the change is for: its size and SHA-256. */
#define KUI_NATIVE_VIVA_STACK_IMAGE_BYTES 1581356u
#define KUI_NATIVE_VIVA_STACK_IMAGE_SHA256 \
    {0xde,0x2e,0x2d,0x76,0xfb,0x01,0xb5,0x0d,0xf1,0xb8,0x2b,0x51,0x57,0x6f,0xcb,0xad, \
     0x88,0xb3,0x26,0x64,0x48,0xa4,0x80,0x11,0x33,0x31,0x7b,0x54,0x17,0x8b,0x88,0x4c}

_Static_assert(KUI_NATIVE_VIVA_STACK_FRAME==UINT32_C(0x8cffffac),"the frame below the new r15");
_Static_assert(KUI_NATIVE_VIVA_STACK_POOL_BEGIN+KUI_NATIVE_VIVA_STACK_POOL_BYTES==UINT32_C(0x8cff0000),
    "the pool ends where the edited RAM-end literal says");

/* The relay's one added address: the frame on the new r15, only when this
 * launch's stage wrote the IP word. address is the frame in P1. */
static inline bool kui_native_viva_stack_frame_ok(uint32_t address,bool ip_edited) {
    return ip_edited && address==KUI_NATIVE_VIVA_STACK_FRAME;
}

/* Whether a program is the one the change is for. */
static inline bool kui_native_viva_stack_image(const uint8_t sha256[32],uint32_t bytes) {
    static const uint8_t viva[32]=KUI_NATIVE_VIVA_STACK_IMAGE_SHA256;
    if(bytes!=KUI_NATIVE_VIVA_STACK_IMAGE_BYTES) return false;
    uint8_t differ=0u;
    for(unsigned i=0u;i<32u;++i) differ|=(uint8_t)(sha256[i]^viva[i]);
    return !differ;
}
#endif
