/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_READAHEAD_LAYOUT_H
#define KUI_NATIVE_READAHEAD_LAYOUT_H
#include <stdint.h>
#ifndef KUI_NATIVE_READAHEAD
#define KUI_NATIVE_READAHEAD 0
#endif
#if KUI_NATIVE_READAHEAD != 0 && KUI_NATIVE_READAHEAD != 1
#error "KUI_NATIVE_READAHEAD must be zero or one"
#endif
#ifndef KUI_NATIVE_GENERAL_LEAN_LAYOUT
#define KUI_NATIVE_GENERAL_LEAN_LAYOUT 0
#endif
#if KUI_NATIVE_GENERAL_LEAN_LAYOUT != 0 && KUI_NATIVE_GENERAL_LEAN_LAYOUT != 1
#error "Native lean layout selector must be exactly zero or one"
#endif
#ifndef KUI_NATIVE_BACKGROUND_COMPACT
#define KUI_NATIVE_BACKGROUND_COMPACT 0
#endif
#if KUI_NATIVE_BACKGROUND_COMPACT != 0 && KUI_NATIVE_BACKGROUND_COMPACT != 1
#error "Compact Background selector must be exactly zero or one"
#endif
#if KUI_NATIVE_BACKGROUND_COMPACT && !KUI_NATIVE_GENERAL_LEAN_LAYOUT
#error "Compact Background extends the separately reviewed lean layout"
#endif
#ifndef KUI_TOY_WIRE_STREAM
#define KUI_TOY_WIRE_STREAM 0
#endif
#if KUI_TOY_WIRE_STREAM != 0 && KUI_TOY_WIRE_STREAM != 1
#error "KUI_TOY_WIRE_STREAM must be zero or one"
#endif
#ifndef KUI_TOY_CDDA_ROOM
#define KUI_TOY_CDDA_ROOM 0
#endif
#if KUI_TOY_CDDA_ROOM != 0 && KUI_TOY_CDDA_ROOM != 1
#error "KUI_TOY_CDDA_ROOM must be zero or one"
#endif
#if KUI_TOY_CDDA_ROOM && !KUI_TOY_WIRE_STREAM
#error "Test 84's room is taken from the Toy wire stream's auxiliary stack"
#endif
#ifndef KUI_TOY_CDDA_HOOK
#define KUI_TOY_CDDA_HOOK 0
#endif
#if KUI_TOY_CDDA_HOOK != 0 && KUI_TOY_CDDA_HOOK != 1
#error "KUI_TOY_CDDA_HOOK must be zero or one"
#endif
#if KUI_TOY_CDDA_HOOK && !KUI_TOY_CDDA_ROOM
#error "Test 84's player hook builds on its ROOM"
#endif
#ifndef KUI_TOY_CDDA_DRIVE
#define KUI_TOY_CDDA_DRIVE 0
#endif
#if KUI_TOY_CDDA_DRIVE != 0 && KUI_TOY_CDDA_DRIVE != 1
#error "KUI_TOY_CDDA_DRIVE must be zero or one"
#endif
#if KUI_TOY_CDDA_DRIVE && !KUI_TOY_CDDA_HOOK
#error "Test 84's drive plays through its player hook"
#endif
#ifndef KUI_TOY_CDDA_CARD
#define KUI_TOY_CDDA_CARD 0
#endif
#if KUI_TOY_CDDA_CARD != 0 && KUI_TOY_CDDA_CARD != 1
#error "KUI_TOY_CDDA_CARD must be zero or one"
#endif
#ifndef KUI_TOY_CDDA_YIELD
#define KUI_TOY_CDDA_YIELD 0
#endif
#if KUI_TOY_CDDA_YIELD != 0 && KUI_TOY_CDDA_YIELD != 1
#error "KUI_TOY_CDDA_YIELD must be zero or one"
#endif
#if KUI_TOY_CDDA_YIELD && !KUI_TOY_CDDA_CARD
#error "Test 85's YIELD gives a window up for its CARD's audio"
#endif
#ifndef KUI_TOY_CDDA_PAGE
#define KUI_TOY_CDDA_PAGE 0
#endif
#if KUI_TOY_CDDA_PAGE != 0 && KUI_TOY_CDDA_PAGE != 1
#error "KUI_TOY_CDDA_PAGE must be zero or one"
#endif
#if KUI_TOY_CDDA_PAGE && !KUI_NATIVE_BACKGROUND_COMPACT
#error "Test 103's page move is the compact Background layout's"
#endif
#ifndef KUI_TOY_CART_LEASE
#define KUI_TOY_CART_LEASE 0
#endif
#if KUI_TOY_CART_LEASE != 0 && KUI_TOY_CART_LEASE != 1
#error "KUI_TOY_CART_LEASE must be zero or one"
#endif
#if KUI_TOY_CART_LEASE && (!KUI_TOY_CDDA_PAGE || (KUI_TOY_WIRE_STREAM && !KUI_TOY_CDDA_ROOM))
#error "The CART lease is the CD music reader's layout with a shorter data area"
#endif
#if KUI_TOY_WIRE_STREAM
/* Test 68 is Test 66 with the continuous card stream: the same lease, with
 * two more pages of it given to auxiliary code. */
