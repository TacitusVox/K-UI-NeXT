/* SPDX-License-Identifier: GPL-3.0-only */
/* Ways into the watch: the header the launch stage reads, the disc and menu
 * vectors, and the debug unit's exception through DBR. Code runs cached; all
 * data is linked at its uncached address, since a game's start-up throws the
 * cache away. */
    .section .head,"ax"
    .align 2
    .global _watch_header
_watch_header:
    .long 0x57415443,_watch_gd_entry,_watch_menu_entry,_watch_launch,__watch_code_end,__watch_end
    .text
/* R4 to R7 are the game's arguments; nothing of its own is changed. */
    .align 2
_watch_gd_entry:
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    sts.l pr,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    mov.l .Lgd,r0
    jsr @r0
    nop
    lds.l @r15+,macl
    lds.l @r15+,mach
    lds.l @r15+,pr
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    mov.l .Llaunch,r0
    mov.l @r0,r0            /* next_gd */
    jmp @r0
    nop
    .align 2
_watch_menu_entry:
    mov r4,r0
    cmp/eq #1,r0
    bt .Lpage
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    sts.l pr,@-r15
    mov.l .Lmenu,r0
    jsr @r0
    nop
    lds.l @r15+,pr
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    mov.l .Llaunch,r0
    mov.l @(4,r0),r0        /* next_menu */
    jmp @r0
    nop
.Lpage:
    bra _watch_page_entry
    mov #0,r4
/* R4: 1 when the game went to the start-up ROM by itself. Exceptions stay
 * blocked and nothing returns, so the stack starts again. */
    .align 2
    .global _watch_page_entry
_watch_page_entry:
    stc sr,r0
    mov.l .Lblock,r1
    or r1,r0
    ldc r0,sr
    mov.l .Lstack,r15
    mov.l .Lpage_body,r0
    jmp @r0
    nop
    .align 2
.Lgd: .long _watch_gd
.Lmenu: .long _watch_menu
.Llaunch: .long _watch_launch
.Lblock: .long 0x100000f0
.Lpage_body: .long _watch_page

/* R15 is free here: the processor kept the game's in SGR. */
    .align 2
    .global _watch_debug_entry
_watch_debug_entry:
    mov.l .Lstack,r15
    add #-4,r15             /* r[15], filled below */
    mov.l r14,@-r15
    mov.l r13,@-r15
    mov.l r12,@-r15
    mov.l r11,@-r15
    mov.l r10,@-r15
    mov.l r9,@-r15
    mov.l r8,@-r15
    mov.l r7,@-r15
    mov.l r6,@-r15
    mov.l r5,@-r15
    mov.l r4,@-r15
    mov.l r3,@-r15
    mov.l r2,@-r15
    mov.l r1,@-r15
    mov.l r0,@-r15
    stc sgr,r0
    mov.l r0,@(60,r15)
    sts.l pr,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    stc.l gbr,@-r15
    stc.l spc,@-r15
    stc.l ssr,@-r15
    stc.l r7_bank,@-r15
    stc.l r6_bank,@-r15
    stc.l r5_bank,@-r15
    stc.l r4_bank,@-r15
    stc.l r3_bank,@-r15
    stc.l r2_bank,@-r15
    stc.l r1_bank,@-r15
    stc.l r0_bank,@-r15
    mov.l .Lstop,r0
    jsr @r0
    mov r15,r4
    tst r0,r0
    bf .Lrom
    add #32,r15             /* the other bank was only read */
    add #12,r15             /* SSR, SPC and GBR still hold */
    lds.l @r15+,macl
    lds.l @r15+,mach
    lds.l @r15+,pr
    mov.l @r15+,r0
    mov.l @r15+,r1
    mov.l @r15+,r2
    mov.l @r15+,r3
    mov.l @r15+,r4
    mov.l @r15+,r5
    mov.l @r15+,r6
    mov.l @r15+,r7
    mov.l @r15+,r8
    mov.l @r15+,r9
    mov.l @r15+,r10
    mov.l @r15+,r11
    mov.l @r15+,r12
    mov.l @r15+,r13
    mov.l @r15+,r14
    stc sgr,r15
    rte
    nop
.Lrom:
    bra _watch_page_entry
    mov #1,r4
    .align 2
.Lstack: .long __watch_stack_top
.Lstop: .long _watch_stop

    .align 2
    .global _watch_set_dbr
_watch_set_dbr:
    mov.l .Lentry,r0
    rts
    ldc r0,dbr
/* Leave as K-UI's reader does, but with exceptions open, so that the debug
 * unit stops at the ROM's first instruction if it is still set. */
    .global _watch_to_rom
_watch_to_rom:
    stc sr,r0
    mov.l .Lopen,r1
    and r1,r0
    or #0xf0,r0
    mov.l .Lrom_start,r2
    ldc r0,sr
    jmp @r2
    nop
    .align 2
.Lentry: .long _watch_debug_entry
.Lopen: .long 0xefffffff
.Lrom_start: .long 0xa0000000
