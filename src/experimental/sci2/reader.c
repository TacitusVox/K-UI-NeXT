/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI by TacitusVox. Read whole SD frames from continuous SCI captures.
 */
#include "reader.h"

struct burst {
    uint32_t lba, blocks, bytes;
    uint8_t *wire, *dst;
};

static bool overlaps(const void *a, size_t na, const void *b, size_t nb) {
    uintptr_t x = (uintptr_t)a, y = (uintptr_t)b;
    return x <= y ? y - x < na : x - y < nb;
}

bool sci2_prepare(struct sci2_reader *reader, uint8_t *slots, size_t bytes, uint32_t blocks) {
    if (!reader) return false;
    reader->slots = NULL;
    if (!slots || ((uintptr_t)slots & 31u) || blocks < 2 || blocks > 128 ||
        bytes < SCI2_SLOT_BYTES(blocks) ||
        (uintptr_t)slots > UINTPTR_MAX - SCI2_SLOT_BYTES(blocks) ||
        overlaps(reader, sizeof *reader, slots, SCI2_SLOT_BYTES(blocks)))
        return false;

    for (unsigned i = 0; i < 256; ++i) {
        unsigned reverse = 0;
        uint16_t crc = (uint16_t)(i << 8);
        for (unsigned bit = 0; bit < 8; ++bit) {
            reverse = (reverse << 1) | ((i >> bit) & 1u);
            crc = (uint16_t)((crc << 1) ^ ((crc & 0x8000u) ? 0x1021u : 0));
        }
        reader->reverse[i] = (uint8_t)reverse;
        reader->crc[i] = crc;
    }
    reader->burst_blocks = blocks;
    reader->slots = slots;
    reader->bursts = reader->pio_blocks = reader->tail_blocks = reader->max_gap = 0;
    return true;
}

/* Separate the inner loop so both tables stay in registers on SH-4. */
static bool decode(const uint8_t *raw, uint8_t *dst, const uint8_t *reverse,
                   const uint16_t *table) {
    uint16_t crc = 0;
    for (unsigned i = 0; i < 512; ++i) {
        uint8_t value = reverse[raw[i]];
        dst[i] = value;
        crc = (uint16_t)((crc << 8) ^ table[(crc >> 8) ^ value]);
    }
    return reverse[raw[512]] == (crc >> 8) && reverse[raw[513]] == (uint8_t)crc;
}

/* Only inspect a slot once its entire transfer and CMD12 have succeeded.
 * The command path consumed the first token. Further frames start at an
 * arbitrary offset. A non-fill byte other than a token is never skipped. */
static enum sci2_result unpack(struct sci2_reader *r, const struct burst *b) {
    const uint8_t *p = b->wire, *end = p + b->bytes;
    uint8_t *dst = b->dst;
    for (uint32_t block = 0; block < b->blocks; ++block) {
        if (block) {
            const uint8_t *start = p;
            while (p < end && *p == 0xff) ++p;
            uint32_t gap = (uint32_t)(p - start);
            if (gap > r->max_gap) r->max_gap = gap;
            if (p == end) return SCI2_SHORT;
            if (r->reverse[*p++] != 0xfe) return SCI2_TOKEN;
        }
        if (end - p < 514) return SCI2_SHORT;
        if (!decode(p, dst, r->reverse, r->crc)) return SCI2_CRC;
        p += 514;
        dst += 512;
    }
    return SCI2_OK;
}

static enum sci2_result quarantine(struct sci2_card *card) {
    card->poisoned = true;
    card->ready = false;
    return SCI2_POISONED;
}

/* Recovery is limited to an insufficient framing budget in a completed
 * capture. Never mask a bad CRC, a data error token or a DMA fault. */
static enum sci2_result read_exact(struct sci2_reader *r, struct sci2_card *c,
                                   const struct burst *b) {
    r->pio_blocks += b->blocks;
    return sci2_read_pio(c, b->lba, b->blocks, b->dst);
}

enum sci2_result sci2_read(struct sci2_reader *r, struct sci2_card *c,
                           uint32_t lba, uint32_t count, void *out) {
    if (!r || !c || !out || !count || !r->slots || !c->io.start || !c->io.finish)
        return SCI2_ARGUMENT;
    if (c->poisoned) return SCI2_POISONED;
    if (c->active) return SCI2_BUSY;
    if (!c->ready) return SCI2_CARD;
    uint64_t end = (uint64_t)lba + count;
    uint64_t limit = c->block_addressed ? (UINT64_C(1) << 32) : (UINT64_C(1) << 23);
    if (end > c->blocks || end > limit || count > UINT32_MAX / 512u ||
        (uintptr_t)out > UINTPTR_MAX - count * 512u)
        return SCI2_RANGE;
    uint32_t stride = SCI2_CAPTURE_BYTES(r->burst_blocks);
    if (overlaps(out, count * 512u, r->slots, 2u * stride) ||
        overlaps(out, count * 512u, r, sizeof *r))
        return SCI2_ARGUMENT;

    /* Even with zero fill the capture overshoots by less than one block.
     * Reserve one following sector on the card. Never ask DMA to clock
     * beyond the last LBA or a single-block request. */
    uint32_t remaining = count - (end == c->blocks || end == limit);
    uint8_t *dst = out;
    struct burst prev = {0};
    unsigned slot = 0;
    r->bursts = r->pio_blocks = r->tail_blocks = r->max_gap = 0;
    while (remaining >= 2) {
        uint32_t n = remaining < r->burst_blocks ? remaining : r->burst_blocks;
        struct burst next = {lba, n, SCI2_CAPTURE_BYTES(n), r->slots + slot * stride, dst};
        enum sci2_result status = sci2_begin(c, lba, n);
        if (status != SCI2_OK) return status;
        if (!c->io.start(c->io.ctx, next.wire, next.bytes)) return quarantine(c);
        ++r->bursts;

        enum sci2_result checked = prev.blocks ? unpack(r, &prev) : SCI2_OK;
        /* Always join, even when the previous slot failed. Only the backend
         * can certify ownership. Do not send commands on an uncertain bus. */
        status = c->io.finish(c->io.ctx);
        if (status != SCI2_OK && status != SCI2_SHORT) return quarantine(c);
        enum sci2_result stopped = sci2_stop(c);
        if (stopped != SCI2_OK) return stopped;
        if (status != SCI2_OK) return status;
        if (checked == SCI2_SHORT) checked = read_exact(r, c, &prev);
        if (checked != SCI2_OK) return checked;

        prev = next;
        slot ^= 1;
        remaining -= n;
        count -= n;
        dst += n * 512u;
        if (count) lba += n;
    }

    if (prev.blocks) {
        enum sci2_result status = unpack(r, &prev);
        if (status == SCI2_SHORT) status = read_exact(r, c, &prev);
        if (status != SCI2_OK) return status;
    }
    if (!count) return SCI2_OK;
    r->tail_blocks = count;
    struct burst tail = {.lba = lba, .blocks = count, .dst = dst};
    return read_exact(r, c, &tail);
}
