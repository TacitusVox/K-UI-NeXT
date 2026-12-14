/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_SAMPLE_H
#define KUI_SCI2_SAMPLE_H

#include "kui/media.h"

#define SAMPLE_SECTORS 2048u
#define SAMPLE_BYTES (512u * SAMPLE_SECTORS)

/* Return NULL only for a single run with at least one sector after it. */
const char *sci2_sample_lba(const struct kui_media_ops *media, uint32_t *lba);
#endif
