/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox). The caller owns the card, reader and bus lease.
 */
#ifndef KUI_SCI2_MEDIA_H
#define KUI_SCI2_MEDIA_H

#include "kui/media.h"
#include "reader.h"
#include "writer.h"

struct sci2_media {
    struct sci2_reader *reader;
    struct sci2_card *card;
    enum sci2_result result;
    struct sci2_writer *writer;
};

static uint64_t sci2_blocks(void *ctx) {
    struct sci2_card *card = ((struct sci2_media *)ctx)->card;
    return card->ready && !card->poisoned ? card->blocks : 0;
}

static int sci2_read_blocks(void *ctx, uint32_t lba, size_t count, uint8_t *out) {
    struct sci2_media *m = ctx;
    m->result = count > UINT32_MAX / 512u ? SCI2_RANGE :
        m->reader ? sci2_read(m->reader, m->card, lba, (uint32_t)count, out) :
        sci2_read_pio(m->card, lba, (uint32_t)count, out);
    return m->result == SCI2_OK ? 0 : -1;
}

static inline struct kui_media_ops sci2_read_only(struct sci2_media *m) {
    return (struct kui_media_ops){.ctx = m, .blocks = sci2_blocks, .read = sci2_read_blocks};
}
static inline int sci2_write_blocks(void *ctx, uint32_t lba, size_t count, const uint8_t *src) {
    struct sci2_media *m = ctx;
    m->result = count > UINT32_MAX / 512u ? SCI2_RANGE :
        sci2_write(m->writer, m->card, lba, (uint32_t)count, src);
    return m->result == SCI2_OK ? 0 : -1;
}

static inline int sci2_sync_blocks(void *ctx) {
    struct sci2_media *m = ctx;
    m->result = sci2_sync(m->card);
    return m->result == SCI2_OK ? 0 : -1;
}

/* Explicit opt-in. A writer without a DMA reader can still check guards
 * through the command path. Never make a read-only mount writable. */
static inline struct kui_media_ops sci2_read_write(struct sci2_media *m) {
    struct kui_media_ops ops = sci2_read_only(m);
    if (m->writer) {
        ops.write = sci2_write_blocks;
        ops.sync = sci2_sync_blocks;
    }
    return ops;
}

#endif
