/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_PACK_HOOK_H
#define KUI_PACK_HOOK_H
#include "kui/game_metadata.h"
#include "kui/retail_image.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The pack-disc hand-over hook (docs/pack-quake3-background-spec.md). K-UI
 * prepares one file of its own on the card with a changed copy of one disc
 * sector, and points the disc map at it. This module holds every decision
 * and all arithmetic; the callbacks read the image, publish the file and
 * read the card. The image's files are never written. Linked into K-UI
 * only. */
#define KUI_PACK_HOOK_PROGRAMS 4u        /* Rows in the stub's block. */
#define KUI_PACK_HOOK_STUB_MAX 1536u     /* From 100h of the sector, the block included. */
#define KUI_PACK_HOOK_TEXT 64u           /* The launch report's reader field. */
#define KUI_PACK_HOOK_FILE_BLOCKS 6u     /* A raw sector and its neighbours' ends. */

/* A program that the disc's transfer file can start. */
struct kui_pack_program {
    uint32_t staged,sectors;                /* As the launcher fills the header. */
    uint32_t vector,normal,fpu,original;    /* The program's SDK SCI family. */
    uint32_t exit_word;                     /* Offset in the program; 0: none. */
};
/* A reviewed pack disc: addresses and hashes, no byte of its files. */
struct kui_pack_disc {
    const char *product,*version,*region;   /* IP.BIN fields, exact. */
    uint32_t ip_crc32,launcher_bytes;       /* The boot sectors, as map->ip_crc32. */
    uint8_t launcher_sha256[32];
    uint32_t transfer_bytes;                /* GINXFER.BIN in the root directory. */
    uint8_t transfer_sha256[32];
    uint32_t program_count;                 /* 1 to 4. */
    struct kui_pack_program programs[KUI_PACK_HOOK_PROGRAMS];
};
/* Reads no file: a row for a valid native GD-ROM IP.BIN that is not Windows
 * CE, whose boot file is 1ST_READ.BIN, and whose product, version, area and
 * boot file size are the row's; NULL otherwise. */
const struct kui_pack_disc *kui_pack_disc_candidate(const struct kui_game_metadata *);
/* The boot sectors' CRC32 and the launcher's SHA-256 are the row's. */
bool kui_pack_disc_launcher(const struct kui_pack_disc *,uint32_t ip_crc32,const uint8_t sha256[32]);

enum kui_pack_hook_result {
    KUI_PACK_HOOK_OK, KUI_PACK_HOOK_CANCELLED, KUI_PACK_HOOK_ARGUMENT,
    KUI_PACK_HOOK_MEMORY, KUI_PACK_HOOK_READ, KUI_PACK_HOOK_UNKNOWN, KUI_PACK_HOOK_PLACE,
    KUI_PACK_HOOK_BLOCKS, KUI_PACK_HOOK_SLOTS, KUI_PACK_HOOK_PUBLISH,
    KUI_PACK_HOOK_MAP, KUI_PACK_HOOK_CHECK, KUI_PACK_HOOK_RESULTS
};
/* Each callback returns IO_OK, IO_ERROR or IO_CANCELLED. */
struct kui_pack_hook_ops {
    void *context;
    /* One data sector of the image, 2048 user bytes. */
    enum kui_game_metadata_io_result (*read_sector)(void *,uint32_t lba,uint8_t out[2048]);
    /* 512-byte blocks of map track `track`'s file, block 0 being the one its
     * first extent starts with. */
    enum kui_game_metadata_io_result (*read_blocks)(void *,uint32_t track,uint32_t block,
        uint32_t count,uint8_t *out);
    /* Write the hook file as one contiguous piece and return its place. */
    enum kui_game_metadata_io_result (*publish)(void *,const struct kui_retail_manifest *,
        const uint8_t *data,uint32_t bytes,uint32_t *card_lba);
    /* One block of the card, by the map's block numbers. */
    enum kui_game_metadata_io_result (*read_card)(void *,uint32_t lba,uint8_t out[512]);
};
/* The transfer file at `lba`, read whole: OK, with its fifth sector, which
 * holds its code, in `code`; UNKNOWN if its size or SHA-256 is not the
 * row's. `at` is the sector a failure is about. */
enum kui_pack_hook_result kui_pack_hook_transfer(const struct kui_pack_hook_ops *,
    const struct kui_pack_disc *,uint32_t lba,uint32_t bytes,uint8_t code[2048],uint32_t *at);
#define KUI_PACK_HOOK_CODE_SECTOR 4u     /* That sector within the file. */
/* The fifth sector as the game will read it (spec 3.2 and 3.3). Only the
 * first 244 bytes of `code` are used. False, with `out` cleared, for a stub
 * that does not fit, a row without 1 to 4 programs, or a first instruction
 * that is not the known one. */
bool kui_pack_hook_sector(const uint8_t code[2048],const struct kui_pack_disc *,
    const uint8_t *stub,size_t stub_bytes,uint8_t out[2048]);

struct kui_pack_hook {
    uint32_t lba;               /* The sector replaced. */
    uint32_t track,block,blocks;/* The track's file blocks it touches: the hook file. */
    uint32_t card_lba,slots_before,slots_after;
    uint32_t at;                /* The sector a failure is about. */
    uint8_t data[KUI_PACK_HOOK_FILE_BLOCKS*512u]; /* The hook file. */
    uint8_t sector[2048];       /* The prepared sector, */
    uint8_t before[2048],after[2048]; /* and its neighbours in the image. */
};

/* The reading part: the track file's blocks that hold sector `lba`, with
 * the 2048 prepared bytes in it. `map` is the launch's own, already valid. */
enum kui_pack_hook_result kui_pack_hook_read(struct kui_pack_hook *,const struct kui_pack_hook_ops *,
    const struct kui_retail_manifest *map,uint32_t lba,const uint8_t prepared[2048]);
/* The writing part: publishes the file, changes a copy of the map, checks
 * it as the stand-alone New module's stage does and through the production
 * image reader, and only then replaces `map`. Any other result leaves `map`
 * as it was. `slots` is the selected module's capacity. */
enum kui_pack_hook_result kui_pack_hook_apply(struct kui_pack_hook *,const struct kui_pack_hook_ops *,
    struct kui_retail_manifest *map,uint32_t slots);
/* The map with the sector's blocks at card_lba. `out` is a separate map,
 * meaningful only for OK. */
enum kui_pack_hook_result kui_pack_hook_map(const struct kui_pack_hook *,
    const struct kui_retail_manifest *map,uint32_t card_lba,uint32_t slots,struct kui_retail_manifest *out);

const char *kui_pack_hook_result_text(enum kui_pack_hook_result);
#endif
