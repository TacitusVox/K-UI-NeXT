/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI read-only adapter. The caller owns the card, reader and bus lease.
 */
#ifndef KUI_SCI2_MEDIA_H
#define KUI_SCI2_MEDIA_H

#include "kui/media.h"
#include "reader.h"

struct sci2_media {
    struct sci2_reader *reader;
    struct sci2_card *card;
    enum sci2_result result;
};

static uint64_t sci2_blocks(void *ctx) {
    struct sci2_card *card = ((struct sci2_media *)ctx)->card;
    return card->ready && !card->poisoned ? card->blocks : 0;
}

static int sci2_read_blocks(void *ctx, uint32_t lba, size_t count, uint8_t *out) {
    struct sci2_media *m = ctx;
    m->result = count > UINT32_MAX / 512u ? SCI2_RANGE :
        sci2_read(m->reader, m->card, lba, (uint32_t)count, out);
    return m->result == SCI2_OK ? 0 : -1;
}

static inline struct kui_media_ops sci2_read_only(struct sci2_media *m) {
    return (struct kui_media_ops){.ctx = m, .blocks = sci2_blocks, .read = sci2_read_blocks};
}
#endif
