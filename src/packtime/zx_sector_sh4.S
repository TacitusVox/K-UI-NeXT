/* SPDX-License-Identifier: GPL-3.0-only */
/* int kui_zx_unpack(const uint8_t *in, uint32_t bytes, uint8_t *out, uint32_t room)
 *
 * The block format is in zx_sector.c. One control bit at a time; r7 holds the
 * bits still to come above a marker bit, so a refill needs no counter. Every
 * count is checked against the room left before a copy. The input is checked
 * at every refill and after every match: at most one byte past it is read. */
 .little
 .text
 .align 5
 .global _kui_zx_unpack
 .type _kui_zx_unpack,@function
#ifdef KUI_ZX_LINUX_TEST
 .global kui_zx_unpack
kui_zx_unpack:
#endif
_kui_zx_unpack:
 mov.l r8,@-r15
 mov.l r9,@-r15
 mov.l r10,@-r15
 mov.l r11,@-r15
 mov.l r12,@-r15
 mov.l r13,@-r15
 mov r4,r11
 add r5,r11          ! r11 = input end
 mov r6,r5           ! r5 = out
 mov r6,r10          ! r10 = out start
 mov r6,r12
 add r7,r12          ! r12 = out end
 mov #1,r9
 rotr r9             ! r9 = 0x80000000
 mov r9,r7           ! bits empty
 mov #1,r8           ! offset 1
 mov.l k23,r13       ! 0x00800000
 .macro BIT bad       ! T = next bit
 cmp/eq r9,r7
 bf/s 1f
 shll r7
 cmp/hs r11,r4        ! input used up?
 bt \bad
 mov.b @r4+,r7
 shll16 r7
 shll8 r7
 or r13,r7
 shll r7
1:
 .endm
 .macro GAM bad       ! r2 = value (r2 preset to 1)
2: BIT \bad
 bt 3f
 BIT \bad
 bra 2b
 rotcl r2
3:
 .endm
 bra lits
 nop
biglit:              ! source r4, dest r5
 mov r4,r1
 add r2,r4           ! input advances now
 mov r1,r0
 xor r5,r0
 tst #3,r0
 bf 8f
7: mov r5,r0
 tst #3,r0
 bt 9f
 mov.b @r1+,r3
 add #-1,r2
 mov.b r3,@r5
 bra 7b
 add #1,r5
9: mov.l @r1+,r3
 add #-8,r2
 mov.l @r1+,r0
 mov.l r3,@r5
 mov.l r0,@(4,r5)
 add #8,r5
 mov #8,r3
 cmp/hs r3,r2
 bt 9b
 bra 10f
 tst r2,r2
8: mov.b @r1+,r3
 add #-2,r2
 mov.b @r1+,r0
 mov.b r3,@r5
 mov.b r0,@(1,r5)
 add #2,r5
 mov #2,r3
 cmp/hs r3,r2
 bt 8b
 tst r2,r2
10: bt litend
11: mov.b @r1+,r3
 dt r2
 mov.b r3,@r5
 bf/s 11b
 add #1,r5
 bra litend
 nop
full:
 bra done
 nop
early:
 bra out
 mov #-1,r0
lits:
 mov #1,r2
 GAM early
 mov r12,r0
 sub r5,r0           ! room
 cmp/hi r0,r2
 bt early
 tst r2,r2           ! a number of 33 bits or more can wrap to 0
 bt early
 mov r11,r0
 sub r4,r0
 cmp/hi r0,r2
 bt early
 ! copy r2 literals from r4 to r5
 mov r5,r0
 sub r4,r0           ! r0 = dst-src, store at @(r0,r4) before increment
 add #-1,r0          ! after one increment
 mov #16,r1
 cmp/hs r1,r2
 bt biglit
litl:
 mov.b @r4+,r3
 dt r2
 bf/s litl
 mov.b r3,@(r0,r4)
 mov r4,r5
 add r0,r5
 add #1,r5
litend:
 cmp/hs r12,r5
 bt full
 BIT early
 bt newoff
 mov #1,r2
 GAM fail            ! repeat offset, length r2
match:
 mov r5,r0
 sub r10,r0
 cmp/hi r0,r8        ! offset > produced ?
 bt fail
 mov r12,r0
 sub r5,r0
 cmp/hi r0,r2
 bt fail
 tst r2,r2
 bt fail
 mov r5,r1
 sub r8,r1           ! source
 mov #16,r0
 cmp/hs r0,r2
 bt bigm
ml:
 mov.b @r1+,r3
 dt r2
 mov.b r3,@r5
 bf/s ml
 add #1,r5
mend:
 cmp/hs r12,r5
 bt done
 cmp/hi r11,r4
 bt fail
 BIT fail
 bf lits
newoff:
 mov #1,r2
 GAM fail
 mov r2,r8
 add #-1,r8
 shll8 r8
 shlr r8             ! (msb-1)<<7
 mov.b @r4+,r0
 extu.b r0,r0
 shlr r0             ! T = first length bit
 add r0,r8
 add #1,r8           ! keeps T
 bt/s match
 mov #2,r2           ! delay: length 2 when gamma is 1
 mov #1,r2
4: BIT fail
 rotcl r2
 BIT fail
 bf 4b
 bra match
 add #1,r2
done:
 cmp/hi r11,r4
 bt fail
 mov r5,r0
 sub r10,r0
out:
 mov.l @r15+,r13
 mov.l @r15+,r12
 mov.l @r15+,r11
 mov.l @r15+,r10
 mov.l @r15+,r9
 rts
 mov.l @r15+,r8
fail:
 bra out
 mov #-1,r0
bigm:                ! 16 or more bytes, source r1
 mov #8,r0
 cmp/hs r0,r8
 bf ml               ! short distance: byte loop
 mov r1,r0
 xor r5,r0
 tst #3,r0
 bf bm1
5: mov r5,r0
 tst #3,r0
 bt 6f
 mov.b @r1+,r3
 add #-1,r2
 mov.b r3,@r5
 bra 5b
 add #1,r5
6: mov.l @r1+,r3
 add #-8,r2
 mov.l @r1+,r0
 mov.l r3,@r5
 mov.l r0,@(4,r5)
 add #8,r5
 mov #8,r3
 cmp/hs r3,r2
 bt 6b
 tst r2,r2
 bt mend
 bra ml
 nop
bm1:
 mov.b @r1+,r3
 add #-2,r2
 mov.b @r1+,r0
 mov.b r3,@r5
 mov.b r0,@(1,r5)
 add #2,r5
 mov #2,r3
 cmp/hs r3,r2
 bt bm1
 tst r2,r2
 bt mend
 bra ml
 nop
 .align 2
k23: .long 0x00800000
 .size _kui_zx_unpack,.-_kui_zx_unpack
