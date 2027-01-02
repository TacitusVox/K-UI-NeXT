/* SPDX-License-Identifier: GPL-3.0-only */
/* Virtua Cop 2's music: its header and the places the game's code comes in
 * (docs/smash-vc2-music-spec.md). Every one runs privileged, as the code that
 * was called before did. */
#include "kui/vc2_music.h"
    .section .header,"aw"
    .align 5
    .global _kui_vc2_music_header
_kui_vc2_music_header:
    .long 0x314d5656                    /* KUI_VC2_MUSIC_MAGIC */
    .long __vc2_music_code_bytes
    .long __vc2_music_table_offset
    .long _kui_vc2_music_install+0x20000000
    .long 0,0,0,0

    .text
    .align 2
/* For the literal through which the game's CD driver calls the drive: every
 * argument, the return address and the stack are as the caller left them when
 * K-UI's entry is reached. It knows its callers by their return address. */
    .global _kui_vc2_music_tap
_kui_vc2_music_tap:
    sts.l pr,@-r15
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    mov.l .Lcall,r0
    jsr @r0
    mov r7,r6
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    lds.l @r15+,pr
    mov.l .Ldrive,r0
    jmp @r0
    nop
/* In the controller bridge's place of the save helper's hook: r4 its
 * argument, r5 the phase, r6 the previous mode. Before the hook's first phase
 * the card goes back, and the hook is entered as from the bridge itself. The
 * music's work follows its second. */
    .global _kui_vc2_music_wrapper
_kui_vc2_music_wrapper:
    sts.l pr,@-r15
    tst r5,r5
    bf .Lafter
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l .Lbefore,r0
    jsr @r0
    nop
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    lds.l @r15+,pr
    mov.l .Lhook,r0
    mov.l @r0,r0
    jmp @r0
    nop
.Lafter:
    mov.l .Lhook,r0
    mov.l @r0,r0
    jsr @r0
    nop
    lds.l @r15+,pr
    mov.l .Lmusic,r0
    jmp @r0
    nop
/* r4: a function without argument, on the music's own stack. */
    .global _kui_vc2_music_private
_kui_vc2_music_private:
    sts.l pr,@-r15
    mov.l r8,@-r15
    mov r15,r8
    mov.l .Lstack,r15
    jsr @r4
    nop
    mov r8,r15
    mov.l @r15+,r8
    lds.l @r15+,pr
    rts
    nop
    .align 2
.Lcall: .long _kui_vc2_music_call
.Ldrive: .long 0x8c0010f0
.Lbefore: .long _kui_vc2_music_before
.Lmusic: .long _kui_vc2_music_after
.Lhook: .long _kui_vc2_music_hook
.Lstack: .long __vc2_music_stack_top

    .section .bss.hook,"aw",@nobits
    .align 2
    .global _kui_vc2_music_hook
_kui_vc2_music_hook:
    .space 4
