/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's FTP server, written for K-UI, over the TCP sockets of an adapter
 * on the expansion port or SCI (kui/net.h). One loop on
 * the storage worker serves up to three clients: their commands, their
 * data connections (passive or active) and the card through FatFs.
 *
 * Sockets: 0-2 carry data, 3-6 listen for control connections on port 21:
 * one more than there are sessions, so a client over the limit is told
 * why. On the W5500, data sockets have 4 KB buffers each way (0 is first
 * used for DHCP) and control sockets 1 KB; the data sockets are alike, as
 * a transfer lands on whichever is free, often not 0, which a listing just
 * before may still be closing. Lease renewals borrow the last free data
 * socket for UDP. The Wi-Fi board keeps its own lease.
 *
 * On the W5500, one upload or download at a time moves by the chip's async
 * frames when the wiring check passed them (DMA on the console,
 * kui_w5500_stream): the network fills (or empties) a ring while the card
 * is written (or read), each at its own speed, instead of the two taking
 * turns. */
#include "kui/ftp.h"
#include "kui/network_bba.h"
#include "kui/browser_service.h"
#include "kui/clock.h"
#include "platform.h"
#if KUI_SCI2_FTP
#include "sci2_gate.h"
#include "kui/cd_audio.h"
#include "kui/music.h"
#endif
#if KUI_SCI2_SPECIAL_GUI
#if !KUI_SCI2_NETWORK_GUI || !KUI_SCI2_FTP || !KUI_SCI2_NATIVE_GUI || !KUI_SCI2_STORAGE_GUI
#error "Native network sharing requires the SCI2 network, FTP and shared storage gates"
#endif
#include "storage_session.h"
#include "sci_audit.h"
#endif
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATA_SOCKETS 3u
#define CONTROL_FIRST 3u
#define CONTROL_SOCKETS 4u
#define BROWSER_SOCKETS 2u
#define CARD_CAP (KUI_FILES_PATH_CAP + 2u)
/* Keep the original buffer for listings, shared buses and low memory.
 * BBA + SCI2 can sustain two of these per card operation. */
#define BUFFER_BYTES (32u * 1024u)
/* The streamed transfer's ring: four card pieces (a power of two). */
#define RING_BYTES (4u * BUFFER_BYTES)
/* While it moves, the other sockets are looked at every POLL_MS, each time
 * waiting for the piece under way; every SHARED_MS while another transfer
 * moves the plain way, which moves only then. */
#define POLL_MS 100u
#define SHARED_MS 5u
#define IN_CAP 1024u
#define OUT_CAP 2048u
#define CONNECT_MS 30000u   /* for the client to open a data connection */
#define STALL_MS 60000u     /* a transfer with no progress is given up */
#define LOGIN_MS 60000u
#define IDLE_MS 600000u
#define HOLD_MS 2000u       /* after a wrong password */
#define PUBLISH_MS 250u
#define RENEW_LIMIT_MS 3000u
#define DRAIN_MS 10000u     /* for a closing data connection to finish */
#define CLOSING_MS 250u     /* bound the observed W5500 CLOSING ACK/RST storm */
#define STOP_MS 1000u
/* Seconds at the start of a streamed transfer that the log traces. */
#define TRACE_SECONDS 10u
#define PART_LIMIT 99u
#define WIFI_ONLINE_MS 30000u
#define WIFI_LISTEN_MS 3000u /* for queued listener commands to reach the board */
/* Several link frames share one FTP/control pass. Card operations stay on
 * the outer loop; these bounds return to input and other clients promptly. */
#define WIFI_BURST_FRAMES 8u
#define WIFI_BURST_MS 20u
#define WIFI_BURST_STALL 2u
/* A BBA data socket stages 4 KiB at a time. Give each transfer at most
 * one card buffer per pass and check the time between socket calls. */
#define BBA_BURST_CHUNKS 8u
#define BBA_BURST_MS 5u
/* A file an upload replaces, until the upload has taken its name. */
#define OLD_SUFFIX ".kui-old"
enum {FREE = -1, REJECTING = -2, RENEWING = -3};
enum transfer {T_NONE, T_LIST, T_NLST, T_MLSD, T_RETR, T_STOR};
enum phase {P_IDLE, P_CONNECT, P_RUN, P_DRAIN};

struct session {
    bool active, user, logged_in, closing;
    unsigned control, failures;
    uint8_t peer[4];
    uint64_t hold_until, last_activity, opened_ms, closing_ms;
    char cwd[KUI_FILES_PATH_CAP], rename_from[KUI_FILES_PATH_CAP];
    bool rename_ready;
    uint64_t rest;
    char in[IN_CAP], out[OUT_CAP];
    size_t in_len, out_len;
    bool discarding;
    /* The data connection: a listening (passive) socket, or where to
     * connect (active, after PORT or EPRT). */
    int data;
    bool active_ready;
    uint8_t active_ip[4];
    uint16_t active_port;
    enum transfer kind;
    enum phase phase;
    uint64_t phase_ms, progress_ms;
    FIL file;
    DIR dir;
    FILINFO info;
    bool file_open, dir_open, single, source_done, replacing;
    char path[KUI_FILES_PATH_CAP], part[KUI_FILES_PATH_CAP];
    char pattern[KUI_FILES_NAME_CAP]; /* LIST/NLST: only names matching it */
    uint8_t *buffer;
    size_t buffered, sent;
    bool wide;
    uint32_t first_pass;
    uint64_t done, total, rate_mark_ms, rate_mark_bytes;
    uint32_t rate;
    /* By the stream: its count last added to `done`; the client has sent
     * everything (an upload); a card read or write failed, and how. */
    bool streamed, ending, card_failed;
    FRESULT card_result;
    uint32_t seen;
    /* Microseconds: when the data connection opened, time spent on the card
     * and (streamed) with the network moving data; after a stream ended,
     * when it did and the card's time until then. The stream's socket,
     * bytes, pieces, stops and frames tried again (kui_w5500_stream), and
     * the bytes it moved while the card was busy. Whether this transfer
     * streamed, went on without the stream, or why it never had one. */
    uint64_t run_us, card_us, net_us, plain_us, plain_card_us, stream_bytes, overlap;
    unsigned stream_socket;
    uint32_t pieces, starved, stalled, retries;
    bool used_stream, fell_back;
    const char *no_stream;
    /* The trace of its first seconds (trace_line): when the last line was,
     * the counts then, and the slowest card operation since. */
    uint64_t trace_us, trace_slowest_us;
    uint32_t trace_net, trace_card, trace_retries, trace_starved, trace_stalled, trace_passes;
    unsigned trace_lines;
    uint32_t wifi_first_burst, wifi_first_frame;
};
struct server {
    /* The Wi-Fi board needs a large link buffer, allocated only when used. */
    const struct kui_net_ports *ports;
    struct kui_bba_session bba;
    bool bba_online;
    bool sci2;
    struct kui_w5500_session w5500;
    struct kui_wifi_session *wifi;
    struct kui_net_sockets net;
    uint8_t ip[4], mac[6];
    /* The Wi-Fi board's status and restarts already seen. */
    uint32_t wifi_seen, wifi_lost;
    struct kui_ftp_status *status;
    kui_log_fn log;
    kui_cancel_fn cancel;
    kui_ftp_publish_fn publish;
    uint16_t control_port, passive_first, passive_count, passive_next;
    struct session sessions[KUI_FTP_SESSIONS];
    int data_owner[DATA_SOCKETS];
    bool data_draining[DATA_SOCKETS];
    bool data_aborting[DATA_SOCKETS]; /* force-close still waiting for queue room */
    uint64_t data_since[DATA_SOCKETS];
    uint8_t data_close_state[DATA_SOCKETS];
    uint64_t data_close_since[DATA_SOCKETS];
    int control_owner[CONTROL_SOCKETS];
    uint64_t control_since[CONTROL_SOCKETS];
    char password[KUI_FTP_PASSWORD_CAP];
    uint64_t published_ms, link_ms;
    uint32_t passes; /* over the sockets, by the main loop */
    bool changed;
#if KUI_SCI2_SPECIAL_GUI
    struct kui_storage_session card;
#else
    bool connected, mounted;
#endif
    bool (*invalidate_games)(kui_log_fn);
    const char *(*games_watch_root)(void);
    const char *games_root;
    bool games_invalidated, games_marker_failed;
    const char *stop_reason;
    FATFS fs;
    struct kui_w5500_stream stream;
    struct session *streaming;
    uint8_t *ring;
    uint64_t poll_ms;
    uint32_t wifi_bursts, wifi_frames;
    unsigned wifi_max_burst;
    /* Optional read-only browser mode. It borrows this gateway's only
     * storage-worker/SCI ownership; FTP listeners stay closed in this mode. */
    struct kui_browser_service *browser[BROWSER_SOCKETS];
    struct kui_browser_status *browser_status;
    kui_browser_publish_fn browser_publish;
};
/* Both entry points run on the sole worker. Also reject accidental nested
 * starts before either can probe/reset the other service's adapter. */
static bool gateway_running;

static bool usable_ports(const struct kui_net_ports *p) {
    if(!p) return false;
    /* The clock is also needed while probing, before an adapter is selected. */
    if(p->bba) return p->bba->open && p->bba->poll && p->bba->end && p->bba->now_ms && p->bba->pause;
    if(p->w5500) return p->w5500->bus && p->w5500->bus->now_ms && p->w5500->bus->pause;
    return p->wifi && p->wifi->bus && p->wifi->bus->now_ms && p->wifi->bus->pause;
}
static uint64_t now_ms(struct server *sv) {
    const struct kui_net_ports *p = sv->ports;
    if(p->bba) return p->bba->now_ms();
    return p->w5500 ? p->w5500->bus->now_ms(p->w5500->bus->ctx) : p->wifi->bus->now_ms(p->wifi->bus->ctx);
}
static void pause_ms(struct server *sv, unsigned ms) {
    const struct kui_net_ports *p = sv->ports;
    if(p->bba) p->bba->pause(ms);
    else if(p->w5500) p->w5500->bus->pause(p->w5500->bus->ctx, ms);
    else p->wifi->bus->pause(p->wifi->bus->ctx, ms);
}
/* The adapter's sockets. */
static bool net_state(struct server *sv, unsigned s, uint8_t *state) { return sv->net.state(sv->net.ctx, s, state); }
static bool net_close(struct server *sv, unsigned s) { return sv->net.close(sv->net.ctx, s); }
static bool net_disconnect(struct server *sv, unsigned s) { return sv->net.disconnect(sv->net.ctx, s); }
static bool net_peer(struct server *sv, unsigned s, uint8_t ip[4], uint16_t *port) {
    return sv->net.peer(sv->net.ctx, s, ip, port);
}
static void net_keepalive(struct server *sv, unsigned s) {
    if(sv->net.keepalive) (void)sv->net.keepalive(sv->net.ctx, s, 60);
}
static bool net_received(struct server *sv, unsigned s, size_t *bytes) { return sv->net.received(sv->net.ctx, s, bytes); }
static bool net_receive(struct server *sv, unsigned s, void *data, size_t bytes) {
    return sv->net.receive(sv->net.ctx, s, data, bytes);
}
static bool net_room(struct server *sv, unsigned s, size_t *bytes) { return sv->net.room(sv->net.ctx, s, bytes); }
static bool net_send(struct server *sv, unsigned s, const void *data, size_t bytes) {
    return sv->net.send(sv->net.ctx, s, data, bytes);
}
/* Microseconds, for a transfer's timing: the W5500 port's clock if it has
 * one, otherwise milliseconds. */
static uint64_t now_us(struct server *sv) {
    const struct kui_net_ports *p = sv->ports;
    if(!sv->bba_online && p->w5500 && p->w5500->bus && p->w5500->bus->now_us)
        return p->w5500->bus->now_us(p->w5500->bus->ctx);
    return now_ms(sv) * 1000u;
}
static bool card(char out[CARD_CAP], const char *path) {
    int n = snprintf(out, CARD_CAP, "0:%s", path);
    return n > 0 && n < (int)CARD_CAP;
}
/* FatFs cannot stat the root folder; it always exists. */
static FRESULT stat_path(const char *path, FILINFO *info) {
    if(!path[1]) { memset(info, 0, sizeof(*info)); info->fattrib = AM_DIR; return FR_OK; }
    char c[CARD_CAP];
    if(!card(c, path)) return FR_INVALID_NAME;
    return f_stat(c, info);
}
static bool missing(FRESULT r) { return r == FR_NO_FILE || r == FR_NO_PATH; }
static void event(struct server *sv, const char *format, ...) {
    struct kui_ftp_status *st = sv->status;
    memmove(st->events[1], st->events[0], sizeof(st->events[0]) * (KUI_FTP_EVENTS - 1u));
    va_list args;
    va_start(args, format);
    vsnprintf(st->events[0], sizeof(st->events[0]), format, args);
    va_end(args);
    if(st->event_count < KUI_FTP_EVENTS) ++st->event_count;
    if(sv->log) sv->log("FTP: %s", st->events[0]);
    sv->changed = true;
}
static void size_words(char out[16], uint64_t bytes) { kui_files_size_text(out, bytes); }
static unsigned index_of(const struct server *sv, const struct session *s) { return (unsigned)(s - sv->sessions); }

/* ---- Control connection output ---- */
static void reply(struct session *s, const char *format, ...) {
    char line[KUI_FTP_LINE_CAP + 160u];
    va_list args;
    va_start(args, format);
    int n = vsnprintf(line, sizeof(line) - 2u, format, args);
    va_end(args);
    if(n < 0) return;
    size_t len = (size_t)n < sizeof(line) - 2u ? (size_t)n : sizeof(line) - 3u;
    line[len++] = '\r';
    line[len++] = '\n';
    if(s->out_len + len > sizeof(s->out)) { s->closing = true; return; } /* a client that never reads */
    memcpy(s->out + s->out_len, line, len);
    s->out_len += len;
}
static bool flush(struct server *sv, struct session *s, uint64_t now) {
    if(!s->out_len || now < s->hold_until) return false;
    size_t room = 0;
    if(!net_room(sv, s->control, &room) || !room) return false;
    size_t n = s->out_len < room ? s->out_len : room;
    if(!net_send(sv, s->control, s->out, n)) return false;
    memmove(s->out, s->out + n, s->out_len - n);
    s->out_len -= n;
    return true;
}