#if !defined(KUI_TOY_SUITE_MODE) || KUI_TOY_SUITE_MODE != 66 || !KUI_NATIVE_BACKGROUND_COMPACT
#error "The Toy wire stream extends the Test 66 reader only"
#endif
#if KUI_TOY_CART_LEASE
/* The CART lease (docs/cdda-early-sdk-cart-sound-buffer-study.md, "Spec: a
 * 0x37000 lease for CART and Super Speed Racing"): the CD music reader's
 * layout with its data area cut to 0x1A000-0x37000. CART Flag to Flag and
 * Super Speed Racing leave 226,112 and 226,752 bytes of their SDK pool free
 * after their own two blocks; 0x47000 is 64,736 bytes too many. Everything
 * below the data area is as without the switch. */
#define KUI_NATIVE_RA_LEASE_BYTES UINT32_C(0x37000)
#else
#define KUI_NATIVE_RA_LEASE_BYTES UINT32_C(0x47000)
#endif
#define KUI_NATIVE_RA_AUX_OFFSET UINT32_C(0x13000)
#if KUI_TOY_CDDA_ROOM
/* Test 84 (ROOM): the same span and the same stack top; 2,304 bytes of the
 * private stack go to code. Its deepest linked path with every callback
 * charged is about 1 KiB (tests/test_toy_cdda_stack_bound.py). */
#define KUI_NATIVE_RA_STACK_OFFSET UINT32_C(0x19900)
#else
#define KUI_NATIVE_RA_STACK_OFFSET UINT32_C(0x19000)
#endif
#define KUI_NATIVE_RA_STACK_END UINT32_C(0x1a000)
#define KUI_NATIVE_RA_DATA_OFFSET UINT32_C(0x1a000)
#define KUI_NATIVE_RA_AUX_SPAN UINT32_C(0x7000)
#if KUI_TOY_CDDA_ROOM
#define KUI_NATIVE_RA_AUX_IMAGE_BYTES UINT32_C(0x6900)
#else
#define KUI_NATIVE_RA_AUX_IMAGE_BYTES UINT32_C(0x6000)
#endif
#if KUI_TOY_CART_LEASE
#define KUI_NATIVE_RA_DATA_BYTES UINT32_C(0x1d000)
#define KUI_NATIVE_RA_BLOCKS 232u
#else
#define KUI_NATIVE_RA_DATA_BYTES UINT32_C(0x2d000)
#define KUI_NATIVE_RA_BLOCKS 360u
#endif
#elif defined(KUI_TOY_SUITE_MODE) && (KUI_TOY_SUITE_MODE == 26 || KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28 || \
    KUI_TOY_SUITE_MODE == 57 || KUI_TOY_SUITE_MODE == 58 || KUI_TOY_SUITE_MODE == 59 || KUI_TOY_SUITE_MODE == 60 || KUI_TOY_SUITE_MODE == 61 || KUI_TOY_SUITE_MODE == 62 || KUI_TOY_SUITE_MODE == 64 || KUI_TOY_SUITE_MODE == 65 || KUI_TOY_SUITE_MODE == 66)
#if !KUI_NATIVE_BACKGROUND_COMPACT
#error "The extended Toy auxiliary requires the compact Background layout"
#endif
#if KUI_TOY_CART_LEASE
/* The CART lease as the low readers see it (they are compiled without the
 * stream's switch and use only the lease's size): the same end. */
#define KUI_NATIVE_RA_LEASE_BYTES UINT32_C(0x37000)
#else
#define KUI_NATIVE_RA_LEASE_BYTES UINT32_C(0x47000)
#endif
#define KUI_NATIVE_RA_AUX_OFFSET UINT32_C(0x13000)
#define KUI_NATIVE_RA_STACK_OFFSET UINT32_C(0x17000)
#define KUI_NATIVE_RA_STACK_END UINT32_C(0x18000)
#define KUI_NATIVE_RA_DATA_OFFSET UINT32_C(0x18000)
#define KUI_NATIVE_RA_AUX_SPAN UINT32_C(0x5000)
#define KUI_NATIVE_RA_AUX_IMAGE_BYTES UINT32_C(0x4000)
#if KUI_TOY_CART_LEASE
#define KUI_NATIVE_RA_DATA_BYTES UINT32_C(0x1f000)
#define KUI_NATIVE_RA_BLOCKS 248u
#else
#define KUI_NATIVE_RA_DATA_BYTES UINT32_C(0x2f000)
#define KUI_NATIVE_RA_BLOCKS 376u
#endif
#else
#if KUI_NATIVE_BACKGROUND_COMPACT && KUI_TOY_CART_LEASE
/* The CART lease as the legacy low reader sees it (compiled without the
 * suite's mode; it uses only the lease's size): the same end. */
