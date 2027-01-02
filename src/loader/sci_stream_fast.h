/* SPDX-License-Identifier: GPL-3.0-only */
/* The faster block check of SCI3's Windows CE form (KUI_CE_FAST_CHECK,
 * docs/wince-card-stream-spec.md section 3). The block lies as the card sent
 * it (SCMR.SDIR), so nothing is turned round and nothing is written: this
 * only computes its CRC16 (0x1021, zero start), two bytes at a time.
 *
 * Two tables of 256 entries. step: one byte's remainder; pair: the
 * remainder of that byte and a zero byte behind it. The remainder is kept
 * with its two bytes exchanged, as the bytes lie in a little-endian word, so
 * the result compares with the block's CRC bytes read the same way. */
#ifndef KUI_SCI_STREAM_FAST_H
#define KUI_SCI_STREAM_FAST_H
#include "kui/target.h"
#include <stdint.h>

#define KUI_SCI_FAST_ENTRIES 512u /* step[256], then pair[256] */
#define KUI_SCI_FAST_BYTES (KUI_SCI_FAST_ENTRIES * 2u)
typedef uint32_t kui_sci_fast_word __attribute__((__may_alias__));

/* The remainder over one more byte. */
static inline uint32_t kui_sci_fast_byte(uint32_t crc, uint32_t byte) {
    uint32_t x = (crc ^ byte) & 0xffu;
    x ^= x >> 4;
    /* (x << 12) ^ (x << 5) ^ x, its two bytes exchanged */
    uint32_t y = (x << 12 ^ x << 5 ^ x) & 0xffffu;
    return (crc >> 8) ^ (y >> 8) ^ (y << 8 & 0xff00u);
}
static inline void kui_sci_fast_fill(uint16_t *step) {
    for(uint32_t i = 0; i < 256u; ++i) {
        uint32_t c = kui_sci_fast_byte(0, i);
        step[i] = (uint16_t)c;
        step[256u + i] = (uint16_t)kui_sci_fast_byte(c, 0);
    }
}
static inline uint32_t kui_sci_fast_check(const kui_sci_fast_word *p, const uint16_t *step) {
    const uint16_t *pair = step + 256;
    uint32_t words = 128u, crc = 0;
#if defined(KUI_SH_COMPILER) && !defined(KUI_SCI_CHECK_PORTABLE)
    uint32_t a, b;
    /* Loads extend the sign: extu.w cuts it off before each use. */
    __asm__("1:\n\t"
            "mov.l @%[p]+,%[a]\n\t"
            "xor   %[a],%[crc]\n\t"
            "extu.b %[crc],r0\n\t"
            "mov   %[crc],%[b]\n\t"
            "add   r0,r0\n\t"
            "shlr8 %[b]\n\t"
            "mov.w @(r0,%[pair]),%[a]\n\t"
            "extu.b %[b],r0\n\t"
            "add   r0,r0\n\t"
            "shlr16 %[crc]\n\t"
            "mov.w @(r0,%[step]),%[b]\n\t"
            "xor   %[b],%[a]\n\t"
            "extu.w %[a],%[a]\n\t"
            "xor   %[a],%[crc]\n\t"
            "extu.b %[crc],r0\n\t"
            "mov   %[crc],%[b]\n\t"
            "add   r0,r0\n\t"
            "shlr8 %[b]\n\t"
            "mov.w @(r0,%[pair]),%[a]\n\t"
            "mov   %[b],r0\n\t"
            "add   r0,r0\n\t"
            "mov.w @(r0,%[step]),%[b]\n\t"
            "dt    %[words]\n\t"
            "xor   %[a],%[b]\n\t"
            "bf.s  1b\n\t"
            "extu.w %[b],%[crc]"
            : [p] "+r"(p), [words] "+r"(words), [crc] "+r"(crc), [a] "=&r"(a), [b] "=&r"(b)
            : [step] "r"(step), [pair] "r"(pair) : "r0", "t", "memory");
#else
    while(words--) {
        uint32_t x = crc ^ *p++;
        x = (x >> 16) ^ pair[x & 0xffu] ^ step[x >> 8 & 0xffu];
        crc = (uint32_t)pair[x & 0xffu] ^ step[x >> 8];
    }
#endif
    return crc;
}
#endif