/* ---- Data sockets ---- */
static int data_take(struct server *sv, struct session *s, uint64_t now) {
    /* W5500 sends were acknowledged before retirement. The BBA and Wi-Fi
     * stacks can still be delivering queued data and retain the full grace. */
    uint64_t grace = sv->wifi || sv->bba_online ? DRAIN_MS : 1000u;
    for(unsigned pass = 0; pass < 2; ++pass)
        for(unsigned j = 0; j < DATA_SOCKETS; ++j) {
            if(sv->data_owner[j] != FREE) continue;
            /* A connection still closing is cut short only when needed. */
            if(sv->data_draining[j] && !sv->data_aborting[j] &&
               (!pass || now - sv->data_since[j] < grace)) continue;
            if(sv->data_draining[j] && !net_close(sv, j)) return -1;
            sv->data_draining[j] = sv->data_aborting[j] = false;
            sv->data_owner[j] = (int)index_of(sv, s);
            sv->data_since[j] = now;
            return (int)j;
        }
    return -1;
}
/* graceful: the transfer finished; let TCP close it in its own time. */
static void data_release(struct server *sv, struct session *s, bool graceful, uint64_t now) {
    if(s->data < 0) return;
    unsigned j = (unsigned)s->data;
    s->data = -1;
    sv->data_owner[j] = FREE;
    sv->data_draining[j] = graceful && net_disconnect(sv, j);
    sv->data_aborting[j] = false;
    if(!sv->data_draining[j]) {
        /* Wi-Fi commands can be rejected while its outgoing queue is full.
         * Keep responsibility until a later poll actually queues the close. */
        sv->data_aborting[j] = !net_close(sv, j);
        sv->data_draining[j] = sv->data_aborting[j];
    }
    sv->data_since[j] = now;
    sv->data_close_state[j] = 0xffu;
}
static void data_poll(struct server *sv, uint64_t now) {
    for(unsigned j = 0; j < DATA_SOCKETS; ++j) {
        if(!sv->data_draining[j] || sv->data_owner[j] != FREE) continue;
        if(sv->data_aborting[j]) {
            if(net_close(sv, j)) sv->data_draining[j] = sv->data_aborting[j] = false;
            continue;
        }
        uint8_t state = KUI_W5500_CLOSED;
        if(!net_state(sv, j, &state)) continue;
        uint64_t elapsed = now - sv->data_since[j];
        if(state != sv->data_close_state[j]) {
            sv->data_close_state[j] = state;
            sv->data_close_since[j] = now;
            if(sv->log) sv->log("FTP: data socket %u closing state %02X after %llu ms",
                j, (unsigned)state, (unsigned long long)elapsed);
        }
        if(state == KUI_W5500_CLOSED) {
            sv->data_draining[j] = false;
            continue;
        }
        /* The owner's W5500 remains in CLOSING (1A), flooding ACKs in response
         * to peer resets. These unowned, gracefully retired data sockets have
         * already completed their application payload: P_DRAIN waits for all
         * sent bytes to be acknowledged; uploads drain and finalize the file.
         * Give CLOSING a bounded final-handshake grace period, measured from
         * entry to that state, then stop the storm. FIN_WAIT/LAST_ACK retain
         * the original deadline. TIME_WAIT can be reaped immediately. */
        bool finished = !sv->wifi && !sv->bba_online && state == KUI_W5500_TIME_WAIT;
        uint64_t state_elapsed = now - sv->data_close_since[j];
        bool closing_stuck = !sv->wifi && !sv->bba_online && state == KUI_W5500_CLOSING && state_elapsed >= CLOSING_MS;
        if((finished || closing_stuck || elapsed > DRAIN_MS) && net_close(sv, j)) {
            sv->data_draining[j] = false;
            if(sv->log) sv->log("FTP: data socket %u closed from %02X after %llu ms, state %llu ms (%s)",
                j, (unsigned)state, (unsigned long long)elapsed, (unsigned long long)state_elapsed,
                finished ? "TIME_WAIT cleanup" : closing_stuck ? "CLOSING timeout" : "deadline");
        }
    }
}
static uint16_t next_port(struct server *sv) {
    uint16_t port = (uint16_t)(sv->passive_first + sv->passive_next);
    sv->passive_next = (uint16_t)((sv->passive_next + 1u) % sv->passive_count);
    return port;
}
static void forget_data(struct server *sv, struct session *s, uint64_t now) {
    data_release(sv, s, false, now);
    s->active_ready = false;
}

/* ---- Transfers ---- */
static bool transferring(const struct session *s) { return s->kind != T_NONE; }
/* While a transfer is moving, a pass with nothing to do yields instead of
 * sleeping. On the console a 1 ms sleep lasts a scheduler tick (about 8 ms),
 * and a transfer finds nothing to do after nearly every 4 KB: the client's
 * acknowledgements, or its next segments, are still on their way. */
static bool moving(const struct server *sv) {
    for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) {
        const struct session *s = &sv->sessions[i];
        if(s->active && transferring(s) && (s->phase == P_RUN || s->phase == P_DRAIN)) return true;
    }
    return false;
}
/* A transfer other than the streamed one is moving. */
static bool moving_plainly(const struct server *sv) {
    for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) {
        const struct session *s = &sv->sessions[i];
        if(s != sv->streaming && s->active && transferring(s) && s->phase != P_IDLE) return true;
    }
    return false;
}
/* Both inputs are validated UTF-8. FatFs folds each BMP character when it
 * compares names. This also covers competing STORs whose destination does
 * not exist yet and hence has no canonical directory entry. */
static uint32_t path_letter(const char **text) {
    const unsigned char *p = (const unsigned char *)*text;
    uint32_t code = *p++;
    if(code >= 0xc0u) {
        code &= code < 0xe0u ? 0x1fu : code < 0xf0u ? 0x0fu : 0x07u;
        while((*p & 0xc0u) == 0x80u) code = (code << 6) | (*p++ & 0x3fu);
    }
    *text = (const char *)p;
    return code < 0x10000u ? ff_wtoupper(code) : code;
}
static bool path_within(const char *path, const char *folder) {
    if(!folder[1]) return true;
    while(*folder)
        if(!*path || path_letter(&path) != path_letter(&folder)) return false;
    return !*path || *path == '/';
}
/* Update packages in the dedicated inbox never add a Games selector. */
static bool update_package_path(const char *path) {
    const char *ext = strrchr(kui_files_leaf(path), '.');
    return path_within(path, "/KUI/updates") && ext &&
           (kui_ftp_glob(".kup", ext) || kui_ftp_glob(".zip", ext));
}
static void invalidate_games(struct server *sv, const char *path, bool directory) {
    if(sv->games_invalidated || !sv->invalidate_games || (!directory && update_package_path(path))) return;
    if(!sv->games_root) sv->games_root = sv->games_watch_root ? sv->games_watch_root() : "/";
    if(!path_within(path, sv->games_root)) return;
    sv->games_invalidated = sv->invalidate_games(sv->log);
    sv->games_marker_failed = !sv->games_invalidated;
    if(sv->games_marker_failed) event(sv, "Games index could not be marked; refresh Games after restart");
}
/* Another client owns this file, its upload staging file, or a descendant. */
static bool in_use(const struct server *sv, const struct session *self, const char *path) {
    for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) {
        const struct session *o = &sv->sessions[i];
        if(o == self || !o->active) continue;
        if(o->dir_open && path_within(o->path, path)) return true;
        if(o->kind != T_RETR && o->kind != T_STOR) continue;
        if(path_within(o->path, path) || path_within(path, o->path)) return true;
        if(o->kind == T_STOR && o->part[0] && path_within(path, o->part)) return true;
    }
    return false;
}
/* ---- The streamed transfer ---- */
/* The stream's count of bytes moved: into the ring (an upload) or out of
 * it to the chip (a download). */
static uint32_t stream_mark(const struct server *sv, const struct session *s) {
    return s->kind == T_STOR ? sv->stream.head : sv->stream.tail;
}
static void stream_account(struct server *sv, struct session *s, uint64_t now) {
    uint32_t mark = stream_mark(sv, s), moved = mark - s->seen;
    if(!moved) return;
    s->seen = mark;
    s->done += moved;
    if(s->kind == T_STOR) sv->status->bytes_in += moved;
    else sv->status->bytes_out += moved;
    s->progress_ms = now;
}
static bool card_write(struct server *sv, struct session *s, const uint8_t *data, size_t bytes) {
    UINT wrote = 0;
    uint64_t start = now_us(sv);
    FRESULT r = f_write(&s->file, data, (UINT)bytes, &wrote);
    s->card_us += now_us(sv) - start;
    if(r == FR_OK && wrote == bytes) return true;
    s->card_failed = true;
    s->card_result = r;
    return false;
}
/* Ends the stream, with the bus held afterwards. keep: the transfer goes on
 * without it, so an upload's data in the ring goes to the card now, and a
 * download's data not yet on the chip is read from the card again. */
static bool stream_stop(struct server *sv, struct session *s, bool keep, uint64_t now) {
    struct kui_w5500_stream *st = &sv->stream;
    if(sv->streaming != s) return true;
    (void)kui_w5500_stream_hold(st);
    stream_account(sv, s, now);
    while(keep && s->kind == T_STOR && kui_w5500_stream_ready(st) && !s->card_failed) {
        uint32_t at = st->tail & (RING_BYTES - 1u), n = kui_w5500_stream_ready(st);
        if(n > RING_BYTES - at) n = RING_BYTES - at;
        if(card_write(sv, s, sv->ring + at, n)) kui_w5500_stream_take(st, n);
    }
    uint32_t left = st->head - st->tail;
    s->net_us += st->busy_us;
    s->stream_bytes += stream_mark(sv, s);
    s->pieces += st->pieces;
    s->starved += st->starved;
    s->stalled += st->stalled;
    s->retries += st->retries;
    s->plain_us = now_us(sv);
    s->plain_card_us = s->card_us;
    bool ok = kui_w5500_stream_end(st);
    sv->streaming = NULL;
    s->streamed = false;
    if(keep && s->kind == T_RETR && left) {
        if(f_lseek(&s->file, f_tell(&s->file) - left) != FR_OK) { s->card_failed = true; s->card_result = FR_INT_ERR; }
        s->source_done = false;
    }
    return ok && !s->card_failed;
}
/* Clients can browse on one authenticated control connection while another
 * transfers a file. Give both a full idle interval after data activity. */
static void transfer_activity(struct server *sv, struct session *s, uint64_t now) {
    static const uint8_t unknown[4] = {0};
    s->last_activity = now;
    if(!s->logged_in || !memcmp(s->peer, unknown, sizeof(unknown))) return;
    for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) {
        struct session *other = &sv->sessions[i];
        if(other->active && other->logged_in && !memcmp(other->peer, s->peer, sizeof(s->peer)))
            other->last_activity = now;
    }
}
static void end_transfer(struct server *sv, struct session *s, bool ok, uint64_t now) {
    transfer_activity(sv, s, now);
    (void)stream_stop(sv, s, false, now);
    if(s->file_open) {
        FRESULT r = f_close(&s->file);
        if(r != FR_OK) ok = false;
        s->file_open = false;
    }
    if(s->dir_open) { (void)f_closedir(&s->dir); s->dir_open = false; }
    if(s->kind == T_STOR && s->part[0]) {
        char c[CARD_CAP];
        if(card(c, s->part)) (void)f_unlink(c);
        s->part[0] = 0;
    }
    free(s->buffer);
    s->buffer = NULL;
    s->buffered = s->sent = 0;
    data_release(sv, s, ok, now);
    s->active_ready = false;
    s->kind = T_NONE;
    s->phase = P_IDLE;
    s->rate = 0;
    s->pattern[0] = 0;
    sv->changed = true;
}
static void transfer_failure(struct server *sv, bool upload, const char *name, const char *reason) {
    struct kui_ftp_status *st = sv->status;
    const char *direction = upload ? "Upload" : "Download";
    event(sv, "%s of %.40s stopped: %.40s", direction, name, reason);
    ++st->failures;
    snprintf(st->failed_transfer, sizeof(st->failed_transfer), "%s: %.37s", direction, name);
    snprintf(st->failure_reason, sizeof(st->failure_reason), "%.79s", reason);
}
/* Stops the transfer with the given reply (426 and the like). */
static void fail_transfer(struct server *sv, struct session *s, uint64_t now, const char *format, ...) {
    char text[KUI_FTP_LINE_CAP];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    if(s->kind == T_STOR || s->kind == T_RETR)
        transfer_failure(sv, s->kind == T_STOR, kui_files_leaf(s->path), text + 4);
    end_transfer(sv, s, false, now);
#if KUI_SCI2_FTP
    /* A failed DMA release also prevents saving an SD report. Preserve
     * the first fault in the client's own log before closing its socket. */
    if(sv->sci2 && *kui_sci2_failure())
        reply(s, "%s (%.50s)", text, kui_sci2_failure());
    else
#endif
        reply(s, "%s", text);
}
/* A KUI-ftp-<n><suffix> name nobody uses yet beside target. */
static bool spare_path(struct server *sv, struct session *s, char out[KUI_FILES_PATH_CAP], const char *target, const char *suffix) {
    char parent[KUI_FILES_PATH_CAP], name[32];
    if(!kui_files_parent(parent, target)) return false;
    for(unsigned n = 1; n <= PART_LIMIT; ++n) {
        snprintf(name, sizeof(name), "KUI-ftp-%u%s", n, suffix);
        FILINFO info;
        if(!kui_files_join(out, parent, name)) return false;
        if(path_within(out, target) || in_use(sv, s, out)) continue;
        if(stat_path(out, &info) == FR_NO_FILE) return true;
    }
    return false;
}
static void rate(struct server *sv, struct session *s, uint64_t now) {
    if(!s->rate_mark_ms) { s->rate_mark_ms = now; s->rate_mark_bytes = s->done; return; }
    uint64_t span = now - s->rate_mark_ms;
    if(span < 1000u) return;
    if(s->done != s->rate_mark_bytes) transfer_activity(sv, s, now);
    s->rate = (uint32_t)((s->done - s->rate_mark_bytes) * 1000u / span);
    s->rate_mark_ms = now;
    s->rate_mark_bytes = s->done;
}
static void begin_transfer(struct server *sv, struct session *s, enum transfer kind, const char *path, uint64_t now) {
    transfer_activity(sv, s, now);
    s->kind = kind;
    s->phase = P_CONNECT;
    s->phase_ms = s->progress_ms = now;
    s->done = s->total = 0;
    s->rate = 0;
    s->rate_mark_ms = 0;
    s->source_done = false;
    s->card_failed = s->ending = false;
    s->card_result = FR_OK;
    s->buffered = s->sent = 0;
    snprintf(s->path, sizeof(s->path), "%s", path);
    if(s->data < 0 && s->active_ready) {
        /* Active mode: connect out to the address PORT or EPRT gave. */
        int j = data_take(sv, s, now);
        if(j < 0 || !sv->net.connect(sv->net.ctx, (unsigned)j, next_port(sv), s->active_ip, s->active_port)) {
            if(j >= 0) { s->data = j; }
            fail_transfer(sv, s, now, "425 Cannot open the data connection");
            return;
        }
        s->data = j;
    }
    sv->changed = true;
}
/* The data connection, once open: the client must be the one on the
 * control connection. */
static bool data_ready(struct server *sv, struct session *s, uint64_t now, bool *failed) {
    uint8_t state = KUI_NET_CLOSED;
    *failed = false;
    if(!net_state(sv, (unsigned)s->data, &state)) { *failed = true; return false; }
    if(state == KUI_NET_ESTABLISHED || (state == KUI_NET_PEER_CLOSED && s->kind == T_STOR)) {
        uint8_t ip[4];
        uint16_t port;
        if(!net_peer(sv, (unsigned)s->data, ip, &port) || memcmp(ip, s->peer, 4)) {
            *failed = true;
            return false;
        }
        net_keepalive(sv, (unsigned)s->data);
        return true;
    }
    if(state == KUI_NET_CLOSED || state == KUI_NET_PEER_CLOSED || now - s->phase_ms > CONNECT_MS) *failed = true;
    return false;
}
static bool fill_listing(struct server *sv, struct session *s) {
    uint16_t today = (uint16_t)(kui_clock_fattime() >> 16);
    while(!s->source_done && BUFFER_BYTES - s->buffered >= 1024u) {
        FILINFO *info = &s->info;
        if(s->single) s->source_done = true;
        else {
            FRESULT r = f_readdir(&s->dir, info);
            if(r != FR_OK) return false;
            if(!info->fname[0]) { s->source_done = true; break; }
        }
        if(!strcmp(info->fname, ".") || !strcmp(info->fname, "..")) continue;
        if(s->pattern[0] && !kui_ftp_glob(s->pattern, info->fname)) continue;
        bool directory = info->fattrib & AM_DIR;
        char *at = (char *)s->buffer + s->buffered;
        size_t room = BUFFER_BYTES - s->buffered, n;
        if(s->kind == T_NLST) {
            int w = snprintf(at, room, "%s\r\n", info->fname);
            n = w > 0 && (size_t)w < room ? (size_t)w : 0;
        } else if(s->kind == T_MLSD) n = kui_ftp_mlsd_line(at, room, info->fname, info->fsize, info->fdate, info->ftime, directory);
        else {
            char full[KUI_FILES_PATH_CAP];
            bool locked = (info->fattrib & AM_RDO) ||
                (kui_files_join(full, s->path, info->fname) && kui_files_protected(full));
            n = kui_ftp_list_line(at, room, info->fname, info->fsize, info->fdate, info->ftime, directory, locked, today);
        }
        s->buffered += n;
    }
    (void)sv;
    return true;
}
/* After a transfer's own event, the line the screen keeps for the last
 * upload or download: its speed from the data connection's opening, then
 * the card's and the network's own speeds (each over the time it worked)
 * and how the two went together. Streamed, "overlap" is the share of the
 * data the network moved while the card was busy: near 100% when they
 * worked at once, 0% when they took turns (the total then comes out as
 * the two speeds one after the other). Otherwise the network's time is the
 * rest, and the line says why there was no stream. Then the share of DMA
 * pieces tried again (a read the DMA fell behind on). The log also gets the
 * stream's socket, average piece, how often it stopped to wait for the
 * card (a full or empty ring) or for the network, and its frames tried
 * again. */
