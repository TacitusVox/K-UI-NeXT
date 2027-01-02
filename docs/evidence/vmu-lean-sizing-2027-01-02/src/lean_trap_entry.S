/* SPDX-License-Identifier: GPL-3.0-only */
/* DRAFT FOR SIZE ONLY, never run. Entry through DBR with SR.BL set. Keeps the
 * interrupted state on the game's stack, works on a private stack with
 * interrupts masked and exceptions open again, and returns with RTE. */
    .text
    .align 2
    .global _lean_trap_entry
    .type _lean_trap_entry,@function
_lean_trap_entry:
    mov.l r0,@-r15
    mov.l r1,@-r15
    mov.l r2,@-r15
    mov.l r3,@-r15
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    sts.l pr,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    stc.l gbr,@-r15
    stc.l spc,@-r15
    stc.l ssr,@-r15
    mov r15,r5
    stc spc,r4
    mov.l .Lstack,r15
    mov.l r5,@-r15
    stc sr,r0
    mov.l .Lopen,r1
    and r1,r0
    or #0xf0,r0
    ldc r0,sr
    mov.l .Lvisit,r0
    jsr @r0
    nop
    stc sr,r0
    mov.l .Lblock,r1
    or r1,r0
    ldc r0,sr
    mov.l @r15,r15
    ldc.l @r15+,ssr
    ldc.l @r15+,spc
    ldc.l @r15+,gbr
    lds.l @r15+,macl
    lds.l @r15+,mach
    lds.l @r15+,pr
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    mov.l @r15+,r3
    mov.l @r15+,r2
    mov.l @r15+,r1
    mov.l @r15+,r0
    rte
    nop
    .align 2
.Lstack: .long __lean_stack_top
.Lvisit: .long _lean_trap
.Lopen: .long 0xefffffff
.Lblock: .long 0x10000000
