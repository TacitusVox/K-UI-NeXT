/* SPDX-License-Identifier: GPL-3.0-only */
/* Deterministic checks of FTP's BBA data loop. The socket model offers one
 * slice per call. Only moving bytes advances the clock. */
#include "../src/apps/ftp_server.c"
#include <assert.h>

static uint64_t ticks, origin;
static unsigned offers, moves, cost_ms, blocked_at, lost_at, reads;
static size_t credit;
static enum { NORMAL, IO_ERROR, SHORT_READ, EARLY_EOF, BAD_POSITION, GROW, SHRINK } fault;
static uint64_t clock_ms(void) { return ticks; }
static const struct kui_bba_port bba = {.now_ms = clock_ms};
static const struct kui_net_ports ports = {.bba = &bba};
static struct kui_ftp_status status;
static struct session s;

static uint8_t pattern(uint64_t n) { return (uint8_t)(n ^ (n >> 8) ^ (n >> 16) ^ (n >> 32)); }
static bool offer(void *ctx, unsigned j, size_t *bytes) {
    assert(ctx == &s && j == 1);
    ++offers;
    *bytes = offers == blocked_at ? 0 : credit;
    return offers != lost_at;
}
static bool receive_slice(void *ctx, unsigned j, void *data, size_t bytes) {
    assert(ctx == &s && j == 1 && bytes && bytes <= credit);
    assert(data == s.buffer + s.buffered && s.buffered + bytes <= buffer_size(&s));
    for(size_t i = 0; i < bytes; ++i) ((uint8_t *)data)[i] = pattern(s.done + i);
    ticks += cost_ms;
    ++moves;
    return true;
}
static bool send_slice(void *ctx, unsigned j, const void *data, size_t bytes) {
    assert(ctx == &s && j == 1 && bytes && bytes <= credit);
    assert(data == s.buffer + s.sent && s.sent + bytes <= s.buffered);
    for(size_t i = 0; i < bytes; ++i) assert(((const uint8_t *)data)[i] == pattern(origin + s.done + i));
    ticks += cost_ms;
    ++moves;
    return true;
}
static struct server sv = {.ports = &ports, .status = &status,
    .net = {.ctx = &s, .received = offer, .room = offer, .receive = receive_slice, .send = send_slice}};

FRESULT f_read(FIL *file, void *out, UINT bytes, UINT *got) {
    assert(file == &s.file && bytes && bytes <= buffer_size(&s));
    ++reads;
    if(fault == IO_ERROR) return FR_DISK_ERR;
    *got = fault == EARLY_EOF ? 0 : bytes - (fault == SHORT_READ);
    for(UINT i = 0; i < *got; ++i) ((uint8_t *)out)[i] = pattern(file->fptr + i);
    file->fptr += *got;
    if(fault == BAD_POSITION) --file->fptr;
    if(fault == GROW) ++file->obj.objsize;
    if(fault == SHRINK) --file->obj.objsize;
    return FR_OK;
}