static unsigned long long kib_per_s(uint64_t bytes, uint64_t us) { return us ? bytes * 1000000u / us / 1024u : 0; }
static void timing(struct server *sv, const struct session *s) {
    uint64_t end = now_us(sv), total = end - s->run_us;
    if(!s->run_us || total < 100000u || !s->done) return;
    uint64_t net = total > s->card_us ? total - s->card_us : 0;
    char how[40];
    if(s->used_stream) {
        /* The stream's own time, then the plain way's time off the card. */
        uint64_t after = s->plain_us ? end - s->plain_us : 0, card = s->card_us - s->plain_card_us;
        net = s->net_us + (after > card ? after - card : 0);
        unsigned share = (unsigned)(s->overlap * 100u / s->done);
        /* The share of DMA pieces tried again, rounded up so one shows. */
        uint64_t tries = (uint64_t)s->pieces + s->retries;
        unsigned tenths = tries ? (unsigned)(((uint64_t)s->retries * 1000u + tries - 1u) / tries) : 0;
        if(s->fell_back) snprintf(how, sizeof(how), "overlap %u%%, then no DMA", share);
        else if(s->retries) snprintf(how, sizeof(how), "overlap %u%%, %u.%u%% retried", share, tenths / 10u, tenths % 10u);
        else snprintf(how, sizeof(how), "overlap %u%%", share);
    } else snprintf(how, sizeof(how), "%s", s->no_stream ? s->no_stream : "no DMA");
    bool in = s->kind == T_STOR;
    char *line = in ? sv->status->last_in : sv->status->last_out;
    if(sv->bba_online) {
        /* The remaining time includes scheduling and other clients. It
         * cannot tell us how fast the network ran on its own. */
        unsigned share = (unsigned)(s->card_us * 100u / total);
        snprintf(line, KUI_APP_LINE_CAP, "Last %s %llu KiB/s  %s  %u KiB  file I/O %u%%",
                 in ? "up" : "down", kib_per_s(s->done, total), sv->sci2 ? "BBA + SCI2" : "BBA",
                 s->wide ? 64u : 32u, share);
    } else if(snprintf(line, KUI_APP_LINE_CAP, "Last %s %llu KiB/s: card %llu, net %llu, %s", in ? "up" : "down",
                kib_per_s(s->done, total), kib_per_s(s->done, s->card_us), kib_per_s(s->done, net), how) < 0)
        line[0] = 0;
    sv->changed = true;
    if(!sv->log) return;
    sv->log("FTP: %s", line);
    if(sv->bba_online) {
        sv->log("FTP BBA %s %llu bytes, %u KiB buffer, %lu passes", in ? "up" : "down",
                (unsigned long long)s->done, s->wide ? 64u : 32u,
                (unsigned long)(sv->passes - s->first_pass + 1u));
        sv->log("FTP BBA us total=%llu card=%llu other=%llu",
                (unsigned long long)total, (unsigned long long)s->card_us, (unsigned long long)net);
    }
    if(sv->wifi) {
        sv->log("FTP Wi-Fi: %lu SPI frames in %lu bounded bursts; largest %u frames",
            (unsigned long)(sv->wifi_frames - s->wifi_first_frame),
            (unsigned long)(sv->wifi_bursts - s->wifi_first_burst), sv->wifi_max_burst);
        if(sv->wifi->port->bus->gap_us)
            sv->log("FTP Wi-Fi: gap %u us; link totals %lu bad frames, %lu retransmits",
                sv->wifi->port->bus->gap_us(sv->wifi->port->bus->ctx),
                (unsigned long)sv->wifi->host.link.stats.bad, (unsigned long)sv->wifi->host.link.stats.resent);
    }
    if(s->pieces)
        sv->log("FTP: socket %u, %llu B pieces; waited for the card %lu times, network %lu; %lu retries",
            s->stream_socket, (unsigned long long)(s->stream_bytes / s->pieces), (unsigned long)s->starved,
            (unsigned long)s->stalled, (unsigned long)s->retries);
}
static void finish_upload(struct server *sv, struct session *s, uint64_t now) {
    char from[CARD_CAP], to[CARD_CAP], aside[KUI_FILES_PATH_CAP] = "", kept[CARD_CAP] = "";
    FRESULT r = f_close(&s->file);
    s->file_open = false;
    const char *problem = NULL;
    bool replacing = false;
    if(r != FR_OK) problem = "451 The SD card could not finish the file";
    else if(!card(from, s->part) || !card(to, s->path)) problem = "451 Invalid path";
    else {
        FILINFO old;
        FRESULT seen = stat_path(s->path, &old);
        /* A FAT32 short alias can appear while another file is created.
         * Only move aside a destination that existed at STOR. Otherwise
         * f_rename must claim a free name (or rename our own staging entry). */
        replacing = s->replacing && seen == FR_OK;
        if(replacing && (old.fattrib & AM_DIR)) problem = "553 A folder now has that name";
        /* Read-only files are not replaced, as when uploads deleted them. */
        else if(replacing && (old.fattrib & AM_RDO)) problem = "451 Cannot replace the old file";
        else if(seen != FR_OK && seen != FR_NO_FILE) problem = "451 Cannot check the destination";
        /* Invalidate before publishing a change, including removal of the
         * old name if its replacement cannot complete. */
        if(!problem) invalidate_games(sv, s->path, false);
        /* The old file moves aside until the upload has its name, so a
         * failed rename can put it back. */
        if(!problem && replacing && (!spare_path(sv, s, aside, s->path, OLD_SUFFIX) || !card(kept, aside) || f_rename(to, kept) != FR_OK))
            problem = "451 Cannot replace the old file";
        else if(!problem && f_rename(from, to) != FR_OK) {
            problem = "451 Cannot give the upload its name";
            if(replacing && f_rename(kept, to) == FR_OK) problem = "451 Cannot name the upload; old file kept";
            else if(replacing) {
                event(sv, "The old %.32s is now %.24s", kui_files_leaf(s->path), kui_files_leaf(aside));
                fail_transfer(sv, s, now, "451 Cannot name the upload; the old file is now %s", kui_files_leaf(aside));
                return;
            }
        }
    }
    if(problem) { fail_transfer(sv, s, now, "%s", problem); return; }
    s->part[0] = 0;
    if(replacing && f_unlink(kept) != FR_OK)
        event(sv, "The old %.32s is left as %.24s", kui_files_leaf(s->path), kui_files_leaf(aside));
    char size[16];
    size_words(size, s->done);
    ++sv->status->files_in;
    event(sv, "Received %.56s (%s)", s->path, size);
    timing(sv, s);
    end_transfer(sv, s, true, now);
    reply(s, "226 Upload complete: %llu bytes", (unsigned long long)s->done);
}
static void card_failure(struct server *sv, struct session *s, uint64_t now) {
    if(s->kind == T_STOR)
        fail_transfer(sv, s, now, s->card_result == FR_OK ? "452 The SD card is full; upload discarded" :
            "451 The SD card could not be written; upload discarded");
    else fail_transfer(sv, s, now, "451 The SD card could not be read");
}
static bool write_buffer(struct server *sv, struct session *s, uint64_t now) {
    if(!s->buffered) return true;
    if(!card_write(sv, s, s->buffer, s->buffered)) { card_failure(sv, s, now); return false; }
    s->buffered = 0;
    return true;
}
/* Each second of a streamed transfer's first TRACE_SECONDS, one log line
 * short enough for the Diagnostics page: the time since the data
 * connection opened; what the network ("net") and the card each moved
 * (KiB/s); the ring's fill (KiB); the stream's pieces tried again ("re"),
 * and its stops ("w") for the card (a full or empty ring) and for the
 * network (nothing through all its waits); the main loop's passes over the
 * sockets ("p"); and the slowest card operation ("slow", ms). For telling
 * where a slow start goes. */
static void trace_line(struct server *sv, struct session *s) {
    uint64_t now = now_us(sv), us = now - s->trace_us;
    if(s->trace_lines >= TRACE_SECONDS || us < 1000000u) return;
    const struct kui_w5500_stream *st = &sv->stream;
    uint32_t net = stream_mark(sv, s), card = s->kind == T_STOR ? st->tail : st->head;
    uint64_t tenths = (now - s->run_us) / 100000u;
    ++s->trace_lines;
    if(sv->log)
        sv->log("FTP %llu.%llus net %llu card %llu ring %lu re %lu w %lu/%lu p %lu slow %lu",
            (unsigned long long)(tenths / 10u), (unsigned long long)(tenths % 10u), kib_per_s(net - s->trace_net, us),
            kib_per_s(card - s->trace_card, us), (unsigned long)((st->head - st->tail) / 1024u),
            (unsigned long)(st->retries - s->trace_retries), (unsigned long)(st->starved - s->trace_starved),
            (unsigned long)(st->stalled - s->trace_stalled), (unsigned long)(sv->passes - s->trace_passes),
            (unsigned long)(s->trace_slowest_us / 1000u));
    s->trace_us = now;
    s->trace_net = net;
    s->trace_card = card;
    s->trace_retries = st->retries;
    s->trace_starved = st->starved;
    s->trace_stalled = st->stalled;
    s->trace_passes = sv->passes;
    s->trace_slowest_us = 0;
}
/* The streamed transfer on the chip's side, with the bus held: progress,
 * the connection's state and the ends. The card's side is stream_card. */
static bool stream_transfer(struct server *sv, struct session *s, uint64_t now, uint8_t state) {
    struct kui_w5500_stream *st = &sv->stream;
    stream_account(sv, s, now);
    trace_line(sv, s);
    if(s->card_failed) { card_failure(sv, s, now); return true; }
    /* First, as a connection that has gone also stops the stream. */
    if(state != KUI_NET_ESTABLISHED && state != KUI_NET_PEER_CLOSED) {
        fail_transfer(sv, s, now, s->kind == T_STOR ? "426 The connection was lost; upload discarded" :
            "426 The connection was closed; transfer stopped");
        return true;
    }
    if(st->failed) {
        /* The async frames kept failing, or one never ended (then they stay
         * off): the transfer goes on without them. */
        bool lost = !sv->w5500.chip.async;
        s->fell_back = true;
        event(sv, lost ? "DMA transfers stopped; going on without them" : "DMA transfers kept failing; going on without");
        if(!stream_stop(sv, s, true, now)) {
            if(s->card_failed) card_failure(sv, s, now);
            else fail_transfer(sv, s, now, "426 The network adapter stopped");
        }
        return true;
    }
    if(s->kind == T_STOR) {
        /* The client has sent everything once it has closed its side and the
         * chip holds nothing more: the rest is in the ring. */
        if(state == KUI_NET_PEER_CLOSED && !s->ending) {
            size_t waiting = 1;
            if(!net_received(sv, (unsigned)s->data, &waiting)) {
                fail_transfer(sv, s, now, "426 The network adapter stopped");
                return true;
            }
            s->ending = !waiting;
        }
        if(s->ending && !kui_w5500_stream_ready(st)) {
            if(!stream_stop(sv, s, true, now)) { fail_transfer(sv, s, now, "426 The network adapter stopped"); return true; }
            finish_upload(sv, s, now);
            return true;
        }
    } else if(s->source_done && kui_w5500_stream_sent(st)) {
        if(!stream_stop(sv, s, true, now)) { fail_transfer(sv, s, now, "426 The connection was lost"); return true; }
        s->phase = P_DRAIN;
        s->phase_ms = now;
        return true;
    }
    if(now - s->progress_ms > STALL_MS) {
        fail_transfer(sv, s, now, "426 No data moved for 60 seconds; transfer stopped");
        return true;
    }
    rate(sv, s, now);
    return false;
}
/* The card's side of the streamed transfer, while the bus is lent: one
 * piece written from the ring, or read into it. */
static bool stream_card(struct server *sv) {
    struct session *s = sv->streaming;
    struct kui_w5500_stream *st = &sv->stream;
    if(!s || s->phase != P_RUN || s->card_failed) return false;
    /* Meanwhile the stream moves what it can: that share overlapped. */
    uint32_t before = stream_mark(sv, s);
    uint64_t card_before = s->card_us;
    if(s->kind == T_STOR) {
        uint32_t ready = kui_w5500_stream_ready(st), at = st->tail & (RING_BYTES - 1u);
        if(ready < BUFFER_BYTES && !(s->ending && ready)) return false;
        uint32_t n = ready < BUFFER_BYTES ? ready : BUFFER_BYTES;
        if(n > RING_BYTES - at) n = RING_BYTES - at;
        if(card_write(sv, s, sv->ring + at, n)) kui_w5500_stream_take(st, n);
        s->overlap += stream_mark(sv, s) - before;
        if(s->card_us - card_before > s->trace_slowest_us) s->trace_slowest_us = s->card_us - card_before;
        return true;
    }
    if(s->source_done || kui_w5500_stream_room(st) < BUFFER_BYTES) return false;
    UINT got = 0;
    uint64_t start = now_us(sv);
    FRESULT r = f_read(&s->file, sv->ring + (st->head & (RING_BYTES - 1u)), BUFFER_BYTES, &got);
    s->card_us += now_us(sv) - start;
    s->overlap += stream_mark(sv, s) - before;
    if(s->card_us - card_before > s->trace_slowest_us) s->trace_slowest_us = s->card_us - card_before;
    if(r != FR_OK) { s->card_failed = true; s->card_result = r; return true; }
    if(got) kui_w5500_stream_put(st, got);
    if(got < BUFFER_BYTES) s->source_done = true;
    return true;
}
static bool stream_begin(struct server *sv, struct session *s) {
    if(sv->bba_online) {
        s->no_stream = "KOS TCP";
        return false;
    }
    s->no_stream = sv->wifi ? "no overlap (Wi-Fi)" : !sv->w5500.chip.async ? "DMA off" : sv->streaming ? "DMA in use" :
        "no DMA";
    if(sv->wifi || sv->streaming || !sv->w5500.chip.async || (s->kind != T_RETR && s->kind != T_STOR)) return false;
    if(!sv->ring && !(sv->ring = malloc(RING_BYTES))) return false;
    if(!kui_w5500_stream_begin(&sv->stream, &sv->w5500.chip, (unsigned)s->data, s->kind == T_RETR, sv->ring, RING_BYTES))
        return false;
    sv->streaming = s;
    s->streamed = s->used_stream = true;
    s->ending = false;
    s->seen = 0;
    s->stream_socket = (unsigned)s->data;
    s->trace_us = now_us(sv);
    s->trace_slowest_us = 0;
    s->trace_net = s->trace_card = s->trace_retries = s->trace_starved = s->trace_stalled = 0;
    s->trace_passes = sv->passes;
    s->trace_lines = 0;
    return true;
}
/* Move only data already in memory. The Wi-Fi burst reuses these same
 * accounting/credit paths without calling FatFs between link frames. */
