/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_SHORT_START_H
#define KUI_NATIVE_SHORT_START_H
#include "kui/game_metadata.h"
#include <stdbool.h>
#include <stdint.h>

/* Short start (docs/cdda-4-wheel-thunder-study.md, section 5): with the CD
 * music reader, K-UI starts a reviewed boot file without the unused bytes at
 * its end. The program starts at the same sector and has a smaller size.
 * K-UI's builds only (Makefile.dc sets 1 for games_retail.o); K-UI withdraws
 * the route by 0, with no new reader. */
#ifndef KUI_NATIVE_SHORT_START
#define KUI_NATIVE_SHORT_START 0
#endif
struct kui_native_short_start {
    const char *product,*version,*region,*bootfile;  /* IP.BIN fields, exact */
    uint32_t ip_crc32;                                /* the boot sectors, as map->ip_crc32 */
    uint32_t file_bytes;                              /* the boot file on the disc */
    uint32_t program_bytes;                           /* its first bytes: the program */
    uint8_t program_sha256[32];                       /* of those first bytes */
};
/* Reads no file: a row for a valid native GD-ROM IP.BIN that is not Windows
 * CE, whose product, version, area, boot file name, boot sectors' CRC32 and
 * boot file size are the row's; NULL otherwise. */
const struct kui_native_short_start *kui_native_short_start_candidate(
    const struct kui_game_metadata *metadata,uint32_t ip_crc32);
/* The shortened program's size and SHA-256 are the row's. */
bool kui_native_short_start_program(const struct kui_native_short_start *row,
    uint32_t bytes,const uint8_t sha256[32]);
#endif
