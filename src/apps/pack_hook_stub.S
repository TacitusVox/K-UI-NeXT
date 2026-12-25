/* SPDX-License-Identifier: GPL-3.0-only */
! The pack-disc hand-over stub (docs/pack-hook-proof-spec.md, section 3).
!
! It lies at offset 100h of the transfer file's fifth sector, which K-UI's
! disc map serves from a prepared copy. The transfer program's first
! instruction becomes a branch to `start`. The stub reads the spare sectors
! through whichever reader answers at 8C0000BC, compares every word with the
! pattern, and then enters the transfer program at its offset 4 as its own
! first instruction would: PR and SR the same, every other register free.
!
! Position-independent: it finds the sector from the program counter and
! holds no address of its own. Integer instructions only; no multiply (MACH
! and MACL stay as they were), no FPU, no bank change, no rte.
! tools/make_pack_hook_stub.py turns this file into pack_hook_stub.inc.
!
! Registers that live across the calls (the reader keeps r8 to r14):
!   r8  the sector's address (base)
!   r9  SR as at entry
!   r10 n, the sectors the test covers
!   r11 the token of the read in hand
!   r12 the request parameters at 700h; the status words follow at 710h
!   r13 the parameter block at 104h
!   r14 which read is in hand (1 or 2)

        .little
        .text

        .set    STUB, 0x100             ! `start` in the sector
        .set    PARAMS, 0x700
        .set    STATUS, 0x710
        .set    STACK_END, 0x800

        .set    P_MAGIC, 0              ! the parameter block, in bytes
        .set    P_FAD, 4
        .set    P_COUNT, 8
        .set    P_SEED, 12
        .set    P_FLAGS, 16
        .set    P_FLASH, 20
        .set    P_ROUNDS, 24

        .set    H_STAGED, 16            ! the transfer file's header
        .set    H_SECTORS, 20

        .balign 4
start:
        bra     main
         nop
block:  .space  32                      ! filled by K-UI

! ---- 1, 2: mask interrupts, find the sector, take the stack ----
        .balign 4
main:
        stc     sr,r9
        mov     r9,r0
        or      #0xf0,r0
        ldc     r0,sr
        mova    here,r0
        mov.w   to_base,r1
        sub     r1,r0
        mov     r0,r8
        mov.w   to_params,r12
        mov     r8,r13
        add     r8,r12
        mov.w   to_block,r1
        add     r1,r13
        mov.w   to_stack,r15
        add     r8,r15
        mov     #0,r10                  ! no sectors covered yet

! ---- 3: the parameter block ----
        mov.l   @(P_MAGIC,r13),r5
        mov.l   magic,r0
        cmp/eq  r0,r5
        bt.s    1f
         mov    #1,r4
        bra     page
         mov    #0,r6
1:

! ---- 4: n, the smaller of N and the next program's sectors ----
        bsr     header
         nop
        mov.l   @(H_SECTORS,r1),r6
        mov.l   @(P_COUNT,r13),r10
        cmp/hi  r6,r10
        bf      2f
        mov     r6,r10
2:      tst     r10,r10
        bt      finish

! ---- 5: the staged program and the transfer file lie above the test ----
        mov     r10,r2
        shll8   r2
        shll2   r2
        shll    r2
        mov.l   area,r0
        add     r0,r2                   ! the end of the test
        mov.l   @(H_STAGED,r1),r5
        cmp/hs  r2,r5
        bf      3f
        cmp/hs  r2,r1
        bt      4f
3:      bra     page                    ! r5 where it is staged, r6 its sectors
         mov    #6,r4

! ---- 6: two reads ----
4:      bsr     init
         nop
        mov     #1,r14
        mov.l   @(P_FAD,r13),r4
        mov     #1,r5
        mov.l   area,r6
        bsr     read
         nop
        mov     r10,r5
        add     #-1,r5
        tst     r5,r5
        bt      5f
        mov     #2,r14
        mov.l   @(P_FAD,r13),r4
        add     #1,r4
        mov.l   area,r6
        mov.w   sector,r0
        bsr     read
         add    r0,r6
5:

! ---- 7: compare every word ----
        mov.l   area,r1
        mov     r10,r2
        shll8   r2
        shll    r2                      ! 512 words a sector
        mov.l   @(P_SEED,r13),r3
        mov.l   step,r7
6:      mov.l   @r1+,r6
        cmp/eq  r3,r6
        bf      7f
        dt      r2
        bf.s    6b
         add    r7,r3
        bra     finish
         nop
7:      mov     r1,r5
        add     #-4,r5
        mov.l   area,r0
        sub     r0,r5
        bra     page                    ! r5 the byte offset, r6 the word found
         mov    #5,r4