static size_t buffer_size(const struct session *s) {
    return s->wide ? 2u * BUFFER_BYTES : BUFFER_BYTES;
}
static bool file_buffer(const struct server *sv, struct session *s) {
    s->wide = sv->sci2;
    s->buffer = malloc(buffer_size(s));
    if(!s->buffer && s->wide) {
        s->wide = false;
        s->buffer = malloc(BUFFER_BYTES);
    }
    return s->buffer != NULL;
}
static bool receive_buffer(struct server *sv, struct session *s, unsigned j, uint64_t now,
                           size_t *waiting, bool *work) {
    if(!net_received(sv, j, waiting)) return false;
    size_t cap = buffer_size(s);
    if(!*waiting || s->buffered >= cap) return true;
    size_t take = cap - s->buffered < *waiting ? cap - s->buffered : *waiting;
    if(!net_receive(sv, j, s->buffer + s->buffered, take)) return false;
    s->buffered += take;
    s->done += take;
    sv->status->bytes_in += take;
    s->progress_ms = now;
    *waiting -= take;
    *work = true;
    return true;
}
static bool send_buffer(struct server *sv, struct session *s, unsigned j, uint64_t now, bool *work) {
    if(s->sent >= s->buffered) return true;
    size_t room = 0;
    if(!net_room(sv, j, &room)) return false;
    if(!room) return true;
    size_t n = s->buffered - s->sent < room ? s->buffered - s->sent : room;
    if(!net_send(sv, j, s->buffer + s->sent, n)) return false;
    s->sent += n;
    s->done += n;
    if(s->kind == T_RETR) sv->status->bytes_out += n;
    s->progress_ms = now;
    *work = true;
    return true;
}
/* Move immediately available bytes only. Keep file I/O, FIN and drain
 * decisions in transfer_step so a busy client cannot monopolize a pass. */
static bool transfer_buffer(struct server *sv, struct session *s, unsigned j, uint64_t now,
                            size_t *waiting, bool *work) {
    bool upload = s->kind == T_STOR;
    bool burst = sv->bba_online && (upload || s->kind == T_RETR);
    uint64_t start = burst ? now_ms(sv) : 0;
    for(unsigned i = 0; i < BBA_BURST_CHUNKS; ++i) {
        bool moved = false;
        if(upload) {
            if(!receive_buffer(sv, s, j, now, waiting, &moved)) return false;
        } else if(!send_buffer(sv, s, j, now, &moved)) return false;
        if(!moved) break;
        *work = true;
        if(!burst || (upload ? s->buffered == buffer_size(s) : s->sent == s->buffered) ||
           now_ms(sv) - start >= BBA_BURST_MS) break;
    }
    return true;
}
static bool read_buffer(struct server *sv, struct session *s) {
    UINT bytes = (UINT)buffer_size(s), got = 0;
    FSIZE_t at = f_tell(&s->file);
    uint64_t left = 0;
    if(sv->bba_online) {
        /* REST can land anywhere. End the first read on a buffer boundary
         * so subsequent reads avoid partial sectors and split clusters. */
        if(s->done > s->total || at > f_size(&s->file)) return false;
        left = s->total - s->done;
        if(f_size(&s->file) - at != left) return false;
        bytes -= (UINT)(at & (bytes - 1u));
        if(left < bytes) bytes = (UINT)left;
    }
    uint64_t start = now_us(sv);
    FRESULT r = bytes ? f_read(&s->file, s->buffer, bytes, &got) : FR_OK;
    s->card_us += now_us(sv) - start;
    if(r != FR_OK) return false;
    /* FatFs can return FR_OK on a short read. Never report a truncated
     * download as complete or send beyond the announced extent. */
    if(sv->bba_online && (got != bytes || f_tell(&s->file) != at + got || f_size(&s->file) != at + left))
        return false;
    s->buffered = got;
    s->source_done = sv->bba_online ? got == left : !got;
    return true;
}
static bool transfer_step(struct server *sv, struct session *s, uint64_t now) {
    if(s->phase == P_CONNECT) {
        bool failed;
        if(data_ready(sv, s, now, &failed)) {
            s->phase = P_RUN;
            s->progress_ms = now;
            s->run_us = now_us(sv);
            s->first_pass = sv->passes;
            s->card_us = s->net_us = s->plain_us = s->plain_card_us = s->stream_bytes = s->overlap = 0;
            s->pieces = s->starved = s->stalled = s->retries = 0;
            s->used_stream = s->fell_back = false;
            s->wifi_first_burst = sv->wifi_bursts;
            s->wifi_first_frame = sv->wifi_frames;
            (void)stream_begin(sv, s);
            return true;
        }
        if(failed) { fail_transfer(sv, s, now, "425 Cannot open the data connection"); return true; }
        return false;
    }
    unsigned j = (unsigned)s->data;
    uint8_t state = KUI_NET_CLOSED;
    if(!net_state(sv, j, &state)) { fail_transfer(sv, s, now, "426 The network adapter stopped"); return true; }
    if(s->streamed) return stream_transfer(sv, s, now, state);
    bool work = false;
    if(s->kind == T_STOR) {
        size_t waiting = 0;
        if(!transfer_buffer(sv, s, j, now, &waiting, &work)) {
            fail_transfer(sv, s, now, "426 The network adapter stopped"); return true;
        }
        bool ended = state == KUI_NET_PEER_CLOSED && !waiting;
        /* Whole buffers suit the card; the rest is written at the end. */
        if(s->buffered == buffer_size(s) || (ended && s->buffered)) {
            if(!write_buffer(sv, s, now)) return true;
            work = true;
        }
        if(ended && !s->buffered) { finish_upload(sv, s, now); return true; }
        if(state != KUI_NET_ESTABLISHED && state != KUI_NET_PEER_CLOSED) {
            fail_transfer(sv, s, now, "426 The connection was lost; upload discarded");
            return true;
        }
    } else if(s->phase == P_RUN) {
        /* A client may close its own side early and still read. */
        if(state != KUI_NET_ESTABLISHED && state != KUI_NET_PEER_CLOSED) {
            fail_transfer(sv, s, now, "426 The connection was closed; transfer stopped");
            return true;
        }
        if(s->sent == s->buffered && !s->source_done) {
            s->sent = s->buffered = 0;
            if(s->kind == T_RETR) {
                if(!read_buffer(sv, s)) { fail_transfer(sv, s, now, "451 The SD card could not be read"); return true; }
            } else if(!fill_listing(sv, s)) {
                fail_transfer(sv, s, now, "451 The folder could not be read");
                return true;
            }
            work = true;
        }
        if(!transfer_buffer(sv, s, j, now, NULL, &work)) {
            fail_transfer(sv, s, now, "426 The connection was lost"); return true;
        }
        if(s->source_done && s->sent == s->buffered) { s->phase = P_DRAIN; s->phase_ms = now; }
    } else {
        /* Everything sent: close once it has all left the adapter. */
        bool acked = false;
        if(!sv->net.sent(sv->net.ctx, j, &acked)) acked = false;
        if(acked && (state == KUI_NET_ESTABLISHED || state == KUI_NET_PEER_CLOSED)) {
            if(s->kind == T_RETR) {
                char size[16];
                size_words(size, s->done);
                ++sv->status->files_out;
                event(sv, "Sent %.60s (%s)", s->path, size);
                timing(sv, s);
            }
            end_transfer(sv, s, true, now);
            reply(s, "226 Transfer complete");
            return true;
        }
        if(state != KUI_NET_ESTABLISHED && state != KUI_NET_PEER_CLOSED) {
            fail_transfer(sv, s, now, "426 The connection was lost before the end");
            return true;
        }
        if(now - s->phase_ms > CONNECT_MS) { fail_transfer(sv, s, now, "426 The client did not take the end of the data"); return true; }
        return false;
    }
    if(s->phase != P_CONNECT && now - s->progress_ms > STALL_MS) {
        fail_transfer(sv, s, now, "426 No data moved for 60 seconds; transfer stopped");
        return true;
    }
    rate(sv, s, now);
    return work;
}

/* ---- Commands ---- */
static bool need_login(struct session *s) {
    if(s->logged_in) return false;
    reply(s, "530 Log in with USER and PASS first");
    return true;
}
static bool same_name(const char *first, const char *second) {
    while(*first && *second)
        if(path_letter(&first) != path_letter(&second)) return false;
    return !*first && !*second;
}
/* For a short-name lookup FatFs f_stat can report the spelling supplied
 * by the caller. f_readdir returns the stored long and short names together. */
static bool expand_short_name(const char *folder, const char *name, FILINFO *info) {
    if(!info->altname[0] || !same_name(name, info->altname)) return true;
    char parent[CARD_CAP];
    DIR dir;
    if(!card(parent, folder) || f_opendir(&dir, parent) != FR_OK) return false;
    bool found = false;
    while(f_readdir(&dir, info) == FR_OK && info->fname[0]) {
        if(same_name(name, info->fname) || same_name(name, info->altname)) {
            found = true;
            break;
        }
    }
    return f_closedir(&dir) == FR_OK && found;
}
/* Expand existing components to their directory names so FAT32 short names
 * and alternate case are checked against the same protected/active paths.
 * Preserve missing components for commands which create a new name. */
static bool resolved(struct session *s, char out[KUI_FILES_PATH_CAP], const char *argument) {
    char requested[KUI_FILES_PATH_CAP];
    if(!kui_ftp_resolve(requested, s->cwd, argument)) goto invalid;
    strcpy(out, "/");
    bool exists = true;
    for(char *name = requested + 1; *name;) {
        char *slash = strchr(name, '/');
        if(slash) *slash = 0;
        char next[KUI_FILES_PATH_CAP];
        if(!kui_files_join(next, out, name)) goto invalid;
        if(exists) {
            FILINFO info;
            FRESULT result = stat_path(next, &info);
            if(missing(result)) exists = false;
            else if(result != FR_OK || !expand_short_name(out, name, &info)) {
                reply(s, "451 Cannot check %s", next);
                return false;
            }
            else if(!kui_files_join(next, out, info.fname)) goto invalid;
        }
        strcpy(out, next);
        if(!slash) break;
        name = slash + 1;
    }
    return true;
invalid:
    reply(s, "553 Invalid name or path (names are FAT-safe, under 128 bytes)");
    return false;
}
static bool protect(struct session *s, const char *path) {
    if(!kui_files_protected(path)) return false;
    reply(s, "550 K-UI needs %s to start; it cannot be changed over FTP", path);
    return true;
}
static bool busy(struct server *sv, struct session *s, const char *path) {
    if(!in_use(sv, s, path)) return false;
    reply(s, "450 %s is being transferred by another client; try again after", path);
    return true;
}
static void open_passive(struct server *sv, struct session *s, bool extended, uint64_t now) {
    forget_data(sv, s, now);
    int j = data_take(sv, s, now);
    uint16_t port = next_port(sv);
    if(j < 0) { reply(s, "425 Too many data connections at once; try again"); return; }
    s->data = j;
    unsigned tried = 0;
    while(!sv->net.listen(sv->net.ctx, (unsigned)j, port)) {
        /* KOS keeps a closed connection's port reserved through TIME_WAIT.
         * Skip occupied ports for BBA passive transfers. */
        if(sv->bba_online && errno == EADDRINUSE && ++tried < sv->passive_count &&
           !(sv->cancel && sv->cancel())) {
            port = next_port(sv);
            continue;
        }
        forget_data(sv, s, now);
        reply(s, "425 Cannot open a data port");
        return;
    }
    const uint8_t *ip = sv->ip;
    if(extended) reply(s, "229 Entering Extended Passive Mode (|||%u|)", port);
    else reply(s, "227 Entering Passive Mode (%u,%u,%u,%u,%u,%u)", ip[0], ip[1], ip[2], ip[3], port >> 8, port & 255u);
}
static void set_active(struct server *sv, struct session *s, const uint8_t ip[4], uint16_t port, uint64_t now) {
    /* Only to the client itself, and not to a system port: no bouncing. */
    if(memcmp(ip, s->peer, 4) || port < 1024u) { reply(s, "500 PORT is allowed only to your own address, above 1023"); return; }
    forget_data(sv, s, now);
    memcpy(s->active_ip, ip, 4);
    s->active_port = port;
    s->active_ready = true;
    reply(s, "200 PORT command successful");
}
static bool data_prepared(struct session *s) {
    if(s->data >= 0 || s->active_ready) return true;
    reply(s, "425 Use PASV, EPSV, PORT or EPRT first");
    return false;
}
/* REST belongs to one transfer attempt. Consume it before any path or
 * socket check can fail, but let the client prepare TYPE and data ports. */
