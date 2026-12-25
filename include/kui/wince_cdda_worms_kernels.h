/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_WINCE_CDDA_WORMS_KERNELS_H
#define KUI_WINCE_CDDA_WORMS_KERNELS_H
/* The Windows CE 2 kernels of Worms Armageddon's CD music group: the reviewed
 * Worms Armageddon US kernel and the kernels that carry its nk.exe build and
 * the same coredll.dll, sndcore.dll and wsegacd.dll with its RAM end. Most
 * carry its dsound.dll too; one with another build of it names that build
 * (SOUND in its record, kui/wince_cdda_worms_sound.h). Otherwise they differ
 * only in placement, as in World Party's and Bust-A-Move 4's groups.
 * tools/wince_cdda_worms_kernels.py derives a record from the kernel itself; a
 * record is added here only from that tool's output.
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
#define KUI_WINCE_CDDA_WORMS_KERNEL_SEGA_RALLY_2 1
#define KUI_WINCE_CDDA_WORMS_KERNEL_SPACE_GRIFFON 2
#define KUI_WINCE_CDDA_WORMS_KERNEL_QUARTERBACK_CLUB_2000 3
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
#elif KUI_WINCE_CDDA_WORMS_KERNEL == KUI_WINCE_CDDA_WORMS_KERNEL_SEGA_RALLY_2
/* Sega Rally 2 (US, MK-51019) */
#define KUI_WINCE_CDDA_WORMS_DATA_SHIFT 0x10000
#define KUI_WINCE_CDDA_WORMS_ROMHDR 0x8c12ce38
#define KUI_WINCE_CDDA_WORMS_ROMHDR_CRC 0x30e03812
#define KUI_WINCE_CDDA_WORMS_RAM_START 0x8c12e000
#define KUI_WINCE_CDDA_WORMS_RAM_FREE 0x8c139000
#define KUI_WINCE_CDDA_WORMS_COREDLL_TOC 0x8c12ceac
#define KUI_WINCE_CDDA_WORMS_SNDCORE_TOC 0x8c12d04c
#define KUI_WINCE_CDDA_WORMS_DSOUND_TOC 0x8c12d06c
#define KUI_WINCE_CDDA_WORMS_KERNEL_BYTES 1171456
#define KUI_WINCE_CDDA_WORMS_PREFIX_CRC 0xde8fa33e
#define KUI_WINCE_CDDA_WORMS_BODY_CRC 0xda53fed5
#define KUI_WINCE_CDDA_WORMS_SHA256_BYTES \
    0x01,0x8e,0x74,0x7e,0x54,0xe5,0x45,0x2b,0xab,0x05,0x77,0x0b,0x56,0xa5,0xff,0xa2, \
    0x03,0x30,0xcd,0xc1,0xfb,0x89,0x88,0x40,0x83,0x6a,0x5d,0xda,0xe8,0xd9,0x47,0xb3
#elif KUI_WINCE_CDDA_WORMS_KERNEL == KUI_WINCE_CDDA_WORMS_KERNEL_SPACE_GRIFFON
/* Space Griffon VF-9 (Japan, T39601M) */
#define KUI_WINCE_CDDA_WORMS_DATA_SHIFT 0x1a0000
#define KUI_WINCE_CDDA_WORMS_ROMHDR 0x8c2bd2f4
#define KUI_WINCE_CDDA_WORMS_ROMHDR_CRC 0xcb4b0a20
#define KUI_WINCE_CDDA_WORMS_RAM_START 0x8c2be000
#define KUI_WINCE_CDDA_WORMS_RAM_FREE 0x8c2c9000
#define KUI_WINCE_CDDA_WORMS_COREDLL_TOC 0x8c2bd368
#define KUI_WINCE_CDDA_WORMS_SNDCORE_TOC 0x8c2bd528
#define KUI_WINCE_CDDA_WORMS_DSOUND_TOC 0x8c2bd548
#define KUI_WINCE_CDDA_WORMS_KERNEL_BYTES 2809856
#define KUI_WINCE_CDDA_WORMS_PREFIX_CRC 0x3de5c7c7
#define KUI_WINCE_CDDA_WORMS_BODY_CRC 0x374cf101
#define KUI_WINCE_CDDA_WORMS_SHA256_BYTES \
    0x56,0x2d,0xa0,0x8d,0xaa,0xc5,0xc9,0x2b,0x26,0x77,0xfe,0xe6,0x44,0x1d,0x9a,0x3b, \
    0xb5,0x15,0xce,0xdd,0xa1,0x65,0x4d,0x7d,0x5c,0x5b,0x59,0xf3,0x86,0x90,0x8a,0x0b
#elif KUI_WINCE_CDDA_WORMS_KERNEL == KUI_WINCE_CDDA_WORMS_KERNEL_QUARTERBACK_CLUB_2000
/* NFL Quarterback Club 2000 (US, T8101N) */
#define KUI_WINCE_CDDA_WORMS_SOUND KUI_WINCE_CDDA_WORMS_SOUND_QUARTERBACK_CLUB_2000
#define KUI_WINCE_CDDA_WORMS_DATA_SHIFT (-0x8000)
#define KUI_WINCE_CDDA_WORMS_ROMHDR 0x8c1149f8
#define KUI_WINCE_CDDA_WORMS_ROMHDR_CRC 0x419f6006
#define KUI_WINCE_CDDA_WORMS_RAM_START 0x8c115000
#define KUI_WINCE_CDDA_WORMS_RAM_FREE 0x8c121000
#define KUI_WINCE_CDDA_WORMS_COREDLL_TOC 0x8c114a6c
#define KUI_WINCE_CDDA_WORMS_SNDCORE_TOC 0x8c114c2c
#define KUI_WINCE_CDDA_WORMS_DSOUND_TOC 0x8c114c4c
#define KUI_WINCE_CDDA_WORMS_KERNEL_BYTES 1071104
#define KUI_WINCE_CDDA_WORMS_PREFIX_CRC 0x231e8703
#define KUI_WINCE_CDDA_WORMS_BODY_CRC 0x47a76557
#define KUI_WINCE_CDDA_WORMS_SHA256_BYTES \
    0x3b,0xc1,0xb3,0x56,0x10,0xc9,0xa5,0xf8,0xd7,0xbf,0x8f,0xca,0x79,0x83,0x2a,0x8f, \
    0x81,0x58,0xc9,0xa9,0xd9,0x7a,0xc3,0xe2,0x17,0x18,0x43,0xf2,0x96,0x1a,0xdf,0xdc
#else
#error "Unknown kernel of Worms Armageddon's CD music group"
#endif
#ifndef KUI_WINCE_CDDA_WORMS_SOUND
#define KUI_WINCE_CDDA_WORMS_SOUND 0
#endif
#endif
