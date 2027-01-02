/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_ARMADA_CE_STREAM_SEED_H
#define KUI_ARMADA_CE_STREAM_SEED_H
#include "kui/armada_ce_excerpt_pool.h"
#include "kui/retail_image.h"
#include "kui/wince_cdda_profiles.h"
#include "kui/wince_cdda_wwp_kernel.h"

/* Authored pre-boot metadata only. Audio remains in the user's image; the
 * package contains a blank fixed wire map, never proprietary PCM. */
#define KUI_ARMADA_CE_STREAM_MAGIC UINT32_C(0x32584543) /* CEX2 */
#define KUI_ARMADA_CE_STREAM_VERSION 2u
#define KUI_ARMADA_CE_STREAM_SEED_WORDS 16u
#define KUI_ARMADA_CE_STREAM_SEED_BYTES 64u
#define KUI_ARMADA_CE_STREAM_SOURCE_BEGIN (KUI_ARMADA_CE_EXCERPT_POOL_BEGIN+64u)
/* K-UI writes the legacy CEX2 wire description. After the stage checks
 * that exact description, only the live source start and extent change.
 * Anchor the controller, map and workspace at the unchanged upper end. */
#define KUI_ARMADA_CE_STREAM_WIRE_SOURCE_BYTES 352800u
#if KUI_CE_CDDA_COMPACT
#if !KUI_WINCE_CDDA_WWP || KUI_ARMADA_CE_STREAM_MANATEE || KUI_ARMADA_CE_CDDA_VMU
#error "compact layout requires a standalone WWP DirectSound stream"
#endif
#define KUI_ARMADA_CE_STREAM_SOURCE_BYTES (KUI_ARMADA_CE_STREAM_WIRE_SOURCE_BYTES-0x40000u)
#else
#define KUI_ARMADA_CE_STREAM_SOURCE_BYTES KUI_ARMADA_CE_STREAM_WIRE_SOURCE_BYTES
#endif
#define KUI_ARMADA_CE_STREAM_RING_BYTES 352768u
#define KUI_ARMADA_CE_STREAM_CODE_BEGIN (KUI_ARMADA_CE_EXCERPT_POOL_END-0x29000u)
#define KUI_ARMADA_CE_STREAM_CODE_END (KUI_ARMADA_CE_EXCERPT_POOL_END-0x11000u)
#define KUI_ARMADA_CE_STREAM_MAP_BEGIN KUI_ARMADA_CE_STREAM_CODE_END
#define KUI_ARMADA_CE_STREAM_WORK_BEGIN (KUI_ARMADA_CE_EXCERPT_POOL_END-0x10000u)
#define KUI_ARMADA_CE_STREAM_WORK_END (KUI_ARMADA_CE_EXCERPT_POOL_END-0x1000u)
#define KUI_ARMADA_CE_STREAM_GUARD_END KUI_ARMADA_CE_EXCERPT_POOL_END
#define KUI_ARMADA_CE_STREAM_MAP_CRC_WORD 6u
#if KUI_CE_CDDA_COMPACT
_Static_assert(KUI_ARMADA_CE_EXCERPT_POOL_BEGIN==0x8cf90000u &&
    KUI_ARMADA_CE_STREAM_CODE_BEGIN==0x8cfa7000u &&
    KUI_ARMADA_CE_STREAM_MAP_BEGIN==0x8cfbf000u &&
    KUI_ARMADA_CE_STREAM_WORK_BEGIN==0x8cfc0000u &&
    KUI_ARMADA_CE_STREAM_WORK_END==0x8cfcf000u &&
    KUI_ARMADA_CE_STREAM_GUARD_END==0x8cfd0000u,
    "compact pool moved outside the checked high RAM layout");
