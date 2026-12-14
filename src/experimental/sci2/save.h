/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_SAVE_H
#define KUI_SCI2_SAVE_H

#include "kui/media.h"

#define SCI2_PATH_BYTES 32
#define SCI2_REPORT_BYTES 12288

/* Standalone bench only, after all timed reads and SCI2 port release.
 * Return NULL and the published FatFs path on success. Never reuse a name
 * belonging to an existing report or an interrupted save. */
const char *sci2_save(const struct kui_media_ops *media, const char *text,
                      char path[SCI2_PATH_BYTES]);

#endif