static uint64_t take_restart(struct session *s) {
    uint64_t from = s->rest;
    s->rest = 0;
    return from;
}
static void start_list(struct server *sv, struct session *s, enum transfer kind, const char *argument, uint64_t now) {
    s->rest = 0;
    char path[KUI_FILES_PATH_CAP], folder[KUI_FTP_LINE_CAP];
    const char *target = kind == T_MLSD ? argument : kui_ftp_list_path(argument);
    /* "NLST *.bin" (mget) lists the folder, filtered. */
    char pattern[KUI_FILES_NAME_CAP] = "";
    if(kind != T_MLSD && kui_ftp_split_pattern(target, folder, pattern)) target = folder;
    if(!resolved(s, path, target)) return;
    FILINFO info;
    FRESULT r = stat_path(path, &info);
    if(r != FR_OK) { reply(s, missing(r) ? "550 %s: no such file or folder" : "451 Cannot read %s", path); return; }
    bool directory = info.fattrib & AM_DIR;
    if((kind == T_MLSD || pattern[0]) && !directory) { reply(s, "501 %s is not a folder", path); return; }
    if(!data_prepared(s)) return;
    if(!(s->buffer = malloc(BUFFER_BYTES))) { reply(s, "451 Insufficient memory"); return; }
    memcpy(s->pattern, pattern, sizeof(s->pattern));
    s->single = !directory;
    if(directory) {
        char c[CARD_CAP];
        if(!card(c, path) || f_opendir(&s->dir, c) != FR_OK) {
            free(s->buffer);
            s->buffer = NULL;
            reply(s, "451 Cannot open the folder %s", path);
            return;
        }
        s->dir_open = true;
    } else {
        s->info = info;
        memcpy(s->info.fname, kui_files_leaf(path), strlen(kui_files_leaf(path)) + 1u);
    }
    begin_transfer(sv, s, kind, directory ? path : "/", now);
    if(s->kind == kind) {
        if(!directory) {
            /* One file: the listing's folder is its own. */
            char parent[KUI_FILES_PATH_CAP];
            if(kui_files_parent(parent, path)) snprintf(s->path, sizeof(s->path), "%s", parent);
        }
        reply(s, "150 Here comes the listing of %s", path);
    }
}
static void start_retr(struct server *sv, struct session *s, const char *argument, uint64_t now) {
    uint64_t from = take_restart(s);
    char path[KUI_FILES_PATH_CAP], c[CARD_CAP];
    if(!resolved(s, path, argument)) return;
    FILINFO info;
    FRESULT r = stat_path(path, &info);
    if(r != FR_OK || (info.fattrib & AM_DIR)) {
        reply(s, r != FR_OK && !missing(r) ? "451 Cannot read %s" : "550 %s: no such file", path);
        return;
    }
    if(busy(sv, s, path)) return;
    if(from > info.fsize) { reply(s, "554 The restart point is past the end of the file"); return; }
    if(!data_prepared(s)) return;
    if(!file_buffer(sv, s)) { reply(s, "451 Insufficient memory"); return; }
    FRESULT opened = card(c, path) ? f_open(&s->file, c, FA_READ) : FR_INVALID_NAME;
    if(opened == FR_OK && (f_lseek(&s->file, from) != FR_OK ||
       (sv->bba_online && (f_size(&s->file) != info.fsize || f_tell(&s->file) != from)))) {
        (void)f_close(&s->file);
        opened = FR_INT_ERR;
    }
    if(opened != FR_OK) {
        free(s->buffer);
        s->buffer = NULL;
        reply(s, "451 Cannot open %s", path);
        return;
    }
    s->file_open = true;
    begin_transfer(sv, s, T_RETR, path, now);
    if(s->kind != T_RETR) return;
    s->total = info.fsize - from;
    if(from) reply(s, "150 Sending %s from byte %llu (%llu bytes)", path, (unsigned long long)from, (unsigned long long)s->total);
    else reply(s, "150 Sending %s (%llu bytes)", path, (unsigned long long)s->total);
}
static void start_stor(struct server *sv, struct session *s, const char *argument, uint64_t now) {
    uint64_t from = take_restart(s);
    char path[KUI_FILES_PATH_CAP], parent[KUI_FILES_PATH_CAP], c[CARD_CAP];
    if(!resolved(s, path, argument)) return;
    if(!path[1]) { reply(s, "553 Name a file to store"); return; }
    if(from) { reply(s, "554 Resuming an upload is not supported; send the whole file"); return; }
    if(protect(s, path) || busy(sv, s, path)) return;
    FILINFO info;
    FRESULT r = stat_path(path, &info);
    if(r == FR_OK && (info.fattrib & AM_DIR)) { reply(s, "553 %s is a folder", path); return; }
    if(r == FR_OK && (info.fattrib & AM_RDO)) { reply(s, "550 %s is read-only", path); return; }
    if(r != FR_OK && r != FR_NO_FILE) { reply(s, missing(r) ? "553 The folder for %s does not exist" : "451 Cannot check %s", path); return; }
    if(!kui_files_parent(parent, path) || stat_path(parent, &info) != FR_OK || !(info.fattrib & AM_DIR)) {
        reply(s, "553 The folder for %s does not exist", path);
        return;
    }
    if(!data_prepared(s)) return;
    if(!spare_path(sv, s, s->part, path, KUI_FILES_PART_SUFFIX)) { reply(s, "451 Too many unfinished uploads in that folder"); return; }
    if(!file_buffer(sv, s)) { s->part[0] = 0; reply(s, "451 Insufficient memory"); return; }
    if(!card(c, s->part) || f_open(&s->file, c, FA_WRITE | FA_CREATE_NEW) != FR_OK) {
        free(s->buffer);
        s->buffer = NULL;
        s->part[0] = 0;
        reply(s, "451 Cannot create a file in that folder");
        return;
    }
    s->file_open = true;
    s->replacing = r == FR_OK;
    begin_transfer(sv, s, T_STOR, path, now);
    if(s->kind == T_STOR) reply(s, "150 Ready to receive %s", path);
}
static void simple_stat(struct server *sv, struct session *s) {
    reply(s, "211-K-UI FTP server on a Dreamcast");
    reply(s, " Connected from %u.%u.%u.%u%s", s->peer[0], s->peer[1], s->peer[2], s->peer[3],
        s->logged_in ? ", logged in" : "");
    if(s->kind == T_RETR || s->kind == T_STOR)
        reply(s, " %s %s: %llu bytes so far", s->kind == T_RETR ? "Sending" : "Receiving", s->path,
            (unsigned long long)s->done);
    else reply(s, " No transfer in progress");
    (void)sv;
    reply(s, "211 End of status");
}
static void remove_item(struct server *sv, struct session *s, const char *argument, bool folder) {
    char path[KUI_FILES_PATH_CAP], c[CARD_CAP];
    if(!resolved(s, path, argument)) return;
    if(!path[1]) { reply(s, "550 The card's root cannot be removed"); return; }
    if(protect(s, path) || busy(sv, s, path)) return;
    FILINFO info;
    FRESULT r = stat_path(path, &info);
    if(r != FR_OK) { reply(s, missing(r) ? "550 %s: no such file or folder" : "451 Cannot read %s", path); return; }
    bool directory = info.fattrib & AM_DIR;
    if(directory != folder) { reply(s, folder ? "550 %s is not a folder" : "550 %s is a folder; use RMD", path); return; }
    if(!card(c, path)) { reply(s, "553 Invalid path"); return; }
    invalidate_games(sv, path, directory);
    /* Read-only marks are cleared first, as the File Manager does. */
    if(info.fattrib & AM_RDO) (void)f_chmod(c, 0, AM_RDO);
    r = f_unlink(c);
    if(r != FR_OK) {
        if(info.fattrib & AM_RDO) (void)f_chmod(c, AM_RDO, AM_RDO);
        reply(s, r == FR_DENIED && folder ? "550 %s is not empty" : "450 Cannot remove %s", path);
        return;
    }
    event(sv, "Deleted %.64s", path);
    reply(s, "250 %s removed", path);
}
static void rename_to(struct server *sv, struct session *s, const char *argument) {
    char path[KUI_FILES_PATH_CAP], from[CARD_CAP], to[CARD_CAP];
    bool ready = s->rename_ready;
    s->rename_ready = false;
    if(!ready) { reply(s, "503 Send RNFR first"); return; }
    if(!resolved(s, path, argument)) return;
    if(protect(s, path) || protect(s, s->rename_from) || busy(sv, s, s->rename_from) || busy(sv, s, path)) return;
    FILINFO info, seen;
    FRESULT r = stat_path(s->rename_from, &info);
    if(r != FR_OK) { reply(s, "550 %s is no longer there", s->rename_from); return; }
    if((info.fattrib & AM_DIR) && kui_files_within(path, s->rename_from) && strcmp(path, s->rename_from) &&
       !kui_files_within(s->rename_from, path)) {
        reply(s, "553 A folder cannot be moved into itself");
        return;
    }
    r = stat_path(path, &seen);
    /* The same item under other capitals is a rename FatFs allows. */
    bool same = r == FR_OK && kui_files_within(path, s->rename_from) && kui_files_within(s->rename_from, path);
    if(r == FR_OK && !same) { reply(s, "553 %s already exists", path); return; }
    if(r != FR_OK && r != FR_NO_FILE) { reply(s, missing(r) ? "553 The folder for %s does not exist" : "451 Cannot check %s", path); return; }
    /* A case-only rename must give FatFs the spelling the client requested. */
    char requested[KUI_FILES_PATH_CAP];
    if(!kui_ftp_resolve(requested, s->cwd, argument) || !card(from, s->rename_from) || !card(to, requested)) {
        reply(s, "553 Invalid path");
        return;
    }
    invalidate_games(sv, s->rename_from, (info.fattrib & AM_DIR) != 0);
    invalidate_games(sv, path, (info.fattrib & AM_DIR) != 0);
    r = f_rename(from, to);
    if(r != FR_OK) { reply(s, r == FR_EXIST ? "553 %s already exists" : "450 Cannot rename to %s", path); return; }
    event(sv, "Renamed %.34s to %.34s", kui_files_leaf(s->rename_from), kui_files_leaf(path));
    reply(s, "250 Renamed to %s", path);
}
static void feat(struct session *s) {
    reply(s, "211-Extensions supported:");
    reply(s, " EPRT");
    reply(s, " EPSV");
    reply(s, " MDTM");
    reply(s, " MLST type*;size*;modify*;");
    reply(s, " PASV");
    reply(s, " REST STREAM");
    reply(s, " SIZE");
    reply(s, " UTF8");
    reply(s, "211 End");
}
static bool password_matches(const struct server *sv, const char *given) {
    size_t a = strlen(sv->password), b = strlen(given);
    unsigned diff = (unsigned)(a != b);
    for(size_t i = 0; i < a; ++i) diff |= (unsigned)(sv->password[i] ^ (i < b ? given[i] : 0));
    return !diff;
}
static void command(struct server *sv, struct session *s, char *line, uint64_t now) {
    char verb[8], path[KUI_FILES_PATH_CAP];
    const char *arg;
    s->last_activity = now;
    if(!kui_ftp_parse(line, verb, &arg)) { reply(s, "500 Unknown command"); return; }
    if(strcmp(verb, "RNTO")) s->rename_ready = false;
    if(!strcmp(verb, "USER")) {
        if(s->logged_in) { reply(s, "503 Already logged in"); return; }
        s->user = true;
        reply(s, "331 Password required (it is shown on the Dreamcast)");
    } else if(!strcmp(verb, "PASS")) {
        if(s->logged_in) { reply(s, "230 Already logged in"); return; }
        if(!s->user) { reply(s, "503 Send USER first"); return; }
        if(password_matches(sv, arg)) {
            s->logged_in = true;
            event(sv, "%u.%u.%u.%u logged in", s->peer[0], s->peer[1], s->peer[2], s->peer[3]);
            reply(s, "230 Logged in; the card is at /");
            return;
        }
        s->user = false;
        if(++s->failures >= 3) {
            event(sv, "%u.%u.%u.%u: wrong password three times", s->peer[0], s->peer[1], s->peer[2], s->peer[3]);
            reply(s, "421 Too many wrong passwords; closing");
            s->closing = true;
            s->closing_ms = now;
            return;
        }
        /* Each wrong guess costs two seconds before the answer. */
        s->hold_until = now + HOLD_MS;
        reply(s, "530 Wrong password");
    } else if(!strcmp(verb, "QUIT")) {
        reply(s, "221 Goodbye");
        s->closing = true;
        s->closing_ms = now;
    } else if(!strcmp(verb, "NOOP")) reply(s, "200 OK");
    else if(!strcmp(verb, "SYST")) reply(s, "215 UNIX Type: L8");
    else if(!strcmp(verb, "FEAT")) feat(s);
    else if(!strcmp(verb, "AUTH") || !strcmp(verb, "PBSZ") || !strcmp(verb, "PROT"))
        reply(s, "502 TLS is not available; this server is for a trusted home network");
    else if(!strcmp(verb, "OPTS")) {
        if(!strncmp(arg, "UTF8", 4) || !strncmp(arg, "utf8", 4)) reply(s, "200 UTF-8 is always on");
        else if(!strncmp(arg, "MLST", 4) || !strncmp(arg, "mlst", 4)) reply(s, "200 MLST OPTS type;size;modify;");
        else reply(s, "501 Unknown option");
    } else if(!strcmp(verb, "HELP")) {
        reply(s, "214-Commands:");
        reply(s, " USER PASS QUIT NOOP SYST FEAT OPTS HELP STAT TYPE MODE STRU ALLO");
        reply(s, " PWD CWD CDUP LIST NLST MLSD MLST SIZE MDTM REST RETR STOR");
        reply(s, " DELE MKD RMD RNFR RNTO PASV EPSV PORT EPRT ABOR");
        reply(s, "214 End");
    } else if(!strcmp(verb, "ABOR")) {
        s->rest = 0;
        if(transferring(s)) {
            fail_transfer(sv, s, now, "426 Transfer aborted");
            reply(s, "226 Abort successful");
        } else reply(s, "225 No transfer to abort");
    } else if(!strcmp(verb, "STAT") && !arg[0]) simple_stat(sv, s);
    else if(need_login(s)) return;
    else if(!strcmp(verb, "PWD") || !strcmp(verb, "XPWD")) reply(s, "257 \"%s\" is the current folder", s->cwd);
    else if(!strcmp(verb, "CWD") || !strcmp(verb, "XCWD") || !strcmp(verb, "CDUP") || !strcmp(verb, "XCUP")) {
        bool up = !strcmp(verb, "CDUP") || !strcmp(verb, "XCUP");
        if(!resolved(s, path, up ? ".." : arg)) return;
        FILINFO info;
        FRESULT r = stat_path(path, &info);
        if(r != FR_OK || !(info.fattrib & AM_DIR)) { reply(s, "550 %s: no such folder", path); return; }
        snprintf(s->cwd, sizeof(s->cwd), "%s", path);
        reply(s, "250 The current folder is %s", path);
    } else if(!strcmp(verb, "TYPE")) {
        char t = (char)(arg[0] & ~0x20);
        if(t == 'I' || t == 'A' || t == 'L') reply(s, "200 Type set to %c (all transfers are binary)", t);
        else reply(s, "504 Type not supported");
    } else if(!strcmp(verb, "MODE")) reply(s, (arg[0] & ~0x20) == 'S' ? "200 Stream mode" : "504 Only stream mode");
    else if(!strcmp(verb, "STRU")) reply(s, (arg[0] & ~0x20) == 'F' ? "200 File structure" : "504 Only file structure");
    else if(!strcmp(verb, "ALLO")) reply(s, "202 No space needs reserving");
    else if(!strcmp(verb, "PASV")) open_passive(sv, s, false, now);
    else if(!strcmp(verb, "EPSV")) {
        if(!arg[0] || !strcmp(arg, "1")) open_passive(sv, s, true, now);
        else if(!strcmp(arg, "ALL") || !strcmp(arg, "all")) reply(s, "200 EPSV ALL accepted");
        else reply(s, "522 Only IPv4 is supported (1)");
    } else if(!strcmp(verb, "PORT") || !strcmp(verb, "EPRT")) {
        uint8_t ip[4];
        uint16_t port;
        bool ipv6 = false;
        bool ok = verb[0] == 'P' ? kui_ftp_parse_port(arg, ip, &port) : kui_ftp_parse_eprt(arg, ip, &port, &ipv6);
        if(!ok) reply(s, ipv6 ? "522 Only IPv4 is supported (1)" : "501 Invalid address");
        else set_active(sv, s, ip, port, now);
    } else if(!strcmp(verb, "REST")) {
        s->rest = 0;
        uint64_t at = 0;
        const char *p = arg;
        bool digits = *p;
        for(; *p; ++p) {
            if(*p < '0' || *p > '9' || at > UINT64_MAX / 10u - 9u) { digits = false; break; }
            at = at * 10u + (uint64_t)(*p - '0');
        }
        if(!digits) { reply(s, "501 REST needs a byte count"); return; }
        s->rest = at;
        reply(s, "350 Restarting at %llu; send RETR", (unsigned long long)at);
    } else if(!strcmp(verb, "LIST") || !strcmp(verb, "NLST") || !strcmp(verb, "MLSD"))
        start_list(sv, s, verb[0] == 'L' ? T_LIST : verb[0] == 'N' ? T_NLST : T_MLSD, arg, now);
    else if(!strcmp(verb, "RETR")) start_retr(sv, s, arg, now);
    else if(!strcmp(verb, "STOR")) start_stor(sv, s, arg, now);
    else if(!strcmp(verb, "SIZE") || !strcmp(verb, "MDTM") || !strcmp(verb, "MLST")) {
        if(!resolved(s, path, arg)) return;
        FILINFO info;
        FRESULT r = stat_path(path, &info);
        if(r != FR_OK) { reply(s, missing(r) ? "550 %s: no such file" : "451 Cannot read %s", path); return; }
        bool directory = info.fattrib & AM_DIR;
        if(verb[1] == 'L') {
            char facts[KUI_FTP_LINE_CAP + 64u];
            size_t n = kui_ftp_mlsd_line(facts, sizeof(facts), path, info.fsize, info.fdate, info.ftime, directory);
            if(n >= 2) facts[n - 2] = 0;
            reply(s, "250-Facts for %s", path);
            reply(s, " %s", n ? facts : path);
            reply(s, "250 End");
        } else if(directory) reply(s, "550 %s is a folder", path);
        else if(verb[0] == 'S') reply(s, "213 %llu", (unsigned long long)info.fsize);
        else {
            char stamp[15];
            kui_ftp_timestamp(stamp, info.fdate, info.ftime);
            reply(s, "213 %s", stamp);
        }
    } else if(!strcmp(verb, "DELE")) remove_item(sv, s, arg, false);
    else if(!strcmp(verb, "RMD") || !strcmp(verb, "XRMD")) remove_item(sv, s, arg, true);
    else if(!strcmp(verb, "MKD") || !strcmp(verb, "XMKD")) {
        char c[CARD_CAP];
        if(!resolved(s, path, arg)) return;
        if(!path[1] || !card(c, path)) { reply(s, "550 The root already exists"); return; }
        if(busy(sv, s, path)) return;
        invalidate_games(sv, path, true);
        FRESULT r = f_mkdir(c);
        if(r != FR_OK) { reply(s, r == FR_EXIST ? "550 %s already exists" : missing(r) ? "550 The folder for %s does not exist" :
            "450 Cannot create %s", path); return; }
        event(sv, "Created folder %.56s", path);
        reply(s, "257 \"%s\" created", path);
    } else if(!strcmp(verb, "RNFR")) {
        if(!resolved(s, s->rename_from, arg)) return;
        FILINFO info;
        if(!s->rename_from[1] || stat_path(s->rename_from, &info) != FR_OK) { reply(s, "550 %s: no such file or folder", s->rename_from); return; }
        if(protect(s, s->rename_from)) return;
        s->rename_ready = true;
        reply(s, "350 Ready for RNTO");
    } else if(!strcmp(verb, "RNTO")) rename_to(sv, s, arg);
    else if(!strcmp(verb, "STAT")) reply(s, "502 STAT with a path is not supported; use LIST");
    else reply(s, "502 %s is not supported", verb);
}

