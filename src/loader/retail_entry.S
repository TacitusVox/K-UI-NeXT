/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/retail_loader_layout.h"
#include "kui/smash_card_session.h"
#if KUI_VMU_MAPLE_OBSERVE && KUI_VMU_READONLY_PROOF == 4
#include "kui/vmu_maple_observe_profile.h"
#endif
#if KUI_WINCE_CDDA_KERNEL_RECORD
/* The selected sound group's kernel record: Armada's group, Bust-A-Move 4's,
 * Worms Armageddon's or World Party's. */
#if KUI_WINCE_CDDA_ARMADA_GROUP
#include "kui/wince_cdda_armada_kernels.h"
#define KUI_CDK_PROFILE KUI_WINCE_CDDA_ARMADA_PROFILE
#define KUI_CDK_KERNEL_BYTES KUI_WINCE_CDDA_ARMADA_KERNEL_BYTES
#define KUI_CDK_POOL_BEGIN KUI_WINCE_CDDA_ARMADA_POOL_BEGIN
#define KUI_CDK_SHA256_BYTES KUI_WINCE_CDDA_ARMADA_SHA256_BYTES
#elif KUI_WINCE_CDDA_BAM4
#include "kui/wince_cdda_bam4_kernels.h"
#define KUI_CDK_PROFILE KUI_WINCE_CDDA_BAM4_PROFILE
#define KUI_CDK_KERNEL_BYTES KUI_WINCE_CDDA_BAM4_KERNEL_BYTES
#define KUI_CDK_POOL_BEGIN KUI_WINCE_CDDA_BAM4_POOL_BEGIN
#define KUI_CDK_SHA256_BYTES KUI_WINCE_CDDA_BAM4_SHA256_BYTES
#elif KUI_WINCE_CDDA_WORMS
#include "kui/wince_cdda_worms_kernels.h"
#define KUI_CDK_PROFILE KUI_WINCE_CDDA_WORMS_PROFILE
#define KUI_CDK_KERNEL_BYTES KUI_WINCE_CDDA_WORMS_KERNEL_BYTES
#define KUI_CDK_POOL_BEGIN KUI_WINCE_CDDA_WORMS_POOL_BEGIN
#define KUI_CDK_SHA256_BYTES KUI_WINCE_CDDA_WORMS_SHA256_BYTES
#else
#include "kui/wince_cdda_wwp_kernels.h"
#define KUI_CDK_PROFILE KUI_WINCE_CDDA_WWP_PROFILE
#define KUI_CDK_KERNEL_BYTES KUI_WINCE_CDDA_WWP_KERNEL_BYTES
#define KUI_CDK_POOL_BEGIN KUI_WINCE_CDDA_WWP_POOL_BEGIN
#define KUI_CDK_SHA256_BYTES KUI_WINCE_CDDA_WWP_SHA256_BYTES
#endif
#endif
#ifndef KUI_RETAIL_STAGE_BIN
#define KUI_RETAIL_STAGE_BIN "build/retail/stage.bin"
#endif
#ifdef KUI_RETAIL_CE
#define STAGE_ADDRESS KUI_RETAIL_CE_STAGE_ADDRESS
#define PACKAGE_MAGIC KUI_RETAIL_CE_PACKAGE_MAGIC
#else
#define STAGE_ADDRESS KUI_RETAIL_STAGE_ADDRESS
#if KUI_RETAIL_ZSO
#if KUI_ZSO_CODECS == 2
#define PACKAGE_MAGIC "KUIRLB01"
#else
#define PACKAGE_MAGIC "KUIRZB01"
#endif
#else
#define PACKAGE_MAGIC KUI_RETAIL_PACKAGE_MAGIC
#endif
#endif
    .section .entry,"ax"
    .align 2
    .global _start
_start:
#if KUI_SMASH_NATIVE_GIN_ADOPT
    /* This opt-in capsule is read into original-ROM scratch, preserving
     * GIN's already loaded MDE and active register bank. Its independently
     * linked verifier must finish before the stage reclaims high MDE RAM. */
    mov.l .Lstack,r15
    mov.l .Lverify_cache_p2,r0
    jmp @r0
    nop
.Lverify_cache:
    mov.l .Lcache_register,r0
    mov.l .Lcache_profile,r1
    mov.l r1,@r0
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    mov.l .Lverify,r0
    jsr @r0
    nop
    tst r0,r0
    bt .Lverified
    mov.l .Lverify_failure,r1
    mov.l r0,@r1
