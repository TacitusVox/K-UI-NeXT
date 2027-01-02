/* SPDX-License-Identifier: GPL-3.0-only */
/* In place of the emulator's function that hands the controllers' answers
 * on, which runs with interrupts masked: the save card's answers first, on a
 * stack of our own, then that function as if it had been called itself. */
    .text
    .align 2
    .global _genesis_answers
_genesis_answers:
    sts.l pr,@-r15
    mov.l r8,@-r15
    mov r15,r8
    mov.l .Lstack,r15
    mov.l .Lafter,r0
    jsr @r0
    nop
    mov r8,r15
    mov.l @r15+,r8
    lds.l @r15+,pr
    mov.l .Loriginal,r0
    jmp @r0
    nop
    .align 2
.Lstack: .long __genesis_stack
.Lafter: .long _lean_after
.Loriginal: .long 0x8c1cc256
    .data
    .align 5
    .global _genesis_returning
    .global _genesis_returning_end
_genesis_returning:
    .incbin KUI_GENESIS_RETURN_BIN
    .align 2
_genesis_returning_end:
