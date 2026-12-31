/* SPDX-License-Identifier: GPL-3.0-only */
/* QVC2 replaces a single literal in the matched SC_WaitForMultiple call.
 * Normal callee returns 25 in R0. No other call to GetTimerPeriod changes. */
    .section .entry,"ax"
    .align 2
    .global _qvc_entry
_qvc_entry:
    bra .Lwait
    nop
    bra .Ltick
    nop
.Lwait:
    mov #4,r0
    cmp/eq r13,r0
    bf .Lstock
    mov.l .Lcurrent,r0
    cmp/eq r11,r0
    bf .Lstock
    sts pr,r0
    mov.l r1,@-r15
    mov.l .Lreturn,r1
    cmp/eq r1,r0
    bf .Lrestore
    mov.l .Llog,r0
    mov.l @(4,r0),r1
    add #1,r1
    mov.l r1,@(4,r0)
    /* Only use the known frame. All C stack use stays on this page. */
    mov.l .Lpage,r0
    mov r15,r1
    and r0,r1
    mov.l .Lsp,r0
    cmp/eq r0,r1
    bf .Lrestore
    mov.l .Llog,r0
    mov.l @(8,r0),r1
    add #1,r1
    mov.l r1,@(8,r0)
    mov.l r2,@-r15
    mov.l r3,@-r15
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    sts.l pr,@-r15
    mov r15,r4
    add #40,r4
    mov.l .Lcheck,r0
    jsr @r0
    mov r10,r5
    lds.l @r15+,pr
    lds.l @r15+,macl
    lds.l @r15+,mach
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    mov.l @r15+,r3
    mov.l @r15+,r2
.Lrestore:
    mov.l @r15+,r1
.Lstock:
    rts
    mov #25,r0
    .align 2
.Llog: .long 0x8cf902c0
.Lcurrent: .long 0x8c155894
.Lreturn: .long 0x8c01a984
.Lpage: .long 0xfff
.Lsp: .long 0xdd4
.Lcheck: .long _qvc_check
    /* Only the kernel API table is redirected. Other internal uses of
     * GetTickCount remain original. Tail-call the getter for every stack
     * except the observed decoder stack at the actual CE API dispatcher.
     * The dispatcher consumes R0 only. No C stack is used on other pages. */
.Ltick:
    mov r15,r0
    and #255,r0
    cmp/eq #4,r0
    bf .Lpass
    mov.l r1,@-r15
    mov.l .Lmask,r0
    and r15,r0
    mov.l .Lexpected,r1
    cmp/eq r1,r0
    bf .Lpop
    sts pr,r0
    mov.l .Ldispatch,r1
    cmp/eq r1,r0
.Lpop:
    mov.l @r15+,r1
    bf .Lpass
    sts.l pr,@-r15
    mov.l .Loriginal,r0
    jsr @r0
    nop
    mov r0,r4
    mov r9,r5
    mov r15,r6
    add #4,r6
    mov.l .Lprobe,r0
    jsr @r0
    mov.l r4,@-r15
    mov.l @r15+,r0
    lds.l @r15+,pr
    rts
    nop
.Lpass:
    mov.l .Loriginal,r0
    jmp @r0
    nop
    .align 2
.Loriginal: .long 0x8c02cc40
.Lmask: .long 0xfe000fff
.Lexpected: .long 0x0c000b00
.Ldispatch: .long 0x8c012276
.Lprobe: .long _qvc_tick
