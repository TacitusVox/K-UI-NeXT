/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_PACK_HOOK_H
#define KUI_PACK_HOOK_H
#include "kui/game_metadata.h"
#include "kui/retail_image.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The pack-disc hand-over hook (docs/pack-hook-proof-spec.md, section 4).
 * K-UI prepares one file of its own on the card with a changed copy of each
 * transfer file's fifth sector and 32 test sectors, and points the disc map
 * at it. This module holds every decision and all arithmetic; the callbacks
 * read the image, publish the file and read the card. The image's files are
 * never written. Linked into K-UI only. */
#define KUI_PACK_HOOK_SPARE 32u          /* Sectors with the test pattern. */
#define KUI_PACK_HOOK_GUARD 16u          /* Kept free on each side of them. */
#define KUI_PACK_HOOK_FILES 4u           /* Transfer files hooked at most. */
#define KUI_PACK_HOOK_COPIES 32u         /* Files of that name noted at most. */
#define KUI_PACK_HOOK_RUNS (KUI_PACK_HOOK_FILES+1u)
#define KUI_PACK_HOOK_CANDIDATES 4u      /* Free runs tried, largest first. */
#define KUI_PACK_HOOK_DIRECTORIES 1024u
#define KUI_PACK_HOOK_RECORDS 8192u
#define KUI_PACK_HOOK_LEVELS 8u
#define KUI_PACK_HOOK_STUB_MAX 1536u     /* From 100h to the scratch at 700h. */
#define KUI_PACK_HOOK_TEXT 64u           /* The launch report's field. */

enum kui_pack_hook_result {
    KUI_PACK_HOOK_OK, KUI_PACK_HOOK_CANCELLED, KUI_PACK_HOOK_ARGUMENT,
    KUI_PACK_HOOK_MEMORY, KUI_PACK_HOOK_READ, KUI_PACK_HOOK_DESCRIPTOR,
    KUI_PACK_HOOK_RECORD, KUI_PACK_HOOK_DIRECTORY, KUI_PACK_HOOK_COUNT,
    KUI_PACK_HOOK_LEVEL, KUI_PACK_HOOK_EXTENT, KUI_PACK_HOOK_UNKNOWN,
    KUI_PACK_HOOK_MANY, KUI_PACK_HOOK_NO_SPACE, KUI_PACK_HOOK_PLACE,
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
/* What a transfer file is known by, and the code that goes into it. */
struct kui_pack_hook_code {
    const char *name;
    uint32_t bytes;
    uint8_t sha256[32];
    const uint8_t *stub;
    size_t stub_bytes;
};
struct kui_pack_hook_copy {uint32_t lba,bytes;bool known;};
struct kui_pack_hook_run {
    uint32_t lba,sectors;       /* The sectors replaced. */
    uint32_t track,block,blocks;/* The track's file blocks they touch. */
    uint32_t at;                /* The run's first block in the hook file. */
    uint8_t before[2048],after[2048]; /* The image's neighbouring sectors. */
};
struct kui_pack_hook {
    bool stop;
    /* Recorded whether or not the hook is applied. */
    uint32_t directories,records,copy_count,hooked;
    struct kui_pack_hook_copy copies[KUI_PACK_HOOK_COPIES];
    uint32_t free_lba,free_sectors,free_track,free_sector_bytes; /* The largest free run. */
    uint32_t spare_lba;         /* 0 until one is chosen. */
    uint32_t blocks,card_lba,slots_before,slots_after;
    uint32_t at;                /* The sector or block a failure is about. */
    /* The hook file in memory, and its runs. */
    uint32_t run_count;
    struct kui_pack_hook_run runs[KUI_PACK_HOOK_RUNS];
    uint8_t *data;
};

/* Word w of the spare run. */
uint32_t kui_pack_hook_pattern(uint32_t fad,uint32_t word);
/* The transfer file's fifth sector as the game will read it. `original` is
 * the image's; only its first 244 bytes are used. False, with `out` cleared,
 * for a stub that does not fit or a first instruction that is not the known
 * one. */
bool kui_pack_hook_sector(const uint8_t original[2048],const uint8_t *stub,size_t stub_bytes,
    uint32_t fad,bool stop,uint8_t out[2048]);

/* The reading part (4.2 to 4.4): walks the volume, finds the transfer files
 * and spare sectors, and builds the hook file in memory. `map` is the
 * launch's own, already valid. root_lba is the root directory's transfer
 * file. Call kui_pack_hook_free afterwards, whatever the result. */
enum kui_pack_hook_result kui_pack_hook_read(struct kui_pack_hook *,const struct kui_pack_hook_ops *,
    const struct kui_pack_hook_code *,const struct kui_retail_manifest *map,uint32_t root_lba,bool stop);
/* The writing part (4.4 to 4.6): publishes the file, changes a copy of the
 * map, checks it through the production image reader, and only then replaces
 * `map`. Any other result leaves `map` as it was. `slots` is the selected
 * module's capacity. */
enum kui_pack_hook_result kui_pack_hook_apply(struct kui_pack_hook *,const struct kui_pack_hook_ops *,
    struct kui_retail_manifest *map,uint32_t slots);
/* The map with each run's blocks at card_lba + run.at. `out` is a separate
 * map, meaningful only for OK. */
enum kui_pack_hook_result kui_pack_hook_map(const struct kui_pack_hook *,
    const struct kui_retail_manifest *map,uint32_t card_lba,uint32_t slots,struct kui_retail_manifest *out);
void kui_pack_hook_free(struct kui_pack_hook *);

const char *kui_pack_hook_result_text(enum kui_pack_hook_result);
/* The launch report's reader text. */
void kui_pack_hook_reader_text(const struct kui_pack_hook *,enum kui_pack_hook_result,
    char out[KUI_PACK_HOOK_TEXT]);
#endif
