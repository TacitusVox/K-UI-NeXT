/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox
 * Experimental Dreamcast SCI transport.
 */
#ifndef KUI_SCI2_SH4_H
#define KUI_SCI2_SH4_H

#include "sci2.h"

/* Zero-initialize. One foreground owner, with exclusive use of SCI, PA7
 * and DMAC channel 1 until close. No concurrent serial/SD or video DMA.
 * The port and both DMA slots must outlive all operations, even on failure.
 * Never access or recycle a quarantined slot before a hardware restart. */
struct sci2_arm_issue {
    const char *site;
    uint32_t value;
    char path; /* F fresh, H held, S staged */
};

struct sci2_sh4 {
    uint32_t sar, dar, count, channel, dmaor, pa_mode;
    uint16_t priority;
    uint8_t mode, divisor, smart, pins, data;
    bool selected, fast, active, poisoned, was_stopped;
    bool keep_tail; /* Append the raw RDR byte to the DMA bytes. */
    bool transmitting;
    bool reuse_tx; /* Opt in after open, before selecting the card. */
    bool stage_tx; /* Opt in with reuse_tx to preload while the card is busy. */
    bool tx_held; /* Disabled channel retained until rearm or deselect. */
    bool tx_staged; /* SAR/TCR hold the next prepared frame, still disabled. */
    const char *fault;
    struct sci2_arm_issue arm_issue;
    uint8_t *wire;
    uint32_t size, physical; /* Actual DMA count and base address. */
    uint32_t prepared; /* P1 address of one preflushed frame, or zero. */
    uint32_t staged_frames; /* Verified preloads during this lease. */
    /* Ripper only. Restore the channel between frames, before SD busy waits.
     * No scheduling, allocation or OS calls between frame and finish. */
    bool isolated_tx, poll_due;
    uint8_t saved_imask;
};

const char *sci2_sh4_fault(const struct sci2_sh4 *port);
bool sci2_sh4_open(struct sci2_sh4 *port, struct sci2_io *out);
/* Use the open port's ctx. Send exactly one bit-reversed 512-byte sector
 * from a dedicated, 32-byte-aligned P1 buffer. Leave it untouched until
 * finish succeeds. CRC, response and busy handling belong to the caller.
 * A failed transfer requires reset. Never retry part of a sector. */
bool sci2_sh4_tx_start(void *ctx, const uint8_t *wire);
/* As above, but the slot owns 544 bytes and contains 515 wire bytes
 * (reversed token, data, CRC). Only response and busy remain after finish.
 * With reuse_tx, keep the disabled TX descriptor until deselect or close. */
bool sci2_sh4_tx_frame(void *ctx, const uint8_t *wire);
/* Optional during a frame transfer. Flush the next disjoint slot early.
 * Keep it immutable until its own finish or deselect. Even if this fails,
 * finish the active frame before abandoning the command. */
bool sci2_sh4_tx_prepare(void *ctx, const uint8_t *wire);
enum sci2_result sci2_sh4_tx_finish(void *ctx);
/* Optional for full frames with descriptor reuse. finish_reply replaces
 * finish and returns exactly the first SD-order response byte. poll runs
 * after decoding the response and counts only non-idle bytes. Isolated
 * frames may use poll without retaining a descriptor. With
 * stage_tx, only the prepared slot may start after a busy poll. */
enum sci2_result sci2_sh4_tx_finish_reply(void *ctx, uint8_t *first);
enum sci2_result sci2_sh4_tx_poll(void *ctx, uint32_t limit, uint32_t *busy);
/* Call after every successful open, including errors. A false return means
 * the port is quarantined. Reset the console before any further use. */
bool sci2_sh4_close(struct sci2_sh4 *port);

#endif