/* ---- Control connection input ---- */
static bool read_input(struct server *sv, struct session *s) {
    size_t waiting = 0;
    if(!net_received(sv, s->control, &waiting) || !waiting) return false;
    size_t room = sizeof(s->in) - s->in_len;
    if(!room) return false;
    size_t take = waiting < room ? waiting : room;
    if(!net_receive(sv, s->control, s->in + s->in_len, take)) return false;
    s->in_len += take;
    return true;
}
/* The next whole line, with Telnet commands (IAC and the byte after it)
 * removed; an empty line when it was too long or held a NUL. consume:
 * take it out of the buffer. */
static bool next_line(struct session *s, char *line, size_t cap, bool consume) {
    char *end = memchr(s->in, '\n', s->in_len);
    if(!end) {
        if(s->in_len == sizeof(s->in)) {
            /* Longer than any command: dropped up to its end. */
            s->in_len = 0;
            if(!s->discarding) reply(s, "500 Command line too long");
            s->discarding = true;
        }
        return false;
    }
    size_t n = (size_t)(end - s->in), out = 0;
    bool bad = s->discarding;
    for(size_t i = 0; i < n; ++i) {
        unsigned char c = (unsigned char)s->in[i];
        if(c == 0xff) { ++i; continue; }
        if(c == '\r' && i + 1u == n) break;
        if(!c || out + 1u >= cap) { bad = true; continue; }
        line[out++] = (char)c;
    }
    line[out] = 0;
    if(consume) {
        memmove(s->in, end + 1, s->in_len - n - 1u);
        s->in_len -= n + 1u;
        if(bad) {
            s->rest = 0;
            if(!s->discarding) reply(s, "500 Command line too long or invalid");
        }
        s->discarding = false;
    }
    if(bad) line[0] = 0;
    return true;
}

/* ---- Sessions ---- */
static void session_open(struct server *sv, struct session *s, unsigned control, uint64_t now) {
    memset(s, 0, sizeof(*s));
    s->data = -1;
    s->kind = T_NONE;
    s->phase = P_IDLE;
    s->active = true;
    s->control = control;
    s->opened_ms = s->last_activity = now;
    strcpy(s->cwd, "/");
    uint16_t port;
    if(!net_peer(sv, control, s->peer, &port)) memset(s->peer, 0, 4);
    net_keepalive(sv, control);
    ++sv->status->connections;
    event(sv, "%u.%u.%u.%u connected", s->peer[0], s->peer[1], s->peer[2], s->peer[3]);
    reply(s, "220 K-UI FTP server on a Dreamcast; log in with the password on its screen");
}
static void session_close(struct server *sv, struct session *s, uint64_t now, bool graceful) {
    if(transferring(s)) fail_transfer(sv, s, now, "426 The connection is closing");
    forget_data(sv, s, now);
    unsigned c = s->control - CONTROL_FIRST;
    if(graceful) (void)net_disconnect(sv, s->control);
    else (void)net_close(sv, s->control);
    /* The control socket listens again once it has closed. */
    sv->control_owner[c] = REJECTING;
    sv->control_since[c] = now;
    event(sv, "%u.%u.%u.%u disconnected", s->peer[0], s->peer[1], s->peer[2], s->peer[3]);
    s->active = false;
    sv->changed = true;
}
static bool allowed_during_transfer(const char *line) {
    char verb[8];
    const char *arg;
    if(!kui_ftp_parse(line, verb, &arg)) return false;
    return !strcmp(verb, "ABOR") || !strcmp(verb, "QUIT") || !strcmp(verb, "NOOP") || (!strcmp(verb, "STAT") && !arg[0]);
}
static bool service(struct server *sv, struct session *s, uint64_t now) {
    bool work = flush(sv, s, now);
    uint8_t state = KUI_NET_CLOSED;
    if(!net_state(sv, s->control, &state)) return work;
    if(s->closing) {
        if(!s->out_len || now - s->closing_ms > STOP_MS || state != KUI_NET_ESTABLISHED) {
            session_close(sv, s, now, true);
            return true;
        }
        return work;
    }
    if(state != KUI_NET_ESTABLISHED && state != KUI_NET_PEER_CLOSED) { session_close(sv, s, now, false); return true; }
    work |= read_input(sv, s);
    if(transferring(s)) work |= transfer_step(sv, s, now);
    if(s->closing) return true;
    if(now >= s->hold_until) {
        char line[KUI_FTP_LINE_CAP];
        if(next_line(s, line, sizeof(line), false)) {
            if(!transferring(s) || !line[0] || allowed_during_transfer(line)) {
                next_line(s, line, sizeof(line), true);
                if(line[0]) command(sv, s, line, now);
                work = true;
            }
        } else if(state == KUI_NET_PEER_CLOSED && !transferring(s)) {
            /* The client has gone and said all it had to say. */
            session_close(sv, s, now, true);
            return true;
        }
    }
    if(!s->logged_in && now - s->opened_ms > LOGIN_MS) {
        reply(s, "421 No login within a minute; closing");
        s->closing = true;
        s->closing_ms = now;
    } else if(!transferring(s) && now - s->last_activity > IDLE_MS) {
        reply(s, "421 Idle for ten minutes; closing");
        s->closing = true;
        s->closing_ms = now;
    }
    return work;
}
static bool listen_control(struct server *sv, unsigned c) {
    unsigned socket = CONTROL_FIRST + c;
    sv->control_owner[c] = FREE;
    return sv->net.listen(sv->net.ctx, socket, sv->control_port);
}
static bool controls(struct server *sv, uint64_t now) {
    bool work = false;
    for(unsigned c = 0; c < CONTROL_SOCKETS; ++c) {
        unsigned socket = CONTROL_FIRST + c;
        uint8_t state = KUI_NET_CLOSED;
        if(!net_state(sv, socket, &state)) return work;
        if(sv->control_owner[c] == FREE) {
            if(state == KUI_NET_ESTABLISHED || state == KUI_NET_PEER_CLOSED) {
                struct session *free_session = NULL;
                for(unsigned i = 0; i < KUI_FTP_SESSIONS && !free_session; ++i)
                    if(!sv->sessions[i].active) free_session = &sv->sessions[i];
                if(free_session) {
                    sv->control_owner[c] = (int)index_of(sv, free_session);
                    session_open(sv, free_session, socket, now);
                } else {
                    static const char full[] = "421 K-UI serves 3 connections at once; try again later\r\n";
                    size_t room = 0;
                    if(net_room(sv, socket, &room) && room >= sizeof(full) - 1u)
                        (void)net_send(sv, socket, full, sizeof(full) - 1u);
                    (void)net_disconnect(sv, socket);
                    sv->control_owner[c] = REJECTING;
                    sv->control_since[c] = now;
                }
                work = true;
            } else if(state == KUI_NET_CLOSED) {
                if(!listen_control(sv, c)) return work;
                work = true;
            }
        } else if(sv->control_owner[c] == REJECTING) {
            if(state == KUI_NET_CLOSED || now - sv->control_since[c] > 2000u) {
                if(!listen_control(sv, c)) return work;
                work = true;
            }
        }
    }
    return work;
}

/* ---- Lease, status ---- */
/* The W5500's DHCP lease; the Wi-Fi board keeps its own. */
static void lease(struct server *sv, uint64_t now) {
    if(kui_w5500_session_expires_in(&sv->w5500, now) == 0) { sv->stop_reason = "The network address lease ran out"; return; }
    if(kui_w5500_session_renew_in(&sv->w5500, now)) return;
    /* The last free data socket, leaving 0 (the largest) for transfers. */
    int j = -1;
    for(unsigned k = DATA_SOCKETS; k-- > 0 && j < 0;)
        if(sv->data_owner[k] == FREE && !sv->data_draining[k]) j = (int)k;
    if(j < 0) return; /* all busy: try again shortly */
    sv->data_owner[j] = RENEWING;
    bool refused = false;
    if(kui_w5500_session_renew(&sv->w5500, (unsigned)j, RENEW_LIMIT_MS, &refused, sv->cancel)) event(sv, "Address lease renewed");
    else if(refused) sv->stop_reason = "The network refused to renew K-UI's address";
    else event(sv, "Lease renewal: %.60s", sv->w5500.problem);
    sv->data_owner[j] = FREE;
}
static void publish(struct server *sv, uint64_t now, bool force) {
    if(!force && !sv->changed && now - sv->published_ms < PUBLISH_MS) return;
    if(!force && now - sv->published_ms < PUBLISH_MS / 2u) return;
    struct kui_ftp_status *st = sv->status;
    for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) {
        const struct session *s = &sv->sessions[i];
        struct kui_ftp_client *c = &st->clients[i];
        memset(c, 0, sizeof(*c));
        if(!s->active) continue;
        c->active = true;
        c->logged_in = s->logged_in;
        memcpy(c->ip, s->peer, 4);
        if(s->kind == T_RETR || s->kind == T_STOR) {
            c->sending = s->kind == T_RETR;
            c->receiving = s->kind == T_STOR;
            snprintf(c->name, sizeof(c->name), "%s", kui_files_leaf(s->path));
            c->done = s->done;
            c->total = s->total;
            c->rate = s->rate;
        }
    }
    st->lease_left = sv->wifi || sv->bba_online ? UINT32_MAX : kui_w5500_session_expires_in(&sv->w5500, now);
    if(sv->browser_status) {
        struct kui_browser_status *browser = sv->browser_status;
        switch(st->state) {
        case KUI_FTP_STARTING: browser->state = KUI_BROWSER_STARTING; break;
        case KUI_FTP_READY: browser->state = KUI_BROWSER_READY; break;
        case KUI_FTP_STOPPED: browser->state = KUI_BROWSER_STOPPED; break;
        default: browser->state = KUI_BROWSER_FAILED; break;
        }
        snprintf(browser->message, sizeof(browser->message), "%s", st->message);
        snprintf(browser->adapter, sizeof(browser->adapter), "%s", st->adapter);
        memcpy(browser->ip, st->ip, 4);
        browser->port = st->port;
        browser->wifi = st->wifi;
        browser->link = st->link;
        if(browser->state == KUI_BROWSER_READY)
            snprintf(browser->url, sizeof(browser->url), "http://%u.%u.%u.%u:%u/",
                st->ip[0], st->ip[1], st->ip[2], st->ip[3], st->port);
        else browser->url[0] = 0;
        if(sv->browser_publish) sv->browser_publish(browser);
    }
    if(sv->publish) sv->publish(st);
    sv->published_ms = now;
    sv->changed = false;
}

/* ---- Start and stop ---- */
static uint64_t mix(uint64_t x) {
    x += UINT64_C(0x9e3779b97f4a7c15);
    x = (x ^ (x >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    x = (x ^ (x >> 27)) * UINT64_C(0x94d049bb133111eb);
    return x ^ (x >> 31);
}
static const char *password(struct server *sv, uint32_t seed) {
    FIL file;
    FRESULT r = f_open(&file, KUI_FTP_PASSWORD_PATH, FA_READ);
    if(r == FR_OK) {
        char text[80];
        UINT got = 0;
        r = f_read(&file, text, sizeof(text) - 1u, &got);
        bool closed = f_close(&file) == FR_OK;
        if(r != FR_OK || !closed) return "Cannot read KUI/ftp-password.txt";
        text[got] = 0;
        char *start = text, *end = text + got;
        while(*start == ' ' || *start == '\t' || *start == '\r' || *start == '\n') ++start;
        while(end > start && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r' || end[-1] == '\n')) --end;
        size_t n = (size_t)(end - start);
        bool valid = n && n < KUI_FTP_PASSWORD_CAP && got < sizeof(text) - 1u;
        for(size_t i = 0; valid && i < n; ++i) valid = start[i] >= 0x20 && start[i] <= 0x7e;
        if(!valid) return "KUI/ftp-password.txt must hold 1 to 32 letters, digits or symbols";
        memcpy(sv->password, start, n);
        sv->password[n] = 0;
        return NULL;
    }
    if(r != FR_NO_FILE && r != FR_NO_PATH) return "Cannot read KUI/ftp-password.txt";
    uint64_t x = mix((uint64_t)seed << 32 ^ now_ms(sv));
    for(unsigned i = 0; i < 6; ++i) x = mix(x ^ sv->mac[i]);
    snprintf(sv->password, sizeof(sv->password), "%08u", (unsigned)(x % 100000000u));
    (void)f_mkdir("0:/KUI");
    if(f_open(&file, KUI_FTP_PASSWORD_PATH, FA_WRITE | FA_CREATE_NEW) != FR_OK) return "Cannot create KUI/ftp-password.txt";
    char text[KUI_FTP_PASSWORD_CAP + 2u];
    int n = snprintf(text, sizeof(text), "%s\r\n", sv->password);
    UINT wrote = 0;
    r = f_write(&file, text, (UINT)n, &wrote);
    bool closed = f_close(&file) == FR_OK;
    if(r != FR_OK || wrote != (UINT)n || !closed) return "Cannot save KUI/ftp-password.txt";
    event(sv, "New password saved in KUI/ftp-password.txt");
    return NULL;
}
/* A pause in which the Wi-Fi board's link keeps moving. */
static void idle(struct server *sv, unsigned ms) {
    if(sv->wifi && sv->wifi->open) (void)kui_wifi_session_step(sv->wifi);
    pause_ms(sv, ms);
}
static void stop_all(struct server *sv, const char *why) {
    uint64_t now = now_ms(sv);
    for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) {
        struct session *s = &sv->sessions[i];
        if(!s->active) continue;
        if(transferring(s)) fail_transfer(sv, s, now, "426 The server is stopping");
        if(!s->closing) reply(s, "421 %s", why);
        s->closing = true;
    }
    /* A moment for the goodbyes to go out. */
    uint64_t start = now;
    for(bool pending = true; pending && now - start < STOP_MS; now = now_ms(sv)) {
        pending = false;
        for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) {
            struct session *s = &sv->sessions[i];
            if(!s->active || !s->out_len) continue;
            flush(sv, s, now);
            pending = pending || s->out_len;
        }
        if(pending) idle(sv, 5);
    }
    for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i)
        if(sv->sessions[i].active) session_close(sv, &sv->sessions[i], now, true);
}
static void fail(struct server *sv, const char *why) {
    sv->status->state = KUI_FTP_FAILED;
    snprintf(sv->status->message, sizeof(sv->status->message), "%s", why);
    if(sv->log) sv->log("FTP server: %s", why);
}
static void stage(struct server *sv, const char *text) {
    snprintf(sv->status->message, sizeof(sv->status->message), "%s", text);
    if(sv->log) sv->log("FTP server: %s", text);
    publish(sv, now_ms(sv), true);
}
static void dhcp_stage(enum kui_network_stage s);
static struct server *dhcp_server;
static void dhcp_stage(enum kui_network_stage s) {
    if(dhcp_server && (s == KUI_NET_DISCOVER || s == KUI_NET_REQUEST || s == KUI_NET_CONFLICT))
        stage(dhcp_server, s == KUI_NET_CONFLICT ? "Checking that the address is free" : "Asking the router for an address (DHCP)");
}
/* ---- The adapter ---- */
/* The expansion adapter leaves SCI available for storage. An installed
 * adapter's startup failure is reported; absence continues discovery. */
