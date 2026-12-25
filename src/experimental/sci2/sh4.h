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
};

struct sci2_sh4 {
    uint32_t sar, dar, count, channel, dmaor, pa_mode;
    uint16_t priority;
    uint8_t mode, divisor, smart, pins, data;
    bool selected, fast, active, poisoned, was_stopped;
    bool keep_tail; /* Append the raw RDR byte to the DMA bytes. */
    bool transmitting;
    const char *fault;
    struct sci2_arm_issue arm_issue;
    uint8_t *wire;
    uint32_t size, physical; /* Actual DMA count and base address. */
    uint32_t prepared; /* P1 address of one preflushed frame, or zero. */
    /* Restore the channel between frames, before SD busy waits. No
     * scheduling, allocation or OS calls between frame and finish. */
    bool poll_due;
    uint8_t saved_imask;
};

const char *sci2_sh4_fault(const struct sci2_sh4 *port);
bool sci2_sh4_open(struct sci2_sh4 *port, struct sci2_io *out);
/* Use the open port's ctx. The slot owns 544 bytes, 32-byte-aligned in
 * P1, and contains 515 bit-reversed wire bytes (token, data, CRC). Leave it
 * untouched until finish succeeds. Response and busy belong to the caller.
 * A failed transfer requires reset. Never retry part of a frame. */
bool sci2_sh4_tx_frame(void *ctx, const uint8_t *wire);
/* Optional during a frame transfer. Flush the next disjoint slot early.
 * Keep it immutable until its own finish or deselect. Even if this fails,
 * finish the active frame before abandoning the command. */
bool sci2_sh4_tx_prepare(void *ctx, const uint8_t *wire);
enum sci2_result sci2_sh4_tx_finish(void *ctx);
/* Once after each finished frame, after decoding the response. Counts
 * only non-idle bytes. */
enum sci2_result sci2_sh4_tx_poll(void *ctx, uint32_t limit, uint32_t *busy);
/* Call after every successful open, including errors. A false return means
 * the port is quarantined. Reset the console before any further use. */
bool sci2_sh4_close(struct sci2_sh4 *port);

#endif
