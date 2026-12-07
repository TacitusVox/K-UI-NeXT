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
#define KUI_NATIVE_HEAP_RESTART_BLOCK_BYTES 36
#ifndef __ASSEMBLER__
#include <stdint.h>
struct kui_native_heap_restart_block {
    uint32_t slot,pr,begin_cell,begin_copy_cell,resume,allocate,release,count,armed;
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
#endif
#endif
