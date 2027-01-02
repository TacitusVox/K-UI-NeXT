/* SPDX-License-Identifier: GPL-3.0-only */
/* uint32_t check(const uint32_t *p, uint32_t words, const uint16_t *step, const uint16_t *pair): nothing is written. */
    .text
    .balign 4
    .global _check
_check:
    mov     #0,r3
1:  mov.l   @r4+,r2
    xor     r2,r3
    extu.b  r3,r0
    mov     r3,r1
    add     r0,r0
    shlr8   r1
    mov.w   @(r0,r7),r2
    extu.b  r1,r0
    add     r0,r0
    shlr16  r3
    mov.w   @(r0,r6),r1
    xor     r1,r2
    extu.w  r2,r2
    xor     r2,r3
    extu.b  r3,r0
    mov     r3,r1
    add     r0,r0
    shlr8   r1
    mov.w   @(r0,r7),r2
    mov     r1,r0
    add     r0,r0
    mov.w   @(r0,r6),r1
    dt      r5
    xor     r2,r1
    bf.s    1b
    extu.w  r1,r3
    rts
    mov     r3,r0