static void reset(enum transfer kind, bool wide) {
    free(s.buffer);
    s = (struct session){.kind = kind};
    status = (struct kui_ftp_status){0};
    sv.bba_online = true;
    sv.sci2 = wide;
    assert(file_buffer(&sv, &s) && buffer_size(&s) == (wide ? 65536u : 32768u));
    offers = moves = cost_ms = blocked_at = lost_at = reads = 0;
    ticks = origin = 0;
    credit = 4096;
    fault = NORMAL;
    if(kind != T_STOR) {
        s.buffered = buffer_size(&s);
        for(size_t i = 0; i < s.buffered; ++i) s.buffer[i] = pattern(i);
    }
}
static size_t step(bool expect_ok) {
    bool work = false;
    size_t waiting = 0;
    uint64_t before = s.done;
    bool ok = transfer_buffer(&sv, &s, 1, ticks, s.kind == T_STOR ? &waiting : NULL, &work);
    assert(ok == expect_ok && work == (s.done > before));
    assert(status.bytes_in == (s.kind == T_STOR ? s.done : 0));
    assert(status.bytes_out == (s.kind == T_RETR ? s.done : 0));
    return waiting;
}
static void bursts(enum transfer kind) {
    reset(kind, true);
    step(true);
    assert(moves == 8 && s.done == 32768);
    step(true);
    assert(moves == 16 && s.done == 65536);
    if(kind == T_STOR)
        for(size_t i = 0; i < s.buffered; ++i) assert(s.buffer[i] == pattern(i));

    for(unsigned n = 1; n <= 8; ++n) {
        reset(kind, true);
        blocked_at = n;
        step(true);
        assert(offers == n && moves == n - 1 && s.done == credit * moves);
        reset(kind, true);
        lost_at = n;
        step(false);
        assert(offers == n && moves == n - 1 && s.done == credit * moves);
    }
    for(unsigned ms = 1; ms <= 6; ++ms) {
        reset(kind, true);
        cost_ms = ms;
        step(true);
        assert(moves == (5u + ms - 1u) / ms && offers == moves);
    }
    reset(kind, false);
    sv.bba_online = false;
    step(true);
    assert(offers == 1 && moves == 1 && s.done == credit);
}

static void resume(uint64_t from, uint64_t size, bool wide) {
    reset(T_RETR, wide);
    origin = s.file.fptr = from;
    s.total = size;
    s.file.obj.objsize = from + size;
    credit = 1460;
    size_t cap = buffer_size(&s);
    do {
        size_t bytes = cap - (from + s.done) % cap;
        if(bytes > size - s.done) bytes = (size_t)(size - s.done);
        unsigned before = reads;
        s.sent = s.buffered = 0;
        assert(read_buffer(&sv, &s) && reads == before + (bytes != 0));
        assert(s.buffered == bytes && s.source_done == (s.done + bytes == size));
        while(s.sent < s.buffered) {
            size_t sent = s.sent;
            step(true);
            assert(s.sent > sent);
        }
        assert(s.source_done || (from + s.done) % cap == 0);
    } while(!s.source_done);
    assert(s.done == size && f_tell(&s.file) == from + size);
}

int main(void) {
    bursts(T_STOR);
    bursts(T_RETR);
    reset(T_LIST, false);
    step(true);
    assert(offers == 1 && moves == 1);
    reset(T_STOR, true);
    s.buffered = buffer_size(&s) - 1;
    assert(step(true) == credit - 1 && s.done == 1 && offers == 1);

    const uint64_t offsets[] = {0, 1, 511, 512, 513, 32767, 32768, 65535, 65536, 65537,
                                UINT32_MAX, UINT64_C(0x100000001)};
    for(size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i)
        for(unsigned wide = 0; wide < 2; ++wide) {
            resume(offsets[i], 0, wide);
            resume(offsets[i], 65536, wide);
            resume(offsets[i], 131073, wide);
        }
    reset(T_RETR, true);
    s.total = s.file.obj.objsize = UINT64_C(0x100000001);
    s.buffered = 0;
    assert(read_buffer(&sv, &s) && s.buffered == 65536 && !s.source_done);
    for(int error = IO_ERROR; error <= SHRINK; ++error) {
        reset(T_RETR, true);
        s.total = s.file.obj.objsize = UINT64_C(0x100000001);
        s.buffered = 0;
        fault = error;
        assert(!read_buffer(&sv, &s) && reads == 1 && !s.source_done && !s.buffered);
    }
    reset(T_RETR, true);
    s.total = 100;
    s.file.obj.objsize = 99;
    assert(!read_buffer(&sv, &s) && !reads);
    s.file.obj.objsize = 101;
    assert(!read_buffer(&sv, &s) && !reads);
    s.done = 101;
    assert(!read_buffer(&sv, &s) && !reads);
    free(s.buffer);
    puts("FTP BBA: bounded bursts, partial credits, REST alignment, EOF and extent checks passed");
    return 0;
}
