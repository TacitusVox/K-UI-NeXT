/* SPDX-License-Identifier: GPL-3.0-only */
/* Host check of Virtua Cop 2's music (src/loader/vc2_music/vc2_music.c) with
 * the card driver as built, on that driver's card model and a model of the
 * sound chip's two channels. Not a console result.
 *
 * One life is one game: play requests, pauses, calls to the drive, visits
 * with lost bytes, damaged blocks, a busy sound bus, a sound driver that
 * clears the channels, and a card the game keeps for itself. Every frame the
 * two channels play is compared with the disc's. docs/smash-vc2-music-spec.md */
#define MODEL_SLOW_RECEIVE 1
#include "sci3_model.h"
#include "sci_sd_bus.h"
#include "retail_async.h"
#include "kui/vc2_music.h"

#define BANK_ADDRESS 0x0c300000u
#define BANK 9280u
#define FRAMES 16256u
static unsigned checks;
static uint32_t seed_now, rng;
#define CHECK(x) do { ++checks; if(!(x)) { \
    fprintf(stderr, "seed %u line %d: %s\n", (unsigned)seed_now, __LINE__, #x); abort(); } } while(0)
static uint32_t rnd(uint32_t n) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng % n;
}
#define R kui_retail_async_region
bool sci3_host_held(void);
bool sci3_host_held(void) { return R.shared.port.acquired; }
uint8_t music_test_bank[BANK] __attribute__((aligned(32)));
struct kui_vc2_music_table music_test_table;
extern void music_test_start(void);
extern void kui_vc2_music_before(void);
extern void kui_vc2_music_after(void);
extern uint32_t kui_vc2_music_finish(void);
extern void kui_vc2_music_call(uint32_t, const uint32_t *, uint32_t);

static struct {
    uint8_t memory[0x10000];
    uint16_t channel[2][32];
    bool on[2];
    bool masked, lent, game_has_card, dma, enabled;
    uint32_t loans, runs, slow_runs, keyed, position, ticks, fifo;
    uint32_t loss_odds, corrupt_odds, token_odds, purged;
    uint64_t clock;       /* frames since the start, times 498752/1764 */
    uint32_t level[2];
    /* what should be heard */
    bool playing, paused;
    uint32_t track, from, total, heard;
    uint64_t good, silent;
    uint32_t starts, visit, requests;
} w;
static struct kui_loader_sd sd;

