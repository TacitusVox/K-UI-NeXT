/* SPDX-License-Identifier: GPL-3.0-only */
#define KUI_SCI2_WINDOW_TEST 1
#include "sci2_ftp_rx.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t caller, mask, fifo, busy;
static unsigned pending, starts, finishes, restores, writes, reads;
static unsigned exchanges, fail_at;
static bool masked, reject;
static enum sci2_result result;
static uint8_t reverse[256], wire[SCI2_CAPTURE_BYTES(FTP_RX_BLOCKS)+1];

uint32_t kui_test_irq_disable(void) {
    assert(!masked && mask == caller);
    masked = true;
    mask = 0xf0;
    writes = reads = 0;
    return caller;
}

void kui_test_irq_restore(uint32_t saved) {
    assert(masked && mask == 0xf0 && saved == caller && writes == 6);
    mask = saved;
    masked = false;
    ++restores;
}

void kui_test_g2_write(uintptr_t addr, uint32_t value) {
    assert(masked && mask == 0xf0 && writes < 6);
    assert(addr == 0xa05f781cu + (writes % 3)*32 && value == (writes < 3));
    ++writes;
}

uint32_t kui_test_g2_read(uintptr_t address) {
    /* DMA start registers can stay set across suspension. Never poll them. */
    assert(masked && writes == 3 && address == 0xa05f688cu);
    assert(++reads <= FTP_FIFO_POLLS);
    if (!pending) return fifo;
    --pending;
    return fifo | busy;
}

static bool arm(void *ctx, uint8_t *slot, uint32_t n) {
    assert(masked && writes == 3 && !pending && !(fifo & 0x30u));
    assert(ctx == &mask && slot == wire && n < sizeof wire);
    ++starts;
    return !reject;
}

static enum sci2_result finish(void *ctx) {
    assert(masked && writes == 3 && ctx == &mask);
    ++finishes;
    return result;
}

static bool exchange(void *ctx, uint8_t tx, uint8_t *rx) {
    assert(ctx == &mask && tx == 0xff && !masked && mask == caller && writes == 6);
    *rx = (uint8_t)exchanges++;
    return exchanges != fail_at;
}

/* Raw wire bytes, as the port's bulk receive returns them. */
static bool receive(void *ctx, uint8_t *raw, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t b;
        if (!exchange(ctx, 0xff, &b)) return false;
        raw[i] = reverse[b];
    }
    return true;
}

int main(void) {
    struct sci2_io io = {.ctx=&mask, .start=arm, .start_stream=arm, .finish=finish,
                         .exchange=exchange, .receive=receive};
    for (unsigned i=0; i<256; ++i)
        for (unsigned j=0; j<8; ++j) reverse[i] |= ((i>>j)&1u) << (7-j);
    ftp_rx_install(&io);
    for (caller = 0; caller <= 0xf0; caller += 0x10) {
        mask = caller;
        assert(!io.start(io.ctx, wire, sizeof wire));
        assert(!io.start(io.ctx, NULL, 1088));
        assert(!io.start_stream(io.ctx, wire, 513));
        assert(!io.start_stream(NULL, wire, 514));
        assert(io.finish(io.ctx) == SCI2_POISONED && !masked);
        for (unsigned bits = 0; bits < 16; ++bits) {
            fifo = bits;
            result = SCI2_OK;
            assert(io.start_stream(io.ctx, wire, 1031) && masked && reads == 1);
            assert(!io.start(io.ctx, wire, 1088));
            assert(io.finish(NULL) == SCI2_POISONED && masked);
            assert(io.finish(io.ctx) == SCI2_OK && !masked);
            assert(io.finish(io.ctx) == SCI2_POISONED);
        }
        fifo = 0x0e; /* VA1 G2 trace, 39cf23167a4e */
        for (busy = 0x10; busy <= 0x30; busy += 0x10) {
            pending = FTP_FIFO_POLLS-1;
            assert(io.start(io.ctx, wire, 1088) && masked && reads == FTP_FIFO_POLLS);
            assert(io.finish(io.ctx) == SCI2_OK && !masked);
            unsigned saved_starts = starts;
            for (unsigned i = 0; i < 3; ++i) {
                unsigned n = i == 0 ? 1088 : i == 1 ? 514 : 1031;
                memset(wire, 0x55, sizeof wire);
                pending = FTP_FIFO_POLLS;
                unsigned before = restores;
                exchanges = 0;
                assert((i ? io.start_stream : io.start)(io.ctx, wire, n));
                assert(!masked && reads == FTP_FIFO_POLLS && restores == before+1);
                assert(!io.start(io.ctx, wire, 1088));
                assert(exchanges == n + (i != 0) && starts == saved_starts);
                for (unsigned j=0; j<n; ++j) assert(wire[j] == reverse[j&255]);
                assert(wire[n] == 0x55 && io.finish(io.ctx) == SCI2_OK && restores == before+1);
            }
            for (fail_at = 1; fail_at <= 1032; ++fail_at) {
                pending = FTP_FIFO_POLLS;
                exchanges = 0;
                assert(!io.start_stream(io.ctx, wire, 1031));
                assert(exchanges == fail_at && starts == saved_starts && !masked);
                assert(io.finish(io.ctx) == SCI2_POISONED);
            }
            fail_at = 0;
            pending = 0;
            exchanges = 0;
            assert(io.start_stream(io.ctx, wire, 514) && masked && starts == saved_starts+1);
            result = SCI2_POISONED;
            assert(io.finish(io.ctx) == SCI2_POISONED && !masked);
            reject = true;
            assert(!io.start_stream(io.ctx, wire, 514) && !masked);
            reject = false;
            result = SCI2_OK;
            assert(mask == caller && !exchanges);
        }
    }
    assert(starts == finishes + 48 && ftp_rx.polled == 144);
    puts("PASS SCI2 FTP RX: VA1 FIFO 0x0e, shared drain, bounded PIO, 49536 failed bytes, DMA resumption and error cleanup");
    return 0;
}
