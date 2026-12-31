/* SPDX-License-Identifier: GPL-3.0-only */
/* QVC1 replaces a single literal in the matched SC_WaitForMultiple call.
 * Normal callee returns 25 in R0. No other call to GetTimerPeriod changes. */
    .section .entry,"ax"
    .align 2
    .global _qvc_entry
_qvc_entry:
    mov #4,r0
    cmp/eq r13,r0
    bf .Lstock
    mov.l .Lcurrent,r0
    cmp/eq r11,r0
    bf .Lstock
    mov r15,r0
    and #255,r0
    add #-88,r0
    add #-128,r0
    tst r0,r0
    bf .Lstock
    sts pr,r0
    mov.l r1,@-r15
    mov.l .Lreturn,r1
    cmp/eq r1,r0
    bf .Lrestore
    mov #99,r0
    cmp/hi r0,r10
    bt .Lrestore
    tst r10,r10
    bt .Lrestore
    /* Only use the known frame. All C stack use stays on this page. */
    mov.l .Lpage,r0
    mov r15,r1
    and r0,r1
    mov.l .Lsp,r0
    cmp/eq r0,r1
    bf .Lrestore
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
    tst r0,r0
    bt .Lrestore
    mov r0,r10
    mov.l @r15+,r1
    rts
    mov #0,r0
.Lrestore:
    mov.l @r15+,r1
.Lstock:
    rts
    mov #25,r0
    .align 2
.Lcurrent: .long 0x8c155894
.Lreturn: .long 0x8c01a984
.Lpage: .long 0xfff
.Lsp: .long 0xdd4
.Lcheck: .long _qvc_check