#define KUI_NATIVE_RA_LEASE_BYTES UINT32_C(0x37000)
#define KUI_NATIVE_RA_AUX_OFFSET UINT32_C(0x13000)
#define KUI_NATIVE_RA_STACK_OFFSET UINT32_C(0x16000)
#define KUI_NATIVE_RA_STACK_END UINT32_C(0x17000)
#define KUI_NATIVE_RA_DATA_OFFSET UINT32_C(0x17000)
#elif KUI_NATIVE_BACKGROUND_COMPACT
#define KUI_NATIVE_RA_LEASE_BYTES UINT32_C(0x47000)
#define KUI_NATIVE_RA_AUX_OFFSET UINT32_C(0x13000)
#define KUI_NATIVE_RA_STACK_OFFSET UINT32_C(0x16000)
#define KUI_NATIVE_RA_STACK_END UINT32_C(0x17000)
#define KUI_NATIVE_RA_DATA_OFFSET UINT32_C(0x17000)
#elif KUI_NATIVE_GENERAL_LEAN_LAYOUT
#define KUI_NATIVE_RA_LEASE_BYTES UINT32_C(0x51000)
#define KUI_NATIVE_RA_AUX_OFFSET UINT32_C(0x1d000)
#define KUI_NATIVE_RA_STACK_OFFSET UINT32_C(0x20000)
#define KUI_NATIVE_RA_STACK_END UINT32_C(0x21000)
#define KUI_NATIVE_RA_DATA_OFFSET UINT32_C(0x21000)
#else
#define KUI_NATIVE_RA_LEASE_BYTES UINT32_C(0x55000)
#define KUI_NATIVE_RA_AUX_OFFSET UINT32_C(0x21000)
#define KUI_NATIVE_RA_STACK_OFFSET UINT32_C(0x24000)
#define KUI_NATIVE_RA_STACK_END UINT32_C(0x25000)
#define KUI_NATIVE_RA_DATA_OFFSET UINT32_C(0x25000)
#endif
#define KUI_NATIVE_RA_AUX_SPAN UINT32_C(0x4000)
#define KUI_NATIVE_RA_AUX_IMAGE_BYTES UINT32_C(0x3000)
#if KUI_NATIVE_BACKGROUND_COMPACT && KUI_TOY_CART_LEASE
#define KUI_NATIVE_RA_DATA_BYTES UINT32_C(0x20000)
#define KUI_NATIVE_RA_BLOCKS 256u
#else
#define KUI_NATIVE_RA_DATA_BYTES UINT32_C(0x30000)
#define KUI_NATIVE_RA_BLOCKS 384u
#endif
#endif
#if KUI_TOY_CDDA_PAGE
/* Test 103 (PAGE): the worker's end, the map and the shared state lie one
 * 4 KiB page lower (include/kui/vmu_native_background.h), and the page
 * that comes free in front of the auxiliary is a front page of it, for
 * code. The loader takes the auxiliary from that page on. The header stays
 * at KUI_NATIVE_RA_AUX_OFFSET, and the span and the image size above count
 * from the header as before (docs/cdda-background-test-103.md). Every low
 * reader is compiled with this switch, in whichever branch above. */
#define KUI_NATIVE_RA_AUX_FRONT_BYTES UINT32_C(0x1000)
_Static_assert(KUI_NATIVE_RA_AUX_OFFSET==UINT32_C(0x13000) &&
    KUI_NATIVE_RA_LEASE_BYTES==(KUI_TOY_CART_LEASE?UINT32_C(0x37000):UINT32_C(0x47000)),
    "Test 103's front page lies in front of the header at 0x13000 of the 0x47000 lease (CART: 0x37000)");
#endif
#define KUI_NATIVE_RA_LOW_ENTRY_OFFSET 40u
#define KUI_NATIVE_RA_ENTRY_INDEX 0u
#define KUI_NATIVE_RA_CONTEXT_INDEX 1u
#define KUI_NATIVE_RA_OPS_MAGIC UINT32_C(0x4b52414f)
#define KUI_NATIVE_RA_AUX_MAGIC UINT32_C(0x4b524131)
#define KUI_NATIVE_RA_VERSION 1u
/* Keep the cache directly after the auxiliary private stack and within its lease. */
_Static_assert(KUI_NATIVE_RA_AUX_OFFSET+KUI_NATIVE_RA_AUX_IMAGE_BYTES==KUI_NATIVE_RA_STACK_OFFSET,
    "Auxiliary initialized bytes stop before its private stack");
_Static_assert(KUI_NATIVE_RA_AUX_OFFSET+KUI_NATIVE_RA_AUX_SPAN==KUI_NATIVE_RA_STACK_END &&
    KUI_NATIVE_RA_STACK_END==KUI_NATIVE_RA_DATA_OFFSET,
    "Auxiliary stack and cache are adjacent disjoint spans");
_Static_assert(KUI_NATIVE_RA_DATA_OFFSET+KUI_NATIVE_RA_DATA_BYTES==KUI_NATIVE_RA_LEASE_BYTES,
    "The complete cache ends at the exact compact lease boundary");
#endif
