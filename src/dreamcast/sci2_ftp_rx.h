/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_SCI2_FTP_RX_H
#define KUI_SCI2_FTP_RX_H

#include "reader.h"

#ifdef KUI_SCI2_WINDOW_TEST
uint32_t kui_test_g2_read(uintptr_t address);
void kui_test_g2_write(uintptr_t address, uint32_t value);
uint32_t kui_test_irq_disable(void);
void kui_test_irq_restore(uint32_t mask);
#define g2_status kui_test_g2_read
#define g2_write_suspend kui_test_g2_write
#define irq_disable kui_test_irq_disable
#define irq_restore kui_test_irq_restore
#else
#include <kos/irq.h>
static inline uint32_t g2_status(uintptr_t address) {
    return *(const volatile uint32_t *)address;
}
static inline void g2_write_suspend(uintptr_t address, uint32_t value) {
    *(volatile uint32_t *)address = value;
}
#endif

enum { FTP_RX_BLOCKS = 2, FTP_FIFO_POLLS = 256 };
enum ftp_rx_mode { FTP_RX_IDLE, FTP_RX_DMA, FTP_RX_PIO };

static struct {
    struct sci2_io port;
    const uint8_t *reverse;
    uint32_t mask, polled;
    enum ftp_rx_mode mode;
} ftp_rx;

/* Match the pinned KOS dc/g2bus.h lock order and shared FIFO mask, with
 * a finite wait. The device FIFOs can remain nonempty while the shared
 * bus is idle (0x0e on VA1). Neither they nor DMA start bits are locks. */
static void ftp_rx_suspend(uint32_t suspend) {
    g2_write_suspend(0xa05f781cu, suspend); /* SPU */
    g2_write_suspend(0xa05f783cu, suspend); /* BBA */
    g2_write_suspend(0xa05f785cu, suspend); /* CH2 */
}

static void ftp_rx_leave(void) {
    ftp_rx_suspend(0);
    irq_restore(ftp_rx.mask);
}

static bool ftp_rx_enter(void) {
    ftp_rx.mask = irq_disable();
    ftp_rx_suspend(1);
    for (unsigned i = 0; i < FTP_FIFO_POLLS; ++i)
        if (!(g2_status(0xa05f688cu) & 0x30u)) return true; /* SH4 | G2 */
    ftp_rx_leave();
    return false;
}

/* CMD18 has already supplied the first token. If the shared FIFO cannot
 * drain before arming, clock just this slot synchronously with IRQs restored.
 * Preserve the DMA wire format and stream cursor (RDR plus one overrun
 * byte). The usual decoder still checks tokens and every sector CRC. */
static bool ftp_rx_poll(void *ctx, uint8_t *wire, uint32_t bytes, bool stream) {
    uint8_t value;
    for (uint32_t i = 0; i < bytes; ++i) {
        if (!ftp_rx.port.exchange(ctx, 0xff, &value)) return false;
        wire[i] = ftp_rx.reverse[value];
    }
    if (stream && !ftp_rx.port.exchange(ctx, 0xff, &value)) return false;
    ++ftp_rx.polled;
    return true;
}

/* Hold the G2 lock for one receive only (two sectors take about 0.67 ms
 * on the wire). Never replay a started DMA or substitute PIO on error. */
static bool ftp_rx_start(void *ctx, uint8_t *wire, uint32_t bytes, bool stream) {
    if (ftp_rx.mode != FTP_RX_IDLE || ctx != ftp_rx.port.ctx || !wire ||
        bytes < 514u || bytes > SCI2_CAPTURE_BYTES(FTP_RX_BLOCKS) ||
        (!stream && (bytes & 31u))) return false;
    if (!ftp_rx_enter()) {
        ftp_rx.mode = FTP_RX_PIO;
        if (ftp_rx_poll(ctx, wire, bytes, stream)) return true;
        ftp_rx.mode = FTP_RX_IDLE;
        return false;
    }
    ftp_rx.mode = FTP_RX_DMA;
    if (stream ? ftp_rx.port.start_stream(ctx, wire, bytes)
               : ftp_rx.port.start(ctx, wire, bytes)) return true;
    ftp_rx.mode = FTP_RX_IDLE;
    ftp_rx_leave();
    return false;
}

static bool ftp_rx_bounded(void *ctx, uint8_t *wire, uint32_t bytes) {
    return ftp_rx_start(ctx, wire, bytes, false);
}

static bool ftp_rx_stream(void *ctx, uint8_t *wire, uint32_t bytes) {
    return ftp_rx_start(ctx, wire, bytes, true);
}

static enum sci2_result ftp_rx_finish(void *ctx) {
    if (ftp_rx.mode == FTP_RX_IDLE || ctx != ftp_rx.port.ctx) return SCI2_POISONED;
    if (ftp_rx.mode == FTP_RX_PIO) {
        ftp_rx.mode = FTP_RX_IDLE;
        return SCI2_OK;
    }
    enum sci2_result result = ftp_rx.port.finish(ctx);
    ftp_rx.mode = FTP_RX_IDLE;
    ftp_rx_leave();
    return result;
}

static void ftp_rx_install(struct sci2_io *io, const uint8_t *reverse) {
    ftp_rx.port = *io;
    ftp_rx.reverse = reverse;
    ftp_rx.polled = 0;
    io->start = ftp_rx_bounded;
    if (io->start_stream) io->start_stream = ftp_rx_stream;
    io->finish = ftp_rx_finish;
}
#endif
