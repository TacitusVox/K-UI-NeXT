! SPDX-License-Identifier: GPL-3.0-only
! Host prototype only. US wrapper ABI, 2 padding bytes per WAVEFORMATEX.
.set base,0x98328
.org 0x9832a-base
! Aligned final word (cbSize). r1=&wrapper[24], r4=sp+32.
mov.w @r4,r0
mov.w r0,@r1
mov #49,r0
shll8 r0
mov.w r0,@(2,r1)
.org 0x98494-base
mov.l r8,@-r15
mov.l r9,@-r15
mov.l r10,@-r15
sts.l pr,@-r15
mov r4,r8
mov r6,r10
add #-24,r15
mov.l @r8,r1
tst r1,r1
mov.l inactive,r0
bt leave
mov.l @(4,r8),r9
tst r9,r9
mov.l empty,r0
bt leave
mov.l @r9,r3
mov.l @(16,r3),r3
mov #16,r5
add r15,r5
mov #20,r6
add r15,r6
jsr @r3
mov r9,r4
tst r0,r0
mov.l failed,r0
bf leave
mov.l @(16,r15),r4
! No new OS calls. DS+116 measures hardware-bound bytes committed.
mov #116,r0
mov.l @(r0,r9),r1
sub r4,r1
extu.w r1,r1
tst r1,r1
bt skip
mov.w @(26,r8),r0
cmp/hs r0,r1
bt/s skip
mov r1,r0
mov.w r0,@(26,r8)
skip:
mov.w @(22,r8),r0
extu.w r0,r5
shll2 r4
mov.l divide,r0
jsr @r0
shll r4
mov r0,r4
mov.l divide,r0
jsr @r0
mov.l @(32,r8),r5
mov.l r0,@r10
mov #0,r0
leave:
add #24,r15
lds.l @r15+,pr
mov.l @r15+,r10
mov.l @r15+,r9
rts
mov.l @r15+,r8
.org 0x98504-base
.org 0x98648-base
failed: .long 0x0d000001
empty: .long 0x07000101
inactive: .long 0x07000102
divide: .long 0x48188
