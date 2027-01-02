/* SPDX-License-Identifier: GPL-3.0-only */
! Prototype of the step B stub (docs/pack-quake3-background-spec.md, 3.4).
! Not built into anything. chain_check.py beside it runs it on the PC.
!
! It lies at offset 100h of the transfer file's fifth sector, in K-UI's prepared
! copy. The transfer program's first instruction becomes a branch to `start`.
! For a program it has a row for, it tells K-UI's stand-alone New reader which
! program comes next, and changes one word of that program's way out. Then it
! enters the transfer program at its offset 4, as its own first instruction would.
!
! It calls nothing, reads no disc and uses no stack. Every check that fails
! leads to `leave` with nothing changed.
!
!   r8  the sector's address         r11 the reader's region (R)
!   r9  SR to leave with             r12 R + 530h, the route's three words
!   r10 the reader's exports         r13 the parameter block, then the row

        .little
        .text
        .set    STUB, 0x100
        .set    H_STAGED, 16            ! the transfer file's header
        .set    H_SECTORS, 20
        .set    MAGIC, 16               ! in the region: four roles, then this

        .balign 4
start:
        bra     main
         nop
block:  .space  144                     ! filled by K-UI: KPH2, rows, 0, 0, four rows

main:
        stc     sr,r9
        mov     r9,r0
        or      #0xf0,r0
        mov     r0,r9
        ldc     r0,sr
        mova    here,r0
        mov.w   to_base,r1
        sub     r1,r0
        mov     r0,r8
! ---- the parameter block and the row ----
        mov.w   to_block,r13
        add     r8,r13
        mov.l   @r13+,r1
        mov.l   here,r0
        cmp/eq  r0,r1
        bf      leave
        mov.l   @r13+,r2
        mov     #5,r0
        tst     r2,r2
        bt      leave
        cmp/hs  r0,r2
        bt      leave
        add     #8,r13
        mov.w   to_header,r1
        add     r8,r1
        mov.l   @(H_STAGED,r1),r3
        mov.l   @(H_SECTORS,r1),r4
1:      mov.l   @r13,r0
        cmp/eq  r3,r0
        bf      2f
        mov.l   @(4,r13),r0
        cmp/eq  r4,r0
        bt      row
2:      dt      r2
        bf.s    1b
         add    #32,r13
        bra     leave
         nop
! ---- the reader: its exports, its region, its source words ----
row:    mov.l   exports,r0
        mov.l   @r0,r10
        bsr     low
         mov    r10,r0
        bf      leave
        mov.l   @r10,r0
        mov.l   kind,r1
        cmp/eq  r1,r0
        bf      leave
        mov.l   @(4,r10),r0
        cmp/eq  #1,r0
        bf      leave
        mov.l   @(8,r10),r0
        cmp/eq  #20,r0
        bf      leave
        mov.l   @(16,r10),r11
        bsr     low
         mov    r11,r0
        bf      leave
        mov.l   @r11,r11
        bsr     low
         mov    r11,r0
        bf      leave
        mov     r11,r0
        tst     #31,r0
        bf      leave
        mov.w   route,r12
        add     r11,r12
        bsr     low
         mov    r12,r0
        bf      leave
        mov.l   source,r7
        mov.l   @(MAGIC,r11),r0
        cmp/eq  r7,r0
        bf      leave
! ---- the next program's roles, and no route yet ----
        mov     #0,r0
        mov.l   r0,@(MAGIC,r11)         ! nothing valid while it changes
        mov.l   @(8,r13),r1
        mov.l   r1,@r11
        mov.l   @(12,r13),r1
        mov.l   r1,@(4,r11)
        mov.l   @(16,r13),r1
        mov.l   r1,@(8,r11)
        mov.l   @(20,r13),r1
        mov.l   r1,@(12,r11)
        mov.l   r0,@r12                 ! cookie
        mov.l   r1,@(4,r12)             ! default, as the original role
        mov.l   r0,@(8,r12)             ! vector base
        ocbp    @r12
        mov.l   r7,@(MAGIC,r11)
        ocbp    @r11
! ---- the way out ----
        mov.l   @(24,r13),r0
        tst     r0,r0
        bt      leave
        add     r3,r0
        tst     #3,r0
        bf      leave
        mov.l   @r0,r1
        mov.l   flag,r2
        cmp/eq  r2,r1
        bf      leave
        mov.l   r10,@r0
leave:
        mov     r8,r0
        add     #4,r0
        lds     r0,pr
        ldc     r9,sr
        jmp     @r0
         nop

! T set when r0 is a word in the reader's memory with 32 bytes of room.
low:    tst     #3,r0
        bf      9f
        mov.l   memory,r1
        sub     r1,r0
        mov.w   size,r1
        cmp/hs  r0,r1
9:      rts
         nop

        .balign 4
here:   .ascii  "KPH2"
exports:        .long   0x8c004024      ! the reader's word with its exports' address
kind:           .long   0x4b535231
source:         .long   0x53524431
flag:           .long   0x8c0080fc
memory:         .long   0x8c004000
to_base:        .word   here-start+STUB
to_block:       .word   block-start+STUB
to_header:      .word   -0x2000
route:          .word   0x530
size:           .word   0x4000-32
        .balign 4
