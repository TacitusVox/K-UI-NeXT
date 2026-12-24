/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_WINCE_CDDA_WORMS_KERNELS_H
#define KUI_WINCE_CDDA_WORMS_KERNELS_H
/* The Windows CE 2 kernels of Worms Armageddon's CD music group: the reviewed
 * Worms Armageddon US kernel and the kernels that carry its nk.exe build and
 * the same coredll.dll, sndcore.dll, dsound.dll and wsegacd.dll with its RAM
 * end. They differ only in placement, as in World Party's and Bust-A-Move 4's
 * groups. tools/wince_cdda_worms_kernels.py derives a record from the kernel
 * itself; a record is added here only from that tool's output.
 *
 * Plain integers. Worms Armageddon is the default, so every existing build
 * keeps its values; another kernel's module admits only that kernel's SHA-256. */
/* Common to the group: Worms Armageddon's sound profile
 * (KUI_WINCE_CDDA_WORMS_ARMAGEDDON in kui/wince_cdda_profiles.h) and its stream
 * pool below the CE 2 RAM end. A module built for another kernel is
 * ce-cdda-<first 12 hex digits of its SHA-256>.kui and carries the KUICDK01
 * record at payload 0x300 (src/loader/retail_entry.S). */
#define KUI_WINCE_CDDA_WORMS_PROFILE 3
#define KUI_WINCE_CDDA_WORMS_POOL_BEGIN 0x8ce70000

#define KUI_WINCE_CDDA_WORMS_KERNEL_WORMS_ARMAGEDDON 0
#ifndef KUI_WINCE_CDDA_WORMS_KERNEL
#define KUI_WINCE_CDDA_WORMS_KERNEL KUI_WINCE_CDDA_WORMS_KERNEL_WORMS_ARMAGEDDON
#endif

#if KUI_WINCE_CDDA_WORMS_KERNEL == KUI_WINCE_CDDA_WORMS_KERNEL_WORMS_ARMAGEDDON
/* Worms Armageddon (US, T40601N); the PAL disc carries the same kernel */
#define KUI_WINCE_CDDA_WORMS_DATA_SHIFT 0x0
#define KUI_WINCE_CDDA_WORMS_ROMHDR 0x8c11de70
#define KUI_WINCE_CDDA_WORMS_ROMHDR_CRC 0xf7c57d43
#define KUI_WINCE_CDDA_WORMS_RAM_START 0x8c11f000
#define KUI_WINCE_CDDA_WORMS_RAM_FREE 0x8c129000
#define KUI_WINCE_CDDA_WORMS_COREDLL_TOC 0x8c11dee4
#define KUI_WINCE_CDDA_WORMS_SNDCORE_TOC 0x8c11e0e4
#define KUI_WINCE_CDDA_WORMS_DSOUND_TOC 0x8c11e104
#define KUI_WINCE_CDDA_WORMS_KERNEL_BYTES 1110016
#define KUI_WINCE_CDDA_WORMS_PREFIX_CRC 0xeffd7677
#define KUI_WINCE_CDDA_WORMS_BODY_CRC 0xcd686951
#define KUI_WINCE_CDDA_WORMS_SHA256_BYTES \
    0x39,0xb8,0x0e,0x30,0x59,0x47,0x05,0x65,0x51,0x31,0x8b,0xb6,0x55,0x29,0xcc,0xcc, \
    0x88,0x60,0x21,0xbe,0x60,0x40,0x6c,0x06,0xf3,0x11,0x0f,0x7f,0xe0,0x3b,0xf5,0x71
#else
#error "Unknown kernel of Worms Armageddon's CD music group"
#endif
#endif