.Lverify_halt:
    bra .Lverify_halt
    nop
.Lverified:
#elif !KUI_SMASH_CE_CHILD
    mov.l .Lsr,r0
    ldc r0,sr
#endif
    mov.l .Lsource,r0
    mov.l .Ltarget,r1
    mov.l .Llength,r2
    shlr2 r2
.Lcopy:
    mov.l @r0+,r3
    mov.l r3,@r1
    add #4,r1
    dt r2
    bf .Lcopy
    mov.l .Lstack,r15
    mov.l .Lmap,r4
    mov.l .Ltarget,r0
    jmp @r0
    nop
    .align 2
.Lsr: .long 0x500000f0
#if KUI_SMASH_NATIVE_GIN_ADOPT
.Lsource: .long 0xacc02000
#else
.Lsource: .long __retail_stage_blob_start
#endif
.Ltarget:
#if KUI_SMASH_NATIVE_GIN_ADOPT
    .long STAGE_ADDRESS+0x20000000
#else
    .long STAGE_ADDRESS
#endif
.Llength: .long __retail_stage_blob_end-__retail_stage_blob_start
.Lstack: .long KUI_RETAIL_STAGE_STACK
.Lmap:
#if KUI_SMASH_NATIVE_GIN_ADOPT
    .long 0x8cc01000
.Lverify_cache_p2: .long .Lverify_cache-_start+0xacc00000
.Lcache_register: .long 0xff00001c
.Lcache_profile: .long 0x00000909
.Lverify: .long 0x8cc00300
.Lverify_failure: .long 0xacd00000
#else
    .long __retail_map
#endif
#if (defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE) || (defined(KUI_NATIVE_SG2) && KUI_NATIVE_SG2) || \
    (defined(KUI_NATIVE_STUNT_GP) && KUI_NATIVE_STUNT_GP)
#include "kui/native_extension_capability.h"
    /* .org rejects any future overlap with the entry program. The package
     * header begins at 0x100, immediately after these sixteen bytes. */
    .org KUI_NATIVE_EXTENSION_OFFSET
    .ascii KUI_NATIVE_EXTENSION_MAGIC
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
    .long KUI_NATIVE_EXTENSION_VERSION,KUI_NATIVE_AIRFORCE_BIT
#else
    /* Trial reader M (docs/cdda-sg2-plasma-study.md, 7.1) and a reader with
     * Stunt GP's rows (docs/cdda-stunt-gp-study.md, 6.2). */
    .long KUI_NATIVE_EXTENSION_VERSION,KUI_NATIVE_LARGE_ROWS_BIT
#endif
#endif
#if KUI_SMASH_NATIVE_GIN_ADOPT
    .section .smash_native_gin_capability,"a"
    .ascii "KUINAD01"
    .long 1,16
    .section .smash_native_gin_header,"a"
    .ascii "KUISNGI1"
    .long 1,160,3,0
    .zero 136
    .section .smash_native_gin_verify,"ax"
    .balign 4
    .incbin KUI_SMASH_NATIVE_GIN_VERIFY_BIN
#endif
#if KUI_SMASH_CE_CHILD
#if KUI_SMASH_CE_RETURN
    .section .smash_ce_return_capability,"a"
    .long 0x5349554b,0x31524543,1,16
#endif
    /* The original post-GIN SR already blocks interrupts. Keep its active
     * register bank; all integer state is sealed in this launch-local record.
     * Only the authenticated collection handoff fills the blank record. */
    .section .smash_ce_gin_header,"a"
    .ascii "KUISGIN1"
    .long 1,160,1+KUI_SMASH_SWIRL_VMU,0
    .zero 136
#endif
#if KUI_SMASH_NATIVE_MENU && !KUI_SMASH_NATIVE_GIN_ADOPT
    /* A matching cold handoff can inspect this in its existing first512B
     * capsule probe, before overwriting or preserving any source image. */
    .section .cold_image_header,"a"
    .ascii "KUICAP01"
    .long 1,24,1848288,~1848288
#endif
#if KUI_SMASH_CARD_SESSION
    .section .collection_session_header,"a"
    .ascii "KUISCR02"
    .long KUI_SMASH_CARD_RECEIPT_VERSION,96,0,0
    .zero 72
