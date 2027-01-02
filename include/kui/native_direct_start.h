/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_DIRECT_START_H
#define KUI_NATIVE_DIRECT_START_H
#include "kui/game_metadata.h"
#include <stdbool.h>
#include <stdint.h>

/* Direct start (docs/cdda-f2-handover-spec.md, 5.2): with the CD music
 * reader, K-UI starts a reviewed launcher disc's game program in place of
 * its launcher. K-UI's builds only (Makefile.dc sets 1 for games_retail.o);
 * K-UI withdraws the route by 0, with no new reader. */
#ifndef KUI_NATIVE_DIRECT_START
#define KUI_NATIVE_DIRECT_START 0
#endif
struct kui_native_direct_start {
    const char *product,*version,*region;   /* IP.BIN fields, exact */
    uint32_t ip_crc32;                      /* the boot sectors, as map->ip_crc32 */
    uint32_t launcher_bytes;
    uint8_t launcher_sha256[32];
    const char *target;                     /* a file name, at most 16 characters */
    uint32_t target_bytes;
    uint8_t target_sha256[32];
    /* The root directory's folder that holds the target, at most 16
     * characters (docs/pack-quake3-cdda-spec.md, 5.1); NULL: the root
     * directory itself. */
    const char *folder;
};
/* Reads no file: a row for a valid native GD-ROM IP.BIN that is not Windows
 * CE, whose boot file is 1ST_READ.BIN, and whose product, version, area and
 * boot file size are the row's; NULL otherwise. */
const struct kui_native_direct_start *kui_native_direct_start_candidate(
    const struct kui_game_metadata *metadata);
/* The boot sectors' CRC32 and the boot file's SHA-256 are the row's. */
bool kui_native_direct_start_launcher(const struct kui_native_direct_start *row,
    uint32_t ip_crc32,const uint8_t sha256[32]);
/* The game file's size and SHA-256 are the row's. */
bool kui_native_direct_start_target(const struct kui_native_direct_start *row,
    uint32_t bytes,const uint8_t sha256[32]);
#endif
