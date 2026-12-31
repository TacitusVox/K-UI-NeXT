! SPDX-License-Identifier: GPL-3.0-only
! Fast zero detection for aligned groups of four movie bytes.
! r4 is zero on initial entry and after the classifier rejects a code.
! The scanner checks for five bytes remaining and never consumes an
! extra byte beyond the same final scan position as the byte scanner.
.text
.balign 2
scan:
  mov r8,r0
  tst #3,r0
  bf.s bytes
  mov #-4,r0
  add r10,r0
word:
  cmp/hi r8,r0
  bf bytes
  mov.l @r8+,r5
  cmp/str r4,r5
  bf word
  add #-4,r8
bytes:
  mov.b @r8+,r5
  tst r5,r5
  bt.s one_zero
  cmp/hi r8,r10
test:
  bt scan
  bra eof
  nop
one_zero:
  bf eof
  mov.b @r8+,r5
  tst r5,r5
  bf.s test
  cmp/hi r8,r10
two_zeros:
  bf eof
  mov.b @r8+,r0
  tst r0,r0
  bt.s two_zeros
  cmp/hi r8,r10
  bf eof
  cmp/eq #1,r0
  bf scan
  bra classify
  mov.b @r8+,r5
  .set classify,scan+66
  .set eof,scan+88
