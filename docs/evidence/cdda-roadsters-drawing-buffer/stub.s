! SPDX-License-Identifier: GPL-3.0-only
! Call one routine with its argument, its own stack and faults blocked; the two marked words are filled in by over.py.
    .section .text
    .globl start
start:
    mov.l 1f,r15
    mov.l 2f,r4
    mov.l 3f,r5
    mov.l 4f,r0
    mov.l 5f,r1
    ldc r1,sr
    nop
    jsr @r0
    nop
done: bra done
    nop
    .align 2
1:  .long 0x8c427f00
2:  .long 0x11111111
3:  .long 0x8c427f40
4:  .long 0x22222222
5:  .long 0x700000f0
