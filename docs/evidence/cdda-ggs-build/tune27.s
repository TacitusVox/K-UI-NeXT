! SPDX-License-Identifier: GPL-3.0-only
! The sample disc's tune loader from 8C06CE0A to 8C06CE54, written anew: tune 27 (the versus screen) goes through the game's
! own heap while the heap holds nothing, and the heap's own start runs again; tunes 23, 24 load where they did.
! In: r13 the tune's number, r15 the names (one pointer for each number). It is assembled for its place (org 8C06CE0A).
        .org 0xce0a
        mov.l   buffer23,r14
        mov     r13,r0
        cmp/eq  #23,r0
        bt      load
        mov.l   buffer24,r14
        cmp/eq  #27,r0
        bf      load
        mov.l   heap,r14
        mov.l   @(8,r14),r0
        tst     r0,r0
        bf      done
        add     #32,r14
load:   mov     r13,r4
        shll2   r4
        add     r15,r4
        mov     r14,r5
        mov.l   loader,r2
        jsr     @r2
        mov.l   @r4,r4
        mov.l   upload,r3
        mov     #7,r5
        jsr     @r3
        mov     r14,r4
        mov     r13,r0
        cmp/eq  #27,r0
        bf      done
        mov.l   heap,r4
        mov     #23,r5
        mov.l   heapstart,r3
        jsr     @r3
        shll16  r5
        bra     done
        nop
        .org 0xce4c
heapstart: .long 0x8c024bcc
        nop
        nop
done:
        .org 0xced4
buffer23: .long 0
buffer24: .long 0
loader: .long 0
upload: .long 0
heap:   .long 0x0c190000