! ---- 8: stop mode ends on the pass page ----
finish:
        mov.l   @(P_FLAGS,r13),r0
        tst     #1,r0
        bt      flash
        bsr     header
         nop
        mov.l   @(H_SECTORS,r1),r5
        mov.l   @(H_STAGED,r1),r6
        bra     page
         mov    #0,r4

! ---- 9: pass mode flashes the border colour ----
flash:
        mov.l   @(P_FLASH,r13),r5
        tst     r5,r5
        bt      leave
        mov.l   border,r1
        mov.l   video,r2
        mov.l   @r1,r3
        mov.l   @r2,r4
        mov.l   green,r0
        mov.l   r0,@r1
        mov     r4,r0
        or      #8,r0                   ! blank the picture
        mov.l   r0,@r2
8:      dt      r5
        bf      8b
        mov.l   r4,@r2
        mov.l   r3,@r1

! ---- 10: on into the transfer program, from its offset 4 ----
leave:
        mov     r8,r0
        add     #4,r0
        lds     r0,pr
        ldc     r9,sr
        jmp     @r0
         nop

! The transfer file's header, in r1. Changes nothing else.
header:
        mov.w   to_header,r1
        rts
         add    r8,r1

! One call of the reader: r7 the function, r4 and r5 its arguments. The
! caller's bsr set PR, so the reader returns there with its result in r0.
init:
        mov     #3,r7
        mov     #0,r4
        mov     #0,r5
gd:
        mov.l   entry,r0
        mov.l   @r0,r0
        jmp     @r0
         mov    #0,r6

! Read r5 sectors from FAD r4 to r6, or end on a page.
read:
        sts.l   pr,@-r15
        mov.l   r4,@r12
        mov.l   r5,@(4,r12)
        mov.l   r6,@(8,r12)
        mov     #0,r0
        mov.l   r0,@(12,r12)
        mov     #17,r4
        mov     r12,r5
        bsr     gd
         mov    #0,r7
        cmp/pl  r0
        bt.s    1f
         mov    r0,r5
        mov     r14,r6                  ! not accepted: the result, which read
        bra     page
         mov    #2,r4
1:      mov     r0,r11
        mov.l   @(P_ROUNDS,r13),r0
        mov.l   r0,@-r15
2:      mov     #0,r4
        mov     #0,r5
        bsr     gd                      ! EXEC
         mov    #2,r7
        mov     r11,r4
        mov     r12,r5
        add     #(STATUS-PARAMS),r5
        bsr     gd                      ! CHECK
         mov    #1,r7
        cmp/eq  #2,r0
        bt      4f
        cmp/eq  #1,r0
        bf      3f
        mov.l   @r15,r1
        dt      r1
        bf.s    2b
         mov.l  r1,@r15
        mov     r0,r5                   ! out of rounds: the result, the bytes
        mov.l   @(STATUS-PARAMS+8,r12),r6
        bra     page
         mov    #4,r4
3:      mov     r0,r5                   ! ended as failed: the result, the error
        mov.l   @(STATUS-PARAMS+4,r12),r6
        bra     page
         mov    #3,r4
4:      add     #4,r15
        lds.l   @r15+,pr
        rts
         nop

! Show the reader's stop page with the code r4 and the details r5 and r6,
! by a read request it always refuses. Does not return.
page:
        mov     r4,r14
        mov     r5,r13
        bsr     init
         mov    r6,r11
        mov     r8,r0
        shlr16  r0
        shll8   r0
        or      r14,r0
        shll8   r0
        or      r10,r0                  ! bbbbccnn
        mov.w   first_fad,r1            ! the page takes 150 off again
        add     r1,r0
        mov.l   r0,@r12
        mov.l   r13,@(4,r12)
        mov.l   r11,@(8,r12)
        mov     #1,r0
        mov.l   r0,@(12,r12)
        mov     #17,r4
        mov     r12,r5
        bsr     gd
         mov    #0,r7
! It returned, so this reader has no such page: a colour that stays.
        mov.l   green,r0
        tst     r14,r14
        bt      1f
        mov.l   red,r0
1:      mov.l   border,r1
        mov.l   r0,@r1
        mov.l   video,r1
        mov.l   @r1,r0
        or      #8,r0
        mov.l   r0,@r1
2:      bra     2b
         nop

        .balign 4
here:                                   ! mova's place, `to_base` past the sector
magic:  .ascii  "KPH1"
area:   .long   0x8c010000              ! the test, where the copy will go
step:   .long   0x9e3779b1
entry:  .long   0x8c0000bc
border: .long   0xa05f8040
video:  .long   0xa05f80e8
green:  .long   0x0000ff00
red:    .long   0x00ff0000
to_base:        .word   here-start+STUB
to_params:      .word   PARAMS
to_block:       .word   block-start+STUB
to_stack:       .word   STACK_END
to_header:      .word   -0x2000
sector:         .word   2048
first_fad:      .word   150
        .balign 4
stub_end:
