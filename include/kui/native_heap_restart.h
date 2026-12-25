/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_HEAP_RESTART_H
#define KUI_NATIVE_HEAP_RESTART_H
/* docs/cdda-unreal-round-2.md. Unreal Tournament starts its pool a second
 * time at every level change, through a second pointer to the initializer.
 * The CD music reader's stage (KUI_NATIVE_HEAP_RESTART) points that slot at
 * the worker's handler for the two images below only; the handler runs the
 * game's own initializer, allocator and release to put the lease back where
 * the first install left it. Shared with the host tests. */
#define KUI_NATIVE_HEAP_RESTART_MAGIC 0x4b485231
#define KUI_NATIVE_HEAP_RESTART_DATA 0x0cfdd000
/* The handler's block in the worker's data: byte offsets (the handler's
 * assembly uses them). The stage fills the first seven words before it arms
 * the worker; count and armed start at 0. */
#define KUI_NATIVE_HEAP_RESTART_SLOT 0
#define KUI_NATIVE_HEAP_RESTART_PR 4
#define KUI_NATIVE_HEAP_RESTART_BEGIN_CELL 8
#define KUI_NATIVE_HEAP_RESTART_COPY_CELL 12
#define KUI_NATIVE_HEAP_RESTART_RESUME 16
#define KUI_NATIVE_HEAP_RESTART_ALLOCATE 20
#define KUI_NATIVE_HEAP_RESTART_RELEASE 24
#define KUI_NATIVE_HEAP_RESTART_COUNT 28
#define KUI_NATIVE_HEAP_RESTART_ARMED 32
#if KUI_NATIVE_HEAP_RESTART_DIRECT && !KUI_NATIVE_HEAP_RESTART_ROUTINE
#error "KUI_NATIVE_HEAP_RESTART_DIRECT needs KUI_NATIVE_HEAP_RESTART_ROUTINE (docs/cdda-f1-later-round-2b-spec.md 3.4)"
#endif
#if KUI_NATIVE_HEAP_RESTART_CALLERS && !KUI_NATIVE_HEAP_RESTART_DIRECT
#error "KUI_NATIVE_HEAP_RESTART_CALLERS needs KUI_NATIVE_HEAP_RESTART_DIRECT (docs/cdda-hidden-start-study.md)"
#endif
#if KUI_NATIVE_HEAP_RESTART_ROUTINE
/* docs/cdda-d1-spec-s-h1.md 3.4 (fix H1): a second return address, which
 * step 2 accepts as well as the first. For UT's rows it is the first again. */
#define KUI_NATIVE_HEAP_RESTART_PR2 36
#if KUI_NATIVE_HEAP_RESTART_DIRECT
/* docs/cdda-f1-later-round-2b-spec.md 3.4: the family word (the record's
 * bytes cell for a DIRECT32 record, else 0), which picks the handler's
 * replay, and a third return address (the first again for every row but a
 * DIRECT32 restart row). */
#define KUI_NATIVE_HEAP_RESTART_BYTES_CELL 40
#define KUI_NATIVE_HEAP_RESTART_PR3 44
#if KUI_NATIVE_HEAP_RESTART_CALLERS
/* docs/cdda-hidden-start-study.md: a fourth and a fifth return address (the
 * first again for every other row). */
#define KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES 56
#else
#define KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES 48
#endif
#else
#define KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES 40
#endif
#else
#define KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES 36
#endif
#ifndef __ASSEMBLER__
#include <stdint.h>
struct kui_native_heap_restart_block {
    uint32_t slot,pr,begin_cell,begin_copy_cell,resume,allocate,release,count,armed;
#if KUI_NATIVE_HEAP_RESTART_ROUTINE
    uint32_t pr2;
#endif
#if KUI_NATIVE_HEAP_RESTART_DIRECT
    uint32_t bytes_cell,pr3;
#endif
#if KUI_NATIVE_HEAP_RESTART_CALLERS
    uint32_t pr4,pr5;
#endif
};
_Static_assert(sizeof(struct kui_native_heap_restart_block)==KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES,
    "Heap restart block layout");
