/* SPDX-License-Identifier: GPL-3.0-only */
/* The carry stub of docs/cdda-rogue-spear-study.md: this study's own code, not the game's. It takes the place of Ginsu
 * helpers that nothing calls (8C0106A0-8C010740). The program's own relaunch routine calls it, in place of a helper that
 * does nothing there, right before it jumps to GINXFER.BIN: r14 = GINXFER's header, and its word +10h = the address where
 * the fresh copy of RELEASE.BIN was read. The stub copies the listed places of the running program onto the fresh copy.
 * It uses r0-r7 only. With --defsym PORT62=1 the list also holds the two places of the edit that keeps the music's sound
 * port 62 free (the page's commit R4). With --defsym TV60=1 as well it holds the two places where the game picks its TV
 * picture (docs/wince-pal-60hz.md, Rogue Spear): what the running program has there, 50 or 60 Hz, goes along. */
        .section .text
        .global _carry, _list, _spare, _tail
_carry: mov.l   @(16,r14),r7    /* the fresh copy */
        mov.l   base,r0
        sub     r0,r7           /* r7 = fresh copy - running program */
        mova    _list,r0
        mov     r0,r6
next:   mov.l   @r6+,r4         /* where, in the running program */
        tst     r4,r4
        bt      done
        mov.l   @r6+,r5         /* how many words of four bytes */
        mov     r4,r1
        add     r7,r1
copy:   mov.l   @r4+,r0
        mov.l   r0,@r1
        dt      r5
        bf.s    copy
        add     #4,r1
        bra     next
        nop
done:   rts
        mov     #-1,r0          /* what the replaced helper answers here */
        .align  2
base:   .long   0x8c010000
_list:  .long   0x8c2f4278, 3   /* controller submit: the reader's jump */
        .long   0x8c2f2d6c, 1   /* completion function's address */
        .long   0x8c2f29ec, 1   /* driver initializer's address: the coherence gate */
        .long   0x8c2f6f50, 3   /* exits 0, 2 and 3: the reader's jumps */
        .long   0x8c2cfe8c, 4
        .long   0x8c24a408, 3
        .long   0x8c212bb0, 1   /* where the heap's start is taken from */
        .ifdef  PORT62
        .long   0x8c131f00, 1   /* the two searches for a free port for a looping sound */
        .long   0x8c132390, 1
        .endif
        .ifdef  TV60
        .long   0x8c212380, 1   /* the picture mode the game notes, and the one it starts the display with */
        .long   0x8c2123bc, 1
        .endif
        .long   0x8c01069c, (_tail - _carry) / 4 + 1     /* this stub's own call, the stub, the list and the spare word */
        .long   0
_spare: .long   0x8c4204e0      /* the reader's place ends 20h above; the heap starts there */
_tail:
        .end