#endif
#if KUI_RETAIL_CE_MAP_RECORD
    /* Generic Windows CE module (ce-boot.kui). GUI 00d8ed67d9ad admits it with
     * this record at payload 0x140: "KUICEM01", version 1, and the background
     * map's slot capacity, exactly as in the delivered 3ebb874349dd module. */
    .section .ce_map_capability,"a"
    .ascii "KUICEM01"
    .long 1,KUI_RETAIL_CE_MAP_RECORD
#endif
#if defined(KUI_RETAIL_STAGE_LIVE_LIMIT) && KUI_RETAIL_STAGE_LIVE_LIMIT
    /* docs/cdda-sakatsuku-option-b.md, design B1: the stage's live limit.
     * K-UI admits an SDK pool from this limit up only on a module with this
     * record at payload 0x140, the CE map record's slot above. */
#if KUI_RETAIL_CE_MAP_RECORD
#error "The stage live limit record and the CE map record share payload 0x140"
#endif
#include "kui/stage_live_limit.h"
    .section .ce_map_capability,"a"
    .ascii KUI_STAGE_LIVE_LIMIT_MAGIC
    .long KUI_STAGE_LIVE_LIMIT_VERSION,KUI_RETAIL_STAGE_LIVE_LIMIT
#endif
#if KUI_NATIVE_BACKGROUND_MAP160 || KUI_NATIVE_STANDALONE_MAP128
#include "kui/native_map_capacity.h"
    .section .native_map_capability,"a"
    .ascii KUI_NATIVE_MAP_CAP_MAGIC
#if KUI_NATIVE_STANDALONE_MAP128
    .long KUI_NATIVE_MAP_CAP_VERSION,KUI_NATIVE_MAP_STANDALONE_SLOTS
#elif KUI_NATIVE_LONG_MAP
    .long KUI_NATIVE_LONG_MAP_VERSION,KUI_NATIVE_LONG_MAP_SLOTS
#else
    .long KUI_NATIVE_MAP_CAP_VERSION,KUI_NATIVE_MAP_CAP_SLOTS
#endif
#endif
#if KUI_NATIVE_BACKGROUND_COMPACT && KUI_NATIVE_DUAL_READERS && !KUI_NATIVE_SESSION_CONTROLS
#include "kui/native_heap_capability.h"
    .section .native_heap_capability,"a"
    .ascii KUI_NATIVE_HEAP_CAP_MAGIC
    .long KUI_NATIVE_HEAP_CAP_VERSION,KUI_NATIVE_HEAP_CAP_TAIL
#endif
#if KUI_WINCE_CDDA_KERNEL_RECORD
    /* CD music for a kernel of a sound group other than the group's reviewed
     * kernel (ce-cdda-<first 12 hex digits of the kernel's SHA-256>.kui). The
     * GUI admits the module only with this record at payload 0x300:
     * "KUICDK01", version 1, 64 bytes, the sound profile, the kernel's size,
     * the stream pool's start, zero, and the kernel's SHA-256. The stage
     * admits the same kernel again by its complete SHA-256 before CE starts. */
    .section .ce_cdda_kernel_capability,"a"
    .ascii "KUICDK01"
    .long 1,64,KUI_CDK_PROFILE,KUI_CDK_KERNEL_BYTES
    .long KUI_CDK_POOL_BEGIN,0
    .byte KUI_CDK_SHA256_BYTES
#endif
#if KUI_ARMADA_CE_CDDA_VMU
    /* Combined Armada CD music + writable virtual A2 (ce-armada-all-on.kui).
     * GUI 00d8ed67d9ad admits that route only with this record at payload
     * 0x150: "KUIAVM01", version 1, and the 4096-byte card profile slot,
     * exactly as in the delivered 67b0df9469cc module. */
    .section .armada_all_on_capability,"a"
    .ascii "KUIAVM01"
    .long 1,4096
#endif
#if KUI_NATIVE_EXIT_RULE_FORMS
    /* A regular-game reader that accepts records of the exit rule families
     * (the CD music reader). K-UI reads this record at payload 0x150, the
     * slot of the Armada record above, which such a reader never carries. */
#if KUI_ARMADA_CE_CDDA_VMU
#error "The exit rule record and the Armada record share payload 0x150"
#endif
#include "kui/native_exit_rule_capability.h"
    .section .armada_all_on_capability,"a"
    .ascii KUI_NATIVE_EXIT_RULE_MAGIC
#if KUI_NATIVE_PD107_RAM_END && !KUI_NATIVE_PD107
#error "KUI_NATIVE_PD107_RAM_END needs KUI_NATIVE_PD107 (docs/cdda-early-sdk-pd107-round-3-spec.md 3.3)"
#endif
#if KUI_NATIVE_ZERO_TAIL && !(KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END)
#error "KUI_NATIVE_ZERO_TAIL is built on pd 1.07 round 3's reader (docs/cdda-f1-later-round-1-spec.md 3.6)"
#endif
#if KUI_NATIVE_HEAP_RESTART_CALL && !(KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL)
#error "KUI_NATIVE_HEAP_RESTART_CALL is built on F-1 later kinds round 1's reader (docs/cdda-f1-later-round-2-spec.md 3.6)"
#endif
#if KUI_NATIVE_EARLY_P2_FORM2 && !(KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL)
#error "KUI_NATIVE_EARLY_P2_FORM2 is built on F-1 later kinds round 1's reader: its records are zero-tail records (docs/cdda-f1-later-round-1b-spec.md 3.5)"
#endif
#if KUI_NATIVE_LATE_ROUTE && !(KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_EARLY_P2_FORM2 && KUI_NATIVE_HEAP_RESTART_CALL)
#error "KUI_NATIVE_LATE_ROUTE is built on F-1 later kinds round 1b's reader (docs/cdda-f1-later-round-3-spec.md 0, 3.6)"
#endif
#if KUI_NATIVE_HEAP_RESTART_DIRECT && !(KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_EARLY_P2_FORM2 && KUI_NATIVE_HEAP_RESTART_CALL && KUI_NATIVE_LATE_ROUTE)
#error "KUI_NATIVE_HEAP_RESTART_DIRECT is built on F-1 later kinds round 3's reader with round 2's call rows (docs/cdda-f1-later-round-2b-spec.md 0, 3.6)"
#endif
#if KUI_NATIVE_DIRECT_TAIL
#if !KUI_NATIVE_EARLY_P2_FORM3
#error "The six-byte DIRECT32 suffix requires the Group E1b reader"
#endif
#define KUI_DIRECT_TAIL_BITS KUI_NATIVE_DIRECT_TAIL_BIT
#else
#define KUI_DIRECT_TAIL_BITS 0
#endif
#if KUI_NATIVE_VPOINT && !(KUI_NATIVE_EARLY_P2_FORM3 && KUI_NATIVE_HEAP_V201)
#error "Vanishing Point needs the Group E1b syMalloc2.01 reader"
#endif
#if KUI_NATIVE_VPOINT
#define KUI_VPOINT_BITS KUI_NATIVE_VPOINT_BIT
#else
#define KUI_VPOINT_BITS 0
#endif
/* Lake Masters Pro's 13 inputs (C-L kit C): bit 14 beside the split start. */
#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13
#define KUI_LAKE13_BITS KUI_NATIVE_LAKE13_BIT
#else
#define KUI_LAKE13_BITS 0
#endif
#if KUI_NATIVE_REDLINE && !(KUI_NATIVE_EARLY_P2_FORM3 && KUI_NATIVE_LATE_ROUTE && KUI_NATIVE_EARLY_SDK)
#error "Redline requires the Group E round 1b reader, late route and pd 1.09"
#endif
/* Redline Racer in the late table (C-L kit L): bit 11 beside the split start.
 * Bit 11 is not an exit family here: KUI_NATIVE_EXIT_RULE_KUI_BITS masks it. */
#if defined(KUI_NATIVE_REDLINE) && KUI_NATIVE_REDLINE
#define KUI_REDLINE_BITS KUI_NATIVE_REDLINE_BIT
#else
#define KUI_REDLINE_BITS 0
#endif
#if KUI_NATIVE_EARLY_P2_FORM3
#if !(KUI_NATIVE_EARLY_P2_FORM2 && KUI_NATIVE_LATE_ROUTE && KUI_NATIVE_HEAP_RESTART_CALL)
#error "Split startup requires the early P2 and late route reader"
#endif
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
#define KUI_F3_BITS KUI_NATIVE_F3_BIT
#else
#define KUI_F3_BITS 0
#endif
#if defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START
#define KUI_SPLIT_START_BITS (KUI_NATIVE_EARLY_P2_FORM3_BIT|KUI_NATIVE_VIVA_START_BIT|KUI_DIRECT_TAIL_BITS|KUI_VPOINT_BITS|KUI_F3_BITS|KUI_LAKE13_BITS|KUI_REDLINE_BITS)
#else
#define KUI_SPLIT_START_BITS (KUI_NATIVE_EARLY_P2_FORM3_BIT|KUI_DIRECT_TAIL_BITS|KUI_VPOINT_BITS|KUI_F3_BITS|KUI_LAKE13_BITS|KUI_REDLINE_BITS)
#endif
#else
#define KUI_SPLIT_START_BITS 0
#endif
#if KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_EARLY_P2_FORM2 && KUI_NATIVE_HEAP_RESTART_CALL && KUI_NATIVE_LATE_ROUTE && KUI_NATIVE_HEAP_RESTART_DIRECT
    /* Bit 22 as well, on round 3's reader: the restart handler replays a
     * DIRECT32 initializer and follows its listed rows
     * (docs/cdda-f1-later-round-2b-spec.md 0, 3.6). The word is 0xFFC003FF. */
#if KUI_NATIVE_EARLY_P2_FORM3
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT|KUI_NATIVE_PD107_RAM_END_BIT|KUI_NATIVE_ZERO_TAIL_BIT|KUI_NATIVE_HEAP_RESTART_CALL_BIT|KUI_NATIVE_EARLY_P2_FORM2_BIT|KUI_NATIVE_LATE_ROUTE_BIT|KUI_NATIVE_HEAP_RESTART_DIRECT_BIT|KUI_SPLIT_START_BITS
#else
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT|KUI_NATIVE_PD107_RAM_END_BIT|KUI_NATIVE_ZERO_TAIL_BIT|KUI_NATIVE_HEAP_RESTART_CALL_BIT|KUI_NATIVE_EARLY_P2_FORM2_BIT|KUI_NATIVE_LATE_ROUTE_BIT|KUI_NATIVE_HEAP_RESTART_DIRECT_BIT
#endif
#elif KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_EARLY_P2_FORM2 && KUI_NATIVE_HEAP_RESTART_CALL && KUI_NATIVE_LATE_ROUTE
    /* Bit 25 as well, on round 1b's reader: the waiting route for a listed
     * late program (docs/cdda-f1-later-round-3-spec.md 0, 3.6). The word is
     * 0xFF8003FF. */
#if KUI_NATIVE_EARLY_P2_FORM3
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT|KUI_NATIVE_PD107_RAM_END_BIT|KUI_NATIVE_ZERO_TAIL_BIT|KUI_NATIVE_HEAP_RESTART_CALL_BIT|KUI_NATIVE_EARLY_P2_FORM2_BIT|KUI_NATIVE_LATE_ROUTE_BIT|KUI_SPLIT_START_BITS
#else
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT|KUI_NATIVE_PD107_RAM_END_BIT|KUI_NATIVE_ZERO_TAIL_BIT|KUI_NATIVE_HEAP_RESTART_CALL_BIT|KUI_NATIVE_EARLY_P2_FORM2_BIT|KUI_NATIVE_LATE_ROUTE_BIT
#endif
#elif KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_EARLY_P2_FORM2 && KUI_NATIVE_HEAP_RESTART_CALL
    /* Bit 23 as well, beside round 2's bit 24: the stage replays a family 3
     * record of the second start-up form (docs/cdda-f1-later-round-1b-spec.md
     * 3.5). The word is 0xFD8003FF. */
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT|KUI_NATIVE_PD107_RAM_END_BIT|KUI_NATIVE_ZERO_TAIL_BIT|KUI_NATIVE_HEAP_RESTART_CALL_BIT|KUI_NATIVE_EARLY_P2_FORM2_BIT
#elif KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_EARLY_P2_FORM2
    /* Bit 23 as well, on round 1's reader: the word is 0xFC8003FF. */
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT|KUI_NATIVE_PD107_RAM_END_BIT|KUI_NATIVE_ZERO_TAIL_BIT|KUI_NATIVE_EARLY_P2_FORM2_BIT
#elif KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_HEAP_RESTART_CALL
    /* Bit 24 as well: the stage follows a listed game's second heap call
     * (docs/cdda-f1-later-round-2-spec.md 3.6). The word is 0xFD0003FF. */
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT|KUI_NATIVE_PD107_RAM_END_BIT|KUI_NATIVE_ZERO_TAIL_BIT|KUI_NATIVE_HEAP_RESTART_CALL_BIT
#elif KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END && KUI_NATIVE_ZERO_TAIL
    /* Bit 26 as well: the zero tail's record and the top window's reserve
     * (docs/cdda-f1-later-round-1-spec.md 3.6). The word is 0xFC0003FF. */
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT|KUI_NATIVE_PD107_RAM_END_BIT|KUI_NATIVE_ZERO_TAIL_BIT
#elif KUI_NATIVE_PD107 && KUI_NATIVE_PD107_RAM_END
    /* Bit 27 as well: the RAM-end tolerance, a syMalloc 1.01 pool that
     * ends exactly at 0D000020 (docs/cdda-early-sdk-pd107-round-3-spec.md
     * 3.6). The word is 0xF80003FF. */
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT|KUI_NATIVE_PD107_RAM_END_BIT
#elif KUI_NATIVE_PD107
    /* Bit 28 as well: pd 1.07 records (driver family 5, heap family 7,
     * exit family 21: docs/cdda-early-sdk-pd107-spec.md 3.8). The reader
     * bits are 0x3ff with it (family 21, bit 9). */
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT|KUI_NATIVE_PD107_BIT
#elif KUI_NATIVE_HEAP_V201 && KUI_NATIVE_EARLY_SDK
    /* Bit 29 as well: pd 1.09 records (driver family 4,
     * docs/cdda-early-sdk-spec.md 3.8). */
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT
#elif KUI_NATIVE_HEAP_V201
    /* Bit 31: this reader also takes syMalloc2.01 records (family 5,
     * docs/cdda-e1-allocator-spec.md 3.2). It is not an exit family. Bit 30:
     * its binding takes raw buffers of any alignment (layout rule D3). */
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_HEAP_V201_BIT|KUI_NATIVE_LAYOUT_UNALIGNED_BIT
#elif KUI_NATIVE_EARLY_SDK
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_LAYOUT_UNALIGNED_BIT|KUI_NATIVE_EARLY_SDK_BIT
#else
    .long KUI_NATIVE_EXIT_RULE_VERSION,KUI_NATIVE_EXIT_RULE_READER_BITS|KUI_NATIVE_LAYOUT_UNALIGNED_BIT
#endif
#endif
#if KUI_NATIVE_SURVEY_EXTENDED_SDK
#include "kui/native_sdk_proof_capability.h"
    .section .native_sdk_proof_capability,"a"
    .ascii KUI_NATIVE_SDK_PROOF_MAGIC
    .long KUI_NATIVE_SDK_PROOF_VERSION,KUI_NATIVE_SDK_PROOF_EXTENDED
#endif
    .section .package_header,"a"
    .ascii PACKAGE_MAGIC
    .long KUI_RETAIL_PACKAGE_VERSION
    .long KUI_RETAIL_HEADER_BYTES
    .long KUI_RETAIL_MAP_OFFSET
    .long KUI_RETAIL_MAP_BYTES
    .long STAGE_ADDRESS
    .long __retail_stage_blob_end-__retail_stage_blob_start
    .long STAGE_ADDRESS
    .long KUI_RETAIL_EXEC_ADDRESS
    .long KUI_RETAIL_EXEC_MAX_BYTES
    .long KUI_RETAIL_STAGE_STACK
    .long KUI_RETAIL_STAGE_BLOB_OFFSET
    .long KUI_RETAIL_RESIDENT_ADDRESS
    .long KUI_RETAIL_STANDARD_LIMIT
    .long 0
#if KUI_VMU_MAPLE_OBSERVE && KUI_VMU_READONLY_PROOF == 4
    .section .vmu_launch_header,"a"
    .balign 4
    .global __vmu_launch_capability
    .type __vmu_launch_capability,@object
__vmu_launch_capability:
    .ascii "KUIVMU04"
    .long 1,64,KUI_VMU_MAPLE_PROFILE,4,1
#if KUI_VMU_MAPLE_PROFILE == KUI_VMU_MAPLE_PROFILE_SILVER
    .long 0x5e1b611a,0x770d2fed,0x7d83cf24,2956128,45000,547556
#else
    .long 0xe25531d1,0x38ba2868,0xcdc493b3,748444,45000,548634
#endif
    .long 0,0,0
    .size __vmu_launch_capability,.-__vmu_launch_capability
#endif
    .section .retail_map,"a"
    .global __retail_map
__retail_map:
    .space KUI_RETAIL_MAP_BYTES
    .section .stage_blob,"a"
    .align 2
    .global __retail_stage_blob_start,__retail_stage_blob_end
__retail_stage_blob_start:
    .incbin KUI_RETAIL_STAGE_BIN
    .align 2
__retail_stage_blob_end:
