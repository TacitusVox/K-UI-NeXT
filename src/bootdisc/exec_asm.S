/* SPDX-License-Identifier: GPL-3.0-only */
/* The hand-over's trampoline (docs/boot-disc-plan.md 2.6). kui_boot_exec()
 * in exec.c copies these words to its stack, fills in the six values at the
 * end and enters the copy through its uncached address. Nothing here is
 * linked to an address: every place the code goes to is one of the values.
 *
 * KallistiOS's own trampoline switches both caches off and then copies, so
 * every instruction and every word comes from memory: 135 ms per MiB on the
 * console. Here the copy runs with the caches on, source read through the
 * cache: 19.8 ms per MiB (both 25 December 2026). */

    .globl  _kui_boot_exec_template
    .globl  _kui_boot_exec_template_loop
    .globl  _kui_boot_exec_template_tail
    .globl  _kui_boot_exec_template_values
    .globl  _kui_boot_exec_template_end

    .text
    .align  2
_kui_boot_exec_template:
    /* Uncached. Write 0 to each of the 512 entries of the operand cache's
     * address array: a line that was changed is first written to memory,
     * then marked empty. The same loop as the disc's starter
     * (src/bootstage/stage1_entry.S). After it nothing waits in the cache:
     * not the last bytes of the image, not the saved return address, and no
     * line of this program's own data that could later land on the copy. */
    mov.l   .Larray,r0
    mov.l   .Llines,r1
    mov     #0,r2
1:  mov.l   r2,@r0
    dt      r1
    bf/s    1b
    add     #32,r0
    /* Both caches on and emptied; a write through the cache also goes to
     * memory at once (the mode the starter runs in). */
    mov.l   .Lccr,r0
    mov.l   .Lccr_copy,r1
    mov.l   r1,@r0
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    mov.l   .Lsrc,r0
    mov.l   .Ldst,r1
    mov.l   .Lcount,r2
    mov.l   .Lloop,r3
    jmp     @r3
    nop
    .align  2
_kui_boot_exec_template_loop:
    /* Cached. KallistiOS's copy loop, instruction for instruction: the
     * source through the cache, the destination through its uncached
     * address. It runs forward and the destination lies below the source. */
2:  mov.l   @r0+,r3
    mov.l   r3,@r1
    add     #-1,r2
    cmp/pl  r2
    bt.s    2b
    add     #4,r1
    mov.l   .Ltail,r0
    jmp     @r0
    nop
    .align  2
_kui_boot_exec_template_tail:
    /* Uncached. Both caches off and emptied, as KallistiOS hands over. */
    mov.l   .Lccr,r0
    mov.l   .Lccr_off,r1
    mov.l   r1,@r0
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    /* The stack pointer and return address this program was started with,
     * then the new program: the end of KallistiOS's trampoline. */
    mov.l   .Loldstack,r15
    lds.l   @r15+,pr
    mov.l   .Ldst,r1
    jmp     @r1
    nop

    .align  2
_kui_boot_exec_template_values:
.Lsrc:      .long 0             /* the image, at its cached address */
.Ldst:      .long 0             /* 0xac010000 */
.Lcount:    .long 0             /* 32-bit words */
.Loldstack: .long 0             /* _arch_old_stack */
.Lloop:     .long 0             /* the copy loop in the copy, cached address */
.Ltail:     .long 0             /* the tail in the copy, uncached address */
.Larray:    .long 0xf4000000
.Llines:    .long 512
.Lccr:      .long 0xff00001c
.Lccr_copy: .long 0x0000090b
.Lccr_off:  .long 0x00000808
_kui_boot_exec_template_end:
