/* SPDX-License-Identifier: GPL-3.0-only
 * The CD music study of SCI2 (docs/cdda-sci2-study.md): a link harness that
 * pulls in exactly SCI2's read path (open, card init, prepare, bounded and
 * streamed reads, close), so that --gc-sections leaves only that code.
 * Never run; only linked and measured. The buffers are the caller's in a
 * real user and are reported apart. */
#include "sh4.h"
#include "reader.h"
#define BURST 16u
static struct sci2_sh4 port;
static struct sci2_card card;
static struct sci2_reader rd;
static uint8_t slots[SCI2_SLOT_BYTES(BURST)] __attribute__((aligned(32)));
static uint8_t out[BURST * 512u] __attribute__((aligned(32)));
int start(void) {
    struct sci2_io io;
    if (!sci2_sh4_open(&port, &io)) return 1;
    if (sci2_card_init(&card, &io) != SCI2_OK) return 2;
    if (!sci2_prepare(&rd, slots, sizeof slots, BURST)) return 3;
    if (sci2_read_stream(&rd, &card, 0, BURST, out) != SCI2_OK) return 4;
    if (sci2_read(&rd, &card, 0, BURST, out) != SCI2_OK) return 5;
    return !sci2_sh4_close(&port);
}
