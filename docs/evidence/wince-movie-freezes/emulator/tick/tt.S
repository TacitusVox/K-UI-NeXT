    .section .entry,"ax"
    .align 2
    .global _boot,_menu
! the timer's handler for one interrupt: the real attend, then CE's own
_boot:
    mov.l sp1,r0
    mov.l r15,@r0
    mov.l sp2,r15
    mov.l r4,@-r15
    mov.l r5,@-r15
    mov.l r6,@-r15
    mov.l r7,@-r15
    sts.l pr,@-r15
    sts.l mach,@-r15
    sts.l macl,@-r15
    mov.l f,r0
    jsr @r0
    nop
    lds.l @r15+,macl
    lds.l @r15+,mach
    lds.l @r15+,pr
    mov.l @r15+,r7
    mov.l @r15+,r6
    mov.l @r15+,r5
    mov.l @r15+,r4
    mov.l sp1,r0
    mov.l @r0,r15
    mov.l o,r1
    mov.l @r1,r1
    jmp @r1
    nop
_menu:
    mov r4,r0
    cmp/eq #1,r0
    mov.l sp2,r15
    mov.l g,r0
    jmp @r0
    nop
    .align 2
sp1: .long _saved
sp2: .long _stk+1024
f: .long _boot_c
o: .long _was
g: .long _menu_c