static bool find_adapter(struct server *sv) {
    const struct kui_net_ports *ports = sv->ports;
#if KUI_SCI2_SPECIAL_GUI
    if(kui_storage_session_owned() || kui_sci2_active() || !kui_sci_audit_idle()) {
        fail(sv, "Storage already in use");
        return false;
    }
    if(sv->cancel && sv->cancel()) { fail(sv, "Stopped"); return false; }
#endif
    if(ports->bba) {
        stage(sv, "Starting Broadband Adapter and obtaining an address");
        int found = ports->bba->open(&sv->bba, sv->log, sv->cancel);
        if(found < 0) { fail(sv, sv->bba.problem); return false; }
        if(found > 0) {
            sv->bba_online = true;
            sv->net = sv->bba.net;
            /* Keep a single listening descriptor bound across accepted
             * clients on this service port. PASV ports remain one-shot. */
            if(sv->bba.reuse_listener) sv->bba.reuse_listener(sv->net.ctx, sv->control_port);
            memcpy(sv->ip, sv->bba.ip, sizeof(sv->ip));
            memcpy(sv->mac, sv->bba.mac, sizeof(sv->mac));
            snprintf(sv->status->adapter, sizeof(sv->status->adapter), "%s (expansion port)", sv->bba.name);
            return true;
        }
        if(!ports->w5500 && !ports->wifi) { fail(sv, "No Broadband Adapter found"); return false; }
    }
#if KUI_SCI2_SPECIAL_GUI
    /* Both serial adapters own the SD pins. Do not probe either one with
     * an SCI card present, or allow AUTO discovery on their live bus. */
    if(sv->cancel && sv->cancel()) { fail(sv, "Stopped"); return false; }
    unsigned storage = kui_storage_selected();
    if(kui_storage_sci_reserved() || (storage != KUI_STORAGE_SCIF && storage != KUI_STORAGE_IDE)) {
        fail(sv, "SCI port unavailable. Use a Broadband Adapter or SCIF/IDE storage.");
        return false;
    }
#endif
    if(ports->w5500) {
        stage(sv, "Looking for a W5500 on the SCI port");
        if(kui_w5500_session_find(&sv->w5500, ports->w5500, sv->log)) {
            static const uint8_t rx[KUI_W5500_SOCKETS] = {4, 4, 4, 1, 1, 1, 1, 0}, tx[KUI_W5500_SOCKETS] = {4, 4, 4, 1, 1, 1, 1, 0};
            if(!kui_w5500_buffers(&sv->w5500.chip, rx, tx)) { fail(sv, "The W5500 stopped answering"); return false; }
            kui_w5500_session_sockets(&sv->w5500, &sv->net);
            memcpy(sv->mac, sv->w5500.mac, 6);
            return true;
        }
        if(sv->w5500.version == KUI_W5500_VERSION || !ports->wifi) { fail(sv, sv->w5500.problem); return false; }
    }
#if KUI_SCI2_SPECIAL_GUI
    if(sv->cancel && sv->cancel()) { fail(sv, "Stopped"); return false; }
#endif
    stage(sv, "Looking for the Wi-Fi board on the SCI port");
    if(!(sv->wifi = calloc(1, sizeof(*sv->wifi)))) { fail(sv, "Insufficient memory for the Wi-Fi board"); return false; }
    if(!kui_wifi_session_find(sv->wifi, ports->wifi, sv->log)) {
        fail(sv, sv->wifi->answered || !ports->w5500 ? sv->wifi->problem : "No W5500 or Wi-Fi board answered on the SCI port");
        return false;
    }
    kui_wifi_session_sockets(sv->wifi, &sv->net);
    memcpy(sv->mac, sv->wifi->host.hello.mac, 6);
    sv->status->wifi = true;
    sv->wifi_lost = sv->wifi->host.counts.lost;
    return true;
}
static void wifi_adapter(struct server *sv) {
    const struct kwh_wifi *w = &sv->wifi->host.wifi;
    snprintf(sv->status->adapter, sizeof(sv->status->adapter), "Wi-Fi: %.32s, %s GHz channel %u, %d dBm", w->ssid,
        w->band == 5 ? "5" : "2.4", w->channel, w->rssi);
}
static void wifi_stage(void *ctx, const char *text) { stage(ctx, text); }
/* "overlapped": the network and the card move data at the same time. */
static void w5500_adapter(struct server *sv) {
    const struct kui_w5500_link *l = &sv->w5500.link;
    const struct kui_w5500_port *port = sv->ports->w5500;
    snprintf(sv->status->adapter, sizeof(sv->status->adapter), "W5500 on SCI at %s%s; %s Mbit/s %s duplex",
        port->speed ? port->speed(sv->w5500.level) : "?", sv->w5500.chip.async ? ", overlapped" : "",
        l->fast ? "100" : "10", l->full ? "full" : "half");
    sv->changed = true;
}
static bool wifi_listeners_ready(struct server *sv) {
    /* kwh_listen queues a command and sets LISTEN optimistically. Drain its
     * checked acknowledgements and state replies before publishing READY,
     * so a client can connect as soon as the UI says the server is ready. */
    stage(sv, sv->browser_status ? "Opening the browser connection on the Wi-Fi board" : "Opening FTP listeners on the Wi-Fi board");
    uint64_t start = now_ms(sv);
    while(kui_wifi_session_busy(sv->wifi)) {
        if(sv->cancel && sv->cancel()) { fail(sv, "Stopped"); return false; }
        if(now_ms(sv) - start >= WIFI_LISTEN_MS) {
            fail(sv, "The Wi-Fi board did not acknowledge the FTP listeners");
            return false;
        }
        if(!kui_wifi_session_step(sv->wifi)) { fail(sv, sv->wifi->problem); return false; }
        if(kui_wifi_session_busy(sv->wifi)) pause_ms(sv, 0);
    }
    for(unsigned c = 0; c < (sv->browser_status ? BROWSER_SOCKETS : CONTROL_SOCKETS); ++c) {
        unsigned socket = CONTROL_FIRST + c;
        uint8_t state = KUI_NET_CLOSED;
        /* A client may already have connected before READY is published. */
        if(!net_state(sv, socket, &state) || kwh_error(&sv->wifi->host, socket) ||
           (state != KUI_NET_LISTEN && state != KUI_NET_ESTABLISHED && state != KUI_NET_PEER_CLOSED)) {
            fail(sv, "The Wi-Fi board could not listen for connections");
            return false;
        }
    }
    return true;
}
static bool start_network(struct server *sv) {
#if KUI_SCI2_SPECIAL_GUI
    if(sv->cancel && sv->cancel()) { fail(sv, "Stopped"); return false; }
#endif
    if(sv->wifi) {
        stage(sv, "Waiting for the Wi-Fi network");
        if(!kui_wifi_session_online(sv->wifi, WIFI_ONLINE_MS, sv->cancel, wifi_stage, sv)) {
            fail(sv, sv->wifi->problem);
            return false;
        }
        wifi_adapter(sv);
        memcpy(sv->ip, sv->wifi->host.wifi.ip, 4);
        sv->wifi_seen = sv->wifi->host.counts.wifi;
    } else if(!sv->bba_online) {
        stage(sv, "Waiting for the network cable link");
        if(!kui_w5500_session_link(&sv->w5500, sv->cancel)) { fail(sv, sv->w5500.problem); return false; }
        w5500_adapter(sv);
        dhcp_server = sv;
        bool leased = kui_w5500_session_dhcp(&sv->w5500, true, NULL, sv->log, sv->cancel, dhcp_stage);
        dhcp_server = NULL;
        if(!leased) { fail(sv, sv->w5500.problem); return false; }
        memcpy(sv->ip, sv->w5500.config.ip, 4);
    }
    sv->status->link = true;
    memcpy(sv->status->ip, sv->ip, 4);
    if(sv->browser_status) {
        for(unsigned c = 0; c < BROWSER_SOCKETS; ++c) {
            sv->browser[c] = kui_browser_service_create(&sv->net, CONTROL_FIRST + c, sv->control_port, sv->browser_status);
            if(!sv->browser[c]) { fail(sv, "Cannot open the browser service"); return false; }
        }
    } else for(unsigned c = 0; c < CONTROL_SOCKETS; ++c)
        if(!listen_control(sv, c)) {
            fail(sv, "The network adapter could not listen for connections");
            return false;
        }
    return !sv->wifi || wifi_listeners_ready(sv);
}
static void ready_message(struct server *sv) {
    if(sv->browser_status) {
        snprintf(sv->status->message, sizeof(sv->status->message), "Ready: http://%u.%u.%u.%u:%u/",
            sv->ip[0], sv->ip[1], sv->ip[2], sv->ip[3], sv->control_port);
        return;
    }
    char where[8] = "";
    if(sv->control_port != KUI_FTP_PORT) snprintf(where, sizeof(where), ":%u", sv->control_port);
    snprintf(sv->status->message, sizeof(sv->status->message), "Ready: ftp://%u.%u.%u.%u%s", sv->ip[0], sv->ip[1],
        sv->ip[2], sv->ip[3], where);
}
/* Drain/refill every active data buffer fairly, without card work. A full
 * upload or exhausted download returns to transfer_step on the next pass. */
static bool wifi_buffers(struct server *sv, uint64_t now, bool *work) {
    for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) {
        struct session *s = &sv->sessions[i];
        if(!s->active || s->phase != P_RUN || s->data < 0 || (s->kind != T_STOR && s->kind != T_RETR)) continue;
        unsigned j = (unsigned)s->data;
        uint8_t state;
        if(!net_state(sv, j, &state)) return false;
        /* The outer loop owns connection transitions, failures and FIN. */
        if(state != KUI_NET_ESTABLISHED && state != KUI_NET_PEER_CLOSED) continue;
        if(s->kind == T_STOR) {
            size_t waiting;
            if(!receive_buffer(sv, s, j, now, &waiting, work)) return false;
        } else if(!send_buffer(sv, s, j, now, work)) return false;
        rate(sv, s, now);
    }
    return true;
}
/* Each FTP pass clocks a short burst. CRC errors, reset, silence and idle
 * end it; two unproductive frames still permit the normal reply pipeline. */
static bool adapter_poll(struct server *sv) {
    if(!sv->wifi) return false;
    struct kwh *h = &sv->wifi->host;
    uint64_t start = now_ms(sv);
    unsigned frames = 0, stalled = 0;
    bool work = false;
    ++sv->wifi_bursts;
    do {
        if(sv->cancel && sv->cancel()) break;
        uint32_t lost = h->counts.lost, received = h->link.stats.received;
        uint32_t bad = h->link.stats.bad, failures = h->failures, transfers = h->transfers;
        unsigned head = h->link.out_head, count = h->link.out_count;
        bool answered = kui_wifi_session_step(sv->wifi);
        sv->wifi_frames += h->transfers - transfers;
        if(!answered) { sv->stop_reason = sv->wifi->problem; break; }
        ++frames;
        if(h->counts.lost != lost || h->link.stats.bad != bad || h->failures != failures) break;
        bool moved = false;
        if(!wifi_buffers(sv, now_ms(sv), &moved)) {
            sv->stop_reason = "The Wi-Fi data socket stopped answering"; break;
        }
        work |= moved;
        bool progress = moved || h->link.stats.received != received || h->link.out_head != head || h->link.out_count < count;
        stalled = progress ? 0 : stalled + 1u;
        if(!kui_wifi_session_busy(sv->wifi) || stalled >= WIFI_BURST_STALL) break;
    } while(frames < WIFI_BURST_FRAMES && now_ms(sv) - start < WIFI_BURST_MS);
    if(frames > sv->wifi_max_burst) sv->wifi_max_burst = frames;
    return work || kui_wifi_session_busy(sv->wifi);
}
/* Each second: the W5500's cable link and lease; the Wi-Fi board's status
 * (its answer is read by wifi_news). */
static void adapter_tick(struct server *sv, uint64_t now) {
    if(sv->bba_online) {
        if(!sv->ports->bba->poll(&sv->bba)) {
            sv->status->link = false;
            sv->stop_reason = sv->bba.problem;
        }
        return;
    }
    if(sv->wifi) {
        (void)kwh_wifi_query(&sv->wifi->host);
        return;
    }
    struct kui_w5500_link link;
    if(kui_w5500_link(&sv->w5500.chip, &link) && link.up != sv->status->link) {
        sv->status->link = link.up;
        event(sv, link.up ? "Network cable link back" : "Network cable link lost");
    }
    lease(sv, now);
}
/* The Wi-Fi board's news: its connection and address, and restarts (which
 * close every connection; the control sockets listen again by themselves). */
static void wifi_news(struct server *sv) {
    const struct kwh *h = &sv->wifi->host;
    if(h->counts.lost != sv->wifi_lost) {
        sv->wifi_lost = h->counts.lost;
        event(sv, "The Wi-Fi board restarted; its connections were closed");
    }
    if(h->counts.wifi == sv->wifi_seen) return;
    sv->wifi_seen = h->counts.wifi;
    const struct kwh_wifi *w = &h->wifi;
    bool online = w->state == KWM_WIFI_ONLINE && (w->ip[0] | w->ip[1] | w->ip[2] | w->ip[3]);
    if(online != sv->status->link) {
        sv->status->link = online;
        event(sv, online ? "Wi-Fi connection back" : "Wi-Fi connection lost; the board is reconnecting");
    }
    if(online && memcmp(w->ip, sv->ip, 4)) {
        memcpy(sv->ip, w->ip, 4);
        memcpy(sv->status->ip, w->ip, 4);
        ready_message(sv);
        event(sv, "New address: %u.%u.%u.%u", w->ip[0], w->ip[1], w->ip[2], w->ip[3]);
    }
    if(online) wifi_adapter(sv);
    sv->changed = true;
}
static void release_adapter(struct server *sv) {
    if(sv->bba_online) sv->ports->bba->end(&sv->bba);
    kui_w5500_session_end(&sv->w5500);
    if(sv->wifi) kui_wifi_session_end(sv->wifi);
    free(sv->wifi);
    sv->wifi = NULL;
}

