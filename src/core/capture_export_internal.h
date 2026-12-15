/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_CAPTURE_EXPORT_INTERNAL_H
#define KUI_CAPTURE_EXPORT_INTERNAL_H
#include "kui/capture_export.h"
size_t kui_export_deflate(const uint8_t *,size_t,uint8_t *,size_t);
bool kui_export_inflate(const uint8_t *,size_t,uint8_t *,size_t);

/* Track hashes always cover the original raw bytes, before extracting data
 * or swapping CDDA samples. Only SHA jobs have a source SHA to compare. */
struct kui_export_track_hash {
    uint32_t crc;
    struct kui_sha256 sha;
};
void kui_export_hash_begin(struct kui_export_track_hash *,const struct kui_checkpoint *);
void kui_export_hash_update(struct kui_export_track_hash *,const struct kui_checkpoint *,const void *,size_t);
bool kui_export_hash_matches(const struct kui_export_track_hash *,const struct kui_checkpoint *,unsigned);

static inline const uint8_t *kui_export_payload(const uint8_t raw[KUI_RAW_BYTES],uint8_t mode) {
    if((mode && raw[15]!=mode) || !kui_sector_edc_valid(raw)) return NULL;
    /* EDC validation admits only Mode 1 and Mode 2 Form 1. */
    return raw+(raw[15]==1u?16u:24u);
}

/* Verify an existing file by decoding it against the captured tracks. No
 * compressor, output write or sync callback is required on this path. */
enum kui_capture_export_result kui_export_verify(const struct kui_capture_plan *,
    const struct kui_checkpoint *,const struct kui_capture_export_io *,uint64_t,
    struct kui_capture_export_report *);
enum kui_capture_export_result kui_export_chd(const struct kui_capture_plan *,
    const struct kui_checkpoint *,const struct kui_capture_export_io *,uint64_t,
    struct kui_capture_export_report *);
#endif