/* Keyed as K-UI's reviewed rows (src/core/vmu_native_heap.c): the image's
 * size and SHA-256, its startup slot, the second slot and the data word below
 * it, and the second call's return address. */
struct kui_native_heap_restart_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t startup_slot,slot,data,pr;
};
static const struct kui_native_heap_restart_row kui_native_heap_restart_rows[2]={
    {2609020u,{0x7d,0xa4,0x38,0x73,0x4a,0xb6,0x9a,0xa8,0x23,0x03,0x3d,0xa4,0x3d,0xca,0xda,0x5c,
               0x2f,0x7a,0x28,0x1f,0x7e,0x07,0x8d,0x20,0x18,0x9d,0x73,0x73,0xa7,0x10,0xad,0xb3},
     UINT32_C(0x8c05b17c),UINT32_C(0x8c05b224),UINT32_C(0x8c05b220),UINT32_C(0x8c05b208)},
    {2611836u,{0x10,0x1b,0x81,0x46,0x42,0x33,0x01,0x9e,0x37,0xb4,0xe6,0xc4,0xc7,0xdd,0x5b,0x93,
               0x23,0xc7,0xae,0xcf,0xd4,0x20,0x89,0xa4,0x54,0x4d,0x06,0xcc,0x32,0x3e,0x4d,0xa1},
     UINT32_C(0x8c05b1fc),UINT32_C(0x8c05b2a4),UINT32_C(0x8c05b2a0),UINT32_C(0x8c05b288)},
};
#if KUI_NATIVE_HEAP_RESTART_ROUTINE
/* docs/cdda-d1-spec-s-h1.md 3.2 (fix H1): Heisei Mahjong J (T2202M) and Spec
 * Ops Omega Squad U (T41704N) start their pool again through a routine that
 * works the pool out from the program's end and jumps to the initializer
 * through its own word. That word is the slot; the stage points it at the
 * handler. Keyed by size and SHA-256 as UT's rows. Spec Ops has one caller;
 * its second is its first again. */
#if KUI_NATIVE_HEAP_RESTART_CALLERS
#define KUI_NATIVE_HEAP_ROUTINE_ROWS 1u
#define KUI_NATIVE_HEAP_ROUTINE_CALLERS 5u
#else
#define KUI_NATIVE_HEAP_ROUTINE_ROWS 2u
#define KUI_NATIVE_HEAP_ROUTINE_CALLERS 2u
#endif
struct kui_native_heap_routine_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t startup_slot,slot,routine,cell,
        load[KUI_NATIVE_HEAP_ROUTINE_CALLERS],pr[KUI_NATIVE_HEAP_ROUTINE_CALLERS];
};
static const struct kui_native_heap_routine_row kui_native_heap_routine_rows[KUI_NATIVE_HEAP_ROUTINE_ROWS]={
#if KUI_NATIVE_HEAP_RESTART_CALLERS
    /* docs/cdda-hidden-start-study.md: Marionette Handler J (T2201M). The
     * same 26 instructions on a DIRECT32 initializer, from five callers: the
     * main loop, before every mode, and four mode functions. Two of them load
     * the routine into R2. */
    {1194948u,{0x68,0x80,0x24,0x20,0xf6,0x88,0x81,0xab,0x61,0xc5,0x8e,0xe0,0xed,0x28,0x47,0xaa,
               0xb6,0x1c,0xd2,0x45,0x18,0xd2,0xdc,0x7a,0x34,0xcd,0xdd,0x31,0x4a,0xd6,0xe0,0x02},
     UINT32_C(0x8c015d5c),UINT32_C(0x8c018d18),UINT32_C(0x8c018cb0),UINT32_C(0x8c11ab28),
     {UINT32_C(0x8c0154d6),UINT32_C(0x8c02409c),UINT32_C(0x8c02b2d2),UINT32_C(0x8c050716),UINT32_C(0x8c053d88)},
     {UINT32_C(0x8c0154dc),UINT32_C(0x8c0240a2),UINT32_C(0x8c02b2d8),UINT32_C(0x8c050720),UINT32_C(0x8c053d8e)}},
#else
    {1806532u,{0x13,0x8d,0xcd,0xe3,0x0b,0x20,0x38,0x80,0x12,0x60,0x73,0xf7,0xd5,0x52,0x5e,0x1b,
               0x45,0x5c,0x14,0x3c,0x02,0x68,0xee,0x5c,0x63,0x4a,0x5a,0x9d,0x77,0x6d,0x71,0x49},
     UINT32_C(0x8c010774),UINT32_C(0x8c014fd0),UINT32_C(0x8c014f4c),UINT32_C(0x8c1a4a54),
     {UINT32_C(0x8c0101d0),UINT32_C(0x8c0565d0)},{UINT32_C(0x8c0101d6),UINT32_C(0x8c0565d8)}},
    {847492u,{0x17,0x1b,0x3f,0xc0,0x9f,0xfe,0xd0,0x04,0x5d,0x20,0xf9,0xa9,0xf6,0x9c,0x29,0x4f,
              0x90,0x4c,0x99,0x1b,0xdc,0x3c,0x13,0xab,0xcd,0x82,0x8f,0x32,0x1b,0xfa,0xe5,0x37},
     UINT32_C(0x8c0249ec),UINT32_C(0x8c024ab4),UINT32_C(0x8c024a56),UINT32_C(0x8c0d1a80),
     {UINT32_C(0x8c02270c),UINT32_C(0x8c02270c)},{UINT32_C(0x8c022712),UINT32_C(0x8c022712)}},
#endif
};
/* The routine's 26 instructions, the same in both programs. A PC-relative
 * load (Dnxx) is compared by opcode and register only. The first call's
 * register (instructions 2 and 3) is R3 here; R2 is accepted as well, the
 * same in both. */
static const uint16_t kui_native_heap_routine_ops[26]={
    0x4f22,0x7ffc,0xd300,0x430b,0x0009,0xd200,0xd300,0x6522,0xd200,0x2539,0xd300,0xd100,0x6032,
    0xe3e0,0x251b,0x202b,0x2039,0x6403,0x3508,0x7420,0x2f02,0x75e0,0x7f04,0xd300,0x432b,0x4f26};
#endif
#if KUI_NATIVE_HEAP_RESTART_START
/* docs/cdda-h2-spec.md 5.3 (fix H2-A): Boku Doraemon J (T41802M), Rayblade
 * trial J (6107747), Rayblade J (T42201M) and Sengoku Turb F.I.D J (T38805M)
 * run their whole system start again, heap call included, through the
 * startup slot itself. The stage points that slot at the handler after the
 * first install. A row: size and SHA-256 as UT's; the startup slot (a
 * literal of the system start); the call's load of it into REG (3 or 2) and
 * its return, which is both of the block's returns. */
struct kui_native_heap_start_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t startup_slot,load,pr,reg;
};
#if KUI_NATIVE_PLASMA_E
#define KUI_NATIVE_HEAP_START_ROWS 5u
#else
#define KUI_NATIVE_HEAP_START_ROWS 4u
#endif
static const struct kui_native_heap_start_row kui_native_heap_start_rows[KUI_NATIVE_HEAP_START_ROWS]={
    {978148u,{0x0f,0xe2,0x6e,0x03,0x43,0x48,0xae,0x5b,0x70,0xa9,0xc0,0xcb,0x4b,0xe9,0x03,0x66,
              0x92,0x7a,0xeb,0x52,0x0e,0xf9,0x3c,0xf5,0x15,0x39,0x40,0xa9,0x69,0x84,0xf5,0xb1},
     UINT32_C(0x8c010504),UINT32_C(0x8c0104b4),UINT32_C(0x8c0104ba),3u},
    {944260u,{0xd6,0x62,0xc5,0xda,0x55,0x6f,0x4d,0x0c,0x13,0x0f,0x51,0x05,0xce,0xf5,0x6f,0x67,
              0xe7,0x70,0x86,0x9c,0x18,0x83,0x44,0x99,0x85,0xbf,0x09,0xdf,0x91,0x1d,0x5a,0x19},
     UINT32_C(0x8c018b74),UINT32_C(0x8c018b10),UINT32_C(0x8c018b16),3u},
    {1135588u,{0x08,0xf3,0x4a,0x6a,0x8b,0x55,0xa0,0x4c,0x03,0xbf,0xe4,0xe6,0xd3,0xa2,0x94,0x79,
               0x2d,0x81,0x13,0xe6,0x7f,0x79,0xc7,0x75,0x9f,0x9e,0xfb,0xae,0xff,0x29,0xb9,0xa5},
     UINT32_C(0x8c021534),UINT32_C(0x8c0214c8),UINT32_C(0x8c0214ce),3u},
    {390788u,{0xab,0x82,0xe4,0x06,0xc7,0x24,0x86,0x71,0x77,0x8e,0xd4,0x83,0x83,0xb4,0xb7,0x85,
              0xec,0xb5,0x32,0x8f,0x62,0xf6,0x22,0x8e,0xeb,0xb6,0xe4,0xd0,0x64,0xb4,0x1d,0x7d},
     UINT32_C(0x8c011c5c),UINT32_C(0x8c011b8e),UINT32_C(0x8c011b9e),2u},
#if KUI_NATIVE_PLASMA_E
    /* Plasma Sword (E, T7005D 50): the same call form on a DIRECT32
     * initializer (docs/cdda-plasma-sword-e-read.md 3.2). */
    {9518936u,{0xec,0xe7,0xc3,0x53,0x2e,0x3e,0x8b,0xf7,0x53,0xbb,0x87,0x0e,0x1b,0x17,0xec,0x97,
               0xc3,0x0c,0x5c,0x64,0x78,0x32,0xcb,0x94,0xcc,0x44,0x11,0xf4,0xdd,0xfb,0xde,0x11},
     UINT32_C(0x8c8636b8),UINT32_C(0x8c86361c),UINT32_C(0x8c86362c),2u},
#endif
};
/* The R2 form (Sengoku): the five instructions between its load and its
 * jsr, the last ADD #-32,R5; ADD #32,R4 is in the delay slot. */
static const uint16_t kui_native_heap_start_r2[5]={0x20e9,0x3508,0x6403,0x1f03,0x75e0};
#endif
#if KUI_NATIVE_HEAP_RESTART_CALL
/* docs/cdda-f1-later-round-2-spec.md 3.5: Rippin' Riders U (MK-51010), Snow
 * Surfers E (MK-5101050) and Spec Ops II E (T45004D 50) start their pool
 * again through a second literal slot of their own, from one call in their
 * own routine, as UT does without its data word. The stage points that slot
 * at the handler. A row: size and SHA-256 as UT's; the startup slot; the
 * second slot; the call's load of it into REG (3 or 0); its return, which is
 * both of the block's returns; the word in the call's delay slot. Each row is
 * also one of K-UI's reviewed rows (src/core/vmu_native_heap.c). */
struct kui_native_heap_call_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t startup_slot,slot,load,pr,reg,delay;
};
#if KUI_NATIVE_HEAP_RESTART_DIRECT && KUI_NATIVE_HEAP_RESTART_TWIN && !KUI_NATIVE_PLASMA_E
#define KUI_NATIVE_HEAP_CALL_ROWS 5u
#elif KUI_NATIVE_HEAP_RESTART_DIRECT && (KUI_NATIVE_HEAP_RESTART_TWIN || !KUI_NATIVE_PLASMA_E)
#define KUI_NATIVE_HEAP_CALL_ROWS 4u
#else
#define KUI_NATIVE_HEAP_CALL_ROWS 3u
#endif
static const struct kui_native_heap_call_row kui_native_heap_call_rows[KUI_NATIVE_HEAP_CALL_ROWS]={
    /* Rippin' Riders (US, MK-51010) */
    {1395392u,{0x91,0x52,0x6a,0x90,0x85,0x2e,0xb2,0x21,0x34,0x30,0x17,0x8c,0x21,0xd2,0xfd,0x91,
          0xe1,0x89,0x4d,0xba,0x72,0x0e,0xaf,0x61,0xd3,0x5c,0xa7,0xc1,0x57,0x68,0x6b,0xfb},
     UINT32_C(0x8c081938),UINT32_C(0x8c081a44),UINT32_C(0x8c0819e8),UINT32_C(0x8c0819f6),3u,0x7420u},
    /* Snow Surfers (PAL, MK-5101050) */
    {1396352u,{0x96,0xb6,0xc7,0x98,0x7f,0x1b,0x4d,0xb3,0xdc,0xbc,0x84,0x22,0x40,0xb2,0x95,0x32,
          0x43,0x24,0xa2,0x64,0x4a,0x53,0x82,0x1b,0x8f,0x31,0x75,0xe8,0xe1,0x3b,0x61,0x55},
     UINT32_C(0x8c081c78),UINT32_C(0x8c081d84),UINT32_C(0x8c081d28),UINT32_C(0x8c081d36),3u,0x7420u},
    /* Spec Ops II: Omega Squad (PAL, T45004D 50) */
    {1004180u,{0xc8,0x56,0x46,0x2f,0x6c,0xa3,0xc0,0xf4,0x19,0x7b,0x8b,0x6f,0xff,0xd0,0x3b,0xca,
          0xe9,0x8a,0xef,0xfa,0xff,0x4a,0xf1,0xd3,0x34,0x59,0xf2,0x3d,0x94,0x6a,0xf1,0x3f},
     UINT32_C(0x8c04f2f0),UINT32_C(0x8c04f3f0),UINT32_C(0x8c04f3ce),UINT32_C(0x8c04f3d4),0u,0x0009u},
#if KUI_NATIVE_HEAP_RESTART_DIRECT && KUI_NATIVE_BURRRN
    /* Cool Boarders Burrrn (J, T36901M), the full game's own R3 call. */
    {1360672u,{0xd6,0xc9,0x86,0x2b,0x8d,0x8c,0x65,0x70,0x8f,0x4d,0xd6,0x91,0x28,0xa9,0xd6,0x56,
          0x73,0xf0,0x29,0x3f,0x4e,0xf6,0x7f,0xa6,0x4c,0xb7,0xbc,0x81,0x64,0x2f,0x7d,0x06},
     UINT32_C(0x8c07bb58),UINT32_C(0x8c07bc64),UINT32_C(0x8c07bc08),UINT32_C(0x8c07bc16),3u,0x7420u},
#elif KUI_NATIVE_HEAP_RESTART_DIRECT && !KUI_NATIVE_PLASMA_E
    /* docs/cdda-f1-later-round-2b-spec.md 3.4: the same call form on a
     * DIRECT32 initializer. Cool Boarders Burrrn (J, 6107174) */
    {1232256u,{0x09,0x22,0x39,0xf9,0x49,0xfd,0x0a,0x31,0x33,0xe9,0x0b,0x0a,0xc4,0x43,0x6d,0x2e,
          0xab,0x64,0x33,0xa2,0x36,0x59,0x0a,0x68,0x0e,0x3c,0xfe,0x5a,0x4d,0xef,0x1a,0x85},
     UINT32_C(0x8c063298),UINT32_C(0x8c0633a4),UINT32_C(0x8c063348),UINT32_C(0x8c063356),3u,0x7420u},
#endif
#if KUI_NATIVE_HEAP_RESTART_DIRECT && KUI_NATIVE_HEAP_RESTART_TWIN
    /* docs/cdda-shutokou-trial-study.md: the second copy of the whole system
     * start-up, in the R2 form. Shutokou Battle (J trial, 6107134) */
    {1089504u,{0xe7,0xd6,0x1e,0x11,0xa1,0xe9,0x17,0xc7,0x65,0x2d,0xce,0x94,0x4e,0x75,0x33,0x81,
          0x73,0xff,0x0b,0x82,0x9c,0xa0,0xeb,0x04,0x62,0x5f,0x0b,0x9b,0xad,0xa7,0xea,0x41},
     UINT32_C(0x8c010278),UINT32_C(0x8c010418),UINT32_C(0x8c01037c),UINT32_C(0x8c01038c),2u,0x7420u},
#endif
};
/* The R3 form: the four instructions between its load and its JSR. */
static const uint16_t kui_native_heap_call_r3[4]={0x3508,0x2f02,0x6403,0x75e0};
#endif
#if KUI_NATIVE_HEAP_RESTART_DIRECT
/* docs/cdda-f1-later-round-2b-spec.md 3.1 and 3.4: Roadsters (PAL T22901D
 * 50, US T22901N) load their one slot twice: the SDK's start-up call, and a
 * 21-instruction restart routine of the game's own that works the same pool
 * out from the program's end word (the cell), loads the slot into R3 and
 * jumps through it. The stage points that slot, the startup slot, at the
 * handler after the first install, as H2-A's start rows do. A row: size and
 * SHA-256 as UT's; the slot; the routine; the cell; the caller's load of the
 * routine into REG; the three returns of its calls. */
