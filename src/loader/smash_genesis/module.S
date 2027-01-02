/* SPDX-License-Identifier: GPL-3.0-only */
/* retail-smash-native-menu.kui: K-UI's own start of Smash Pack's Genesis
 * games (docs/smash-genesis-start-spec.md). The menu's module reads it to
 * 8cc00000 and enters it through P2. K-UI knows it by the fields of its other
 * game modules, and fills the map, the card profile and the card record. */
#include "kui/smash_genesis.h"
#include "kui/smash_card_session.h"
    .section .module,"awx"
    .align 5
    .global _genesis_module
_genesis_module:
    mov.l .Lstack,r15
    /* Write the operand cache back and empty it, then K-UI's own setting. */
    mov.l .Larray,r0
    mov #0,r1
    mov.w .Llines,r2
1:  mov.l r1,@r0
    dt r2
    bf/s 1b
    add #32,r0
    mov.l .Lccr,r0
    mov.l .Lcache,r1
    mov.l r1,@r0
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    mov.l .Lbss,r0
    mov.l .Lbss_end,r1
    mov #0,r2
2:  mov.l r2,@r0
    add #4,r0
    cmp/hs r1,r0
    bf 2b
    mov.l .Lmain,r0
    jmp @r0
    nop
.Llines: .word 512
    .align 2
.Lstack: .long __genesis_module_stack
.Larray: .long 0xf4000000
.Lccr: .long 0xff00001c
.Lcache: .long 0x90d
.Lbss: .long __genesis_bss
.Lbss_end: .long __genesis_bss_end
.Lmain: .long _genesis_main
    .org 0x100
    .ascii "KUIRBT01"
    .long 1,64,0x1000,0x1000,0x8ce00000,__genesis_blob_bytes,0x8ce00000
    .long 0x8c010000,0xc00000,0x8cff0000,0x2000,0x8c004000,0x8c007800,0
    .org KUI_SMASH_GENESIS_CAP_OFFSET
    .long KUI_SMASH_GENESIS_CAP0,KUI_SMASH_GENESIS_CAP1,1,16
    .org KUI_SMASH_GENESIS_LAUNCH_OFFSET
    .global _genesis_launch
_genesis_launch:
    .long KUI_SMASH_GENESIS_CAP0,KUI_SMASH_GENESIS_CAP1,1,KUI_SMASH_GENESIS_LAUNCH_BYTES
    .org KUI_SMASH_CARD_RECEIPT_OFFSET
    .global _genesis_receipt
_genesis_receipt:
    .long 0x5349554b,0x32305243,KUI_SMASH_CARD_RECEIPT_VERSION,KUI_SMASH_CARD_RECEIPT_BYTES
    .org 0x1000
    .global _genesis_map
_genesis_map:
    .org 0x2000

    .section .rodata.genesis_records,"a"
    .align 2
/* K-UI looks for these. The module does not read them: what they once held
 * it takes from the menu's module, which stays in memory. */
    .long 0x5349554b,0x31554e4d,1,304,0,0,0,0
    .zero 272
    .long 0x5349554b,0x3154524d,1,368
    .zero 352
    .long 0x5349554b,0x314d4954,1,992
    .zero 976
    .long 0x5349554b,0x31444956,1,80
    .zero 64
    .align 5
    .global _genesis_profile
_genesis_profile:
    .incbin KUI_GENESIS_PROFILE_BIN
    .align 5
    .global _genesis_companion_image
    .global _genesis_companion_image_end
_genesis_companion_image:
    .incbin KUI_GENESIS_COMPANION_BIN
    .align 2
_genesis_companion_image_end:
