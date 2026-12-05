/* SPDX-License-Identifier: GPL-3.0-only */
    .text
    .align 2
    .global __kui_stage_leftover_clear
    .set __kui_stage_leftover_clear,1
    .global _kui_stage_leftover_clear
    .type _kui_stage_leftover_clear,@function
_kui_stage_leftover_clear:
    /* docs/cdda-leftover-memory-clear.md. R4 begin, R5 end: 32-byte
     * aligned P2 addresses of the leftover memory between the program and
     * the stage, begin not above end. The loop is the accepted Smash leaf's
     * (smash_ce_return_ram_clear.S): eight word stores per 32 bytes, integer
     * registers only, no FPU state and no device register. */
    mov #0,r2
    cmp/hs r5,r4
    bt .Ldone
.Lzero:
    mov.l r2,@r4
    mov.l r2,@(4,r4)
    mov.l r2,@(8,r4)
    mov.l r2,@(12,r4)
    mov.l r2,@(16,r4)
    mov.l r2,@(20,r4)
    mov.l r2,@(24,r4)
    mov.l r2,@(28,r4)
    add #32,r4
    cmp/hs r5,r4
    bf .Lzero
.Ldone:
    rts
    nop
    .size _kui_stage_leftover_clear,.-_kui_stage_leftover_clear
