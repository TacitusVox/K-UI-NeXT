/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 */
#ifndef KUI_SCI2_SCRATCH_H
#define KUI_SCI2_SCRATCH_H

#include "kui/media.h"

enum { SCI2_TX_BLOCKS = 4096 };

struct sci2_scratch {
    uint32_t first; /* Absolute LBA of the payload. Zero until verified. */
    uint32_t cookie;
    char path[32];
    uint32_t volume_start, volume_count, capacity;
    unsigned id;
};

/* Exclusive access from create through final verification. Only the reference
 * driver mounts the filesystem. Failed sessions can leave a uniquely named
 * scratch file but never reuse one from an earlier run. */
const char *sci2_scratch_create(const struct kui_media_ops *media, struct sci2_scratch *file,
                                uint32_t cookie);
const char *sci2_scratch_guards(const struct kui_media_ops *media, const struct sci2_scratch *file);
/* Supply a 2 MiB buffer. This regenerates the original payload only. */
void sci2_scratch_seed(const struct sci2_scratch *file, uint8_t *payload);
/* NULL expected selects the initial prefill. Remove only after a full match. */
const char *sci2_scratch_verify(const struct kui_media_ops *media, const struct sci2_scratch *file,
                                const uint8_t *expected, bool remove);

#endif
