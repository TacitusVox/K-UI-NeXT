/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Experimental Dreamcast SCI transport.
 */
#ifndef KUI_SCI2_SH4_H
#define KUI_SCI2_SH4_H

#include "sci2.h"

/* Zero-initialize. One foreground owner, with exclusive use of SCI, PA7
 * and DMAC channel 1 until close. No concurrent serial/SD or video DMA.
 * The port and both DMA slots must outlive all operations, even on failure.
 * Never access or recycle a quarantined slot before a hardware restart. */
struct sci2_sh4 {
    uint32_t sar, dar, count, channel, dmaor, pa_mode;
    uint16_t priority;
    uint8_t mode, divisor, smart, pins, data;
    bool selected, fast, active, poisoned, was_stopped;
    bool keep_tail; /* Append the raw RDR byte to the DMA bytes. */
    bool transmitting;
    const char *fault;
    uint8_t *wire;
    uint32_t size, physical; /* Actual DMA count and base address. */
};

const char *sci2_sh4_fault(const struct sci2_sh4 *port);
bool sci2_sh4_open(struct sci2_sh4 *port, struct sci2_io *out);
/* Use the open port's ctx. Send exactly one bit-reversed 512-byte sector
 * from a dedicated, 32-byte-aligned P1 buffer. Leave it untouched until
 * finish succeeds. CRC, response and busy handling belong to the caller.
 * A failed transfer requires reset. Never retry part of a sector. */
bool sci2_sh4_tx_start(void *ctx, const uint8_t *wire);
enum sci2_result sci2_sh4_tx_finish(void *ctx);
/* Call after every successful open, including errors. A false return means
 * the port is quarantined. Reset the console before any further use. */
bool sci2_sh4_close(struct sci2_sh4 *port);

#endif
