/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_ARTWORK_CLEANUP_H
#define KUI_ARTWORK_CLEANUP_H
#include "kui/probe.h"
/* Exclusive storage worker, card already mounted. Returns false when cleanup
 * was deferred/interrupted. removed counts only successful unlinks. */
bool kui_artwork_cleanup_mounted(unsigned *removed,kui_log_fn log,kui_cancel_fn cancel);
/* Only current, CRC-checked download records are eligible for reuse. */
struct kui_cover_record;
typedef void (*kui_download_record_fn)(void *ctx,const struct kui_cover_record *record,const char key[33]);
bool kui_artwork_visit_downloads(kui_download_record_fn visit,void *ctx,kui_cancel_fn cancel);
/* Mounted scan worker. Caller frees the sorted, distinct sizes found at
 * least twice. An empty hint is also valid if the inventory exceeds budget. */
bool kui_media_size_inventory(uint32_t **sizes,unsigned *count,kui_cancel_fn cancel);
#endif