#if KUI_SCI2_FTP
static bool storage_halted(void) {
#if KUI_SCI2_SPECIAL_GUI
    /* Another job can hold a healthy session while this service is busy. */
    return kui_sci2_storage_faulted();
#else
    return kui_sci2_storage_blocked();
#endif
}
#endif

static const char *open_ftp_card(struct server *sv) {
#if KUI_SCI2_SPECIAL_GUI
    if(sv->bba_online && kui_storage_selected() == KUI_STORAGE_SCI)
        stage(sv, "Checking SCI2 storage for the Broadband Adapter");
    if(sv->cancel && sv->cancel()) return "Stopped";
    /* Keep the BBA's G2 windows guarded from discovery through final sync.
     * Browser exports never need the writer or an FTP password. */
    const char *problem = kui_storage_session_open_media(&sv->card, !sv->browser_status);
    if(problem) return problem;
    sv->sci2 = sv->card.sci2;
    if(sv->sci2 && !sv->browser_status)
        snprintf(sv->status->adapter, sizeof(sv->status->adapter), "%s + SCI2", sv->bba.name);
    if(sv->cancel && sv->cancel()) return "Stopped";
    if(!kui_mount(&sv->fs, sv->log)) return "Cannot mount SD card";
    if(sv->cancel && sv->cancel()) return "Stopped";
#else
    if(!(sv->connected = kui_sd_connect())) return "SD card unavailable";
#if KUI_SCI2_FTP
    if(sv->bba_online && kui_storage_selected() == KUI_STORAGE_SCI &&
       kui_storage_active() == KUI_STORAGE_SCI && !kui_cd_audio_owns_drive() &&
       !kui_disc_reset_required() && !kui_disc_read_pending(NULL)) {
        stage(sv, "Checking SCI2 storage for the Broadband Adapter");
        /* Guarded SCI2 reads let the audio service keep its current state. */
        kui_sci2_reset_failure();
        sv->connected = false; /* The gate consumes the live device, even on refusal. */
        if(!(sv->sci2 = kui_sci2_ftp_open())) return "SCI2 storage check failed";
    }
#endif
    if(!(sv->mounted = kui_mount(&sv->fs, sv->log))) return "Cannot mount SD card";
#endif
    return NULL;
}

static void close_ftp_card(struct server *sv) {
#if KUI_SCI2_SPECIAL_GUI
    const char *problem = kui_storage_session_close(&sv->card);
    if(problem) fail(sv, problem);
#else
#if KUI_SCI2_FTP
    if(sv->sci2) {
        /* All clients and staged files have been closed before bus release. */
        if(!kui_sci2_capture_close()) {
            const char *why = kui_sci2_failure();
            fail(sv, *why ? why : "SCI2 storage release failed");
        }
    } else
#endif
    {
        if(sv->mounted && f_mount(NULL, "0:", 0) != FR_OK && sv->status->state != KUI_FTP_FAILED)
            fail(sv, "Cannot release SD filesystem");
        if(sv->connected) kui_sd_disconnect();
    }
#endif
#if KUI_SCI2_FTP
    if(storage_halted()) {
#if !KUI_SCI2_SPECIAL_GUI
        struct kui_music_status music;
        kui_music_status_copy(&music);
        if(music.playing) kui_music_pause();
#endif
        sv->status->power_off = true;
        char reason[96];
        snprintf(reason, sizeof(reason), "Power off. SCI2 %.50s", kui_sci2_failure());
        fail(sv, reason);
    }
#endif
}

void kui_ftp_run(const struct kui_net_ports *ports, const struct kui_ftp_options *options,
                 struct kui_ftp_status *out, kui_log_fn log, kui_cancel_fn cancel, kui_ftp_publish_fn publish_fn) {
    if(!out) return;
    memset(out, 0, sizeof(*out));
    out->state = KUI_FTP_STARTING;
    if(gateway_running) {
        out->state = KUI_FTP_FAILED;
        snprintf(out->message, sizeof(out->message), "Stop the current network sharing service first");
        if(publish_fn) publish_fn(out);
        return;
    }
#if KUI_SCI2_FTP
    if(storage_halted()) {
        out->state = KUI_FTP_FAILED;
        out->power_off = true;
        snprintf(out->message, sizeof(out->message), "Power off. SCI2 %.50s", kui_sci2_failure());
        if(publish_fn) publish_fn(out);
        return;
    }
#endif
    gateway_running = true;
    struct server *sv = calloc(1, sizeof(*sv));
    if(!sv || !usable_ports(ports)) {
        snprintf(out->message, sizeof(out->message), "%s", sv ? "No network adapter port is available" :
            "Insufficient memory for the FTP server");
        out->state = KUI_FTP_FAILED;
        if(publish_fn) publish_fn(out);
        free(sv);
        gateway_running = false;
        return;
    }
    sv->ports = ports;
    sv->status = out;
    sv->log = log;
    sv->cancel = cancel;
    sv->publish = publish_fn;
    sv->games_watch_root = options ? options->games_watch_root : NULL;
    sv->invalidate_games = options ? options->invalidate_games : NULL;
    sv->control_port = options && options->control_port ? options->control_port : KUI_FTP_PORT;
    sv->passive_first = options && options->passive_first ? options->passive_first : KUI_FTP_PASSIVE_FIRST;
    sv->passive_count = options && options->passive_count ? options->passive_count : KUI_FTP_PASSIVE_COUNT;
    out->port = sv->control_port;
    for(unsigned j = 0; j < DATA_SOCKETS; ++j) sv->data_owner[j] = FREE;
    for(unsigned c = 0; c < CONTROL_SOCKETS; ++c) sv->control_owner[c] = FREE;
    const char *problem = NULL;
    if(!find_adapter(sv)) problem = sv->status->message;
    else {
        stage(sv, "Opening the SD card");
        problem = open_ftp_card(sv);
        if(!problem) problem = password(sv, options ? options->seed : 0);
        if(problem) fail(sv, problem);
    }
#if KUI_SCI2_FTP
    if(!problem && sv->sci2 && *kui_sci2_failure()) {
        problem = kui_sci2_failure();
        fail(sv, problem);
    }
#endif
    if(!problem && start_network(sv)) {
        snprintf(out->password, sizeof(out->password), "%s", sv->password);
        out->state = KUI_FTP_READY;
        ready_message(sv);
        if(log) log("FTP server: %s", out->message);
        publish(sv, now_ms(sv), true);
        while(!sv->stop_reason) {
            if(cancel && cancel()) { sv->stop_reason = "The FTP server was stopped on the Dreamcast"; break; }
            if(!sv->bba_online && !sv->wifi && sv->w5500.chip.failed) { sv->stop_reason = "The W5500 stopped answering"; break; }
            uint64_t now = now_ms(sv);
            bool work = false;
            /* While a transfer streams, the bus is lent to it between passes
             * over the sockets: every POLL_MS (SHARED_MS), or once the stream
             * has stopped (nothing to move, a full or empty ring, a failure). */
            if(!sv->streaming || !sv->stream.busy || sv->stream.failed ||
               now - sv->poll_ms >= (moving_plainly(sv) ? SHARED_MS : POLL_MS)) {
                bool async = sv->w5500.chip.async;
                if(sv->streaming) (void)kui_w5500_stream_hold(&sv->stream);
                work = controls(sv, now);
                data_poll(sv, now);
                for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) {
                    if(sv->sessions[i].active) work |= service(sv, &sv->sessions[i], now);
#if KUI_SCI2_FTP
                    if(sv->sci2 && *kui_sci2_failure()) {
                        sv->stop_reason = kui_sci2_failure();
                        break;
                    }
#endif
                }
                if(sv->stop_reason) break;
                work |= adapter_poll(sv);
                if(sv->stop_reason) break;
                if(sv->wifi) wifi_news(sv);
                if(now - sv->link_ms > 1000u) {
                    sv->link_ms = now;
                    adapter_tick(sv, now);
                }
                if(!sv->bba_online && !sv->wifi && async != sv->w5500.chip.async) w5500_adapter(sv);
                sv->poll_ms = now;
                ++sv->passes;
                if(sv->streaming) kui_w5500_stream_run(&sv->stream);
            }
            if(sv->streaming) {
                kui_w5500_stream_poll(&sv->stream);
                work |= stream_card(sv);
            }
            publish(sv, now, false);
            pause_ms(sv, work || moving(sv) ? 0 : 1);
        }
        if(sv->streaming) (void)kui_w5500_stream_hold(&sv->stream);
        bool asked = cancel && cancel();
        stop_all(sv, asked ? "The FTP server on the Dreamcast is stopping" : sv->stop_reason);
        out->state = asked ? KUI_FTP_STOPPED : KUI_FTP_FAILED;
        snprintf(out->message, sizeof(out->message), "%s", sv->stop_reason);
        if(log) log("FTP server: %s", sv->stop_reason);
    } else if(cancel && cancel()) {
        out->state = KUI_FTP_STOPPED;
        snprintf(out->message, sizeof(out->message), "The FTP server was stopped on the Dreamcast");
    }
    /* A deletion can free room for a marker. Never retry it on a failed card. */
    bool retry_marker = sv->games_marker_failed;
#if KUI_SCI2_FTP
    if(sv->sci2 && *kui_sci2_failure()) retry_marker = false;
#endif
    if(retry_marker && !sv->invalidate_games(sv->log))
        event(sv, "Refresh Games after restart to pick up FTP changes");
    for(unsigned i = 0; i < KUI_FTP_SESSIONS; ++i) free(sv->sessions[i].buffer);
    free(sv->ring);
    release_adapter(sv);
    memset(out->clients, 0, sizeof(out->clients));
    out->link = false;
    close_ftp_card(sv);
    if(publish_fn) publish_fn(out);
    free(sv);
    gateway_running = false;
}

void kui_browser_run(const struct kui_net_ports *ports, const struct kui_browser_options *options,
    struct kui_browser_status *out, kui_log_fn log, kui_cancel_fn cancel, kui_browser_publish_fn publish_fn) {
    if(!out) return;
    memset(out, 0, sizeof(*out));
    out->state = KUI_BROWSER_STARTING;
    out->port = options && options->port ? options->port : KUI_BROWSER_PORT;
    if(gateway_running) {
        out->state = KUI_BROWSER_FAILED;
        snprintf(out->message, sizeof(out->message), "Stop the current network sharing service first");
        if(publish_fn) publish_fn(out);
        return;
    }
#if KUI_SCI2_NETWORK_GUI && KUI_SCI2_FTP
    if(storage_halted()) {
        out->state = KUI_BROWSER_FAILED;
        snprintf(out->message, sizeof(out->message), "Power off. SCI2 %.50s", kui_sci2_failure());
        if(publish_fn) publish_fn(out);
        return;
    }
#endif
    gateway_running = true;
    struct server *sv = calloc(1, sizeof(*sv));
    struct kui_ftp_status gateway_status;
    memset(&gateway_status, 0, sizeof(gateway_status));
    if(!sv || !usable_ports(ports)) {
        out->state = KUI_BROWSER_FAILED;
        snprintf(out->message, sizeof(out->message), "%s", sv ? "No network adapter port is available" : "Insufficient memory for sharing");
        free(sv);
        gateway_running = false;
        if(publish_fn) publish_fn(out);
        return;
    }
    gateway_status.state = KUI_FTP_STARTING;
    gateway_status.port = out->port;
    sv->status = &gateway_status;
    sv->ports = ports;
    sv->log = log;
    sv->cancel = cancel;
    sv->control_port = out->port;
    sv->browser_status = out;
    sv->browser_publish = publish_fn;
    for(unsigned i = 0; i < DATA_SOCKETS; ++i) sv->data_owner[i] = FREE;
    for(unsigned i = 0; i < CONTROL_SOCKETS; ++i) sv->control_owner[i] = FREE;
    const char *problem = NULL;
    if(!find_adapter(sv)) problem = sv->status->message;
    else {
        stage(sv, "Opening the SD card exports");
#if KUI_SCI2_NETWORK_GUI && KUI_SCI2_FTP
        /* Share FTP's guarded card lease only. The browser still opens
         * approved exports read-only and has no FTP password or listeners. */
        problem = open_ftp_card(sv);
        if(sv->sci2) {
            snprintf(gateway_status.adapter, sizeof(gateway_status.adapter), "%s + SCI2", sv->bba.name);
            if(*kui_sci2_failure()) problem = kui_sci2_failure();
        }
#else
        if(!(sv->connected = kui_sd_connect())) problem = "SD card unavailable";
        else if(!(sv->mounted = kui_mount(&sv->fs, log))) problem = "Cannot mount SD card";
#endif
        if(problem) fail(sv, problem);
    }
    if(!problem && start_network(sv)) {
        gateway_status.state = KUI_FTP_READY;
        ready_message(sv);
        publish(sv, now_ms(sv), true);
        while(!sv->stop_reason) {
            if(cancel && cancel()) { sv->stop_reason = "Sharing stopped on the Dreamcast"; break; }
            if(!sv->bba_online && !sv->wifi && sv->w5500.chip.failed) { sv->stop_reason = "The W5500 stopped answering"; break; }
            uint64_t now = now_ms(sv);
            bool work = false;
            for(unsigned c = 0; c < BROWSER_SOCKETS; ++c) {
                work |= kui_browser_service_step(sv->browser[c], now);
#if KUI_SCI2_NETWORK_GUI && KUI_SCI2_FTP
                if(sv->sci2 && *kui_sci2_failure()) {
                    sv->stop_reason = kui_sci2_failure();
                    break;
                }
#endif
                const char *error = kui_browser_service_error(sv->browser[c]);
                if(error) { sv->stop_reason = error; break; }
            }
            if(sv->stop_reason) break;
            work |= adapter_poll(sv);
            if(sv->wifi) wifi_news(sv);
            if(now - sv->link_ms > 1000u) { sv->link_ms = now; adapter_tick(sv, now); }
            publish(sv, now, false);
            pause_ms(sv, work ? 0 : 1);
        }
        bool asked = cancel && cancel();
        gateway_status.state = asked ? KUI_FTP_STOPPED : KUI_FTP_FAILED;
        snprintf(gateway_status.message, sizeof(gateway_status.message), "%s", sv->stop_reason);
    }
    /* The service releases every open export before gateway unmount/disconnect. */
    for(unsigned c = 0; c < BROWSER_SOCKETS; ++c) kui_browser_service_destroy(sv->browser[c]);
    if(cancel && cancel()) {
        gateway_status.state = KUI_FTP_STOPPED;
        snprintf(gateway_status.message, sizeof(gateway_status.message), "Sharing stopped on the Dreamcast");
    }
    release_adapter(sv);
    gateway_status.link = false;
#if KUI_SCI2_NETWORK_GUI && KUI_SCI2_FTP
    /* Close the device after all service sockets and files, including on
     * cancellation. A release fault overrides the ordinary Stop message. */
    close_ftp_card(sv);
#else
    if(sv->mounted && f_mount(NULL, "0:", 0) != FR_OK) fail(sv, "Cannot release SD filesystem");
    if(sv->connected) kui_sd_disconnect();
#endif
    publish(sv, now_ms(sv), true);
    free(sv);
    gateway_running = false;
}