struct kui_native_heap_direct_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t slot,routine,cell,load,reg,pr[3];
};
static const struct kui_native_heap_direct_row kui_native_heap_direct_rows[2]={
    /* Roadsters (PAL, T22901D 50) */
    {840576u,{0x3e,0xf4,0x8a,0x63,0x27,0x96,0xa9,0x51,0xb6,0x8a,0xe3,0xd5,0xb3,0x49,0x9b,0x12,
          0xca,0xa3,0xea,0xe0,0xc1,0xa3,0xa6,0xc1,0x14,0xbc,0xfd,0x46,0x52,0x22,0x59,0x5d},
     UINT32_C(0x8c0156b8),UINT32_C(0x8c015670),UINT32_C(0x8c0d3758),UINT32_C(0x8c015b62),13u,
     {UINT32_C(0x8c015c2e),UINT32_C(0x8c015c60),UINT32_C(0x8c015c7e)}},
    /* Roadsters (US, T22901N) */
    {815104u,{0x65,0x34,0xc7,0xc7,0x3a,0xbc,0x65,0x71,0x80,0x17,0x92,0x5d,0x0c,0x0a,0xf8,0x6c,
          0x3b,0x6d,0x1c,0x9e,0x09,0x40,0x7e,0xe6,0x48,0xf5,0x1a,0x5f,0xdc,0x46,0xda,0x56},
     UINT32_C(0x8c015538),UINT32_C(0x8c0154f0),UINT32_C(0x8c0cd3d8),UINT32_C(0x8c0159e2),14u,
     {UINT32_C(0x8c015a8e),UINT32_C(0x8c015aa8),UINT32_C(0x8c015ac6)}},
};
/* The routine's 21 instructions, as K-UI's (src/core/vmu_native_heap.c). A
 * PC-relative load (Dnxx) is compared by opcode and register only. */
static const uint16_t kui_native_heap_direct_ops[21]={
    0x7ffc,0xd200,0xd300,0x6522,0xd200,0x2539,0xd300,0xd100,0x6032,0xe3e0,0x251b,
    0x202b,0x2039,0xd300,0x6403,0x3508,0x7420,0x2f02,0x75e0,0x432b,0x7f04};
#endif
#endif
#endif
