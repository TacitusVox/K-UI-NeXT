/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SMASH_GENESIS_H
#define KUI_SMASH_GENESIS_H
/* K-UI's own start of Smash Pack's ten Genesis games
 * (docs/smash-genesis-start-spec.md). The menu's module hands over to
 * retail-smash-native-menu.kui, read to KUI_SMASH_GENESIS_MODULE, and stays
 * in memory: its disc reader goes on serving the emulator. */
#define KUI_SMASH_GENESIS_MODULE 0x8cc00000
#define KUI_SMASH_GENESIS_CAP_OFFSET 0x1e0   /* "KUISGEN1", 1, 16 */
#define KUI_SMASH_GENESIS_CAP0 0x5349554b
#define KUI_SMASH_GENESIS_CAP1 0x314e4547
#define KUI_SMASH_GENESIS_LAUNCH_OFFSET 0x200
#define KUI_SMASH_GENESIS_LAUNCH_BYTES 160
/* The emulator, where the disc's launcher would have read it, and GINXFER's
 * header, which holds what the launcher passes to the emulator. */
#define KUI_SMASH_GENESIS_SOURCE 0x8ce00000
#define KUI_SMASH_GENESIS_SECTORS 903
#define KUI_SMASH_GENESIS_GIN 0x8cfd0000
/* The menu's launcher: the word that names its file read, and the read. */
#define KUI_SMASH_GENESIS_READ_WORD 0x8c015e4c
#define KUI_SMASH_GENESIS_READ 0x8c03a73e
/* The companion: what the emulator's heap is asked to leave. Its heap ends
 * 4 MiB below the end of memory, which the game's own file begins at. */
#define KUI_SMASH_GENESIS_COMPANION 0x8cbf8000
#define KUI_SMASH_GENESIS_COMPANION_BYTES 0x8000
#ifndef __ASSEMBLER__
#include <stddef.h>
#include <stdint.h>
/* On the card: the first 16 bytes, then zeros. Written by the menu's module
 * after the whole module has passed its CRC32. */
struct kui_smash_genesis_launch {
    uint32_t magic0,magic1,version,bytes;
    uint32_t runtime;            /* struct kui_smash_menu_loader_runtime */
    uint32_t video;              /* struct kui_smash_phase_video_seed */
    uint32_t ccr;
    uint32_t frame[21];          /* as GINXFER enters the emulator */
    uint32_t reserved[11],crc32; /* of everything before it */
};
_Static_assert(sizeof(struct kui_smash_genesis_launch)==KUI_SMASH_GENESIS_LAUNCH_BYTES,
    "Genesis launch record");
#endif
#endif