static void frame_at(uint32_t n, uint8_t out[4]) {
    uint32_t byte = (w.from - music_test_table.track[w.track].fad) * 2352u + 4u * n, at = byte / 512u;
    uint32_t i = music_test_table.track[w.track].first;
    while(at >= music_test_table.extent[i].blocks) at -= music_test_table.extent[i++].blocks;
    for(unsigned k = 0; k < 4u; ++k) out[k] = data_at(music_test_table.extent[i].lba + at, byte % 512u + k);
}
uint32_t music_test_mask(void) { uint32_t sr = w.masked ? 0xf0u : 0u; w.masked = true; return sr; }
void music_test_unmask(uint32_t sr) { w.masked = sr != 0u; }
int music_test_loan_begin(struct kui_loader_sd *out) {
    CHECK(!w.masked && !w.lent);
    if(w.game_has_card) return 1;
    w.lent = true; ++w.loans; *out = sd;
    return 0;
}
int music_test_loan_end(bool ok) {
    CHECK(!w.masked && w.lent && ok);
    CHECK(!R.shared.port.acquired && !kui_sci_stream_busy());
    CHECK(!card.streaming && cs_high());
    CHECK(m.sar == 0x11111111u && m.dar == 0x22222222u && m.tcr == 0x33u && !m.chcr);
    w.lent = false;
    return 0;
}
void music_test_purge(uint32_t bytes) { CHECK(bytes <= BANK && !(bytes & 31u)); memset(music_test_bank, 0, bytes); w.purged = bytes; }
enum kui_sci_stream_result music_test_run(uint32_t lba, uint32_t bytes, bool slow);
enum kui_sci_stream_result music_test_run(uint32_t lba, uint32_t bytes, bool slow) {
    CHECK(w.masked && w.lent && w.purged == bytes);
    if(w.corrupt_odds && !rnd(w.corrupt_odds)) { card.corrupt_lba = lba + rnd(16); card.corrupt_count = 1; }
    if(w.token_odds && !rnd(w.token_odds)) { card.bad_token_lba = lba + rnd(16); card.bad_token_count = 1; }
    m.rx_total = bytes;
    m.loss_armed = !slow && w.loss_odds && !rnd(w.loss_odds);
    m.loss_at = rnd(bytes);
    enum kui_sci_stream_result r = kui_sci_stream_run(lba, BANK_ADDRESS, bytes, slow);
    ++w.runs; w.slow_runs += slow;
    return r;
}
static bool sound_bus(uint32_t a) { return a - 0xa0700000u < 0x120000u || a - 0xa0800000u < 0x200000u; }
uint32_t music_test_read(uint32_t a, unsigned width) {
    (void)width;
    if(a == 0xa05f688cu) { w.fifo = 0; return rnd(50) ? 0u : 1u; }
    /* The sound driver's channel: its enable word stays 1 after a transfer. */
    if(a == 0xa05f7814u) return w.enabled;
    if(a >= 0xa05f7800u && a < 0xa05f7880u) return w.dma && a == 0xa05f7818u;
    if(a == 0xffd00008u) return 0;
    if(a == 0xffd80004u) return 5;
    if(a == 0xffd80028u) return 0;
    if(a == 0xffd80020u) return UINT32_MAX;
    if(a == 0xffd80024u) return 0u - w.ticks;
    CHECK(sound_bus(a) && w.masked && !w.dma);
    if(a == 0xa0702040u || a == 0xa0702044u) return w.level[(a >> 2) & 1u];
    for(unsigned s = 0; s < 2u; ++s) if(a == 0xa0700000u + 0x80u * (46u + s)) return w.channel[s][0];
    CHECK(!"a read elsewhere");
    return 0;
}
void music_test_write(uint32_t a, uint32_t v) {
    CHECK(w.masked && !w.dma && ++w.fifo <= 8u);
    if(a - 0xa09f0000u < 0x10000u) { memcpy(w.memory + (a & 0xffffu), &v, 4); return; }
    const uint32_t at = a - (0xa0700000u + 0x80u * 46u);
    CHECK(at < 0x100u && !(at & 3u));
    const unsigned s = at >> 7, reg = (at & 0x7fu) >> 2;
    w.channel[s][reg] = (uint16_t)v;
    if(reg || !(v & 0x8000u)) return;
    w.channel[s][0] &= 0x7fffu;
    const bool now = w.channel[0][0] & 0x4000u, second = w.channel[1][0] & 0x4000u;
    CHECK(now == second || !now);
    if(now && second && !w.on[0]) {
        for(unsigned i = 0; i < 2u; ++i) {
            CHECK((w.channel[i][0] & 0x7fffu) == (0x4200u | 0x1fu));
            CHECK(w.channel[i][1] == 0x8000u * i && !w.channel[i][2] && w.channel[i][3] == FRAMES);
        }
        w.position = 0; ++w.keyed; ++w.starts;
    }
    w.on[0] = now; w.on[1] = second;
}
/* The chip plays n frames. */
static void play(uint32_t n) {
    for(; n; --n) {
        if(w.on[0] && w.on[1]) {
            uint8_t got[4], want[4];
            memcpy(got, w.memory + 2u * w.position, 2);
            memcpy(got + 2, w.memory + 0x8000u + 2u * w.position, 2);
            CHECK(w.channel[0][9] == (w.level[0] & 0x0f00u ? w.level[0] & 0x0f1fu : 0u) || w.ticks < 400000u);
            if(w.starts && w.heard < w.total) {
                /* A ring begins at the frame it stopped at; after the sound
                 * driver has cleared the channels, up to a visit later. */
                uint32_t f = w.heard > 8u ? (w.heard - 8u) & ~3u : 0u;
                const uint32_t most = w.heard + 900u;
                for(; f <= most && f < w.total; f += 4u) {
                    unsigned k = 0;
                    for(; k < 300u && f + k < w.total; ++k) {
                        frame_at(f + k, want);
                        if(memcmp(want, w.memory + 2u * k, 2) || memcmp(want + 2, w.memory + 0x8000u + 2u * k, 2)) break;
                    }
                    if(k == 300u || f + k >= w.total) break;
                }
                if(f > most || f >= w.total) {
                    for(f = 0; f < w.total; f += 4u) { unsigned k = 0; for(; k < 300u; ++k) { frame_at(f + k, want); if(memcmp(want, w.memory + 2u * k, 2)) break; } if(k == 300u) break; }
                    fprintf(stderr, "visit %u: heard %u of %u, ring from %u, %u starts\n", w.visit, w.heard, w.total, f, w.keyed);
                    CHECK(!"a ring's beginning");
                }
                w.heard = f; w.starts = 0;
            }
            if(w.heard < w.total) {
                CHECK(w.playing);
                frame_at(w.heard, want);
                if(memcmp(got, want, 4)) { fprintf(stderr, "frame %u of %u, ring %u\n", w.heard, w.total, w.position); CHECK(!"another frame"); }
                ++w.heard; ++w.good;
            } else CHECK(!got[0] && !got[1] && !got[2] && !got[3]);
            if(++w.position == FRAMES) {
                CHECK(!memcmp(w.memory, w.memory + 2u * FRAMES, 4) && !memcmp(w.memory + 0x8000u, w.memory + 0x8000u + 2u * FRAMES, 4));
                w.position = 0; w.starts = 0;
            }
        } else if(w.playing && !w.paused && w.heard < w.total) ++w.silent;
    }
}
static void pass(uint32_t frames) {
    w.clock += (uint64_t)frames * 498752u;
    w.ticks = (uint32_t)(w.clock / 1764u);
    play(frames);
    /* The card sends 23 bytes in the time of a frame. */
    if(kui_sci_stream_busy()) {
        m.rx_step = frames * (m.rx_brr ? 17u : 35u);
        (void)kui_sci_stream_stored();
        m.rx_step = 0;
    }
}
static void ask(uint32_t command, const uint32_t *p) {
    kui_vc2_music_call(command, p, 0);
    CHECK(!w.lent);
}
static void request(void) {
    const struct kui_vc2_music_track *t = &music_test_table.track[w.track = rnd(music_test_table.tracks)];
    const uint32_t start = rnd(3) ? 0u : rnd(t->sectors - 1u), length = rnd(3) ? t->sectors : 1u + rnd(200);
    uint32_t p[3] = {t->fad + start, t->fad + start + length, 0};
    w.from = p[0]; w.playing = true; w.paused = false; w.heard = 0;
    w.total = (start + length > t->sectors ? t->sectors - start : length) * 588u;
    /* What the old request still plays until the next visit is not this one's. */
    w.on[0] = w.on[1] = false;
    ++w.requests;
    ask(21, p);
}
static void game(void) {
    memset(&w, 0, sizeof(w)); memset(&R, 0, sizeof(R)); memset(&sd, 0, sizeof(sd));
    model_reset();
    m.extra = music_test_bank; m.extra_addr = BANK_ADDRESS; m.extra_bytes = BANK;
    sd.blocks = card.blocks; sd.high_capacity = card.high_capacity; sd.ready = true;
    w.level[0] = 0x0f1fu; w.level[1] = 0x0f0fu;
    memset(&music_test_table, 0, sizeof(music_test_table));
    uint32_t fad = 45150u, lba = 1000u;
    music_test_table.tracks = 1u + rnd(6);
    for(unsigned i = 0; i < music_test_table.tracks; ++i) {
        struct kui_vc2_music_track *t = &music_test_table.track[i];
        *t = (struct kui_vc2_music_track){fad, 150u + rnd(1200), music_test_table.extents, 0};
        fad += t->sectors + 150u;
        uint32_t blocks = (t->sectors * 2352u + 511u) / 512u;
        while(blocks) {
            uint32_t some = t->count >= 20u ? blocks : rnd(2) ? 1u + rnd(3000) : 1u + rnd(40);
            if(some > blocks) some = blocks;
            music_test_table.extent[music_test_table.extents++] = (struct kui_vc2_music_extent){lba, some};
            ++t->count; lba += some + 1u + rnd(90); blocks -= some;
        }
    }
    music_test_start();
}
static uint64_t all_good, all_silent;
static uint32_t all_runs, all_slow, all_keyed;
static void life(uint32_t seed, bool clean) {
    static const uint32_t gaps[] = {1, 1, 2, 8, 20}, firsts[] = {1, 40, 330, 900};
    seed_now = seed; rng = seed * 2654435761u + 1u;
    game();
    card.nac = clean ? 1u : gaps[rnd(5)]; card.nac_first = clean ? 300u : firsts[rnd(4)]; card.busy = rnd(300);
    m.rx_step = 0;
    if(!clean) {
        if(rnd(2)) w.loss_odds = 2u + rnd(40);
        if(!rnd(3)) w.corrupt_odds = 2u + rnd(40);
        if(!rnd(3)) w.token_odds = 2u + rnd(40);
    }
    uint32_t busy = 0, dma = 0, flaws = 0;
    for(uint32_t n = 0; n < 2500u; ++n) {
        w.visit = n;
        if(n == 5u || (!clean && !rnd(900)) || (w.playing && w.heard >= w.total && !rnd(40))) request();
        if(!clean) {
            if(w.playing && !rnd(700)) { w.paused = !w.paused; ask(w.paused ? 22 : 23, NULL); }
            if(!rnd(3000)) { w.playing = false; w.on[0] = w.on[1] = false; ask(33, NULL); }
            if(!rnd(60)) ask(38, NULL);                  /* some other request */
            if(!rnd(20)) kui_vc2_music_call(0, NULL, 1u + rnd(2));
            if(!rnd(400)) { busy = 1u + rnd(60); ++flaws; }
            if(!dma && !rnd(60)) dma = 2; /* one visit, then at least one without */
            if(w.on[0] && !rnd(1500)) { memset(w.channel, 0, sizeof(w.channel)); w.on[0] = w.on[1] = false; memset(w.memory, 0xa5, sizeof(w.memory)); }
        }
        if(busy) --busy;
        if(dma) --dma;
        w.dma = dma == 1u;
        w.enabled = w.enabled || w.dma;
        pass(rnd(100));
        kui_vc2_music_before();
        CHECK(!w.lent && !w.masked);
        pass(rnd(10));
        w.game_has_card = busy;
        if(!rnd(3)) kui_vc2_music_call(0, NULL, 4u);
        kui_vc2_music_after();
        CHECK(!w.masked);
        pass(620u + (clean ? 0u : rnd(60)));
    }
    const bool lent = w.lent;
    w.dma = false;
    w.masked = true;
    CHECK(kui_vc2_music_finish() == !lent);
    w.masked = false;
    kui_vc2_music_before();
    w.masked = true;
    CHECK(kui_vc2_music_finish());
    w.masked = false;
    kui_vc2_music_after();
    CHECK(!w.lent && !w.on[0] && !w.on[1]);
    if(clean) {
        /* One start for the request and no silence after it. */
        CHECK(w.good > 300000u && w.keyed <= w.requests && w.keyed + 1u >= w.requests);
    }
    all_good += w.good; all_silent += w.silent; all_runs += w.runs; all_slow += w.slow_runs; all_keyed += w.keyed;
}
int main(int argc, char **argv) {
    (void)wire_text;
    const uint32_t lives = argc > 1 ? (uint32_t)atoi(argv[1]) : 60u;
    for(uint32_t s = 1; s <= 20u; ++s) life(s, true);
    printf("clean card: %llu frames right, %llu silent, %u starts, %u receptions\n",
        (unsigned long long)all_good, (unsigned long long)all_silent, all_keyed, all_runs);
    for(uint32_t s = 1; s <= lives; ++s) life(1000u + s, false);
    printf("all: %u games, %u checks, %llu frames right, %llu silent, %u receptions (%u slow), %u starts\n",
        lives + 20u, checks, (unsigned long long)all_good, (unsigned long long)all_silent, all_runs, all_slow, all_keyed);
    return 0;
}
