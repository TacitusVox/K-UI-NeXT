/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/startup-fixes-every-reader.md: the leftover clear's leaf for recipes
 * that link no object of their own for it. The same instructions as
 * stage_leftover_clear.S (docs/cdda-leftover-memory-clear.md): R4 begin,
 * R5 end, 32-byte aligned P2 addresses, eight word stores per 32 bytes,
 * integer registers only. tests/test_stage_leftover_clear.py executes the
 * linked bytes of either form. */
__asm__(
    "    .text\n"
    "    .align 2\n"
    "    .global __kui_stage_leftover_clear\n"
    "    .set __kui_stage_leftover_clear,1\n"
    "    .global _kui_stage_leftover_clear\n"
    "    .type _kui_stage_leftover_clear,@function\n"
    "_kui_stage_leftover_clear:\n"
    "    mov #0,r2\n"
    "    cmp/hs r5,r4\n"
    "    bt 2f\n"
    "1:\n"
    "    mov.l r2,@r4\n"
    "    mov.l r2,@(4,r4)\n"
    "    mov.l r2,@(8,r4)\n"
    "    mov.l r2,@(12,r4)\n"
    "    mov.l r2,@(16,r4)\n"
    "    mov.l r2,@(20,r4)\n"
    "    mov.l r2,@(24,r4)\n"
    "    mov.l r2,@(28,r4)\n"
    "    add #32,r4\n"
    "    cmp/hs r5,r4\n"
    "    bf 1b\n"
    "2:\n"
    "    rts\n"
    "    nop\n"
    "    .size _kui_stage_leftover_clear,.-_kui_stage_leftover_clear\n");
