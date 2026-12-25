/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_WINCE_CDDA_ARMADA_KERNELS_H
#define KUI_WINCE_CDDA_ARMADA_KERNELS_H
/* The Windows CE kernels of Star Trek: Armada's CD music group: the reviewed
 * Armada US kernel and the kernels that carry its nk.exe build and the same
 * coredll.dll, sndcore.dll, dsound.dll and wsegacd.dll with its RAM end. They
 * differ only in placement: where the kernel's data block lies, as a shift
 * from Armada's, where the ROM header and the three sound DLLs' ROM table
 * entries are, and RAM start and free. tools/wince_cdda_armada_kernels.py
 * derives these from each kernel; docs/evidence/wince-cdda-armada-kernels-2026-12-25.json
 * records them.
 *
 * Plain integers. Armada is the default, so every existing build keeps its
 * values; another kernel's module admits only that kernel's SHA-256. */
/* Common to the group: Armada's sound profile (KUI_WINCE_CDDA_ARMADA in
 * kui/wince_cdda_profiles.h) and its stream pool, which every kernel here
 * keeps (Armada's RAM end and OEM globals). A module built for a kernel other
 * than Armada's is ce-cdda-<first 12 hex digits of its SHA-256>.kui and
 * carries the KUICDK01 record at payload 0x300 (src/loader/retail_entry.S). */
#define KUI_WINCE_CDDA_ARMADA_PROFILE 1
#define KUI_WINCE_CDDA_ARMADA_POOL_BEGIN 0x8cf50000

#define KUI_WINCE_CDDA_ARMADA_KERNEL_ARMADA 0
#define KUI_WINCE_CDDA_ARMADA_KERNEL_HELLO_KITTY_LOVELY_FRUIT_PARK 1
#ifndef KUI_WINCE_CDDA_ARMADA_KERNEL
#define KUI_WINCE_CDDA_ARMADA_KERNEL KUI_WINCE_CDDA_ARMADA_KERNEL_ARMADA
#endif

#if KUI_WINCE_CDDA_ARMADA_KERNEL == KUI_WINCE_CDDA_ARMADA_KERNEL_ARMADA
/* Star Trek: Armada (US, T40301N 00) */
#define KUI_WINCE_CDDA_ARMADA_DATA_SHIFT 0x0
#define KUI_WINCE_CDDA_ARMADA_ROMHDR 0x8c141420
#define KUI_WINCE_CDDA_ARMADA_ROMHDR_CRC 0x7ddd77a1
#define KUI_WINCE_CDDA_ARMADA_RAM_START 0x8c142000
#define KUI_WINCE_CDDA_ARMADA_RAM_FREE 0x8c150000
#define KUI_WINCE_CDDA_ARMADA_COREDLL_TOC 0x8c141494
#define KUI_WINCE_CDDA_ARMADA_SNDCORE_TOC 0x8c141694
#define KUI_WINCE_CDDA_ARMADA_DSOUND_TOC 0x8c1416b4
#define KUI_WINCE_CDDA_ARMADA_KERNEL_BYTES 1253376
#define KUI_WINCE_CDDA_ARMADA_PREFIX_CRC 0x6200729c
#define KUI_WINCE_CDDA_ARMADA_BODY_CRC 0xb9f755bc
#define KUI_WINCE_CDDA_ARMADA_SHA256_BYTES \
    0xa7,0x62,0x8c,0x78,0x09,0x0f,0xce,0x2c,0x93,0x01,0x2d,0x5e,0x4d,0xb6,0x14,0x20, \
    0x96,0xe1,0x38,0xdc,0xeb,0x7e,0xbb,0xf5,0x55,0x14,0x2e,0x90,0x2c,0xa0,0x3c,0x1f
#elif KUI_WINCE_CDDA_ARMADA_KERNEL == KUI_WINCE_CDDA_ARMADA_KERNEL_HELLO_KITTY_LOVELY_FRUIT_PARK
/* Hello Kitty Lovely Fruit Park (JPN, HDR-0055) */
#define KUI_WINCE_CDDA_ARMADA_DATA_SHIFT 0x0
#define KUI_WINCE_CDDA_ARMADA_ROMHDR 0x8c143434
#define KUI_WINCE_CDDA_ARMADA_ROMHDR_CRC 0x3fca5c9f
#define KUI_WINCE_CDDA_ARMADA_RAM_START 0x8c144000
#define KUI_WINCE_CDDA_ARMADA_RAM_FREE 0x8c150000
#define KUI_WINCE_CDDA_ARMADA_COREDLL_TOC 0x8c1434a8
#define KUI_WINCE_CDDA_ARMADA_SNDCORE_TOC 0x8c1436a8
#define KUI_WINCE_CDDA_ARMADA_DSOUND_TOC 0x8c1436c8
#define KUI_WINCE_CDDA_ARMADA_KERNEL_BYTES 1261568
#define KUI_WINCE_CDDA_ARMADA_PREFIX_CRC 0x5be26a6c
#define KUI_WINCE_CDDA_ARMADA_BODY_CRC 0x621f704a
#define KUI_WINCE_CDDA_ARMADA_SHA256_BYTES \
    0xe1,0x0f,0xc4,0xa6,0x84,0x42,0x4b,0x6f,0xec,0x8e,0xb3,0x3f,0x3d,0xba,0x24,0xe7, \
    0x74,0x7a,0x3b,0x07,0x99,0x99,0x4b,0x68,0x4b,0xd1,0x23,0x28,0xe8,0xc7,0xbf,0x38
#else
#error "Unknown KUI_WINCE_CDDA_ARMADA_KERNEL"
#endif
#endif