#endif
struct kui_armada_ce_stream_seed {
    uint32_t words[KUI_ARMADA_CE_STREAM_SEED_WORDS];
    uint8_t wire[KUI_RETAIL_IMAGE_WIRE_BYTES];
};
/* The pool whose addresses the packaged blank seed carries. K-UI recognises
 * the seed by its sound profile's (kui_wince_cdda_seed_pool). A kernel of World
 * Party's group with a lower RAM end has its pool elsewhere: its stage moves
 * the two addresses there before it checks and copies the seed. */
#if defined(KUI_WINCE_CDDA_WWP) && KUI_WINCE_CDDA_WWP == 1
#define KUI_ARMADA_CE_STREAM_BLANK_POOL ((uint32_t)KUI_WINCE_CDDA_WWP_POOL_BEGIN)
#if KUI_CE_CDDA_COMPACT || KUI_WINCE_CDDA_WWP_POOL_END-KUI_WINCE_CDDA_WWP_POOL_BYTES != KUI_WINCE_CDDA_WWP_POOL_BEGIN
#define KUI_ARMADA_CE_STREAM_MOVED_POOL 1
#endif
#else
#define KUI_ARMADA_CE_STREAM_BLANK_POOL KUI_ARMADA_CE_EXCERPT_POOL_BEGIN
#endif
#define KUI_ARMADA_CE_STREAM_BLANK_SOURCE (KUI_ARMADA_CE_STREAM_BLANK_POOL+64u)
#define KUI_ARMADA_CE_STREAM_BLANK_MAP (KUI_ARMADA_CE_STREAM_BLANK_POOL+0x6f000u)
#define KUI_ARMADA_CE_STREAM_BLANK_WORDS \
    {KUI_ARMADA_CE_STREAM_MAGIC,KUI_ARMADA_CE_STREAM_VERSION, \
     KUI_ARMADA_CE_STREAM_BLANK_SOURCE,KUI_ARMADA_CE_STREAM_WIRE_SOURCE_BYTES, \
     KUI_ARMADA_CE_STREAM_BLANK_MAP,KUI_RETAIL_IMAGE_WIRE_BYTES,0, \
     KUI_ARMADA_CE_STREAM_RING_BYTES,0,0,0,0,0,0,0,0}
_Static_assert(sizeof(struct kui_armada_ce_stream_seed)==4160u,"stream seed ABI");
_Static_assert(KUI_ARMADA_CE_STREAM_SOURCE_BEGIN+KUI_ARMADA_CE_STREAM_SOURCE_BYTES<=
    KUI_ARMADA_CE_STREAM_CODE_BEGIN,"source/controller separation");
_Static_assert(KUI_ARMADA_CE_STREAM_CODE_END==KUI_ARMADA_CE_STREAM_MAP_BEGIN &&
    KUI_ARMADA_CE_STREAM_MAP_BEGIN+KUI_RETAIL_IMAGE_WIRE_BYTES==KUI_ARMADA_CE_STREAM_WORK_BEGIN,
    "controller/map/work separation");
static inline bool kui_armada_ce_stream_seed_header_valid(const uint32_t *words) {
    if(!words || words[0]!=KUI_ARMADA_CE_STREAM_MAGIC ||
       words[1]!=KUI_ARMADA_CE_STREAM_VERSION ||
       words[2]!=KUI_ARMADA_CE_STREAM_SOURCE_BEGIN || words[3]!=KUI_ARMADA_CE_STREAM_SOURCE_BYTES ||
       words[4]!=KUI_ARMADA_CE_STREAM_MAP_BEGIN || words[5]!=KUI_RETAIL_IMAGE_WIRE_BYTES ||
       words[7]!=KUI_ARMADA_CE_STREAM_RING_BYTES) return false;
    for(unsigned i=8u;i<KUI_ARMADA_CE_STREAM_SEED_WORDS;i++) if(words[i]) return false;
    return true;
}
#if KUI_ARMADA_CE_STREAM_MOVED_POOL
/* Only for the packaged seed, once: a second call finds the moved addresses
 * and refuses, like any other header. */
static inline bool kui_armada_ce_stream_seed_move(uint32_t *words) {
    if(!words || words[2]!=KUI_ARMADA_CE_STREAM_BLANK_SOURCE ||
       words[4]!=KUI_ARMADA_CE_STREAM_BLANK_MAP) return false;
#if KUI_CE_CDDA_COMPACT
    if(words[3]!=KUI_ARMADA_CE_STREAM_WIRE_SOURCE_BYTES) return false;
    words[3]=KUI_ARMADA_CE_STREAM_SOURCE_BYTES;
#endif
    words[2]=KUI_ARMADA_CE_STREAM_SOURCE_BEGIN;words[4]=KUI_ARMADA_CE_STREAM_MAP_BEGIN;
    return true;
}
#endif
/* The pool that K-UI finds in the blank seed and the KUICDK01 record of each
 * sound profile's modules. */
static inline uint32_t kui_wince_cdda_seed_pool(enum kui_wince_cdda_profile profile) {
    return profile==KUI_WINCE_CDDA_WORMS_WORLD_PARTY?(uint32_t)KUI_WINCE_CDDA_WWP_POOL_BEGIN:
        profile==KUI_WINCE_CDDA_WORMS_ARMAGEDDON?0x8ce70000u:0x8cf50000u;
}
/* The shared menu validates the selected module's placement rather than its
 * own compilation profile. Never fill one runtime's wire seed in another. */
static inline bool kui_wince_cdda_seed_header_valid(const uint32_t *words,
        enum kui_wince_cdda_profile profile) {
    uint32_t pool=kui_wince_cdda_seed_pool(profile);
    if(!words || !kui_wince_cdda_disc(profile) ||
       words[0]!=KUI_ARMADA_CE_STREAM_MAGIC || words[1]!=KUI_ARMADA_CE_STREAM_VERSION ||
       words[2]!=pool+64u || words[3]!=KUI_ARMADA_CE_STREAM_WIRE_SOURCE_BYTES ||
       words[4]!=pool+0x6f000u || words[5]!=KUI_RETAIL_IMAGE_WIRE_BYTES ||
       words[7]!=KUI_ARMADA_CE_STREAM_RING_BYTES) return false;
    for(unsigned i=8u;i<KUI_ARMADA_CE_STREAM_SEED_WORDS;i++) if(words[i]) return false;
    return true;
}
/* Call after the canonical full wire decoder. Do not use an async-sized
 * truncated manifest: both raw audio files must have every mapped block. */
static inline bool kui_armada_ce_stream_map_valid(const struct kui_retail_manifest *map) {
    return kui_wince_cdda_runtime_manifest_valid(map,KUI_WINCE_CDDA_COMPILED_PROFILE);
}
static inline bool kui_armada_ce_stream_maps_match(const struct kui_retail_manifest *full,
        const struct kui_retail_manifest *data) {
    if(!full || !data || full->track_count!=data->track_count ||
       full->card_sectors!=data->card_sectors || full->partition_start!=data->partition_start ||
       full->partition_end!=data->partition_end || full->storage_transport!=data->storage_transport ||
       full->session_lba!=data->session_lba || full->boot_lba!=data->boot_lba ||
       full->boot_bytes!=data->boot_bytes || full->flags!=data->flags ||
       full->boot_crc32!=data->boot_crc32 || full->ip_crc32!=data->ip_crc32 ||
       full->gdi_crc32!=data->gdi_crc32) return false;
    for(unsigned i=0;i<full->track_count;i++) {
        const struct kui_retail_track *a=&full->slots[i].track,*b=&data->slots[i].track;
        if(a->start_lba!=b->start_lba || a->end_lba!=b->end_lba ||
           a->control!=b->control || kui_retail_track_file_offset(a)!=kui_retail_track_file_offset(b)) return false;
    }
    return true;
}
#endif
