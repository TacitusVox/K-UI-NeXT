/* SPDX-License-Identifier: GPL-3.0-only */
/* Tests 85 and 86 (OUTPUT, VOLUME, ADPCM): the CD-music output
 * (src/loader/toy_cdda_output.c) on a model of the sound chip, its bus and
 * the card.
 *
 * The model answers only the addresses the output may read and takes only
 * the stores it may make: the placed ring with its guards, at or above
 * 0x18000 and clear of every pair of the bank table as the table stands at
 * that store, and registers +0x00..+0x44 of the scripted driver's two
 * channels while the driver's records call them free. Every access of the
 * chip must come with the interrupt mask at 15, SR.BL clear, every G2 DMA
 * channel off, the sound CPU out of reset for a store, and at most eight
 * accesses since the FIFO was last seen empty.
 *
 * The model's chip plays: an execute strobe keys on the channels whose key
 * bit is set and that are off, and keys off those whose bit is clear. A
 * channel keeps its own position from its key-on: it steps a frame at a
 * time and goes back to its loop's start when it reaches the loop end
 * register as that register stands then (one scenario has it play the
 * frame there first), so a register changed under a play moves the play
 * for good. The two channels step on the chip's own clock, a set number of
 * parts in a million from TMU0. Every frame the pair plays is taken from
 * sound memory at the moment it is played and held against the play's audio
 * as the test reckons it by itself: the drive's position at the heartbeat
 * that began the ring, the disc's tracks and gaps, the card's pattern.
 *
 * With ADPCM the chip decodes: each channel's decoder begins at its key-on
 * from signal 0 and step 127 and takes one 4-bit code a frame, the low four
 * bits of a byte first, without beginning again at the loop (the format
 * with PCMS 3). A code is held against the one the test's own coder gives
 * the play's frame from the play's first frame on, and what the chip
 * decodes against the play's audio itself: it may be far from it only for
 * a few frames in a hundred.
 *
 * With SPARE the ring lies in the driver's spare memory and nowhere else:
 * 0x16000..0x17FFF under MANATEE 2, 0x15000..0x17FFF under MANATEE 1, the
 * whole of it; with AUDIO64 (Test 93) 0xD040..0xFFFF under AUDIO64 (fix A:
 * past the command history's reach over a movie library's fill).
 *
 * AUDIO64 (Test 93): its builds' headers as the corpus's images have them
 * (version bytes, the date's hash, header word 0xE0), and what their
 * start-up writes that the output reads: the ports' base word before the
 * playing bytes (docs/evidence/cdda-background-test-90/console-2026-11-28/
 * reading.md section 4, and Test 93's second reading). Its stop of a port
 * writes the channel's first register from the driver's record of the
 * port, key and loop bits clear (command 0x9D for a group, 0x94 for one).
 * Its word 0x18C counts the driver's interrupts: one every 44 frames of the
 * chip's time where it asks for timer A's, none where it asks for none.
 * The chip's clock against TMU0 is the console's measured ratio, and others
 * near it. Every heartbeat is held to Rule F1: under AUDIO64 no read of the
 * chip comes behind a visit of the card's.
 *
 * RETURN (Test 94): the game's sounds on the ring's two channels as
 * AUDIO64's commands make them (tests/test_toy_cdda_output_audio64_take.py
 * holds every standalone image to them): its 0x93 sets the port's playing
 * byte and keys the channel on behind its own strobes; its poll's end of a
 * one-shot clears the key bit with no strobe, which leaves the channel
 * keyed in the chip, and then the byte; its 0x94 keys the channel off
 * behind a strobe, the byte cleared later by the poll. While the game's
 * one-shot holds one channel of the pair alone, the pair is not played.
 *
 * LEND (Test 95): AUDIO64's pitch commands for an idle port (0x98, 0xAC) as
 * the images run them (tests/test_toy_cdda_output_audio64_pitch.py holds
 * every standalone image to it): a word in the channel's pitch register
 * (+0x18), nothing else of the channel, the port's playing byte left 0. The
 * model's chip applies no pitch: what is held is the output's handling of
 * the register (put back, the ring begun again or the play lent, the
 * return held), not the sound a pitch makes.
 *
 * The drivers' headers and records are authored from the static readings
 * (docs/cd-audio-corpus.md): the version bytes and the date's hash are those
 * the original images and the console gave (docs/evidence/
 * cdda-background-test-84/driver-check.log); the date's text is not the
 * image's but one found here with the same hash. Host model only; nothing
 * here ran on a console. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/toy_cdda_card.h"
#include "kui/toy_cdda_output.h"
#include "kui/toy_cdda_player.h"
#include "kui/toy_cdda_survey.h"

struct kui_toy_cdda_drive kui_toy_cdda_drive;
#define D kui_toy_cdda_drive
#define O kui_toy_cdda_output
static unsigned long checks;
#define CHECK(x) do { ++checks; if(!(x)) { \
    fprintf(stderr, "test_toy_cdda_output.c:%d: %s\n", __LINE__, #x); exit(1); } } while(0)

#define SOUND UINT32_C(0xa0800000)
#define CHANNELS UINT32_C(0xa0700000)
#define BYTES 0x200000u
#define BL UINT32_C(0x10000000)
#define EXEC UINT32_C(0x43455845)
#define SEGA UINT32_C(0x41474553)
#define GEN2 KUI_TOY_CDDA_FAMILY_GEN2
#define GEN1 KUI_TOY_CDDA_FAMILY_GEN1
#define OLD KUI_TOY_CDDA_FAMILY_GEN1_OLD
#define NAMIHEI KUI_TOY_CDDA_FAMILY_NAMIHEI
#define REST UINT32_C(0x40000000) /* SR between heartbeats: the game's, mask 0 */
#define TCNT_START UINT32_C(0xf0000000)
#define SECOND 781250u
#ifndef KUI_TOY_CDDA_ADPCM
#define KUI_TOY_CDDA_ADPCM 0
#endif
#ifndef KUI_TOY_CDDA_SPARE
#define KUI_TOY_CDDA_SPARE 0
#endif
/* The driver's spare memory and the ring it holds (SPARE): from the end of
 * the family's work areas to 0x17FFF, two guard lines and two planes; under
 * AUDIO64 (Test 93) from the end of its command history to its DSP ring. */
#ifndef KUI_TOY_CDDA_AUDIO64
#define KUI_TOY_CDDA_AUDIO64 0
#endif
#ifndef KUI_TOY_CDDA_RETURN
#define KUI_TOY_CDDA_RETURN 0
#endif
#ifndef KUI_TOY_CDDA_LEND
#define KUI_TOY_CDDA_LEND 0
#endif
#define AUDIO64 KUI_TOY_CDDA_FAMILY_AUDIO64
#if KUI_TOY_CDDA_AUDIO64
#define SPARE_AT (family == GEN2 ? 0x16000u : family == AUDIO64 ? 0xd040u : 0x15000u)
#define SPARE_END (family == AUDIO64 ? 0x10000u : 0x18000u)
#else
#define SPARE_AT (family == GEN2 ? 0x16000u : 0x15000u)
#define SPARE_END 0x18000u
#endif
#define SPARE_FRAMES (SPARE_END - SPARE_AT - 64u)
/* The ring as the test reckons it: a plane's bytes, what follows a plane,
 * the format bits of a channel's first register, the sizes in their order. */
#if KUI_TOY_CDDA_ADPCM
#define PLANE(frames) ((frames) / 2u)
#define REPEAT 0u
#define FORMAT 0x0180u
static const uint32_t sizes[3] = {65472u, 32768u, 16384u};
#else
#define PLANE(frames) (2u * (frames))
#define REPEAT 4u
#define FORMAT 0u
static const uint32_t sizes[3] = {16384u, 8192u, 4096u};
#endif
#define RING(frames) (64u + 2u * (PLANE(frames) + REPEAT))   /* guards, two planes, their repeats */
#define LARGEST (sizes[0])

static uint8_t ram[BYTES];
static uint32_t reg[64][18], mixer[2], sr = REST, arm_reset, dma_enable[4], dma_start[4];
static uint32_t frqcr = 0x0e0au, tcor = UINT32_MAX, tcr = 2u, tstr = 1u;
static uint64_t now;                 /* TMU0 ticks since the model began */
static uint32_t access_ticks = 1u;   /* what one access of the bus costs */
/* When the stretch of bus work that is running began: a heartbeat's start,
 * or the card handing bytes on. No access comes later than 3 ms of TMU0 and
 * a burst behind it. */
static uint64_t stretch_began;
static bool stretch_live;
static uint32_t store_ticks;         /* what a store to sound memory costs on top */
static bool fifo_stuck;
static unsigned since_empty = 8u;
static unsigned long stores, ring_stores, register_stores, chip_reads, g2_reads, fifo_polls;
static uint64_t timer_stopped_at;    /* TMU0 stands still from here while TSTR's bit is clear */
static bool frozen;                  /* no store may be made at all */
static unsigned family, pair[2];
static bool mute_readback;           /* the CD mixers read nothing */
static bool timers_rest;             /* the chip's timer B reads the same at every look */
static bool timer_c_counts;          /* timer C counts in its two lowest bits */
static unsigned long timer_reads;    /* reads of timers B and C */
#if KUI_TOY_CDDA_AUDIO64
/* Test 93 (AUDIO64): the table of playing bytes (header word 0xE0); whether
 * the driver asks for timer A's interrupt, which 0x18C counts; reads of the
 * chip behind a visit of the card's in the same heartbeat, under AUDIO64
 * (Rule F1: none) and under the other families (where the key-on a fill
 * completes reads the chip, as in every test before 93). */
static uint32_t ports_at = 0x1468u;
static bool fiq_counts;
static unsigned long late_reads;
#endif
/* A ring that runs reads the driver's count and then TMU0, which the count
 * is held against. No access of the bus may stand between the two (each
 * takes the model's time, and on the console can wait for the G2 FIFO):
 * the TMU0 count the output keeps for the look is the one that stood when
 * the driver's count was read. */
static bool count_was_read;
static uint32_t count_read_at;

static uint32_t tcnt(void) { return TCNT_START - (uint32_t)(tstr & 1u ? now : timer_stopped_at); }
static bool masked(void) { return (sr & 0xf0u) == 0xf0u && !(sr & BL); }
static bool dma_idle(void) {
    for(unsigned c = 0; c < 4u; ++c)if((dma_enable[c] | dma_start[c]) & 1u)return false;
    return true;
}
static void put32(uint32_t at, uint32_t value) { memcpy(ram + at, &value, 4u); }
static uint32_t get32(uint32_t at) { uint32_t value; memcpy(&value, ram + at, 4u); return value; }

/* ---- the disc and the card ---- */
static const struct { uint32_t number, start, end; } toc[] = {
    {2u, 1000u, 4000u}, {3u, 4151u, 7000u}, {4u, 7000u, 9000u}};
static uint32_t refuse_track;        /* a track the card does not hold */
uint32_t kui_toy_cdda_track_of(uint32_t lba, uint32_t *start, uint32_t *end) {
    for(unsigned i = 0; i < sizeof(toc) / sizeof(toc[0]); ++i)
        if(lba >= toc[i].start && lba < toc[i].end) {
            *start = toc[i].start;
            *end = toc[i].end;
            return toc[i].number;
        }
    return 0u;
}
/* The disc's audio: frame i of sector lba. */
static void pattern(uint32_t lba, uint32_t i, int16_t *l, int16_t *r) {
    const uint32_t g = lba * 588u + i;
    *l = (int16_t)(uint16_t)(g * 7u + 3u);
    *r = (int16_t)(uint16_t)(g * 13u + 5u);
}
static struct { uint32_t generation, track, lba, end, offset; } card;
static uint32_t card_most = 8192u, card_chunk = 1024u, card_ticks = 40u;
static bool card_idle;               /* the card is the game's: nothing is handed on */
static bool card_skips;              /* once, the card leaves a frame out and says so by its offset */
static unsigned card_calls_now;
static unsigned long card_calls, card_nones, card_segments, card_bytes, card_low;
uint32_t kui_toy_cdda_card_heartbeat(const struct kui_toy_cdda_want *want, uint32_t room,
    kui_toy_cdda_take take, void *context) {
    CHECK(masked());
    CHECK(++card_calls_now == 1u);
    ++card_calls;
    if(!want->generation) {
        ++card_nones;
        card.generation = 0u;
        return KUI_TOY_CDDA_CARD_IDLE;
    }
    uint32_t start, end;
    CHECK(D.state == KUI_TOY_CDDA_PLAYING);       /* audio is asked for only while the drive plays */
    CHECK(want->track && kui_toy_cdda_track_of(want->lba, &start, &end) == want->track);
    CHECK(want->lba < want->end && want->end <= end && want->end <= D.end && want->lba >= D.first);
    if(want->generation != card.generation) {
        card.generation = want->generation;
        card.track = want->track;
        card.lba = want->lba;
        card.end = want->end;
        card.offset = 0u;
        ++card_segments;
    } else CHECK(want->track == card.track && want->lba == card.lba && want->end == card.end);
    card_low += want->yield_ok;
    if(want->track == refuse_track)return KUI_TOY_CDDA_CARD_REFUSED;
    if(card_idle)return KUI_TOY_CDDA_CARD_IDLE;
    /* The card hands on what whole card blocks hold of the segment, and
     * none without room for a block (src/loader/toy_cdda_card.c). */
    const uint32_t total = (card.end - card.lba) * 2352u;
    uint32_t give = total - card.offset;
    if(give > room / 512u * 512u)give = room / 512u * 512u;
    if(give > card_most)give = card_most;
    if(card_skips && card.offset + 4u < total) {
        card.offset += 4u;
        card_skips = false;
    }
    while(give) {
        uint8_t bytes[2048];
        const uint32_t count = give < card_chunk ? give : card_chunk;
        for(uint32_t i = 0; i < count; ++i) {
            const uint32_t at = card.offset + i;
            int16_t l, r;
            pattern(card.lba + at / 2352u, at % 2352u / 4u, &l, &r);
            const uint16_t sample = (uint16_t)(at & 2u ? r : l);
            bytes[i] = (uint8_t)(at & 1u ? sample >> 8 : sample);
        }
        now += card_ticks;
        stretch_began = now;
        take(context, bytes, count, card.offset);
        card.offset += count;
        card_bytes += count;
        give -= count;
    }
    return card.offset == total ? KUI_TOY_CDDA_CARD_DONE : KUI_TOY_CDDA_CARD_STREAMING;
}

/* ---- the play as the test reckons it ---- */
static struct { uint32_t first, end, base, passes; } heard_play;
/* Where the drive stands at TMU0 count tc; false: its last pass is over. */
static void hold_over(uint32_t tc);
static bool oracle(uint32_t tc, uint32_t *sector, uint32_t *passes) {
    /* (A play that is held stands where it stood, a second at most.) */
    hold_over(tc);
    const uint64_t ticks = D.hold ? D.held : (uint32_t)(D.base_counter - tc), length = D.end - D.first;
    int64_t offset = D.base_offset + (int64_t)(ticks * 3u / KUI_TOY_CDDA_TICKS_3_SECTORS);
    if(offset < 0)offset = 0;
    const uint64_t laps = (uint64_t)offset / length;
    if(D.passes && D.done + laps >= D.passes)return false;
    *sector = D.first + (uint32_t)((uint64_t)offset % length);
    *passes = D.passes ? (uint32_t)(D.passes - D.done - laps) : 0u;
    return true;
}
/* Test 89: the player's hold, as src/loader/toy_cdda_player.c keeps it. */
static unsigned long holds, releases, holds_over, holds_refused;
static bool over_at_hold;            /* once, the visit a hold begins with finds the play over */
static bool edge_soon;               /* once: see the read of TCNT0 */
static uint32_t held_sector, held_passes;   /* where the play stood at its last hold */
/* A play stands a second at most from the first hold since a ring was last
 * keyed on: at the second's end it went on by itself, whenever that is
 * looked at, and it is not held again until a ring is keyed on. */
static void hold_over(uint32_t tc) {
    if(!D.hold || D.held_at - tc <= KUI_TOY_CDDA_HOLD_TICKS)return;
    D.hold = 0u;
    D.base_counter = D.held_at - KUI_TOY_CDDA_HOLD_TICKS + D.held;
    ++holds_over;
}
void kui_toy_cdda_player_hold(uint32_t hold) {
    CHECK(hold == KUI_TOY_CDDA_LET_GO || hold == KUI_TOY_CDDA_HOLD || hold == KUI_TOY_CDDA_SOUNDS);
    if(D.state != KUI_TOY_CDDA_PLAYING)return;
    hold_over(tcnt());
    if(hold != KUI_TOY_CDDA_HOLD) {
        if(D.hold) {
            D.hold = 0u;
            D.base_counter = tcnt() + D.held;
            ++releases;
        }
        if(hold == KUI_TOY_CDDA_SOUNDS)D.held_open = 0u;
        return;
    }
    if(D.hold)return;
    /* (The player brings the play up to now first: the base moves on by
     * whole groups of three sectors to within one of this count, which is
     * later than the heartbeat's own.) */
    {
        const uint32_t groups = (uint32_t)(D.base_counter - tcnt()) / KUI_TOY_CDDA_TICKS_3_SECTORS;
        D.base_counter -= groups * KUI_TOY_CDDA_TICKS_3_SECTORS;
        D.base_offset += (int32_t)(groups * 3u);
        const int32_t length = (int32_t)(D.end - D.first);
        while(D.base_offset >= length && (!D.passes || D.done + 1u < D.passes)) {
            D.base_offset -= length;
            ++D.done;
        }
    }
    if(over_at_hold) {
        /* (As lap() ends a play at the visit that finds its last pass over.) */
        over_at_hold = false;
        D.state = KUI_TOY_CDDA_ENDED;
        ++D.generation;
        return;
    }
    if(!D.held_open) {
        D.held_open = 1u;
        D.held_at = tcnt();
    } else if(D.held_at - tcnt() > KUI_TOY_CDDA_HOLD_TICKS) {
        /* (Not held: its ring begins where it stands now.) */
        CHECK(oracle(tcnt(), &held_sector, &held_passes));
        ++holds_refused;
        return;
    }
    D.held = D.base_counter - tcnt();
    D.hold = 1u;
    CHECK(oracle(tcnt(), &held_sector, &held_passes));
    ++holds;
}
/* Frame k of the ring that began at heard_play. */
static void expected(uint64_t k, int16_t *l, int16_t *r) {
    const uint64_t length = heard_play.end - heard_play.first, at = heard_play.base - heard_play.first + k / 588u;
    const uint32_t lba = heard_play.first + (uint32_t)(at % length);
    uint32_t start, end;
    *l = *r = 0;
    if(heard_play.passes && at / length >= heard_play.passes)return;
    const uint32_t track = kui_toy_cdda_track_of(lba, &start, &end);
    if(track && track != refuse_track)pattern(lba, (uint32_t)(k % 588u), l, r);
}

/* ---- the chip ---- */
static struct voice { bool active; uint64_t keyed_at, consumed; uint32_t pos, step; int32_t signal; } voice[64];
/* ADPCM: the play as the test's own coder gives it to a chip, a decoder a
 * side from the pair's key-on; cut: silence has taken the play's place. */
static struct coder { int32_t signal; uint32_t step; } told[2];
#if KUI_TOY_CDDA_ADPCM
/* And the codes the output has written, decoded as they are stored, and
 * where in its plane each side's next word belongs: the test's own account,
 * begun with each ring. */
static struct coder wrote[2];
static uint32_t wrote_at[2];
#endif
static bool cut;
static unsigned long far_frames;
static int ppm;                      /* the chip's clock against TMU0 */
/* The driver's count of 4 ms of the chip's time, as its timer interrupt
 * keeps it; tick_base: what it stood at when the driver last started. */
static uint32_t tick_base;
static uint32_t driver_ticks(void);
/* A count that stands still at count_frozen; a count that runs this many
 * parts in a million off the chip's own time (a driver's never does). */
static bool count_stuck;
static uint32_t count_frozen;
static int count_ppm;
/* The first builds of MANATEE 1: a count every 176 frames, none left out. */
static bool count_slow;
static bool inclusive;               /* the chip plays the frame at its loop end too */
static bool strict = true;           /* every frame played is the play's */
static unsigned long heard_frames, wrong_frames, wrong_loud, wrong_nonzero, cut_frames, loud_frames, key_ons, key_offs, lonely;
static uint64_t last_heard;
static long loudest;                 /* of the samples the chip played, since fresh() */
/* The frame a channel stands at, and its step on from there. */
#if KUI_TOY_CDDA_ADPCM
static unsigned code_of(unsigned c) {
    const uint32_t address = (reg[c][0] & 0x7fu) << 16 | reg[c][1], pos = voice[c].pos;
    /* (A channel the driver has taken plays what the driver gave it.) */
    CHECK(((reg[c][0] & 0x0180u) == 0x0180u || !strict) && address + pos / 2u < BYTES);
    return ram[address + pos / 2u] >> 4u * (pos & 1u) & 15u;
}
/* The chip's decoder. The accounts of the chip differ on a move of more
 * than 32,767: the play's audio never asks for one. */
static int32_t decode(int32_t *signal, uint32_t *step, unsigned code) {
    static const uint32_t scale[8] = {230u, 230u, 230u, 230u, 307u, 409u, 512u, 614u};
    int32_t move = (int32_t)(*step * (2u * (code & 7u) + 1u) / 8u);
    if(strict)CHECK(move <= 32767);
    if(move > 32767)move = 32767;
    *signal += code & 8u ? -move : move;
    if(*signal > 32767)*signal = 32767;
    if(*signal < -32768)*signal = -32768;
    *step = *step * scale[code & 7u] / 256u;
    if(*step < 127u)*step = 127u;
    if(*step > 24576u)*step = 24576u;
    return *signal;
}
/* The code the test's coder gives a sample where a decoder stands: the
 * largest of the eight sizes within the difference, by the step, its half
 * and its quarter, and none that moves more than 32,767. */
static unsigned code_for(int32_t signal, uint32_t step, int32_t sample) {
    const uint32_t far = (uint32_t)(sample < signal ? signal - sample : sample - signal);
    unsigned size = 0u;
    uint32_t reach = 0u;
    if(far >= step)size = 4u, reach = step;
    if(far - reach >= step / 2u)size += 2u, reach += step / 2u;
    if(far - reach >= step / 4u)size += 1u;
    while(step * (2u * size + 1u) / 8u > 32767u)--size;
    return size | (sample < signal ? 8u : 0u);
}
#else
static int16_t sample_of(unsigned c) {
    const uint32_t address = (reg[c][0] & 0x7fu) << 16 | reg[c][1], pos = voice[c].pos;
    CHECK(address + 2u * pos + 1u < BYTES);
    return (int16_t)(uint16_t)(ram[address + 2u * pos] | ram[address + 2u * pos + 1u] << 8);
}
#endif
static void step_on(unsigned c) {
    if(++voice[c].pos >= reg[c][3] + (inclusive ? 1u : 0u))voice[c].pos = reg[c][2];
}
#if KUI_TOY_CDDA_RETURN
/* Test 94: the game's one-shot holds one channel of the pair (its own key-on,
 * not the output's): the pair is not played. The G2 FIFO stays full from the
 * register store of this count on (0: never). A command of the game's that
 * the sound CPU runs inside the key-on heartbeat: behind the look that read
 * the playing bytes (at the first guard read after it), or behind the
 * heartbeat's last read (the driver's count); racing: the stores of ours
 * that follow may go to a channel whose byte the game has set, as on the
 * console they would. */
static bool game_owns, racing;
static unsigned long stuck_at_register;
static void (*behind_look)(void), (*behind_count)(void);
#endif
static void chip_run(void) {
    struct voice *l = &voice[pair[0]], *r = &voice[pair[1]];
#if KUI_TOY_CDDA_RETURN
    if(game_owns)return;
#endif
    if(!l->active || !r->active) {
        lonely += l->active != r->active;
        return;
    }
    CHECK(l->keyed_at == r->keyed_at);
    const uint64_t frames = (now - l->keyed_at) * 882u * (uint64_t)(1000000 + ppm) / (15625u * UINT64_C(1000000));
    for(; l->consumed < frames; ++l->consumed) {
        const uint64_t k = l->consumed;
        int16_t el, er;
        const bool loud = ((reg[pair[0]][9] | reg[pair[1]][9]) & 0x0f00u) != 0u;
        /* A chip that plays the frame at the loop end hears the plane's
         * first frame twice a lap. */
        expected(inclusive ? k - k / (reg[pair[0]][3] + 1u) : k, &el, &er);
#if KUI_TOY_CDDA_ADPCM
        /* The codes the chip takes; the codes of the play's frame; the
         * codes of silence where the chip's decoders stand; the codes of a
         * ring that was cleared and not written. */
        const unsigned cl = code_of(pair[0]), cr = code_of(pair[1]);
        const unsigned tl = code_for(told[0].signal, told[0].step, el), tr = code_for(told[1].signal, told[1].step, er);
        const bool same = !cut && cl == tl && cr == tr;
        const bool quiet = cl == code_for(l->signal, l->step, 0) && cr == code_for(r->signal, r->step, 0);
        const bool blank = cl == (l->pos & 1u ? 8u : 0u) && cr == (r->pos & 1u ? 8u : 0u);
        (void)decode(&told[0].signal, &told[0].step, tl);
        (void)decode(&told[1].signal, &told[1].step, tr);
        const int32_t sl = decode(&l->signal, &l->step, cl), sr16 = decode(&r->signal, &r->step, cr);
        if(same)far_frames += labs(sl - el) > 2048 || labs(sr16 - er) > 2048;
#else
        const int16_t sl = sample_of(pair[0]), sr16 = sample_of(pair[1]);
        const bool same = sl == el && sr16 == er, quiet = !sl && !sr16, blank = quiet;
#endif
        step_on(pair[0]);
        step_on(pair[1]);
        ++heard_frames;
        loud_frames += loud;
        if(labs(sl) > loudest)loudest = labs(sl);
        if(labs(sr16) > loudest)loudest = labs(sr16);
        last_heard = k;
        if(same)continue;
        /* Once the drive's play has ended, silence in the place of what
         * the output had not yet read is the play's end, a little early. */
        if(D.state != KUI_TOY_CDDA_PLAYING && quiet) {
            ++cut_frames;
            cut = true;
            continue;
        }
        ++wrong_frames;
        wrong_loud += loud;
        wrong_nonzero += !blank;
        if(strict) {
            fprintf(stderr, "frame %llu of the ring: played %d %d, the play has %d %d\n",
                (unsigned long long)k, (int)sl, (int)sr16, el, er);
            CHECK(!"a frame that is not the play's");
        }
    }
}
static void strobe(void) {
    for(unsigned c = 0; c < 64u; ++c) {
        const bool on = (reg[c][0] & 0x4000u) != 0u;
        if(on && !voice[c].active) {
            voice[c] = (struct voice){true, now, 0u, 0u, 127u, 0};
            if(c == pair[0] || c == pair[1]) {
                told[0].signal = told[1].signal = 0;
                told[0].step = told[1].step = 127u;
                cut = false;
            }
            ++key_ons;
        } else if(!on && voice[c].active) {
            voice[c].active = false;
            ++key_offs;
        }
    }
}
static uint32_t driver_ticks(void) {
    if(count_stuck)return count_frozen;
    const uint64_t chip = now * (uint64_t)(1000000 + ppm) / UINT64_C(1000000);
    if(count_slow)return (uint32_t)(chip * 882u / (15625u * UINT64_C(176))) - tick_base;
    return (uint32_t)(chip * (uint64_t)(1000000 + count_ppm) / (3125u * UINT64_C(1000000))) - tick_base;
}
#if KUI_TOY_CDDA_RESERVE
/* Test 99 (RESERVE): ports 62 and 63's bytes are the output's marks as well
 * as the driver's, so the game's own hold of a port is kept apart: set where
 * the driver's play writes the byte 0xFF, cleared where its poll writes 0 at
 * the sound's end. ended: such an end, which the output must leave at 0, for
 * the game to see, until it primes a ring again; marks: the output's stores
 * of a mark. */
static bool game_holds[2], game_ended[2];
static uint64_t game_ended_at[2];
static unsigned long marks;
/* (Two of the game's frames of TMU0: a mark later than that after the
 * game's end leaves the 0 seen.) */
#define ENDED_SEEN (781250u / 30u)
#endif
#if KUI_TOY_CDDA_RESERVE
/* Test 100: Toy Commander's own tables, as the output may read them and,
 * under its rule alone, store to them: the first word of the program's
 * verified digest; where the allocator's three words stand (0: nowhere, as
 * in any other program); for slots 62 and 63 the wanted entry's number, the
 * owner word and the flag byte. Anything else read or stored fails. */
#define GAME_PAL UINT32_C(0xddde9bcb)
#define GAME_US UINT32_C(0x26a368ee)
static uint32_t game_word, game_code_at, game_wanted[2], game_owner[2];
static unsigned game_code_wrong;       /* 1 to 3: that one of the allocator's three words is another's */
static uint8_t game_flag[2];
static unsigned long game_reads, game_stores;
uint32_t kui_vmu_native_passive_image_word(void);
uint32_t kui_vmu_native_passive_image_word(void) { return game_word; }
uint32_t kui_toy_cdda_output_test_game_read(uint32_t address, unsigned width);
uint32_t kui_toy_cdda_output_test_game_read(uint32_t address, unsigned width) {
    ++game_reads;
    CHECK(game_word == GAME_PAL || game_word == GAME_US);
    const uint32_t code = game_word == GAME_US ? UINT32_C(0x8c04a868) : UINT32_C(0x8c04a860);
    if(width == 4u && address == code)return code == game_code_at && game_code_wrong != 1u ? UINT32_C(0xe7ffd535) : UINT32_C(0x000b0009);
    if(width == 4u && address == code + 0xd8u)return code == game_code_at && game_code_wrong != 2u ? UINT32_C(0x8c0d99a8) : 0u;
    if(width == 4u && address == code + 0xdcu)return code == game_code_at && game_code_wrong != 3u ? UINT32_C(0x8c0d9068) : 0u;
    CHECK(code == game_code_at && !game_code_wrong);
    for(unsigned side = 0; side < 2u; ++side) {
        if(width == 4u && address == UINT32_C(0x8c0d99a8) + 36u * (62u + side))return game_wanted[side];
        if(width == 1u && address == UINT32_C(0x8c0d9068) + 62u + side)return game_flag[side];
    }
    CHECK(!"a read of the game's memory outside its tables");
    return 0u;
}
void kui_toy_cdda_output_test_game_write(uint32_t address, uint32_t value, unsigned width);
void kui_toy_cdda_output_test_game_write(uint32_t address, uint32_t value, unsigned width) {
    ++game_stores;
    CHECK(game_code_at && !game_code_wrong && (game_word == GAME_PAL || game_word == GAME_US));
    for(unsigned side = 0; side < 2u; ++side) {
        /* (Only a slot with no sound of the game's, not yet reserved: the
         * owner first, then the flag.) */
        if(width == 4u && address == UINT32_C(0x8c0da2b4) + 4u * (62u + side)) {
            CHECK(value == UINT32_MAX && !game_wanted[side] && game_flag[side] != 0xffu);
            game_owner[side] = value;
            return;
        }
        if(width == 1u && address == UINT32_C(0x8c0d9068) + 62u + side) {
            CHECK(value == 0xffu && !game_wanted[side] && game_flag[side] != 0xffu && game_owner[side] == UINT32_MAX);
            game_flag[side] = 0xffu;
            return;
        }
    }
    CHECK(!"a store to the game's memory outside the rule");
}
#endif
#if KUI_TOY_CDDA_RETURN
/* The driver's own store of a port's playing byte. */
static void port_byte(unsigned c, uint8_t value) {
    ram[ports_at + c] = value;
#if KUI_TOY_CDDA_RESERVE
    if(c >= 62u) {
        if(!value && game_holds[c - 62u]) {
            game_ended[c - 62u] = true;
            game_ended_at[c - 62u] = now;
        }
        game_holds[c - 62u] = value != 0u;
    }
#endif
}
#endif
static bool record_busy(unsigned side) {
#if KUI_TOY_CDDA_AUDIO64
#if KUI_TOY_CDDA_RESERVE
    if(family == AUDIO64)return game_holds[side];
#else
    if(family == AUDIO64)return ram[ports_at + 62u + side] != 0u;
#endif
#endif
    if(family == GEN2)return ram[0x13800u + 0x40u * (ram[0x12062u] - 2u + side)] & 1u;
    if(family == NAMIHEI)return ram[0x11200u + 0x40u * (6u + side)] & 1u;
    return get32(0x12080u + 12u * (pair[side] - 48u) + 4u) != 0u;
}
static void access(void) {
    CHECK(masked() && dma_idle());
    CHECK(since_empty < 8u);
    if(stretch_live && tstr)CHECK(now - stretch_began <= 2344u + 10u * access_ticks + 8u * store_ticks);
    ++since_empty;
    now += access_ticks;
    chip_run();
}
/* The worker's private stack below the consumer's caller. */
static uint32_t stack_room = 2048u;
uint32_t kui_vmu_native_passive_stack_room(void) { return stack_room; }
void kui_toy_cdda_consumer_heartbeat(void);
uint32_t kui_toy_cdda_output_test_sr(void) { return sr; }
void kui_toy_cdda_output_test_set_sr(uint32_t value) { sr = value; }
/* A word the sound CPU keeps writing: reads of it differ while torn_left. */
static uint32_t torn_address, torn_left;
uint32_t kui_toy_cdda_output_test_read(uint32_t address, unsigned width) {
    switch(address) {
    case UINT32_C(0xffc00000): CHECK(width == 2u); return frqcr;
    case UINT32_C(0xffd80004): CHECK(width == 1u); return tstr;
    case UINT32_C(0xffd80008): CHECK(width == 4u); return tcor;
    case UINT32_C(0xffd80010): CHECK(width == 2u); return tcr;
    case UINT32_C(0xffd8000c):
        CHECK(width == 4u);
        if(edge_soon) {
            /* A group of three sectors of the play becomes whole a few
             * ticks behind this read: between a heartbeat's own count
             * and the visit its hold begins with. */
            edge_soon = false;
            D.base_counter -= (uint32_t)(D.base_counter - tcnt()) % KUI_TOY_CDDA_TICKS_3_SECTORS + 8u;
        }
        return tcnt();
    default: break;
    }
    CHECK(width == 4u && masked());
    if(address == UINT32_C(0xa05f688c)) {
        now += access_ticks;
        ++g2_reads;
        ++fifo_polls;
        if(fifo_stuck)return 0x20u;
        since_empty = 0u;
        return 0u;
    }
    if(address - UINT32_C(0xa05f7800) < 0x80u) {
        const uint32_t channel = (address - UINT32_C(0xa05f7800)) / 0x20u, at = (address - UINT32_C(0xa05f7800)) % 0x20u;
        CHECK(at == 0x14u || at == 0x18u);
        ++g2_reads;
        return at == 0x14u ? dma_enable[channel] : dma_start[channel];
    }
    access();
    ++chip_reads;
#if KUI_TOY_CDDA_AUDIO64
    if(card_calls_now) {
        CHECK(family != AUDIO64);
        ++late_reads;
    }
    if(family == AUDIO64 && address == SOUND + 0x18cu) {
        if(O.phase == KUI_TOY_CDDA_OUT_RUN) {
            count_was_read = true;
            count_read_at = tcnt();
        }
#if KUI_TOY_CDDA_RETURN
        if(behind_count && O.phase == KUI_TOY_CDDA_OUT_PRIME) {
            void (*game)(void) = behind_count;
            behind_count = 0;
            game();
        }
#endif
        /* (One for every 44 frames of the chip's time, or none at all.) */
        return fiq_counts ? (uint32_t)(now * 882u * (uint64_t)(1000000 + ppm) / (15625u * UINT64_C(1000000)) / 44u) : 0x1234u;
    }
#endif
    if(address == torn_address && torn_left) {
        --torn_left;
        return UINT32_C(0xdead0000) + torn_left;
    }
    if(address == UINT32_C(0xa0702c00))return arm_reset;
    /* The chip's timers B and C: B a count of frames with its control bits
     * above it, C at rest (or both at rest). The output only reads them. */
    if(address == UINT32_C(0xa0702894))
        return ++timer_reads, timers_rest ? 0x0100u : 0x0100u | (uint32_t)(now * 882u / 15625u & 255u);
    if(address == UINT32_C(0xa0702898))
        return ++timer_reads, timer_c_counts ? 0x0700u | 0x30u | (uint32_t)(now * 882u / 15625u / 64u & 3u) : 0x0733u;
    if(address == UINT32_C(0xa0702040) || address == UINT32_C(0xa0702044))
        return mute_readback ? 0u : mixer[(address - UINT32_C(0xa0702040)) / 4u];
    if(family && address == SOUND + (family == GEN2 ? 0x12418u : 0x13418u)) {
        if(O.phase == KUI_TOY_CDDA_OUT_RUN) {
            count_was_read = true;
            count_read_at = tcnt();
        }
        return driver_ticks();
    }
    if(address - SOUND < BYTES) {
        CHECK(!(address & 3u));
#if KUI_TOY_CDDA_RETURN
        if(behind_look && O.phase == KUI_TOY_CDDA_OUT_PRIME && O.written >= 4410u && address == SOUND + O.ring) {
            void (*game)(void) = behind_look;
            behind_look = 0;
            game();
        }
#endif
        return get32(address - SOUND);
    }
    const uint32_t c = (address - CHANNELS) / 0x80u, at = (address - CHANNELS) % 0x80u;
    CHECK(address - CHANNELS < 64u * 0x80u && at <= 0x44u && !(at & 3u));
    CHECK(family && (c == pair[0] || c == pair[1]));
    return reg[c][at / 4u];
}
#if KUI_TOY_CDDA_ADPCM
/* The coder reads its samples as 16-bit words: at an odd address the SH-4
 * faults. */
void kui_toy_cdda_output_test_even(const void *address);
void kui_toy_cdda_output_test_even(const void *address) {
    CHECK(!((uintptr_t)address & 1u));
}
#endif
void kui_toy_cdda_output_test_write(uint32_t address, uint32_t value) {
    CHECK(!frozen);
    CHECK(!(arm_reset & 1u));
    access();
    ++stores;
    if(address - SOUND < BYTES) {
        const uint32_t at = address - SOUND;
        now += store_ticks;
#if KUI_TOY_CDDA_RESERVE
        /* Test 99: the word of ports 60 to 63, under AUDIO64 only: 60 and 61
         * as they stand, 62 and 63 as they stand or marked 0xFF. A mark of a
         * port whose game sound ended waits for the music's next prime. */
        if(family == AUDIO64 && at == ports_at + 60u) {
            for(unsigned i = 0; i < 4u; ++i) {
                const uint8_t was = ram[at + i], to = (uint8_t)(value >> 8 * i);
                if(i < 2u || to == was) {
                    CHECK(to == was);
                    continue;
                }
                CHECK(to == 0xffu && !game_holds[i - 2u]);
                CHECK(!game_ended[i - 2u] || O.phase == KUI_TOY_CDDA_OUT_PRIME || now - game_ended_at[i - 2u] >= ENDED_SEEN);
                game_ended[i - 2u] = false;
                ++marks;
            }
            put32(at, value);
            return;
        }
#endif
        CHECK(!(at & 3u) && O.placed && at - O.ring < RING(O.frames));
        if(KUI_TOY_CDDA_SPARE)CHECK(O.spare && O.ring == SPARE_AT && O.frames == SPARE_FRAMES && O.ring + RING(O.frames) == SPARE_END);
        else CHECK(at >= 0x18000u && !O.spare);
        for(unsigned i = 0; i < 84u; ++i) {
            const uint32_t start = get32(0x14000u + 8u * i), size = get32(0x14000u + 8u * i + 4u);
            if(size && at + 4u > start && at < start + size)CHECK(!"a store into a pair of the bank table");
        }
#if KUI_TOY_CDDA_ADPCM
        /* A word of codes into a plane: each plane's words follow on from
         * its first, round the plane, one after the other and never one
         * twice; a ring's first word is the one the output stores with
         * nothing written yet. The codes are decoded as a chip would decode
         * them behind every code before: where the output's own coders
         * must stand when its heartbeat is over (beat()). */
        for(unsigned side = 0; side < 2u && O.phase != KUI_TOY_CDDA_OUT_OFF; ++side) {
            const uint32_t begin = O.ring + 32u + side * PLANE(O.frames);
            if(at - begin >= PLANE(O.frames))continue;
            if(at == begin && !O.written) {
                wrote[side].signal = 0;
                wrote[side].step = 127u;
                wrote_at[side] = 0u;
            }
            CHECK(at - begin == wrote_at[side]);
            wrote_at[side] = wrote_at[side] + 4u < PLANE(O.frames) ? wrote_at[side] + 4u : 0u;
            for(unsigned shift = 0; shift < 32u; shift += 4u)(void)decode(&wrote[side].signal, &wrote[side].step, value >> shift & 15u);
        }
#endif
        put32(at, value);
        ++ring_stores;
        return;
    }
    const uint32_t c = (address - CHANNELS) / 0x80u, at = (address - CHANNELS) % 0x80u;
    CHECK(address - CHANNELS < 64u * 0x80u && at <= 0x44u && !(at & 3u));
    CHECK(family && (c == pair[0] || c == pair[1]));
#if KUI_TOY_CDDA_RETURN
    CHECK(racing || !record_busy(c == pair[1]));
#else
    CHECK(!record_busy(c == pair[1]));
#endif
    reg[c][at / 4u] = value & (at ? 0xffffu : 0x7fffu);   /* the execute bit reads back clear */
    ++register_stores;
#if KUI_TOY_CDDA_RETURN
    if(stuck_at_register && register_stores == stuck_at_register)fifo_stuck = true;
#endif
    if(!at && (value & 0x8000u))strobe();
}

/* ---- the drivers ---- */
static uint32_t hash12(const uint8_t *text) {
    uint32_t hash = UINT32_C(0x811c9dc5);
    for(unsigned i = 0; i < 12u; ++i)hash = (hash ^ text[i]) * UINT32_C(0x01000193);
    return (hash ^ hash >> 16) & 0xffffu;
}
/* A driver's header: version bytes, a date text of the given hash (the date
 * with three more characters), the state word. */
static void header(uint32_t version, uint32_t state, const char *date, uint32_t hash) {
    uint8_t text[12];
    memset(ram, 0, 0x18000u);
    put32(0x20u, version);
    put32(0xf8u, state);
    memcpy(text, date, 9u);
    for(uint32_t tail = 0; ; ++tail) {
        CHECK(tail < UINT32_C(0x1000000));
        text[9] = (uint8_t)tail;
        text[10] = (uint8_t)(tail >> 8);
        text[11] = (uint8_t)(tail >> 16);
        if(hash12(text) == hash)break;
    }
    memcpy(ram + 0x50u, text, 12u);
}
/* A MANATEE 2 build as its start-up leaves it: the default split, the
 * stream ports' register base. */
static void manatee2_build(uint32_t version, const char *date, uint32_t hash) {
    header(version, EXEC, date, hash);
    ram[0x12060u] = 48u;
    ram[0x12061u] = 8u;
    ram[0x12062u] = 8u;
    put32(0x12068u, UINT32_C(0x00801c00));
    family = GEN2;
    pair[0] = 62u;
    pair[1] = 63u;
}
static void manatee2(void) {
    manatee2_build(UINT32_C(0x00090002), "1999.06.1", 0xc46du);
}
/* A MANATEE 1 build from 1.01.37 on: the pool of 16 with its register bases. */
static void manatee1_build(uint32_t version, const char *date, uint32_t hash) {
    header(version, SEGA, date, hash);
    for(uint32_t entry = 0; entry < 16u; ++entry)put32(0x12080u + 12u * entry + 8u, UINT32_C(0x00801800) + 0x80u * entry);
    family = GEN1;
    pair[0] = 61u;
    pair[1] = 62u;
}
static void manatee1(bool pod) {
    if(pod)manatee1_build(UINT32_C(0x00370101), "1998.11.0", 0xe50fu);
    else manatee1_build(UINT32_C(0x003b0101), "1998.12.0", 0x1c1fu);
}
/* A MANATEE 1 build before 1.01.37: the same pool, its last two entries;
 * before 1.01.32 the slower count; the first build leaves no mark. */
static void manatee1_old(uint32_t version, const char *date, uint32_t hash) {
    const uint32_t build = version >> 16 & 255u;
    manatee1_build(version, date, hash);
    if(build < 0x28u)put32(0xf8u, 0u);
    count_slow = build < 0x32u;
    family = OLD;
    pair[0] = 62u;
    pair[1] = 63u;
}
/* A NAMIHEI build: sixteen port records of 0x40 bytes from 0x11000, the
 * last eight the stream ports', each with its channel's register base. */
static void namihei(uint32_t version, const char *date, uint32_t hash) {
    header(version, SEGA, date, hash);
    for(uint32_t port = 0; port < 16u; ++port) {
        put32(0x11000u + 0x40u * port + 4u, 0x13a00u + 0x40u * port);
        put32(0x11000u + 0x40u * port + 8u, UINT32_C(0x00801800) + 0x80u * port);
    }
    family = NAMIHEI;
    pair[0] = 62u;
    pair[1] = 63u;
}
/* The builds of the CD-audio corpus beside the three run on the console:
 * version bytes, the date as far as its day's tens, the date's hash
 * (docs/evidence/cdda-background-test-88/manatee-read.log). */
static const struct build { uint32_t version; const char *date; uint16_t hash; uint8_t family; } builds[] = {
    {UINT32_C(0x00060002), "1999.05.2", 0x2cf9u, GEN2}, {UINT32_C(0x00080002), "1999.06.0", 0x4c07u, GEN2},
    {UINT32_C(0x000b0002), "1999.08.2", 0x85ecu, GEN2}, {UINT32_C(0x00000102), "1999.07.1", 0x5a6bu, GEN2},
    {UINT32_C(0x00020102), "1999.08.2", 0x140du, GEN2}, {UINT32_C(0x00020102), "1999.09.2", 0x6aa1u, GEN2},
    {UINT32_C(0x00020202), "1999.11.2", 0x8af6u, GEN2}, {UINT32_C(0x00040202), "2000.02.1", 0xa4c5u, GEN2},
    {UINT32_C(0x00050202), "2000.03.0", 0x77afu, GEN2}, {UINT32_C(0x00060202), "2000.05.2", 0x4a40u, GEN2},
    {UINT32_C(0x00070202), "2000.05.2", 0xfca8u, GEN2}, {UINT32_C(0x00080202), "2000.07.1", 0xf73eu, GEN2},
    {UINT32_C(0x00015002), "2000.03.1", 0xcb0cu, GEN2}, {UINT32_C(0x00045002), "2000.07.1", 0xd369u, GEN2},
    {UINT32_C(0x00380101), "1998.11.0", 0x6edeu, GEN1}, {UINT32_C(0x00380101), "1998.11.2", 0xa0c1u, GEN1},
    {UINT32_C(0x003f0101), "1999.03.1", 0xfe7fu, GEN1}, {UINT32_C(0x00400101), "1999.05.2", 0x2cf9u, GEN1},
    {UINT32_C(0x001d0101), "1998.08.3", 0xd25du, OLD}, {UINT32_C(0x00280101), "1998.09.2", 0x768du, OLD},
    {UINT32_C(0x00320101), "1998.10.1", 0x1c18u, OLD}, {UINT32_C(0x00360101), "1998.10.2", 0xbd17u, OLD},
    {UINT32_C(0x000d0001), "1998.12.1", 0x0378u, NAMIHEI}, {UINT32_C(0x00120001), "1999.06.0", 0x4902u, NAMIHEI}};
static void driver_of(const struct build *b) {
    if(b->family == GEN2)manatee2_build(b->version, b->date, b->hash);
    else if(b->family == OLD)manatee1_old(b->version, b->date, b->hash);
    else if(b->family == NAMIHEI)namihei(b->version, b->date, b->hash);
    else manatee1_build(b->version, b->date, b->hash);
}
static void bank(unsigned index, uint32_t address, uint32_t size) {
    put32(0x14000u + 8u * index, address);
    put32(0x14000u + 8u * index + 4u, size);
}
#if KUI_TOY_CDDA_LEND
/* Test 95 (LEND): the least lead of every look, LD's, is not kept. The test
 * keeps its own account where a scenario holds the run's least (L2) against
 * it: the least the ring stood ahead of the chip after a look of a ring that
 * ran on, from the play's first key-on. A look fills behind its own account,
 * so this is no less than the output's would be, and the same where the look
 * filled nothing (a card that gave nothing). */
static uint32_t lead_seen;
#endif
static unsigned long starts;
static void fresh(void) {
    starts = 0u;
#if KUI_TOY_CDDA_RESERVE
    game_holds[0] = game_holds[1] = game_ended[0] = game_ended[1] = false;
    marks = 0u;
    game_word = game_code_at = 0u;
    game_code_wrong = 0u;
    game_wanted[0] = game_wanted[1] = game_owner[0] = game_owner[1] = 0u;
    game_flag[0] = game_flag[1] = 0u;
    game_reads = game_stores = 0u;
#endif
    memset(ram, 0x5a, sizeof(ram));   /* what lay in sound memory: not silence */
    memset(ram, 0, 0x18000u);
    memset(reg, 0, sizeof(reg));
    memset(voice, 0, sizeof(voice));
    memset(&O, 0, sizeof(O));
    memset(&D, 0, sizeof(D));
    memset(&card, 0, sizeof(card));
    memset(dma_enable, 0, sizeof(dma_enable));
    memset(dma_start, 0, sizeof(dma_start));
    sr = REST;
    arm_reset = 0u;
    frqcr = 0x0e0au;
    tcor = UINT32_MAX;
    tcr = 2u;
    tstr = 1u;
    access_ticks = 1u;
    store_ticks = 0u;
    fifo_stuck = frozen = mute_readback = card_idle = card_skips = inclusive = timers_rest = false;
    timer_c_counts = count_was_read = false;
    timer_reads = 0u;
    strict = true;
    /* The console's: TMU0 a quarter of a percent slow against the chip. */
    ppm = 2500;
    refuse_track = 0u;
    card_most = 8192u;
    card_chunk = 1024u;
    card_ticks = 40u;
    /* The CD mixers as the drivers leave them, and as ChuChu Rocket's read
     * on the console: the first input hard right, the second hard left. */
    mixer[0] = 0x0f0fu;
    mixer[1] = 0x0f1fu;
    stores = ring_stores = register_stores = chip_reads = g2_reads = fifo_polls = 0u;
    card_calls = card_nones = card_segments = card_bytes = card_low = 0u;
    heard_frames = wrong_frames = wrong_loud = wrong_nonzero = cut_frames = loud_frames = key_ons = key_offs = lonely = 0u;
    far_frames = 0u;
    loudest = 0;
    cut = false;
    tick_base = 0u;
    count_stuck = count_slow = false;
    holds = releases = holds_over = holds_refused = 0u;
    over_at_hold = edge_soon = false;
    count_ppm = 0;
    torn_left = 0u;
    family = 0u;
#if KUI_TOY_CDDA_AUDIO64
    ports_at = 0x1468u;
    fiq_counts = false;
    late_reads = 0u;
#endif
#if KUI_TOY_CDDA_RETURN
    game_owns = racing = false;
    stuck_at_register = 0u;
    behind_look = behind_count = 0;
#endif
#if KUI_TOY_CDDA_LEND
    lead_seen = UINT32_MAX;
#endif
}
/* One heartbeat of the worker, `ticks` after the last ended. */
static uint64_t beat_began;
static void beat(uint32_t ticks) {
    now += ticks;
    beat_began = stretch_began = now;
    stretch_live = true;
    chip_run();
    card_calls_now = 0u;
    since_empty = 8u;
    const uint32_t before = O.phase, rest = sr;
    const unsigned long holds_before = holds, refused_before = holds_refused;
    count_was_read = false;
    uint32_t sector = 0u, passes = 0u;
    const bool live = D.state == KUI_TOY_CDDA_PLAYING && oracle(tcnt(), &sector, &passes);
#if KUI_TOY_CDDA_LEND
    const uint32_t looks = O.heartbeats;
#endif
    /* As the worker's heartbeat calls it. */
    kui_toy_cdda_consumer_heartbeat();
    stretch_live = false;
    CHECK(sr == rest);
#if KUI_TOY_CDDA_LEND
    if(O.heartbeats != looks && before == KUI_TOY_CDDA_OUT_RUN && O.phase == KUI_TOY_CDDA_OUT_RUN && !O.finished) {
        const uint32_t ahead = O.written > O.played ? O.written - O.played : 0u;
        if(ahead < lead_seen)lead_seen = ahead;
    }
#endif
    if(count_was_read && before == KUI_TOY_CDDA_OUT_RUN && O.phase == KUI_TOY_CDDA_OUT_RUN)CHECK(O.played_tick == count_read_at);
#if KUI_TOY_CDDA_ADPCM
    /* What the output holds of its writing is what it stored: both planes
     * as far as each other, the write position behind the last unit, and
     * each plane's coder where a chip's decoder stands behind the codes. */
    if((O.phase == KUI_TOY_CDDA_OUT_PRIME || O.phase == KUI_TOY_CDDA_OUT_RUN) && O.written) {
        CHECK(wrote_at[0] == wrote_at[1] && O.at / 2u == wrote_at[0]);
        for(unsigned side = 0; side < 2u; ++side)
            CHECK(O.coder[side].signal == wrote[side].signal && O.coder[side].step == wrote[side].step);
    }
#endif
    if(before == KUI_TOY_CDDA_OUT_OFF && (O.phase == KUI_TOY_CDDA_OUT_PRIME || O.phase == KUI_TOY_CDDA_OUT_RUN)) {
        /* The ring begins where the play is held: at the heartbeat's own
         * moment, not the beat's. */
        /* The ring begins where the play was held for it, at the
         * heartbeat's own moment (a ring that could be primed at once is
         * keyed on, and its play let go, in the same heartbeat). */
        CHECK(live && holds + holds_refused == holds_before + refused_before + 1u);
        /* (A play that is not held again, its second spent, has its ring
         * where it stood when the hold was asked.) */
        if(holds != holds_before)CHECK(D.hold || O.phase == KUI_TOY_CDDA_OUT_RUN);
        sector = held_sector;
        passes = held_passes;
        heard_play.first = D.first;
        heard_play.end = D.end;
        heard_play.base = sector;
        heard_play.passes = passes;
        ++starts;
    }
}
/* The game's heartbeats for a while: 5.5 ms apart, now and then closer or
 * later, as a game's polls come. */
static void run(uint32_t milliseconds) {
    static uint32_t seed = 12345u;
    for(uint64_t until = now + (uint64_t)milliseconds * SECOND / 1000u; now < until;) {
        seed = seed * 1103515245u + 12345u;
        const uint32_t pick = seed >> 16 & 15u;
        beat(pick == 0u ? 300u : pick == 1u ? 9000u : 4000u + (seed >> 20 & 1023u));
    }
}
static void play(uint32_t first, uint32_t end, uint32_t passes, int32_t offset) {
    D.first = first;
    D.end = end;
    D.passes = passes;
    D.done = 0u;
    D.base_counter = tcnt();
    D.base_offset = offset;
    D.hold = D.held_open = 0u;
    D.state = KUI_TOY_CDDA_PLAYING;
    ++D.generation;
}
static bool sounding(void) { return voice[pair[0]].active && voice[pair[1]].active; }
static bool silent(void) { return !voice[pair[0]].active && !voice[pair[1]].active; }

#if KUI_TOY_CDDA_AUDIO64
/* Test 93: an AUDIO64 build as its start-up leaves it: its header (no mark
 * at 0xF8), and the ports' base word before its playing bytes, which its
 * start-up writes; a MIDI/DA hybrid writes its own there. */
static void audio64_build(uint32_t version, const char *date, uint32_t hash, uint32_t ports, bool hybrid) {
    header(version, 0u, date, hash);
    put32(0xe0u, ports);
    put32(ports - 4u, hybrid ? UINT32_C(0x00801800) : UINT32_C(0x00800000));
    ports_at = ports;
    family = AUDIO64;
    pair[0] = 62u;
    pair[1] = 63u;
}
/* The corpus's AUDIO64 builds: version bytes, the date to its day's tens and
 * its hash, header word 0xE0, whether the start-up asks for timer A's
 * interrupt (the first seven), and the hybrids, which share version bytes. */
static const struct audio64 { uint32_t version; const char *date; uint16_t hash, ports; bool counts, hybrid; } audio64s[] = {
    {UINT32_C(0x00615001), "1999.06.0", 0xbe26u, 0x1454u, true, false},   /* 1.80a.3 */
    {UINT32_C(0x00625001), "1999.06.0", 0xbe26u, 0x1454u, true, false},   /* 1.80b.1, 1.80b.2 */
    {UINT32_C(0x00635001), "1999.07.2", 0xe590u, 0x1454u, true, false},   /* 1.80c.1 */
    {UINT32_C(0x00635001), "1999.09.1", 0xe03du, 0x1468u, true, false},   /* 1.80c.2 */
    {UINT32_C(0x00645001), "1999.09.2", 0xa9ffu, 0x1468u, true, false},   /* 1.80d.2, Toy Commander's */
    {UINT32_C(0x00655001), "1999.09.2", 0x03a9u, 0x1468u, true, false},   /* 1.80e.1 */
    {UINT32_C(0x00675001), "1999.10.1", 0xa546u, 0x1468u, false, false},  /* 1.80g.3 */
    {UINT32_C(0x00625a01), "1999.10.2", 0x1880u, 0x1468u, false, false},  /* 1.90b.1 */
    {UINT32_C(0x00635a01), "1999.11.0", 0xfda4u, 0x1468u, false, false},  /* 1.90c.3 */
    {UINT32_C(0x00645a01), "1999.12.1", 0xc94fu, 0x09a8u, false, false},  /* 1.90d.2 */
    {UINT32_C(0x00645a01), "2000.01.1", 0x4f5eu, 0x09a8u, false, false},  /* 1.90d.3 */
    {UINT32_C(0x00655a01), "2000.01.1", 0x86f4u, 0x09a8u, false, false},  /* 1.90e.1 */
    {UINT32_C(0x00655a01), "2000.02.0", 0x16b5u, 0x0aacu, false, false},  /* 1.90e.3 */
    {UINT32_C(0x00665a01), "2000.03.1", 0xcb0cu, 0x0aacu, false, false},  /* 1.90f.1, 1.90f.2 */
    {UINT32_C(0x00675a01), "2000.05.2", 0x35c2u, 0x0aacu, false, false},  /* 1.90g.1 */
    {UINT32_C(0x00685a01), "2000.06.2", 0x8179u, 0x0bacu, false, false},  /* 1.90h.2 */
    {UINT32_C(0x00655a01), "1990.02.2", 0x8214u, 0x3fccu, true, true},    /* the hybrids: 1.90e.3, */
    {UINT32_C(0x00665a01), "1990.03.1", 0x45e5u, 0x3fccu, true, true},    /* 1.90f.1, */
    {UINT32_C(0x00665a01), "1990.04.2", 0xf785u, 0x3fccu, true, true},    /* 1.90f.2, */
    {UINT32_C(0x00675a01), "1990.05.2", 0x8dd7u, 0x3fccu, true, true},    /* 1.90g.1, */
    {UINT32_C(0x00685a01), "1990.06.2", 0xa00du, 0x40d0u, true, true}};   /* 1.90h.2 */
static void audio64_of(const struct audio64 *a) {
    audio64_build(a->version, a->date, a->hash, a->ports, a->hybrid);
    fiq_counts = a->counts;
}
static void toy_audio64(void) {
    audio64_of(&audio64s[4]);
}
/* The driver stops the ports of a mask (0x9D; 0x94 for one port): each
 * channel's first register from its record of the port, which for a port
 * it has not set up holds the execute bit alone, key and loop bits clear,
 * 63 first. */
static void driver_stops(uint32_t first, uint32_t last) {
    for(uint32_t c = last + 1u; c-- > first;) {
        reg[c][0] = UINT32_C(0x8000) & ~UINT32_C(0x4200) & 0x7fffu;
        strobe();
    }
}
#endif

/* ---- the scenarios ---- */
/* A play from its start to its end on each of the three builds. */
static void plays_through(unsigned build, bool full) {
    fresh();
    if(build == 0u)manatee2();
    else manatee1(build == 2u);
    if(full) {
        /* The game's data fills sound memory. */
        bank(0u, 0x18000u, 0x1e8000u);
    } else {
        /* The game's banks from the driver's end up, and one in the middle. */
        bank(0u, 0x18000u, 0x100000u);
        bank(17u, 0x150000u, 0x20000u);
    }
    bank(40u, 0x4000u, 0x800u);       /* a default table inside the driver */
    beat(1000u);
    CHECK(!stores && !chip_reads && !g2_reads);    /* no play: nothing is touched */
    card_most = 1024u;
    play(1000u, 4000u, 1u, 0);
    /* The ring is being primed and wants all it can get: all the same no
     * two heartbeats use the bus that begin less than 2 ms apart. */
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME; ++beats) {
        CHECK(beats < 100u);
        beat(5000u);
    }
    beat(5000u);
    const unsigned long first = stores + chip_reads + g2_reads;
    const uint32_t spent = (uint32_t)(now - beat_began);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_PRIME && spent < 1000u);
    beat(1500u - spent);
    CHECK(stores + chip_reads + g2_reads == first);
    beat(200u);
    CHECK(stores + chip_reads + g2_reads > first);
    card_most = 8192u;
    run(2000u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_RUN && sounding() && O.keys == 1u && key_ons == 2u && starts == 1u);
    CHECK(O.family == family && O.channel[0] == pair[0] && O.channel[1] == pair[1]);
#if KUI_TOY_CDDA_LEND
    /* (Test 95, LEND: the least lead of every look not kept; Test 96,
     * RESERVE: L2 not kept either.) */
    CHECK(KUI_TOY_CDDA_RESERVE || (O.lead_run != UINT32_MAX && O.lead_run > 3000u));
#else
    CHECK(O.lead_run != UINT32_MAX && O.lead_run >= O.lead_least && O.lead_run > 3000u);
#endif
    /* The largest ring below CRI's slots, clear of the banks; or, with
     * SPARE, the driver's spare memory whatever the banks leave. */
    if(KUI_TOY_CDDA_SPARE)CHECK(O.spare && O.frames == SPARE_FRAMES && O.ring == SPARE_AT);
    else CHECK(!full && !O.spare && O.frames == LARGEST && O.ring + RING(LARGEST) <= 0x1dfe00u && O.ring >= 0x170000u && !(O.ring & 31u));
    CHECK(get32(O.ring) == UINT32_C(0x4b434452) && get32(O.ring + RING(O.frames) - 4u) == UINT32_C(0x4b434452));
    CHECK(heard_frames > 80000u && !wrong_frames && !O.underruns && !O.restarts && !O.faults && !O.timeouts);
    /* (ADPCM: what the chip decodes is the play's audio, but for the frames
     * behind a leap of the test's pattern.) */
    CHECK(far_frames * 50u < heard_frames);
    /* Two heartbeats less than 2 ms apart: the second does nothing. */
    beat(14000u);
    const unsigned long work = stores + chip_reads + g2_reads;
    CHECK(work);
    beat(300u);
    CHECK(stores + chip_reads + g2_reads == work);
    /* The channels as the adapters' driver keyed them. */
    for(unsigned side = 0; side < 2u; ++side) {
        const uint32_t *r = reg[pair[side]], plane = O.ring + 32u + side * (PLANE(O.frames) + REPEAT);
        static const uint32_t rest[] = {0x1fu, 0x1fu, 0u, 0x4210u, 0u};
        CHECK(r[0] == (0x4200u | FORMAT | plane >> 16) && r[1] == (plane & 0xffffu) && !r[2] && r[3] == O.frames);
#if !KUI_TOY_CDDA_ADPCM
        /* Behind the plane, its first two frames once more. */
        CHECK(!memcmp(ram + plane, ram + plane + 2u * O.frames, 4u));
#endif
        CHECK(!memcmp(r + 4, rest, sizeof(rest)) && r[10] == 4u && !r[16] && !r[17]);
        for(unsigned i = 11; i < 16u; ++i)CHECK(r[i] == 0x1fffu);
        CHECK(r[9] == (side ? 0x0f0fu : 0x0f1fu));
    }
    /* Paused: keyed off, and the card is told so. Released: on from where
     * the drive stands. */
    D.state = KUI_TOY_CDDA_PAUSED;
    run(100u);
    CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_OFF && card_nones == 1u && !card.generation);
    const unsigned long quiet_stores = stores, quiet_reads = chip_reads;
    run(300u);
    CHECK(stores == quiet_stores && chip_reads == quiet_reads);
    D.base_counter = tcnt();
    D.base_offset = 400;
    D.state = KUI_TOY_CDDA_PLAYING;
    run(1000u);
    CHECK(sounding() && starts == 2u && heard_play.base == 1400u && !wrong_frames);
    /* To the end of its one pass: the last frames are played, then nothing. */
    run(40000u);
    CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.why && !wrong_frames && !O.underruns);
    CHECK(last_heard >= 2600u * 588u && last_heard < 2600u * 588u + 4096u);
    D.state = KUI_TOY_CDDA_ENDED;
    ++D.generation;
    run(100u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_OFF && silent() && !O.asked);
    printf("PASS a play on %s: placed at 0x%06x, %lu frames played, every one the play's; pause, release and the end\n",
        build == 0u ? "MANATEE 2.00.09" : build == 1u ? "MANATEE 1.01.3b" : "MANATEE 1.01.37", (unsigned)O.ring, heard_frames);
}
/* Tracks, a gap between them, a track the card does not hold, laps. */
static void pieces(void) {
    fresh();
    manatee2();
    play(3900u, 4300u, 0u, 0);        /* the end of track 2, the gap, the start of track 3, for ever */
    run(20000u);
#if KUI_TOY_CDDA_RETURN
    /* (Test 94: the count of silence's frames gives its place to RT.) */
    CHECK(sounding() && !wrong_frames && card_segments >= 4u && !O.underruns);
#else
    CHECK(sounding() && !wrong_frames && O.silence_frames >= 151u * 588u && card_segments >= 4u && !O.underruns);
#endif
    D.state = KUI_TOY_CDDA_IDLE;
    ++D.generation;
    run(100u);
    CHECK(silent());
    refuse_track = 4u;
    play(6900u, 7200u, 2u, 0);        /* into a track the card does not hold: silence in its place */
    run(9000u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.why && !wrong_frames && O.refusals >= 2u && silent());
    printf("PASS tracks, a gap, a track the card refuses and laps: %lu frames, every one the play's or silence\n", heard_frames);
}
/* The chip's clock off TMU0's: the console's quarter of a percent (Test 86)
 * and more, each way. The driver's count is the chip's own time, and the
 * ring's clock. */
static void drifting(int parts) {
    fresh();
    manatee1(false);
    ppm = parts;
    play(1000u, 9000u, 0u, 0);
    run(300000u);
    /* The two clocks as the output read them, for the report: the driver's
     * count of 4 ms of the chip's time, and TMU0's ticks beside it, each
     * true to one of the driver's ticks at either end. (Test 95, LEND: not
     * kept.) */
#if !KUI_TOY_CDDA_LEND
    CHECK(O.chip_ticks > 70000u && llabs((long long)O.tmu_ticks -
        (long long)O.chip_ticks * 3125 * 1000000 / (1000000 + parts)) < 2 * 3125 + 200);
#endif
    /* Five minutes, and the ring never begun again. */
    CHECK(sounding() && !wrong_frames && !O.underruns && !O.clock_faults && !O.restarts && starts == 1u);
    /* For the report: the least a look found the ring ahead of the chip
     * (never less than the margin: it did not run dry; and well below the
     * full ring it ends with: the least, not the last), and the longest
     * wait between two looks, which is how far the game's calls came
     * apart. (Test 95, LEND: neither kept.) */
#if !KUI_TOY_CDDA_LEND
    CHECK(O.lead_least >= 241u && O.lead_least < O.frames * 2u / 3u && O.gap_longest >= 9000u && O.gap_longest < 20000u);
#endif
#if KUI_TOY_CDDA_ADPCM
#if KUI_TOY_CDDA_SPARE
    /* The same in MANATEE 2's spare memory, the smallest ring there is. */
    fresh();
    manatee2();
    bank(0u, 0x18000u, 0x1e8000u);
    ppm = parts;
    play(1000u, 9000u, 0u, 0);
    run(300000u);
    CHECK(sounding() && O.spare && !wrong_frames && !O.underruns && !O.clock_faults && !O.restarts && starts == 1u);
#else
    /* And in the smallest ring of the table's, for eight minutes. */
    fresh();
    manatee1(false);
    bank(0u, 0x18000u, 0x200000u - 0x18000u - 20000u);
    ppm = parts;
    play(1000u, 9000u, 0u, 0);
    run(480000u);
    CHECK(sounding() && O.frames == sizes[2] && !wrong_frames && !O.underruns && !O.clock_faults && !O.restarts && starts == 1u);
#endif
#endif
    /* A chip that plays the frame at its loop end as well: a frame twice a
     * lap, and never one that is not the play's, for a minute. (16-bit
     * samples only: an ADPCM decoder would take a code twice, and the
     * console's chip plays the compressed ring as reckoned, Test 86. Such
     * a chip falls a frame a lap behind the count: the margin holds it for
     * about two minutes of the largest ring.) */
    if(parts > 0 && !KUI_TOY_CDDA_ADPCM) {
        fresh();
        manatee2();
        inclusive = true;
        play(1000u, 9000u, 0u, 0);
        run(60000u);
        CHECK(sounding() && !wrong_frames && !O.underruns && heard_frames > 2600000u);
    }
    /* A play of nearly two minutes to its end: its last frame is played
     * before the key-off. (A chip faster than the drive's clock, which is
     * TMU0's, comes to the play's end ahead of the drive. One slower by
     * more than what the ring holds would have its end cut by the drive's:
     * 180 parts in a million is held here.) */
    fresh();
    manatee2();
    ppm = parts < -180 ? -180 : parts;
    play(1000u, 9000u, 1u, 0);
    run(109000u);
    CHECK(silent() && !wrong_frames && last_heard + 1u >= (9000u - heard_play.base) * 588u && !O.restarts);
    printf("PASS the chip's clock %+d ppm from TMU0 over five minutes: every frame the play's and the ring never begun again; a play's last frame at %+d ppm\n",
        parts, parts < -180 ? -180 : parts);
}
/* The ring's clock is the driver's count, and TMU0 its witness. */
static void clocked(void) {
    /* A count that stands still is seen at the next look or the one after,
     * before the ring has run out: the ring begins again. Still standing,
     * each new ring is given up some ten milliseconds in, and the play at
     * the ninth. Nothing but the play is heard. */
    fresh();
    manatee2();
    bank(0u, 0x18000u, 0x100000u);
    ppm = 2450;
    play(1000u, 9000u, 0u, 0);
    run(20000u);
    CHECK(sounding() && !O.clock_faults && !O.restarts);
    count_frozen = driver_ticks();
    count_stuck = true;
    beat(4500u);
    beat(4500u);
    beat(4500u);
    CHECK(O.clock_faults == 1u && O.restarts == 1u && !O.underruns && !wrong_frames);
    run(3000u);
    CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_CLOCK && O.why_detail == 2u);
    CHECK(O.clock_faults == 9u && O.restarts == 8u && !O.underruns && !wrong_frames);
    /* The next play, with the count running again, plays. */
    count_stuck = false;
    play(2000u, 9000u, 0u, 0);
    run(5000u);
    CHECK(sounding() && O.clock_faults == 9u && !wrong_frames);
    /* A count that fell under a play (the driver began it again, and
     * everything else of the driver is as it was): the ring begins again,
     * once, and plays on. */
    const unsigned long begun = starts;
    tick_base += driver_ticks() / 2u;
    run(5000u);
    CHECK(sounding() && O.clock_faults == 10u && starts == begun + 1u && !O.underruns && !wrong_frames);
    /* A count that jumped ahead: the same. */
    tick_base -= 1000u;
    run(5000u);
    CHECK(sounding() && O.clock_faults == 11u && starts == begun + 2u && !O.underruns && !wrong_frames);
    /* And one that jumps two seconds ahead five minutes into a ring, where
     * that is less than a sixty-fourth of the ring's time: it is the time
     * since the count last moved that does not bear it out. */
    run(310000u);
    CHECK(sounding() && O.clock_faults == 11u && starts == begun + 2u && !O.underruns && !wrong_frames);
    tick_base -= 500u;
    run(5000u);
    CHECK(sounding() && O.clock_faults == 12u && starts == begun + 3u && !O.underruns && !wrong_frames);
    /* A count that is no count of the chip's time, a twentieth fast or
     * slow: TMU0 does not bear it out, and the play is given up. (What is
     * heard on the way is not held to the play.) */
    for(int way = -1; way <= 1; way += 2) {
        fresh();
        manatee1(false);
        strict = false;
        count_ppm = 50000 * way;
        play(1000u, 9000u, 0u, 0);
        run(30000u);
        CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_CLOCK && O.why_detail == 2u &&
            O.clock_faults == 9u);
    }
    printf("PASS the ring's clock: a count that stands still, fell or jumped begins the ring again before anything else is heard; one that is no clock is given up\n");
}
/* A game that calls once a frame of video, as the console's games do: 13,000
 * of TMU0's ticks from one call to the next, the chip a quarter of a percent
 * ahead of TMU0. The chip plays 2,947 bytes of the card's a frame. */
static void frames_of_video(unsigned count) {
    for(unsigned frame = 0; frame < count; ++frame)beat(13000u - (uint32_t)(now - beat_began));
}
static void framed(void) {
    /* The card hands on three kilobytes a heartbeat, and four: the ring
     * holds for a minute, every frame of video a heartbeat that uses the
     * bus, and never less ahead than the margin. The minute takes the play
     * out of one track, through the two seconds between tracks and into
     * the next: silence comes as fast as the chip plays it. (As ADPCM. The
     * build of 16-bit samples, which is not the one delivered, keeps its
     * slower silence and is held within the first track here.) */
    for(uint32_t most = 3072u; most <= 4096u; most += 1024u) {
        fresh();
        manatee1(false);
        ppm = 2450;
        card_most = most;
        play(1000u, 9000u, 0u, 0);
        frames_of_video(KUI_TOY_CDDA_ADPCM ? 3600u : 2000u);
        CHECK(sounding() && !wrong_frames && !O.underruns && !O.restarts && starts == 1u);
#if KUI_TOY_CDDA_LEND
        CHECK(O.heartbeats >= (KUI_TOY_CDDA_ADPCM ? 3590u : 1990u));
#else
        CHECK(O.heartbeats >= (KUI_TOY_CDDA_ADPCM ? 3590u : 1990u) && O.lead_least >= 241u && O.gap_longest < 13100u);
#endif
    }
    /* Two kilobytes a heartbeat, which was all KOF Dream Match 1999's
     * window let through under Test 86: the ring runs dry twice a second,
     * as it did on the console. */
    fresh();
    manatee1(false);
    ppm = 2450;
    card_most = 2048u;
    strict = false;
    play(1000u, 9000u, 0u, 0);
    frames_of_video(3600u);
#if KUI_TOY_CDDA_LEND
    CHECK(O.underruns >= 100u && O.underruns <= 140u && O.restarts == O.underruns);
#else
    CHECK(O.underruns >= 100u && O.underruns <= 140u && O.restarts == O.underruns && O.lead_least < 241u);
#endif
    printf("PASS a game that calls once a frame: three kilobytes a heartbeat hold the ring for a minute, two run it dry %u times\n",
        (unsigned)O.underruns);
}
/* A family is every build of it: each build of the corpus plays, on its
 * family's channels and in its family's spare memory, known by its version
 * bytes and its date. */
static void families(void) {
    for(unsigned i = 0; i < sizeof(builds) / sizeof(builds[0]); ++i) {
        const struct build *b = &builds[i];
        fresh();
        driver_of(b);
        if(!KUI_TOY_CDDA_SPARE)bank(0u, 0x18000u, 0x100000u);
        play(1000u, 9000u, 0u, 0);
        /* (A count taken by the wrong measure is a quarter of a percent
         * out. Taken for more frames than it is, the chip and the writer
         * meet within seconds; taken for fewer, as a later build's by the
         * first builds' measure, the chip gains on the writer by a ring
         * in two minutes.) */
        run(b->family == NAMIHEI ? 150000u : b->family == OLD ? 30000u : 1500u);
        CHECK(O.phase == KUI_TOY_CDDA_OUT_RUN && sounding() && O.keys == 1u && starts == 1u);
        CHECK(O.family == b->family && O.version == b->version && O.hash == b->hash);
        CHECK(O.channel[0] == pair[0] && O.channel[1] == pair[1]);
        if(KUI_TOY_CDDA_SPARE)CHECK(O.spare && O.frames == SPARE_FRAMES && O.ring == SPARE_AT);
        CHECK(heard_frames > 50000u && !wrong_frames && !O.underruns && !O.restarts && !O.faults && !O.timeouts && !O.clock_faults);
    }
    /* A build of the later measure is not taken by the first builds'. */
    fresh();
    manatee1(false);
    play(1000u, 9000u, 0u, 0);
    run(150000u);
    CHECK(sounding() && O.keys == 1u && !wrong_frames && !O.restarts);
    /* MANATEE 1 before 1.01.37 by its last two entries: one in use, the
     * play silent; the entry before them is the game's to use. */
    for(unsigned kind = 0; kind < 4u; ++kind) {
        fresh();
        driver_of(&builds[21]);
        if(kind < 2u)put32(0x12080u + 12u * (14u + kind) + 4u, 0x1234u);
        if(kind == 2u)put32(0x12080u + 12u * 15u + 8u, UINT32_C(0x00801f00));
        if(kind == 3u)put32(0x12080u + 12u * 13u + 4u, 0x1234u);
        play(1000u, 4000u, 1u, 0);
        run(500u);
        if(kind < 2u)CHECK(!stores && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 1u << kind);
        if(kind == 2u)CHECK(!stores && O.why == KUI_TOY_CDDA_OUT_WHY_PROOF);
        if(kind == 3u)CHECK(sounding() && !wrong_frames && O.channel[0] == 62u && O.channel[1] == 63u);
    }
    /* NAMIHEI by its stream ports 6 and 7: one playing, the play silent;
     * a record that does not name its channel proves nothing; port 5 is
     * the game's to use; and MANATEE 1's pool is not asked. */
    for(unsigned kind = 0; kind < 5u; ++kind) {
        fresh();
        driver_of(&builds[23]);
        if(kind < 2u)ram[0x11200u + 0x40u * (6u + kind)] = 1u;
        if(kind == 2u)put32(0x11200u + 0x40u * 7u + 8u, UINT32_C(0x00801f00));
        if(kind == 3u)ram[0x11200u + 0x40u * 5u] = 1u;
        if(kind == 4u)put32(0x12080u + 12u * 14u + 4u, 0x1234u), put32(0x12080u + 12u * 15u + 4u, 0x1234u);
        play(1000u, 4000u, 1u, 0);
        run(500u);
        if(kind < 2u)CHECK(!stores && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 1u << kind);
        if(kind == 2u)CHECK(!stores && O.why == KUI_TOY_CDDA_OUT_WHY_PROOF);
        if(kind > 2u)CHECK(sounding() && !wrong_frames && O.channel[0] == 62u && O.channel[1] == 63u && (!KUI_TOY_CDDA_SPARE || O.ring == 0x15000u));
    }
    printf("PASS every build of the four families plays: %u builds beside the three of the console, each known by its version bytes and its date; the first builds of MANATEE 1 by their count of 176 frames\n",
        (unsigned)(sizeof(builds) / sizeof(builds[0])));
}
/* Whatever is not proved leaves the chip alone. */
static void refused(void) {
    /* A driver that is not running; one whose date cannot be read as it
     * runs is another build of its family, and admitted (families()). */
    for(unsigned kind = 0; kind < 2u; ++kind) {
        fresh();
        manatee2();
        if(kind == 0u)put32(0xf8u, 0u);
        if(kind == 1u)arm_reset = 1u;
        play(1000u, 4000u, 1u, 0);
        run(500u);
        CHECK(!stores && O.phase == KUI_TOY_CDDA_OUT_SILENT && !card_calls &&
            O.why == (kind == 1u ? KUI_TOY_CDDA_OUT_WHY_ARM : KUI_TOY_CDDA_OUT_WHY_DRIVER));
    }
    /* Version bytes of no family given output, and a family's under
     * another's running mark or none. */
    static const struct { uint32_t version, state; } none[] = {
        {UINT32_C(0x00090003), EXEC},     /* 3.00.09 */
        {UINT32_C(0x003b0103), SEGA},     /* 3.01.3b and 0.01.3b: MANATEE 1's but for the first byte */
        {UINT32_C(0x003b0100), SEGA},
        {UINT32_C(0x00120003), SEGA},     /* and NAMIHEI's */
        {UINT32_C(0x01090002), EXEC},     /* a fourth byte */
        {UINT32_C(0x00090002), SEGA},     /* MANATEE 2 under MANATEE 1's mark */
        {UINT32_C(0x003b0101), EXEC},     /* and the other way */
        {UINT32_C(0x003b0101), 0u},
        {UINT32_C(0x003b0201), SEGA},     /* 1.02 */
        {UINT32_C(0x00365001), SEGA},     /* AUDIO64's 1.50 */
        {UINT32_C(0x002d0101), SEGA},     /* between 1.01.28 and 1.01.32: no such build was read */
        {UINT32_C(0x00310101), SEGA},
        {UINT32_C(0x00290101), SEGA},
        {UINT32_C(0x00280101), 0u},       /* from 1.01.28 on a driver that runs has its mark */
        {UINT32_C(0x00360101), 0u},
        {UINT32_C(0x00120001), 0u},       /* NAMIHEI without its mark, and under MANATEE 2's */
        {UINT32_C(0x00120001), EXEC}};
    for(unsigned kind = 0; kind < sizeof(none) / sizeof(none[0]); ++kind) {
        fresh();
        if(none[kind].version & 1u)manatee1(false);
        else manatee2();
        put32(0x20u, none[kind].version);
        put32(0xf8u, none[kind].state);
        play(1000u, 4000u, 1u, 0);
        run(500u);
        CHECK(!stores && O.phase == KUI_TOY_CDDA_OUT_SILENT && !card_calls && !O.family &&
            O.why == KUI_TOY_CDDA_OUT_WHY_DRIVER && O.seen_version == none[kind].version);
    }
    /* Records that do not prove the two channels; and a split of
     * MANATEE 2's that is proved and leaves no pair: one stream port, or
     * none (Bangai-O gives all 64 channels to one-shots; the stream ports'
     * base word is then not asked). */
    for(unsigned kind = 0; kind < 7u; ++kind) {
        fresh();
        if(kind != 3u)manatee2();
        else manatee1(false);
        if(kind == 0u)ram[0x12062u] = 1u, ram[0x12061u] = 15u, put32(0x12068u, UINT32_C(0x00801f80));
        if(kind == 1u)ram[0x12060u] = 47u;
        if(kind == 2u)put32(0x12068u, UINT32_C(0x00801800));
        if(kind == 3u)put32(0x12080u + 12u * 14u + 8u, UINT32_C(0x00801f80));
        if(kind == 4u)ram[0x12060u] = 0u, ram[0x12061u] = 64u, ram[0x12062u] = 0u, put32(0x12068u, 0u);
        if(kind == 5u)ram[0x12060u] = 0u, ram[0x12061u] = 63u, ram[0x12062u] = 0u;
        if(kind == 6u)ram[0x12060u] = 31u, ram[0x12061u] = 16u, ram[0x12062u] = 17u, put32(0x12068u, UINT32_C(0x00801780));
        play(1000u, 4000u, 1u, 0);
        run(500u);
        CHECK(!stores && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_PROOF);
        CHECK(O.why_detail == (kind == 0u || kind == 4u ? KUI_TOY_CDDA_OUT_PROOF_SPLIT : 0u));
    }
    /* A split with two stream ports is a pair: the top two channels. */
    fresh();
    manatee2();
    ram[0x12060u] = 0u, ram[0x12061u] = 62u, ram[0x12062u] = 2u;
    put32(0x12068u, UINT32_C(0x00801f00));
    play(1000u, 4000u, 1u, 0);
    run(500u);
    CHECK(sounding() && !wrong_frames && O.channel[0] == 62u && O.channel[1] == 63u);
    /* A channel the game uses at the start. */
    for(unsigned side = 0; side < 2u; ++side) {
        fresh();
        manatee1(true);
        put32(0x12080u + 12u * (13u + side) + 4u, 0x1234u);
        play(1000u, 4000u, 1u, 0);
        run(500u);
        CHECK(!stores && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 1u << side);
    }
    /* No room: the banks leave less than the smallest ring anywhere. */
    fresh();
    manatee2();
    bank(0u, 0x18000u, 0x1e8000u - 0x3000u);
    play(1000u, 4000u, 1u, 0);
    run(500u);
#if KUI_TOY_CDDA_SPARE
    /* (With SPARE that is no refusal: the driver's spare memory.) */
    CHECK(sounding() && O.spare && O.ring == SPARE_AT && !wrong_frames);
#else
    CHECK(!stores && O.why == KUI_TOY_CDDA_OUT_WHY_RING && O.why_detail == KUI_TOY_CDDA_OUT_RING_NONE);
#endif
    /* A pair the reading does not explain. */
    fresh();
    manatee2();
    bank(33u, 0x00800000u, 16u);
    play(1000u, 4000u, 1u, 0);
    run(500u);
#if KUI_TOY_CDDA_SPARE
    CHECK(sounding() && O.spare && O.ring == SPARE_AT && !wrong_frames);
#else
    CHECK(!stores && O.why == KUI_TOY_CDDA_OUT_WHY_RING && O.why_detail == KUI_TOY_CDDA_OUT_RING_PAIR + 33u);
#endif
    /* The timer out of its profile; SR.BL; a G2 DMA channel. */
    fresh();
    manatee2();
    tcr = 3u;
    play(1000u, 4000u, 1u, 0);
    run(300u);
    CHECK(!stores && !chip_reads && O.why == KUI_TOY_CDDA_OUT_WHY_CLOCK);
    for(unsigned kind = 0; kind < 2u; ++kind) {
        fresh();
        manatee2();
        play(1000u, 4000u, 1u, 0);
        if(kind)dma_start[3] = 1u;
        else dma_enable[1] = 1u;
        run(300u);
        CHECK(!stores && !chip_reads && O.skipped_dma > 10u);
    }
    fresh();
    manatee2();
    play(1000u, 4000u, 1u, 0);
    sr = REST | BL;
    run(300u);
    CHECK(!stores && !chip_reads && !g2_reads && O.skipped_bl > 10u);
    printf("PASS nothing is written for another driver, one not running, a held sound CPU, unproved records, a used channel, no room, no clock, a G2 transfer, SR.BL\n");
}
/* Where the ring goes. */
static void placing(void) {
#if KUI_TOY_CDDA_SPARE
    /* The driver's spare memory, whatever the table says. The game has the
     * driver start again, which clears its work memory: what lies there is
     * no longer the ring. The play takes the place again and begins there;
     * the ninth time in one play it is given up. */
    for(unsigned kind = 0; kind < 2u; ++kind) {
        fresh();
        if(kind)manatee2();
        else manatee1(false);
        bank(48u + 15u, 0x1fbfc0u, 0x4000u);
        play(1000u, 4000u, 1u, 0);
        run(1000u);
        CHECK(sounding() && O.spare && O.ring == SPARE_AT && O.frames == SPARE_FRAMES && !wrong_frames);
        /* (MANATEE 1 clears 0x13000..0x17FFF, MANATEE 2 0x12000..0x16FFF
         * and with it its split, which the game sets again.) */
        memset(ram + (kind ? 0x12000u : 0x13000u), 0, 0x5000u);
        if(kind)manatee2();
        tick_base += driver_ticks();
        strict = false;
        run(40u);
        CHECK(O.lost_guard == 1u && O.restarts == 1u);
        strict = true;
        const unsigned long wrong_spare = wrong_frames;
        run(1000u);
#if KUI_TOY_CDDA_LEND
        /* (Test 95, LEND: the places and the two clocks not kept.) */
        CHECK(sounding() && O.spare && O.ring == SPARE_AT && starts == 2u && wrong_frames == wrong_spare);
#else
        CHECK(sounding() && O.spare && O.ring == SPARE_AT && O.places == 2u && starts == 2u && wrong_frames == wrong_spare);
        /* (The driver's count began again with it, and the output's look
         * at the two clocks with the count.) */
        CHECK(O.chip_ticks > 200u && O.chip_ticks < 400u && llabs((long long)O.tmu_ticks - (long long)O.chip_ticks * 3125) < 2 * 3125 + 200);
#endif
        for(unsigned times = 2; times <= 9u; ++times) {
            CHECK(sounding());
            put32(O.ring + (times & 1u ? 0u : RING(O.frames) - 4u), 0u);
            strict = false;
            run(40u);
            strict = true;
            run(1000u);
            CHECK(O.lost_guard == times);
        }
        CHECK(silent() && O.why == KUI_TOY_CDDA_OUT_WHY_RING && O.why_detail == KUI_TOY_CDDA_OUT_RING_GUARD && O.restarts == 8u &&
            !O.placed);
        /* The next play takes the place again. */
        D.state = KUI_TOY_CDDA_IDLE;
        ++D.generation;
        run(100u);
        play(1000u, 4000u, 1u, 0);
        run(1000u);
#if KUI_TOY_CDDA_LEND
        CHECK(sounding() && O.spare && O.ring == SPARE_AT);
#else
        CHECK(sounding() && O.spare && O.ring == SPARE_AT && O.places == 10u);
#endif
    }
    printf("PASS the ring's place: the driver's spare memory; given up when a guard says so and taken again in the same play, eight times\n");
#else
    /* Banks up to CRI's slots: the ring in the slots' place while the table
     * names none of them. */
    fresh();
    manatee2();
    bank(0u, 0x18000u, 0x1dfe00u - 0x18000u);
    play(1000u, 4000u, 1u, 0);
    run(1000u);
    CHECK(sounding() && O.frames == LARGEST && O.ring == ((0x200000u - RING(LARGEST)) & ~31u) && !wrong_frames);
    /* CRI opens its first slot, which lies in it: no store there after the
     * table names it (the model refuses one), and the play begins again in
     * a place below the slot. */
    bank(48u + 15u, 0x1fbfc0u, 0x4000u);
    strict = false;
    run(40u);
    CHECK(O.lost_table == 1u && O.restarts == 1u);
    strict = true;
    const unsigned long wrong_slot = wrong_frames;
    run(1000u);
    CHECK(sounding() && O.frames == LARGEST && O.ring == ((0x1fbfc0u - RING(LARGEST)) & ~31u) && starts == 2u &&
        O.places == 2u && wrong_frames == wrong_slot);
    /* Less room: the smaller rings. */
    for(unsigned size = 1; size < 3u; ++size) {
        fresh();
        manatee1(false);
        const uint32_t room = size == 1u ? 40000u : 20000u;
        bank(0u, 0x18000u, 0x200000u - 0x18000u - room);
        play(1000u, 4000u, 1u, 0);
        run(3000u);
        CHECK(sounding() && O.frames == sizes[size] && O.ring >= 0x200000u - room && !wrong_frames && !O.underruns);
    }
    /* A guard line overwritten: what lies there is no longer ours. */
    fresh();
    manatee2();
    play(1000u, 4000u, 1u, 0);
    run(1000u);
    CHECK(sounding());
    put32(O.ring + 28u, 0u);
    strict = false;
    run(40u);
    CHECK(O.lost_guard == 1u && O.restarts == 1u);
    strict = true;
    const unsigned long wrong_guard = wrong_frames;
    run(1000u);
    CHECK(sounding() && O.places == 2u && get32(O.ring + 28u) == UINT32_C(0x4b434452) && wrong_frames == wrong_guard);
    /* The ninth time in one play it is given up. */
    for(unsigned times = 2; times <= 9u; ++times) {
        CHECK(sounding());
        put32(O.ring + (times & 1u ? 0u : RING(O.frames) - 4u), 0u);
        strict = false;
        run(40u);
        strict = true;
        run(1000u);
        CHECK(O.lost_guard == times);
    }
    CHECK(silent() && O.why == KUI_TOY_CDDA_OUT_WHY_RING && O.why_detail == KUI_TOY_CDDA_OUT_RING_GUARD && O.restarts == 8u && !O.placed);
    printf("PASS the ring's place: below CRI's slots first, among them when the table names none, smaller where room is short; given up when a pair or a guard says so\n");
#endif
}
/* The driver takes a channel, keys one off, changes its registers, changes itself. */
static void contested(void) {
    for(unsigned side = 0; side < 2u; ++side) {
        fresh();
        manatee2();
        play(1000u, 4000u, 1u, 0);
        run(1000u);
        CHECK(sounding());
        /* The game starts a stream on the port: its record says so first. */
        ram[0x13800u + 0x40u * (6u + side)] |= 1u;
        const unsigned long before = ring_stores;
        run(100u);
        /* Nothing more to that channel (the model refuses it), the other
         * keyed off, no more audio written. */
        CHECK(!voice[pair[!side]].active && ring_stores == before && O.takes == 1u &&
            O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 1u << side);
        CHECK(reg[pair[side]][0] & 0x4000u);
        /* A silent play is looked at every sixtieth of a second, no more. */
        beat(14000u);
        const unsigned long looked = chip_reads;
        beat(6000u);
        CHECK(chip_reads == looked);
        beat(7100u);
        CHECK(chip_reads > looked);
    }
    /* Another address on a channel with its record still free: the driver's. */
    fresh();
    manatee1(false);
    play(1000u, 4000u, 1u, 0);
    run(1000u);
    reg[pair[1]][0] = 0x4203u;
    strict = false;
    run(100u);
    CHECK(O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 8u && !voice[pair[0]].active && reg[pair[1]][0] == 0x4203u);
    /* A stop-all keys our channel off: the ring begins again; nine times in
     * one play is given up. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    for(unsigned times = 1; times <= 9u; ++times) {
        CHECK(sounding());
        reg[63][0] &= ~0x4000u;
        strict = false;                /* the right plane has stopped: the pair is no longer whole */
        strobe();
        run(60u);
        strict = true;
        run(1000u);
        CHECK(O.drops == times && !wrong_loud);
    }
    CHECK(silent() && O.why == KUI_TOY_CDDA_OUT_WHY_FLAP && O.restarts == 8u && starts == 9u);
    /* A command for the idle port rewrites its level: put back, and the
     * play goes on. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    reg[62][9] = 0x0000u;
    reg[63][8] = 0x1234u;
    run(40u);
    CHECK(reg[62][9] == 0x0f1fu && !reg[63][8] && O.fixes == 2u && sounding() && !O.restarts && !wrong_frames);
    /* Its pitch, or its loop's end: put back too, but the chip has moved
     * by then (here the right plane went back to its start early), so the
     * ring begins again; nine times in one play is given up. */
    for(unsigned times = 1; times <= 9u; ++times) {
        CHECK(sounding());
        if(times & 1u)reg[63][3] = 0x1000u;
        else reg[62][6] = 0x0800u;
        strict = false;
        run(40u);
        strict = true;
        CHECK(!reg[62][6] && reg[63][3] == O.frames && O.fixes == 2u + times && O.restarts == (times < 9u ? times : 8u));
        run(1000u);
    }
    /* (What the chip played between the driver's write and that heartbeat
     * was not the play's, and was heard.) */
    CHECK(silent() && O.why == KUI_TOY_CDDA_OUT_WHY_FLAP && O.restarts == 8u && starts == 9u);
    /* The driver is loaded again under the play: not one store more. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding());
    put32(0xf8u, 0u);
    frozen = true;
    strict = false;
    run(500u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_ID && !O.family && !O.placed);
    /* Another admitted build in its place is another driver all the same. */
    fresh();
    manatee1(false);
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding());
    manatee1(true);
    frozen = true;
    strict = false;
    run(500u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_ID);
    /* And so is a build of the same version bytes and another date. */
    fresh();
    driver_of(&builds[14]);
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding() && O.version == builds[14].version && O.hash == builds[14].hash);
    CHECK(builds[15].version == builds[14].version && builds[15].hash != builds[14].hash);
    driver_of(&builds[15]);
    frozen = true;
    strict = false;
    run(500u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_ID && !O.family && !O.placed);
    CHECK(O.seen_hash == builds[15].hash);
    /* And one of the same date and other version bytes (no two builds of
     * the corpus are so: the date is authored). */
    fresh();
    manatee1(false);
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding() && O.hash == 0x1c1fu);
    manatee1_build(UINT32_C(0x003f0101), "1998.12.0", 0x1c1fu);
    frozen = true;
    strict = false;
    run(500u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_ID && O.seen_hash == 0x1c1fu);
    /* A channel the driver left keyed on, its port free: keyed off before
     * the ring's key-on, so that both planes start together. */
    fresh();
    manatee2();
    reg[63][0] = 0x4012u;
    voice[63] = (struct voice){true, now, 0u, 0u, 127u, 0};
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding() && O.rekeys == 1u && !wrong_frames && O.keys == 1u);
    printf("PASS the driver's part: a taken channel is left alone, a dropped key begins the ring again (given up at the ninth), changed registers are put back and the ring begun again where the play was moved, a new driver ends every store\n");
}
/* The card does not keep up; the bus does not answer. */
static void starved(void) {
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding() && !O.underruns);
    /* The game reads: the card hands nothing on for longer than the ring
     * holds (the largest of 16-bit samples a third of a second, of ADPCM a
     * second and a half). */
    card_idle = true;
    strict = false;
    run(KUI_TOY_CDDA_ADPCM ? 2500u : 500u);
    CHECK(O.underruns >= 1u && !sounding());
    /* What was played past the audio was the ring's last lap or silence,
     * and the play begins again when the card is back. */
    card_idle = false;
    run(300u);
    strict = true;
    const unsigned long wrong_before = wrong_frames;
    run(2000u);
    CHECK(sounding() && wrong_frames == wrong_before && O.restarts >= 1u);
    /* Bytes that do not follow on from the last: not one of them is
     * played, and the ring begins again. */
    fresh();
    manatee1(false);
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    card_skips = true;
    run(1000u);
    CHECK(sounding() && !card_skips && O.restarts == 1u && !O.underruns && !wrong_frames);
    /* Dry in the ring's first lap: what is played past the audio is the
     * cleared ring, not what lay in sound memory. */
    fresh();
    manatee2();
    card_most = 2048u;
    play(1000u, 9000u, 0u, 0);
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_RUN; ++beats) {
        CHECK(beats < 200u);
        beat(4500u);
    }
    /* The card hands nothing on, and the next heartbeat comes a fifth of a
     * second later (in the driver's spare memory, where the ring holds
     * less than that, a seventh): the chip has run past the audio by then. */
    card_idle = true;
    strict = false;
    beat((KUI_TOY_CDDA_SPARE ? 150u : 200u) * (SECOND / 1000u));
    run(200u);
    CHECK(O.underruns == 1u && wrong_frames > 1000u && !wrong_nonzero && silent());
    /* A card slower than the music: begun again and again, never wrong
     * audio at the start of a ring. */
    fresh();
    manatee1(true);
    card_most = 512u;
    strict = false;
    play(1000u, 9000u, 0u, 0);
    run(5000u);
    CHECK(O.underruns >= 3u && card_low > 100u);
    /* A card that hands its bytes on in odd counts, a frame and a unit cut
     * anywhere and the next bytes at an odd address: every frame is the
     * play's all the same. */
    fresh();
    manatee1(false);
    card_chunk = 999u;
    play(1000u, 9000u, 0u, 0);
    run(20000u);
    CHECK(sounding() && !wrong_frames && !O.restarts && heard_frames > 800000u);
    /* And three bytes at a time, so that a unit is made whole by a count's
     * last byte. */
    card_chunk = 3u;
    card_ticks = 0u;
    run(3000u);
    CHECK(sounding() && !wrong_frames && !O.restarts && heard_frames > 930000u);
    /* Sound memory turns so slow under a play that a stretch's 3 ms run
     * out in the middle of a kilobyte's stores: the stores end there (no
     * access of the bus comes later than a burst behind the stretch's
     * time), the bytes that did not reach the ring start the play over,
     * and it is not keyed on again. The ring that began again could not
     * key its channels off in the same heartbeat, the stretch being over:
     * the next one does, before it primes anything. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding() && !O.timeouts && O.keys == 1u);
    store_ticks = 300u;
    strict = false;
    beat(4500u);
    CHECK(O.timeouts == 1u && O.restarts == 1u && O.keyed && sounding());
    beat(4500u);
    CHECK(!O.keyed && silent());
    run(2000u);
    CHECK(O.timeouts >= 3u && O.restarts >= 3u && O.keys == 1u && silent());
    /* The FIFO never empties: nothing is read or written, and it ends. */
    fresh();
    manatee2();
    fifo_stuck = true;
    play(1000u, 4000u, 1u, 0);
    run(200u);
    CHECK(!stores && !chip_reads && O.timeouts > 5u);
    /* One heartbeat waits 3 ms of TMU0 for it and no longer; with TMU0
     * standing still, 40,000 polls. */
    uint64_t began = now;
    beat(14000u);
    CHECK(now - began - 14000u <= 2344u + 8u && now - began - 14000u >= 2344u);
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding());
    fifo_stuck = true;
    timer_stopped_at = now;
    tstr = 0u;
    const unsigned long polled = fifo_polls;
    beat(14000u);
    CHECK(fifo_polls - polled == 40000u && O.why == KUI_TOY_CDDA_OUT_WHY_CLOCK);
    tstr = 1u;
    /* A torn word is read until two reads agree. */
    fresh();
    manatee2();
    torn_address = SOUND + 0x20u;
    torn_left = 5u;
    play(1000u, 4000u, 1u, 0);
    run(1000u);
    CHECK(sounding() && !torn_left && !wrong_frames);
    torn_address = 0u;
    printf("PASS a card that hands nothing on, a slow card, a bus that does not answer, a word being written\n");
}
/* VOLUME: the levels follow the CD mixers; without it, full level. */
static void volume(void) {
    fresh();
    manatee2();
    /* (The drivers' own pans: the first input hard right, the second hard
     * left.) */
    mixer[0] = 0x0a0fu;
    mixer[1] = 0x0a1fu;
    play(1000u, 9000u, 0u, 0);
    run(1000u);
#if KUI_TOY_CDDA_VOLUME
    CHECK(reg[62][9] == 0x0a1fu && reg[63][9] == 0x0a0fu);
    /* Test 89: where the game has the two inputs on opposite sides, each
     * plane takes its input's pan (the first input is the disc's right).
     * KOF Dream Match 1999's, half way out; Tetsuman Menkyokaiden's, the
     * same and crossed; and one side nearly in the middle. */
    static const uint16_t sided[][4] = {{0x0f08u, 0x0f17u, 0x0f17u, 0x0f08u}, {0x0f17u, 0x0f08u, 0x0f08u, 0x0f17u},
        {0x0911u, 0x0c0eu, 0x0c0eu, 0x0c11u}};
    for(unsigned i = 0; i < 3u; ++i) {
        mixer[0] = sided[i][0];
        mixer[1] = sided[i][1];
        run(100u);
        CHECK(reg[62][9] == sided[i][2] && reg[63][9] == sided[i][3] && !O.fixes && sounding() && !wrong_frames);
    }
    /* Not on opposite sides: both in the middle (Mr. Driller's 0F00 and
     * 0F00), one in the middle of either kind, both on one side. The
     * planes keep their own sides. */
    static const uint16_t unsided[][2] = {{0x0f00u, 0x0f00u}, {0x0f10u, 0x0f0cu}, {0x0f14u, 0x0f00u}, {0x0f10u, 0x0f00u},
        {0x0f18u, 0x0f1cu}, {0x0f03u, 0x0f0fu}};
    for(unsigned i = 0; i < 6u; ++i) {
        mixer[0] = unsided[i][0];
        mixer[1] = unsided[i][1];
        run(100u);
        CHECK(reg[62][9] == 0x0f1fu && reg[63][9] == 0x0f0fu && !O.fixes);
    }
    /* One level for both planes, the larger of the two; the registers'
     * pans and other bits are not the planes'. As POD SpeedZone had them
     * on the console: */
    mixer[0] = 0x0a00u;
    mixer[1] = 0u;
    run(100u);
    CHECK(reg[62][9] == 0x0a1fu && reg[63][9] == 0x0a0fu && !O.fixes);
    mixer[0] = 0xf005u;
    mixer[1] = 0x030fu;
    run(100u);
    CHECK(reg[62][9] == 0x031fu && reg[63][9] == 0x030fu && !O.fixes && O.mixer[0] == 0xf005u);
    /* No level in either: silence. */
    mixer[0] = 0x001fu;
    mixer[1] = 0x000fu;
    run(100u);
    CHECK(!reg[62][9] && !reg[63][9]);
    /* Mixers that read nothing: MANATEE 2's own level bytes after eight
     * heartbeats, silence until then and where they are zero. */
    mute_readback = true;
    put32(0x12470u, UINT32_C(0x00400040));
    beat(14000u);
    CHECK(!reg[62][9] && !reg[63][9]);
    run(300u);
#if KUI_TOY_CDDA_LEND
    /* (Test 95, LEND: MANATEE 2's own level bytes not kept at all.) */
    CHECK(reg[62][9] == 0x0f1fu && reg[63][9] == 0x0f0fu && O.fallbacks);
#elif KUI_TOY_CDDA_RETURN
    CHECK(reg[62][9] == 0x0f1fu && reg[63][9] == 0x0f0fu && O.fallbacks && !O.shadow);
#else
    CHECK(reg[62][9] == 0x0f1fu && reg[63][9] == 0x0f0fu && O.fallbacks && O.shadow == UINT32_C(0x00400040));
#endif
    /* One of the two bytes is enough; none is silence. */
    put32(0x12470u, UINT32_C(0x00400000));
    run(100u);
    CHECK(reg[62][9] == 0x0f1fu && reg[63][9] == 0x0f0fu);
    put32(0x12470u, UINT32_C(0x00000040));
    run(100u);
    CHECK(reg[62][9] == 0x0f1fu && reg[63][9] == 0x0f0fu);
    put32(0x12470u, UINT32_C(0x1f001f00));
    run(100u);
    CHECK(!reg[62][9] && !reg[63][9]);
    /* MANATEE 1 keeps no such bytes: silence. */
    fresh();
    manatee1(false);
    put32(0x12470u, UINT32_C(0x00400040));
    mute_readback = true;
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding() && !reg[61][9] && !reg[62][9] && !loud_frames);
    printf("PASS VOLUME: both planes at the larger of the CD mixers' two levels; each with its input's pan where the game has the inputs on opposite sides, on its own side where not; MANATEE 2's level bytes where the mixers read nothing\n");
#else
    CHECK(reg[62][9] == 0x0f1fu && reg[63][9] == 0x0f0fu);
    mixer[0] = mixer[1] = 0u;
    run(100u);
    CHECK(reg[62][9] == 0x0f1fu && reg[63][9] == 0x0f0fu);
    printf("PASS without VOLUME: full level, hard left and right, whatever the mixers say\n");
#endif
}
/* The terminal report, another play, the clock lost in play. */
static void endings(void) {
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding());
    const unsigned long calls = card_calls;
    since_empty = 8u;
    kui_toy_cdda_output_terminal();
    CHECK(silent() && !O.keyed && sr == REST && card_calls == calls && !reg[62][9] && !reg[63][9]);
    /* (The levels the planes played at are kept for the report.) */
#if KUI_TOY_CDDA_LEND
    /* (Test 95, LEND: no place for them.) */
    CHECK(!O.level_set[0] && !O.level_set[1]);
#elif KUI_TOY_CDDA_RETURN
    CHECK(!O.level_last[0] && !O.level_last[1] && !O.level_set[0] && !O.level_set[1]);
#else
    CHECK(O.level_last[0] == 0x0f1fu && O.level_last[1] == 0x0f0fu && !O.level_set[0] && !O.level_set[1]);
#endif
    /* A channel that names another address by then is the driver's: it is
     * left as it is, and the other keyed off. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    reg[63][0] = 0x4203u;
    reg[63][9] = 0x0a05u;
    strict = false;
    since_empty = 8u;
    kui_toy_cdda_output_terminal();
    CHECK(!voice[62].active && voice[63].active && reg[63][0] == 0x4203u && reg[63][9] == 0x0a05u && !reg[62][9] && !O.keyed);
    /* Less of the worker's stack below the caller than the output needs:
     * nothing is done, at a heartbeat or at the terminal, and it is counted. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    CHECK(sounding() && !O.skipped_stack);
    stack_room = KUI_TOY_CDDA_OUTPUT_STACK - 4u;
    const unsigned long held_stores = stores, held_reads = chip_reads + g2_reads;
    beat(14000u);
    since_empty = 8u;
    kui_toy_cdda_output_terminal();
    CHECK(sounding() && stores == held_stores && chip_reads + g2_reads == held_reads && O.skipped_stack == 1u);
    stack_room = KUI_TOY_CDDA_OUTPUT_STACK;
    beat(14000u);
    CHECK(chip_reads + g2_reads > held_reads && O.skipped_stack == 1u);
    stack_room = 2048u;
    /* With SR.BL set there, nothing is touched. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    sr = REST | BL;
    const unsigned long before = stores, reads = chip_reads, beats = O.heartbeats;
    kui_toy_cdda_output_terminal();
    CHECK(sounding() && stores == before && chip_reads == reads && O.skipped_bl == 1u && O.heartbeats == beats);
    sr = REST;
    /* Another play begins: the first one's ring ends, the new one's begins
     * at its own place. */
    play(4151u, 7000u, 1u, 20);
    run(1000u);
    CHECK(sounding() && starts >= 2u && heard_play.base >= 4171u && heard_play.base < 4260u && !wrong_frames);
    /* The timer leaves its profile: keyed off, and no play followed. */
    tstr = 0u;
    run(100u);
    CHECK(silent() && O.why == KUI_TOY_CDDA_OUT_WHY_CLOCK);
    tstr = 1u;
    /* The drive's play ends (the game asks, and the player sees its last
     * sector passed) while the ring still holds its last frames: they are
     * played to the end, then nothing. */
    fresh();
    manatee2();
    play(1000u, 1300u, 1u, 0);
    run(3950u);
    CHECK(sounding() && O.finished);
    D.state = KUI_TOY_CDDA_ENDED;
    ++D.generation;
    run(1000u);
    CHECK(silent() && !wrong_frames && !cut_frames && last_heard + 1u >= (1300u - heard_play.base) * 588u &&
        heard_play.base < 1020u && O.phase == KUI_TOY_CDDA_OUT_OFF);
    /* The same where the ring began late and is small, so that the drive
     * ends before the last sectors are asked for: what is in the ring is
     * the play's last, and the card is not asked again. */
    fresh();
    manatee2();
    /* (A ring of less than a fifth of a second of 16-bit samples, begun a
     * quarter of a second late; of ADPCM, a third of a second and four
     * fifths.) */
    bank(0u, 0x18000u, 0x200000u - 0x18000u - (KUI_TOY_CDDA_ADPCM ? 20000u : 40000u));
    card_most = KUI_TOY_CDDA_ADPCM ? 100u : 300u;
    play(1000u, 1300u, 1u, 0);
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_RUN; ++beats) {
        CHECK(beats < 400u);
        beat(4500u);
    }
    card_most = 8192u;
    CHECK(O.frames == (KUI_TOY_CDDA_SPARE ? SPARE_FRAMES : sizes[KUI_TOY_CDDA_ADPCM ? 2 : 1]) && heard_play.base < 1010u);
    /* (Since Test 89 the play is held while its ring primes, and ends with
     * its music: the game is given the end by hand half a second before
     * that, with the last sectors not yet asked for.) */
    CHECK(!D.hold);
    while((uint32_t)(D.base_counter - tcnt()) < 3500u * (SECOND / 1000u))beat(4500u);
    CHECK(sounding() && !O.finished && !O.underruns);
    D.state = KUI_TOY_CDDA_ENDED;
    ++D.generation;
    const unsigned long asked = card_calls - card_nones;
    run(1000u);
    CHECK(silent() && !wrong_frames && cut_frames && card_calls - card_nones == asked && O.phase == KUI_TOY_CDDA_OUT_OFF);
    /* A play that is over by the drive's clock before the output looks. */
    fresh();
    manatee2();
    play(1000u, 1100u, 1u, 0);
    now += 3u * SECOND;
    run(300u);
    CHECK(!key_ons && O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.why && !ring_stores);
    printf("PASS the terminal key-off, a new play over an old one, a lost clock, a play already over\n");
}
/* A play's last frames, whatever the driver's count stands at when the
 * channels are keyed on and when the play ends. The count is true to one
 * count either way, so the chip may be a count short of what it says: a
 * play is keyed off only when the count stands a count and the edge beyond
 * its last frame. Short plays, each begun a third of a millisecond later
 * than the one before: every phase of a count at key-on, and of a
 * heartbeat's look at the end. */
static void last_frames(void) {
    unsigned long least = ~0ul, most = 0ul;
    for(unsigned shift = 0; shift < 150u; ++shift) {
        fresh();
        if(shift & 1u)manatee1(false);
        else manatee2();
        now += 261u * shift;
        play(1000u, 1040u, 1u, 0);
        for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_SILENT; ++beats) {
            CHECK(beats < 1000u);
            beat(2000u + 7u * shift);
        }
        const uint64_t frames = (uint64_t)(1040u - heard_play.base) * 588u;
        CHECK(silent() && !O.why && !wrong_frames && !cut_frames && !O.underruns && !O.clock_faults && key_ons == 2u &&
            heard_play.base < 1010u);
        /* Every frame of the play, and no more than the margin, a count and
         * a look's wait of silence behind it. */
        CHECK(last_heard + 1u >= frames && last_heard + 1u < frames + 1500u);
        const unsigned long over = (unsigned long)(last_heard + 1u - frames);
        if(over < least)least = over;
        if(over > most)most = over;
    }
    printf("PASS a play's last frames at 150 phases of the driver's count and of the heartbeats: every one played, and "
        "%lu to %lu frames of silence behind them before the key-off\n", least, most);
}

/* Test 89: the drive keeps the sound chip's time. How far the drive's
 * position, as the game would read it, stands from the frame the chip
 * plays: the play is held while its ring primes, so the two begin
 * together, to a sector, and from then on they keep their distance. By
 * TMU0's own measure of a sector the drive fell behind the music by a
 * quarter of a percent: 6,600 frames in a minute. */
static int64_t drive_ahead(void) {
    uint32_t sector = 0u, passes = 0u;
    CHECK(oracle(tcnt(), &sector, &passes) && sounding());
    return (int64_t)(sector - heard_play.base) * 588 - (int64_t)voice[pair[0]].consumed;
}
static void aligned(void) {
    for(unsigned build = 0; build < 2u; ++build) {
        fresh();
        if(build)manatee1(false);
        else manatee2();
        timers_rest = build != 0u;
        timer_c_counts = !build;
        play(1000u, 9000u, 0u, 0);
        run(2000u);
        const int64_t early = drive_ahead();
        CHECK(early > -1200 && early < 1200);
#if KUI_TOY_CDDA_AUDIO64
        /* (Test 93: the output with AUDIO64 leaves Test 89's read-only
         * study of the timers out, its question answered by Test 90: it
         * reads neither.) */
        CHECK(!timer_reads);
#else
        /* Timers B and C as read, each with control bits above its count
         * that are not the count's: B's count seen to change in every bit
         * by now and C's in its lowest two, or (the second build here)
         * both at rest, C at 0x33. Nothing was stored for either: the model
         * takes no store outside the ring and the two channels. */
        CHECK(O.timed && (O.timers >> 8 & 0xfcu) == 0x30u && (O.timers & 255u) == (build ? 0u : 3u));
        CHECK(!build || (O.timers >> 8 & 255u) == 0x33u);
        CHECK((O.timers >> 16 & 255u) == (build ? 0u : 255u) && (!build || !(O.timers >> 24)));
#endif
        /* (The least lead: of the whole play, and of the looks a second
         * and more into the ring, which a play's start does not reach.) */
#if KUI_TOY_CDDA_LEND
        CHECK(KUI_TOY_CDDA_RESERVE || (O.lead_run > 2000u && O.lead_run < O.frames));
#else
        CHECK(O.lead_least < 6000u && O.lead_run > O.lead_least + 2000u && O.lead_run < O.frames);
#endif
        run(60000u);
        const int64_t late = drive_ahead();
        CHECK(O.keys == 1u && !O.restarts && !wrong_frames);
        /* (A sector is 588 frames, and the drive's position a whole one.) */
        CHECK(late - early < 900 && early - late < 900);
    }
    printf("PASS the drive on the chip's clock: a minute into a play its position stands where it stood from the music two seconds in, to a sector\n");
}
/* Test 89: a play that is not repeated ends for the game when its music
 * does. The model ends the play as the player's lap() does, by the drive's
 * own clock, and the game plays another track at its next call: the ring
 * of the first is keyed off there. The card hands nothing on for the
 * play's first fifth of a second, as behind a load: without the hold the
 * drive ran on through it, and that much of the play's end was never
 * heard. */
static void ends_together(void) {
    /* A ring given up while its play is held (the driver is gone) lets the
     * play go on. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    card_idle = true;
    /* (A large ring in a place of the table's takes a while to clear.) */
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME; ++beats) {
        CHECK(beats < 400u);
        beat(5000u);
    }
    run(100u);
    CHECK(D.hold && O.phase == KUI_TOY_CDDA_OUT_PRIME);
    put32(0xf8u, 0u);
    run(100u);
    CHECK(!D.hold && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_ID && releases == 1u);
    /* A play stands a second at most. Behind a card that hands nothing on
     * for three seconds (a load), the play goes on at its second's end by
     * itself; the ring is keyed on where the play was held, two seconds
     * behind it, as a ring was before there was a hold. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    card_idle = true;
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME; ++beats) {
        CHECK(beats < 400u);
        beat(5000u);
    }
    const uint32_t stood = held_sector, held_tick = tcnt();
    uint32_t sector = 0u, passes = 0u;
    while(held_tick - tcnt() < SECOND - 20000u)beat(5000u);
    CHECK(D.hold && oracle(tcnt(), &sector, &passes) && sector == stood && !holds_over);
    while(held_tick - tcnt() < 3u * SECOND)beat(5000u);
    CHECK(!D.hold && holds_over == 1u && !releases && O.phase == KUI_TOY_CDDA_OUT_PRIME && !O.why);
    CHECK(oracle(tcnt(), &sector, &passes) && sector >= stood + 148u && sector <= stood + 152u);
    card_idle = false;
    run(2000u);
    CHECK(sounding() && O.keys == 1u && !O.restarts && !wrong_frames && holds == 1u && !releases && !D.held_open);
    CHECK(heard_play.base == stood);
    const int64_t behind = drive_ahead();
    CHECK(behind > 2 * 44100 - 3000 && behind < 2 * 44100 + 3000);
    /* A play of five seconds, played once, is over for the game six
     * seconds on though nothing was ever handed on (by the drive's own
     * measure of a second, a quarter of a percent short of TMU0's). */
    fresh();
    manatee2();
    play(1000u, 1000u + 75u * 5u, 1u, 0);
    card_idle = true;
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME; ++beats) {
        CHECK(beats < 400u);
        beat(5000u);
    }
    const uint32_t from = tcnt();
    while(from - tcnt() < 6u * SECOND + SECOND / 20u) {
        beat(5000u);
        CHECK(oracle(tcnt(), &sector, &passes) || from - tcnt() > 5u * SECOND + SECOND / 2u);
    }
    CHECK(!oracle(tcnt(), &sector, &passes) && !D.hold && holds_over == 1u);
    /* The player ends it at its next visit, and the output gives up the
     * ring it was still priming: nothing is keyed on for a play that is
     * over. */
    CHECK(O.phase == KUI_TOY_CDDA_OUT_PRIME && holds == 1u);
    D.state = KUI_TOY_CDDA_ENDED;
    ++D.generation;
    card_idle = false;
    run(500u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_OFF && !O.keys && !sounding() && !O.why && holds == 1u);
    /* A ring given up before it sounded (the card left a frame out) and
     * taken up again is the same second's: the play is held again within
     * it, and not once it is spent. */
    for(unsigned spent = 0; spent < 2u; ++spent) {
        fresh();
        manatee2();
        play(1000u, 9000u, 0u, 0);
        card_idle = true;
        for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME; ++beats) {
            CHECK(beats < 400u);
            beat(5000u);
        }
        const uint32_t opened = D.held_at, first = held_sector;
        CHECK(D.hold && D.held_open && holds == 1u);
        while(opened - tcnt() < (spent ? SECOND + SECOND / 5u : SECOND / 3u))beat(5000u);
        CHECK(O.phase == KUI_TOY_CDDA_OUT_PRIME && !D.hold == (spent != 0u) && holds_over == spent);
        card_idle = false;
        card_skips = true;
        for(unsigned beats = 0; !O.restarts; ++beats) {
            CHECK(beats < 400u);
            beat(5000u);
        }
        CHECK(!card_skips && O.restarts == 1u && !O.keys && D.held_open && D.held_at == opened);
        /* (At every heartbeat on the way a group of the play's becomes
         * whole just behind the heartbeat's own count: the player's visit
         * for the hold then leaves the base beyond that count, and a play
         * that is not held must not be reckoned from the two.) */
        for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME && O.phase != KUI_TOY_CDDA_OUT_RUN; ++beats) {
            CHECK(beats < 400u);
            edge_soon = true;
            beat(5000u);
        }
        edge_soon = false;
        CHECK(holds == (spent ? 1u : 2u) && holds_refused == spent && D.held_at == opened);
        run(2000u);
        CHECK(sounding() && O.keys == 1u && O.restarts == 1u && !wrong_frames && !D.hold && !D.held_open);
        const int64_t ahead = drive_ahead();
        /* (Held again, the play began with its ring; not held, it runs on
         * while the ring is primed, as before there was a hold: here the
         * card hands on at once.) */
        /* (The groups made whole on the way set the play back up to three
         * sectors a heartbeat.) */
        if(spent)CHECK(heard_play.base + 60u > first && heard_play.base < first + 40u && ahead > -1200 && ahead < 22050);
        else CHECK(heard_play.base + 60u > first && heard_play.base < first + 6u && ahead > -1200 && ahead < 1200);
    }
    /* A play that its hold finds over (the player brings it up to now
     * first) is not begun. */
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    over_at_hold = true;
    for(unsigned beats = 0; beats < 400u; ++beats) {
        CHECK(O.phase != KUI_TOY_CDDA_OUT_PRIME && O.phase != KUI_TOY_CDDA_OUT_RUN && !sounding());
        beat(5000u);
    }
    CHECK(!over_at_hold && D.state == KUI_TOY_CDDA_ENDED && !O.keys && !O.why && !holds);
    for(unsigned build = 0; build < 2u; ++build) {
        fresh();
        if(build)manatee1(false);
        else manatee2();
        play(1000u, 1000u + 75u * 40u, 1u, 0);
        card_idle = true;
        for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME; ++beats) {
            CHECK(beats < 400u);
            beat(5000u);
        }
        run(200u);
        card_idle = false;
        CHECK(D.hold && holds == 1u && !releases && !sounding());
        for(unsigned beats = 0; oracle(tcnt(), &sector, &passes); ++beats) {
            CHECK(beats < 20000u);
            beat(4000u);
        }
        CHECK(sounding() && !D.hold && releases == 1u && O.keys == 1u && !O.restarts && !wrong_frames);
        const uint64_t frames = (uint64_t)(1000u + 75u * 40u - heard_play.base) * 588u;
        D.state = KUI_TOY_CDDA_ENDED;
        ++D.generation;
        beat(4000u);
        play(4151u, 7000u, 0u, 0);
        for(unsigned beats = 0; key_offs < 2u; ++beats) {
            CHECK(beats < 100u);
            beat(4000u);
        }
        /* Of the first play: every frame but the last heartbeats' worth,
         * and none beyond its end but that. */
        const uint64_t heard = voice[pair[0]].consumed;
        /* (The play runs on while a ring takes its place and is cleared: a few sectors where the ring is large.) */
        CHECK(heard_play.base < 1040u && heard + 1500u > frames && heard < frames + 1500u && !wrong_frames);
    }
    printf("PASS a play held while its ring primes: 40 s played once end for the game and for the ear together, to 1,500 frames, behind a card that held the start back a fifth of a second\n");
}
/* Test 89: L2, the least lead of the looks a second and more into their
 * ring. A dip before that is LD's alone; one after it is kept as the
 * least through what follows, through a ring begun again too; and a play
 * that ends by itself, whose ring runs out as it should, leaves it be. */
static void leads(void) {
    fresh();
    manatee1(false);
    play(1000u, 9000u, 0u, 0);
    run(500u);
    card_idle = true;
    run(150u);
    card_idle = false;
    run(1500u);
#if KUI_TOY_CDDA_LEND
    /* (Test 95, LEND: LD's least of every look is not kept: the test's own
     * account of it stands in, which is no less than the output's.) */
    const uint32_t early = lead_seen;
#else
    const uint32_t early = O.lead_least;
#endif
    CHECK(early < 7000u && O.lead_run > early + 2000u && !O.underruns);
    card_idle = true;
    run(200u);
    card_idle = false;
    run(300u);
    const uint32_t dip = O.lead_run;
#if KUI_TOY_CDDA_LEND
    CHECK(dip < early && dip > 400u && !O.underruns);
#else
    CHECK(dip < early && dip > 400u && O.lead_least == dip && !O.underruns);
#endif
    run(2000u);
    CHECK(O.lead_run == dip && O.keys == 1u);
    /* The driver keys a channel off: the ring begins again, L2 does not. */
    reg[pair[1]][0] &= ~0x4000u;
    strict = false;
    strobe();
    run(60u);
    strict = true;
    run(2500u);
    CHECK(O.drops == 1u && O.keys == 2u && sounding() && O.lead_run == dip && !wrong_loud);
    /* A play that ends by itself. */
    fresh();
    manatee2();
    play(1000u, 1000u + 75u * 3u, 1u, 0);
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_SILENT; ++beats) {
        CHECK(beats < 2000u);
        beat(4000u);
    }
    CHECK(silent() && !O.underruns && !wrong_frames && O.lead_run > 3000u && O.lead_run != UINT32_MAX);
    printf("PASS L2: the least lead of the looks a second into their ring, kept through a ring begun again, and not a play's start or its end\n");
}
#if KUI_TOY_CDDA_AUDIO64
/* ---- Test 93: AUDIO64 ---- */
#define RUN_ROOM (12160u - 2048u - 241u - 64u)   /* the most a look leaves the ring ahead of the chip */
/* A minute and more of a ring that runs, a heartbeat at a time: after every
 * heartbeat that looked, the writer is no further ahead of the chip than
 * the ring less its room for TMU0's drift. */
static void audio64_run(uint32_t milliseconds) {
    static uint32_t seed = 54321u;
    for(uint64_t until = now + (uint64_t)milliseconds * SECOND / 1000u; now < until;) {
        seed = seed * 1103515245u + 12345u;
        const uint32_t pick = seed >> 16 & 15u;
        beat(pick == 0u ? 300u : pick == 1u ? 9000u : 4000u + (seed >> 20 & 1023u));
        if(O.phase == KUI_TOY_CDDA_OUT_RUN && !O.finished)CHECK(O.written - O.played <= RUN_ROOM + 8u);
    }
}
/* Every build of the corpus: each standalone build plays on channels 62
 * and 63, in 0xD040..0xFFFF, by TMU0 corrected, whatever its count does;
 * each hybrid is refused, its own reason given, and nothing is written. */
static void audio64_builds(void) {
    for(unsigned i = 0; i < sizeof(audio64s) / sizeof(audio64s[0]); ++i) {
        const struct audio64 *a = &audio64s[i];
        fresh();
        audio64_of(a);
        ppm = 2489;
        play(1000u, 9000u, 0u, 0);
        audio64_run(a->hybrid ? 2000u : 20000u);
        if(a->hybrid) {
            CHECK(!stores && !register_stores && !card_calls && O.phase == KUI_TOY_CDDA_OUT_SILENT &&
                O.why == KUI_TOY_CDDA_OUT_WHY_PROOF && O.why_detail == KUI_TOY_CDDA_OUT_PROOF_HYBRID);
            CHECK(O.seen_version == a->version && O.seen_hash == a->hash);
            continue;
        }
        CHECK(O.phase == KUI_TOY_CDDA_OUT_RUN && sounding() && O.keys == 1u && starts == 1u);
        CHECK(O.family == AUDIO64 && O.version == a->version && O.hash == a->hash);
        CHECK(O.channel[0] == 62u && O.channel[1] == 63u);
        CHECK(O.spare && O.ring == 0xd040u && O.frames == 12160u && O.ring + RING(O.frames) == 0x10000u);
        CHECK(get32(0xd040u) == UINT32_C(0x4b434452) && get32(0xfffcu) == UINT32_C(0x4b434452));
        CHECK(heard_frames > 800000u && !wrong_frames && !O.underruns && !O.restarts && !O.faults && !O.timeouts &&
            !O.clock_faults && !O.takes && !O.drops);
        CHECK(KUI_TOY_CDDA_RESERVE || (O.lead_run != UINT32_MAX && O.lead_run > 3000u && O.lead_run <= RUN_ROOM + 8u));
        /* (For the report: 0x18C, read only, beside TMU0. Where the driver
         * asks for timer A's interrupt, one for 44 frames: 779.5 ticks of
         * TMU0's a count, less the chip's lead on TMU0; where it asks for
         * none, it stands. Test 95, LEND: not kept.) */
#if !KUI_TOY_CDDA_LEND
        if(a->counts)CHECK(O.chip_ticks > 19000u && O.chip_ticks < 21000u &&
            llabs((long long)O.tmu_ticks - (long long)O.chip_ticks * 779483 / 1000 * 1000000 / (1000000 + ppm)) < 2000);
        else CHECK(!O.chip_ticks && O.tmu_ticks > 15000000u);
#endif
    }
    /* Version bytes of no build the corpus holds: AUDIO64 1.80h and 1.90a,
     * and ARMCOM's 1.69, whose layout is the hybrids'. */
    static const uint32_t none[] = {UINT32_C(0x00685001), UINT32_C(0x00605001), UINT32_C(0x00615a01),
        UINT32_C(0x00695a01), UINT32_C(0x00096001), UINT32_C(0x00645002), UINT32_C(0x01645001)};
    for(unsigned kind = 0; kind < sizeof(none) / sizeof(none[0]); ++kind) {
        fresh();
        toy_audio64();
        put32(0x20u, none[kind]);
        play(1000u, 4000u, 1u, 0);
        run(500u);
        CHECK(!stores && !card_calls && O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.family &&
            O.why == KUI_TOY_CDDA_OUT_WHY_DRIVER && O.seen_version == none[kind]);
    }
    /* Records that prove nothing: the table's word unaligned, below the
     * header's end, at or above the driver's work areas (each with the
     * ports' base word before it, so that only its place refuses it); the
     * ports' base word not written (a start-up that has not run), or
     * another. */
    for(unsigned kind = 0; kind < 6u; ++kind) {
        fresh();
        toy_audio64();
        if(kind == 0u)put32(0xe0u, 0x1469u);
        if(kind == 1u)put32(0xe0u, 0x100u), put32(0xfcu, UINT32_C(0x00800000));
        if(kind == 2u)put32(0xe0u, 0xb000u), put32(0xaffcu, UINT32_C(0x00800000));
        if(kind == 3u)put32(0x1464u, 0u);
        if(kind == 4u)put32(0x1464u, UINT32_C(0x00801c00));
        if(kind == 5u)put32(0xe0u, 0u);
        play(1000u, 4000u, 1u, 0);
        run(500u);
        CHECK(!stores && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_PROOF && !O.why_detail);
    }
    /* Game calls 2.2 ms apart: a heartbeat only as the ring has room for a
     * kilobyte more below its room for drift, once in 5.8 ms (345 in two
     * seconds), not at every call that 2 ms allow (850 where the room for
     * drift is left out of that reckoning). */
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    const uint32_t looked = O.heartbeats;
    for(const uint64_t began = now; now - began < 2u * SECOND;)beat(1700u);
    CHECK(sounding() && !wrong_frames && O.heartbeats - looked < 450u);
    printf("PASS AUDIO64: %u builds of the corpus, each standalone build on channels 62 and 63 in 0xD040..0xFFFF, its count "
        "read for the report only; the hybrids refused (PROOF, detail 2), other version bytes and unproved records nothing written; "
        "%u heartbeats in two seconds of calls 2.2 ms apart\n", (unsigned)(sizeof(audio64s) / sizeof(audio64s[0])),
        (unsigned)(O.heartbeats - looked));
}
/* Channels 62 and 63 only while their playing bytes are 0: a port the game
 * plays is its own from the first look, and any byte but 0 is the game's. */
static void audio64_channels(void) {
    for(unsigned kind = 0; kind < 6u; ++kind) {
        fresh();
        toy_audio64();
        ppm = 2489;
        const unsigned side = kind & 1u;
        if(kind < 4u)ram[0x1468u + 62u + side] = kind < 2u ? 0xffu : 0x01u;
        play(1000u, 4000u, 1u, 0);
        run(kind < 4u ? 500u : 3000u);
        if(kind < 4u) {
            CHECK(!stores && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 1u << side);
            continue;
        }
        CHECK(sounding());
        /* The game starts a sound on one of the two ports under a play: no
         * store more to it (the model refuses one), the other keyed off. */
        ram[0x1468u + 62u + side] = 0xffu;
        const unsigned long before = ring_stores;
        run(100u);
        CHECK(!voice[pair[!side]].active && ring_stores == before && O.takes == 1u &&
            O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 1u << side);
    }
    /* Keyed on with another address, its playing byte still 0: the
     * driver's or the game's sound, not a stop. Left alone, the other
     * channel keyed off, the play silent. */
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 4000u, 1u, 0);
    run(1000u);
    CHECK(sounding());
    reg[63][0] = 0x4203u;
    strict = false;
    run(100u);
    CHECK(O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 8u && !voice[62].active && reg[63][0] == 0x4203u &&
        O.takes == 1u && !O.drops);
    strict = true;
    /* The ports around them are the game's to use. */
    fresh();
    toy_audio64();
    ppm = 2489;
    ram[0x1468u + 61u] = 0xffu;
    ram[0x1468u] = 0xffu;
    play(1000u, 4000u, 1u, 0);
    run(3000u);
    CHECK(sounding() && !wrong_frames && O.channel[0] == 62u && O.channel[1] == 63u);
    printf("PASS AUDIO64's channels: 62 and 63 only while their playing bytes are 0, from the first look and under a play; one keyed on "
        "with another address left alone; 61 and 0 the game's\n");
}
/* The driver's stops: a group stop keys the ring's two channels off and
 * leaves their first registers its own, which no longer name the ring. The
 * next look keys them on again, from where the drive stands; a stop a second
 * and more into a ring spends none of the play's starts over, a stop that
 * comes sooner does, and the ninth such is the play's end. */
static void audio64_stops(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding() && O.keys == 1u);
    for(unsigned times = 1; times <= 12u; ++times) {
        strict = false;
        driver_stops(0u, 63u);
        CHECK(silent() && !(reg[62][0] & 0x7fffu) && !(reg[63][0] & 0x7fffu));
        audio64_run(100u);
        strict = true;
        const unsigned long wrong = wrong_frames;
        audio64_run(2000u);
        CHECK(sounding() && O.drops == times && O.keys == times + 1u && O.restarts == times && !O.rearms &&
            !O.takes && wrong_frames == wrong && O.phase == KUI_TOY_CDDA_OUT_RUN);
    }
    CHECK(!wrong_loud && !O.underruns);
    /* A stop of one port (0x94): the other channel is keyed off by the
     * output, and both on again. */
    for(unsigned side = 0; side < 2u; ++side) {
        strict = false;
        driver_stops(62u + side, 62u + side);
        CHECK(!voice[62u + side].active && voice[63u - side].active);
        audio64_run(100u);
        strict = true;
        audio64_run(2000u);
        CHECK(sounding() && O.drops == 13u + side && O.keys == 14u + side && !O.rearms && !O.takes);
    }
    /* Stops that come within a second of their ring's key-on (all but the
     * first here, two seconds into its ring): each spends a start over, and
     * the ninth such ends the play's output. */
    for(unsigned times = 1; times <= 10u; ++times) {
        CHECK(sounding());
        strict = false;
        driver_stops(0u, 63u);
        audio64_run(100u);
        strict = true;
        audio64_run(times < 10u ? 400u : 2000u);
        CHECK(O.rearms == times - 1u && O.drops == 14u + times);
    }
    CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_FLAP && O.rearms == 9u);
    /* The next play has its starts over again. */
    D.state = KUI_TOY_CDDA_IDLE;
    ++D.generation;
    run(100u);
    play(2000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding() && !O.rearms);
    printf("PASS AUDIO64's stops: a group stop and a stop of one port key the ring on again from where the drive stands, "
        "twelve times a play and more; nine within a second of their key-on end the play's output\n");
}
/* The ring's place: the guard lines say when what lies there is no longer
 * the ring; the play takes the place again, cleared, and begins there; the
 * ninth time in one play it is given up. */
static void audio64_guards(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(1000u);
    for(unsigned times = 1; times <= 9u; ++times) {
        CHECK(sounding() && O.ring == 0xd040u);
        put32(times & 1u ? 0xd040u : 0xfffcu, 0u);
        strict = false;
        audio64_run(40u);
        strict = true;
        audio64_run(1000u);
#if KUI_TOY_CDDA_LEND
        CHECK(O.lost_guard == times);
#else
        CHECK(O.lost_guard == times && O.places == (times < 9u ? times + 1u : 9u));
#endif
    }
    CHECK(silent() && O.why == KUI_TOY_CDDA_OUT_WHY_RING && O.why_detail == KUI_TOY_CDDA_OUT_RING_GUARD && !O.placed);
    printf("PASS AUDIO64's ring: a guard line overwritten gives the place up and takes it again, cleared; the ninth time the play's output ends\n");
}
/* Fix A: AUDIO64's command history over a movie library's fill (Sofdec's
 * 0x44504D44 over sound memory, the driver image put back over 0..0x5160):
 * its index starts 4 bytes off its 16-byte grid, so its records reach
 * 0xD00B, and every 128 commands its mark puts 0xFFFFFFFF and then 0 at
 * 0xD000 (docs/cdda-h1-result.md section 2). Those stores, every second
 * for a minute of a play, with words at 0xD004 and 0xD008 (an index 12
 * bytes off its grid): the ring lies past them, so none is lost, begun
 * again or rearmed, every frame is the play's and the guards stand. */
static void audio64_history(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(1000u);
    CHECK(sounding() && O.ring == 0xd040u && O.frames == 12160u);
    const unsigned long wrong = wrong_frames;
    for(unsigned seconds = 0; seconds < 60u; ++seconds) {
        put32(0xd000u, UINT32_C(0xffffffff));
        audio64_run(3u);
        put32(0xd000u, 0u);
        put32(0xd004u, UINT32_C(0x44504d44) + seconds);
        put32(0xd008u, UINT32_C(0x00008c00) | seconds);
        audio64_run(997u);
    }
    CHECK(sounding() && O.ring == 0xd040u && !O.lost_guard && !O.restarts && !O.rearms && !O.underruns &&
        wrong_frames == wrong);
    CHECK(get32(0xd040u) == UINT32_C(0x4b434452) && get32(0xd05cu) == UINT32_C(0x4b434452) &&
        get32(0xffe0u) == UINT32_C(0x4b434452) && get32(0xfffcu) == UINT32_C(0x4b434452));
    printf("PASS AUDIO64's history (fix A): a minute of its stores at 0xD000..0xD00B, the ring at 0xD040 untouched: "
        "none lost, begun again or rearmed, every frame the play's\n");
}
/* The clock: TMU0 corrected by the console's ratio. A chip on the ratio,
 * and chips forty parts in a million either side of it for ten minutes of
 * one ring (the drift the room leaves for: 1,058 frames of the 2,353 a slow
 * chip may lag, less than the lead a fast one may gain): every frame the
 * play's, and the ring never begun again. TMU0 out of its profile: keyed
 * off, as under every family. */
static void audio64_clock(void) {
    static const int ratios[] = {2489, 2449, 2529};
    for(unsigned i = 0; i < sizeof(ratios) / sizeof(ratios[0]); ++i) {
        fresh();
        toy_audio64();
        ppm = ratios[i];
        play(1000u, 9000u, 0u, 0);
        audio64_run(i ? 600000u : 300000u);
        CHECK(sounding() && !wrong_frames && !O.underruns && !O.restarts && !O.clock_faults && starts == 1u);
#if KUI_TOY_CDDA_LEND
        CHECK(O.lead_run <= RUN_ROOM + 8u);
#else
        CHECK(O.lead_least >= 241u && O.lead_run <= RUN_ROOM + 8u);
#endif
    }
    /* What TMU0 says the chip played, within a frame or two of what it did
     * where the chip is on the ratio. */
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(10000u);
    uint64_t worst = 0u;
    for(unsigned looks = 0; looks < 2000u; ++looks) {
        beat(5000u);
        if(O.phase != KUI_TOY_CDDA_OUT_RUN)continue;
        /* (The model's time at the look's TMU0 count, and the frames its
         * chip had played by then.) */
        const uint64_t at = (uint32_t)(TCNT_START - O.played_tick);
        const uint64_t played = (at - voice[62].keyed_at) * 882u * 1002489u / (15625u * UINT64_C(1000000));
        const uint64_t apart = played > O.played ? played - O.played : O.played - played;
        if(apart > worst)worst = apart;
    }
    CHECK(worst <= 3u);
    /* TMU0 stops: no clock, nothing more followed. */
    tstr = 0u;
    timer_stopped_at = now;
    run(300u);
    CHECK(silent() && O.why == KUI_TOY_CDDA_OUT_WHY_CLOCK);
    printf("PASS AUDIO64's clock: TMU0 corrected by 2,483 parts in a million, the chip's frames within %u of it; chips 40 ppm "
        "either side of the ratio for ten minutes, every frame the play's; a stopped TMU0 keys the ring off\n", (unsigned)worst);
}
/* Rule F1: under AUDIO64 no heartbeat reads the chip behind a visit of the
 * card's (the model fails one), through a play's start, its run, the
 * driver's stops and a card that loses bytes; under MANATEE the key-on a
 * fill completes still reads behind it, as in every build before. */
static void audio64_f1(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    /* (A kilobyte a heartbeat while the ring primes: the prime is complete
     * in a heartbeat that visited the card, and the key-on waits for the
     * next; the card at its pace once the ring runs.) */
    card_most = 1024u;
    play(1000u, 9000u, 0u, 0);
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_RUN; ++beats) {
        CHECK(beats < 200u);
        beat(5000u);
    }
    card_most = 8192u;
    audio64_run(3000u);
    driver_stops(0u, 63u);
    strict = false;
    audio64_run(200u);
    strict = true;
    audio64_run(2000u);
    for(unsigned times = 0; times < 3u; ++times) {
        card_skips = true;
        strict = false;
        audio64_run(200u);
        strict = true;
        audio64_run(2000u);
    }
    CHECK(sounding() && O.restarts == 4u && O.drops == 1u && starts == 5u && !O.underruns && !late_reads);
    fresh();
    manatee2();
    card_most = 1024u;
    play(1000u, 9000u, 0u, 0);
    run(3000u);
    CHECK(sounding() && late_reads);
    printf("PASS Rule F1 under AUDIO64: no read of the chip behind a card visit, through starts, a run, stops and lost bytes "
        "(MANATEE's key-on still reads behind its fill: %lu reads)\n", late_reads);
}
#endif

#if KUI_TOY_CDDA_RETURN
/* ---- Test 94: the music's return under AUDIO64 ---- */
/* The game's one-shot on port 62 + side, in short: its playing byte, then
 * its channel's first register keyed on with the game's sample (another
 * address), with no strobe, so that the chip goes on as the output left it
 * (game_play() below makes the strobes AUDIO64's 0x93 makes). Its end, as
 * the driver's poll leaves a one-shot whose position stands: register 0
 * with the key bit and bits 11 to 13 clear, no execute strobe, and the byte
 * 0. */
static void game_sound(unsigned side) {
    port_byte(62u + side, 0xffu);
    reg[62u + side][0] = 0x4003u;
}
static void game_sound_ends(unsigned side) {
    reg[62u + side][0] &= 0x07ffu;
    port_byte(62u + side, 0u);
}
/* A take by the playing byte, held 2 s: silent for it, and for a second
 * more of both bytes 0; then the ring begins again from where the drive
 * stands, its key-on keying both channels off by one strobe first (the
 * game's channel was keyed on, and its end strobed nothing). */
static void audio64_return(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding() && O.keys == 1u && !O.back);
    strict = false;
    game_sound(0u);
    const unsigned long before = ring_stores;
    audio64_run(100u);
    CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 1u &&
        !voice[63].active && voice[62].active && ring_stores == before && reg[62][0] == 0x4003u);
    const unsigned long quieted = register_stores;
    audio64_run(1900u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && register_stores == quieted && ring_stores == before && !card.generation);
    game_sound_ends(0u);
    audio64_run(900u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && register_stores == quieted && !O.back);
    audio64_run(200u);
    CHECK((O.back & 0xffffu) == 1u && !O.why && O.phase != KUI_TOY_CDDA_OUT_SILENT);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK(sounding() && O.keys == 2u && starts == 2u && wrong_frames == wrong && O.phase == KUI_TOY_CDDA_OUT_RUN &&
        !O.restarts && !O.rearms && O.takes == 1u && !late_reads);
    /* (The game's hold, about 2 s: 22 to 25 steps of 2^16 ticks of TMU0.) */
    CHECK((O.back >> 16) >= 22u && (O.back >> 16) <= 25u);
    printf("PASS AUDIO64's return: a take by the playing byte, held 2 s, silent for it and a second more; then the ring from "
        "where the drive stands, both keyed off first; RT %08X\n", O.back);
}

/* Both ports taken: the music returns only once both bytes have been 0 for
 * a second; a port the game takes again within that second begins the
 * second again. */
static void audio64_return_both(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    strict = false;
    game_sound(0u);
    game_sound(1u);
    audio64_run(500u);
    CHECK(O.takes == 1u && O.why_detail == 3u && O.phase == KUI_TOY_CDDA_OUT_SILENT);
    game_sound_ends(0u);
    audio64_run(2000u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back);       /* 63 still the game's */
    game_sound_ends(1u);
    audio64_run(600u);
    game_sound(0u);                                               /* again, within the second */
    audio64_run(300u);
    game_sound_ends(0u);
    audio64_run(900u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back && O.takes == 1u);
    audio64_run(300u);
    CHECK((O.back & 0xffffu) == 1u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK(sounding() && O.keys == 2u && wrong_frames == wrong && !late_reads);
    printf("PASS AUDIO64's return, both ports: back a second after both bytes were 0, the second begun again by a port taken "
        "again; RT %08X\n", O.back);
}
/* MANATEE 2, MANATEE 1 (from 1.01.37, and before it) and NAMIHEI keep their
 * take: a record found busy and then free again leaves the play silent, its
 * reason TAKE, nothing stored, as in every build before. Each family's own
 * record: MANATEE 2's port record, MANATEE 1's pool owner word, NAMIHEI's
 * port record. */
static void record_set(unsigned side, bool busy) {
    if(family == GEN2 || family == NAMIHEI) {
        uint8_t *record = &ram[family == GEN2 ? 0x13800u + 0x40u * (ram[0x12062u] - 2u + side) : 0x11200u + 0x40u * (6u + side)];
        *record = (uint8_t)(busy ? *record | 1u : *record & ~1u);
    } else put32(0x12080u + 12u * (pair[side] - 48u) + 4u, busy ? 1u : 0u);
}
static void manatee_keeps_take(void) {
    for(unsigned kind = 0; kind < 4u; ++kind) {
        fresh();
        if(kind == 0u)manatee2();
        else if(kind == 1u)manatee1(false);
        else driver_of(&builds[kind == 2u ? 21u : 23u]);   /* (MANATEE 1.01.36; NAMIHEI 1.00.12) */
        play(1000u, 9000u, 0u, 0);
        run(3000u);
        CHECK(sounding());
        record_set(0u, true);
        strict = false;
        run(200u);
        CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.takes == 1u);
        record_set(0u, false);
        const unsigned long stores = register_stores;
        run(5000u);
        strict = true;
        CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && !O.back && O.keys == 1u &&
            !voice[pair[1]].active && O.takes == 1u && register_stores == stores);
    }
    printf("PASS MANATEE 2, MANATEE 1 (1.01.3b, 1.01.36) and NAMIHEI under RETURN: a take stays the play's end, the record "
        "free again or not, nothing stored\n");
}
/* The play ends by the drive's clock while lent: the return finds it over
 * and the play stays silent, its reason none; a pause while lent and the
 * play again: taken again if the game still holds the port, back after. */
static void audio64_return_ends(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 1400u, 1u, 0);                 /* 5.3 s, once */
    audio64_run(3000u);
    strict = false;
    game_sound(0u);
    audio64_run(3000u);
    game_sound_ends(0u);
    audio64_run(2000u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.why && !O.why_detail && (O.back & 0xffffu) == 1u && O.keys == 1u);
    audio64_run(2000u);
    CHECK((O.back & 0xffffu) == 1u);
    /* Paused while lent, played again: a second take. */
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    strict = false;
    game_sound(0u);
    audio64_run(500u);
    D.state = KUI_TOY_CDDA_PAUSED;
    audio64_run(500u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_OFF && !O.started && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE);
    D.base_counter = tcnt();
    D.state = KUI_TOY_CDDA_PLAYING;
    audio64_run(500u);
    CHECK(O.takes == 2u && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE);
    game_sound_ends(0u);
    audio64_run(1200u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK(sounding() && (O.back & 0xffffu) == 1u && wrong_frames == wrong);
    printf("PASS AUDIO64's return: a play over while lent stays silent; paused while lent, taken again and back after\n");
}
/* Taken during the prime, and a ring lost while lent: back after the
 * second, the guard found overwritten at the return and the place taken
 * again, cleared. */
static void audio64_return_prime(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    card_most = 1024u;
    play(1000u, 9000u, 0u, 0);
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME; ++beats) {
        CHECK(beats < 100u);
        beat(5000u);
    }
    strict = false;
    game_sound(1u);
    audio64_run(300u);
    CHECK(O.takes == 1u && O.why_detail == 2u && !O.keys && O.phase == KUI_TOY_CDDA_OUT_SILENT);
    put32(0xd040u, 0u);
    game_sound_ends(1u);
    card_most = 8192u;
    /* (A second from the last look that found 63 the game's, not from the
     * take's look: still lent.) */
    audio64_run(900u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back);
    audio64_run(400u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
#if KUI_TOY_CDDA_LEND
    CHECK(sounding() && (O.back & 0xffffu) == 1u && O.lost_guard == 1u && O.keys == 1u && wrong_frames == wrong);
#else
    CHECK(sounding() && (O.back & 0xffffu) == 1u && O.lost_guard == 1u && O.places == 2u && O.keys == 1u && wrong_frames == wrong);
#endif
    printf("PASS AUDIO64's return: taken while priming, its guard lost while lent: back, the place taken again\n");
}

/* Keyed on with another address, its playing byte 0 (no AUDIO64 command
 * is known to do so): the play comes back a second later all the same; at
 * its key-on held() finds that channel keyed on, and the PRIME re-key keys
 * it off first, as it would for any channel left keyed on. */
static void audio64_return_stray(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    reg[63][0] = 0x4203u;
    strict = false;
    audio64_run(500u);
    CHECK(O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 8u && !O.back && reg[63][0] == 0x4203u);
    audio64_run(700u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK((O.back & 0xffffu) == 1u && sounding() && wrong_frames == wrong && O.keys == 2u && O.rekeys == 1u);
    printf("PASS AUDIO64's return after a channel keyed with another address, its byte 0: back a second later, the "
        "stray key keyed off by the PRIME re-key\n");
}
/* A new play while lent: the new play's own start, its reason cleared. */
static void audio64_return_new_play(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    strict = false;
    game_sound(0u);
    audio64_run(500u);
    game_sound_ends(0u);
    play(4200u, 6900u, 0u, 0);
    audio64_run(300u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK(sounding() && !O.back && O.takes == 1u && !O.why && O.keys == 2u && wrong_frames == wrong);
    printf("PASS AUDIO64: a new play while lent starts by itself, at its own place, its reason cleared\n");
}
/* AUDIO64's command 0x93 as the images run it (each held to it by
 * tests/test_toy_cdda_output_audio64_take.py): the playing byte first,
 * register 0 with the key bit clear behind an execute strobe, the game's
 * registers, register 0 keyed on behind a second strobe. Its poll's end of
 * a one-shot: register 0 with the key bit (and bits 11 to 13) clear and no
 * strobe, then the byte 0. */
static void game_play(unsigned side) {
    const unsigned c = 62u + side;
    game_owns = true;
    port_byte(c, 0xffu);
    reg[c][0] = 0x0004u;
    strobe();
    reg[c][1] = 0x1234u;
    reg[c][3] = 0x0100u;
    reg[c][0] = 0x4004u;
    strobe();
}
static void game_end(unsigned side) {
    const unsigned c = 62u + side;
    reg[c][0] &= 0x07ffu;
    port_byte(c, 0u);
    game_owns = false;
}
/* The game's 0x94 of a port: its template's first word, key and loop bits
 * clear, behind a strobe; the byte stays 0xFF until the poll. */
static void game_stop(unsigned side) {
    reg[62u + side][0] = 0x0004u;
    strobe();
    game_owns = false;
}
/* The game's one-shot taken and ended as the images do it: its end keys
 * nothing off, and the key-on's own strobe does; then a sound of the
 * game's on 63 stopped by its 0x94 while lent; the two returns' counts and
 * holds summed in RT. */
static void audio64_return_faithful(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding() && O.keys == 1u);
    strict = false;
    game_play(0u);
    CHECK(voice[62].active && voice[63].active);
    audio64_run(100u);
    CHECK(O.takes == 1u && O.why_detail == 1u && voice[62].active && !voice[63].active && reg[62][0] == 0x4004u);
    audio64_run(700u);
    game_end(0u);
    CHECK(voice[62].active);               /* (keyed inside the chip: no strobe ended it) */
    const unsigned long regs = register_stores;
    audio64_run(950u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back && register_stores == regs);
    audio64_run(150u);
    CHECK((O.back & 0xffffu) == 1u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK(sounding() && O.keys == 2u && wrong_frames == wrong && !late_reads && O.takes == 1u);
    /* (Held 0.8 s: 9 or 10 steps of 2^16 ticks.) */
    const uint32_t held = O.back >> 16;
    CHECK(held >= 8u && held <= 10u);
    /* The game's sound on 63 stopped by its 0x94: the byte stays 0xFF
     * while the release runs, the poll clears it; the music a second later. */
    strict = false;
    game_play(1u);
    audio64_run(500u);
    CHECK(O.takes == 2u && O.why_detail == 2u && O.phase == KUI_TOY_CDDA_OUT_SILENT);
    game_stop(1u);
    CHECK(!voice[63].active);
    audio64_run(50u);
    port_byte(63u, 0u);
    audio64_run(1100u);
    /* (The second hold, 0.55 s and the look's lag: 6 to 8 steps more.) */
    CHECK((O.back & 0xffffu) == 2u && (O.back >> 16) >= held + 6u && (O.back >> 16) <= held + 8u);
    strict = true;
    const unsigned long wrong2 = wrong_frames;
    audio64_run(2000u);
    CHECK(sounding() && O.keys == 3u && wrong_frames == wrong2 && !O.restarts && !O.rearms);
    printf("PASS AUDIO64's return as the images play: the 0x93 with its strobes and the poll's end without one; a 0x94 "
        "while lent; two returns summed, RT %08X\n", O.back);
}
/* The game's one-shot on 62 ended before the first play (its channel keyed
 * inside the chip, its first register's key bit clear): both planes start. */
static void audio64_first_after_game(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    game_play(0u);
    game_end(0u);
    CHECK(voice[62].active);
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding() && O.keys == 1u && !wrong_frames && !O.takes);
    printf("PASS AUDIO64: a play after the game's sound on 62 ended without a strobe starts both planes\n");
}
/* MANATEE 2, MANATEE 1 and NAMIHEI: a ring's start makes the register
 * stores it makes without RETURN, its key-on's 36 alone; AUDIO64's makes
 * the two of the key-on's own strobe ahead of them. */
static void others_start_unchanged(void) {
    for(unsigned kind = 0; kind < 4u; ++kind) {
        fresh();
        if(kind == 0u)manatee2();
        else if(kind == 1u)manatee1(false);
        else if(kind == 2u)namihei(UINT32_C(0x000d0001), "1998.12.1", 0x0378u);
        else toy_audio64();
        play(1000u, 9000u, 0u, 0);
        for(unsigned beats = 0; !O.keys; ++beats) {
            CHECK(beats < 200u);
            beat(5000u);
        }
        CHECK(register_stores == (kind < 3u ? 36u : 38u) && !O.rekeys);
    }
    printf("PASS MANATEE 2, MANATEE 1 and NAMIHEI under RETURN: a ring starts with the key-on's 36 register stores alone; "
        "AUDIO64's with its strobe's 2 ahead of them\n");
}
/* A take by another address, its bytes 0 throughout: RT one, no hold. */
static void audio64_stray_hold(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    reg[63][0] = 0x4203u;
    strict = false;
    audio64_run(1200u);
    strict = true;
    audio64_run(2000u);
    CHECK(O.back == 1u && sounding());
    printf("PASS AUDIO64's return: a take by another address, its bytes 0, returns with no hold counted (RT 00000001)\n");
}
/* A port the game holds as a play begins, and lets go at once: the take is
 * the play's first look, and the second runs from it. */
static void audio64_return_first_look(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    port_byte(62u, 0xffu);
    play(1000u, 9000u, 0u, 0);
    beat(5000u);
    CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.keys && !stores);
    port_byte(62u, 0u);
    audio64_run(900u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back);
    audio64_run(300u);
    CHECK(O.back == 1u);
    audio64_run(2000u);
    CHECK(sounding() && O.keys == 1u && !wrong_frames);
    printf("PASS AUDIO64's return: a take at a play's first look returns a second after it (RT 00000001)\n");
}
/* TCNT0's wrap (it passes 0 every 91.6 minutes). The model's time is only
 * ever moved on, and only before a play, when nothing sounds: to the count
 * from which the play's first 3 s and what follows them fall about the
 * wrap. First the lent second across it: the byte clears 0.2 to 0.4 s
 * before TCNT0 passes 0; still lent at 0.95 s, back by 1.05 s. Then a hold
 * across it: the take 0.4 s before, the byte cleared 0.4 s after; RT's high
 * half is the real hold, 0.8 s less up to a look at either end in 2^16
 * ticks: 8 to 10. */
static void audio64_return_wrap(void) {
    for(unsigned part = 0; part < 2u; ++part) {
        fresh();
        toy_audio64();
        ppm = 2489;
        now += (uint32_t)(tcnt() - (part ? UINT32_C(2656250) : UINT32_C(2968750)));
        play(1000u, 9000u, 0u, 0);
        audio64_run(3000u);
        CHECK(sounding() && O.keys == 1u);
        strict = false;
        game_play(0u);
        if(!part) {
            audio64_run(500u);
            game_end(0u);
            CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && tcnt() > 156250u && tcnt() < 312500u);
            const uint64_t cleared = now;
            while(now - cleared < 742188u)beat(4000u);
            CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back && tcnt() > UINT32_C(0xf0000000));
            while(now - cleared < 820313u)beat(4000u);
            CHECK((O.back & 0xffffu) == 1u);
        } else {
            audio64_run(100u);
            CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.key_tick < 390625u);
            audio64_run(700u);
            game_end(0u);
            CHECK(tcnt() > UINT32_C(0xf0000000) && O.played_tick > UINT32_C(0xf0000000));
            audio64_run(1100u);
            CHECK((O.back & 0xffffu) == 1u && (O.back >> 16) >= 8u && (O.back >> 16) <= 10u);
        }
        strict = true;
        const unsigned long wrong = wrong_frames;
        audio64_run(3000u);
        CHECK(sounding() && wrong_frames == wrong && O.keys == 2u);
    }
    printf("PASS AUDIO64's return across TCNT0's wrap: still lent 0.95 s after the byte, back by 1.05 s; a hold across it "
        "counted as held, RT %08X\n", O.back);
}
/* Review #7: the second itself. Looks a sixtieth of a second apart at the
 * least, a beat every 4,000 ticks: the return is the first look a second
 * and more after the last look that found the byte the game's (that look
 * is played_tick), and no later than the look after it. */
static void audio64_return_second(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    strict = false;
    game_sound(0u);
    audio64_run(500u);
    CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.played_tick == O.last_tick);
    const uint32_t busy_look = O.last_tick;
    game_sound_ends(0u);
    for(unsigned beats = 0; !O.back; ++beats) {
        CHECK(beats < 400u);
        beat(4000u);
    }
    const uint32_t lent = O.played_tick - O.last_tick;
    CHECK(O.played_tick == busy_look && lent >= SECOND && lent < SECOND + 4u * 4000u + 1000u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(2000u);
    CHECK(sounding() && wrong_frames == wrong && O.keys == 2u);
    printf("PASS AUDIO64's second: the return %u ticks of TMU0 after the last look that found the byte the game's\n", lent);
}
/* Review #10: no limit. Twelve takes in one play, more than its eight
 * starts over, each held 0.3 s, each back a second after its byte: RT's low
 * half counts them all, and none spends a start. */
static void audio64_many_returns(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    for(unsigned i = 1; i <= 12u; ++i) {
        strict = false;
        game_play(0u);
        audio64_run(300u);
        game_end(0u);
        audio64_run(1500u);
        CHECK((O.back & 0xffffu) == i && O.takes == i && O.keys == i + 1u && !O.rearms && !O.restarts && sounding() &&
            O.phase == KUI_TOY_CDDA_OUT_RUN);
    }
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(2000u);
    CHECK(sounding() && wrong_frames == wrong && O.why != KUI_TOY_CDDA_OUT_WHY_FLAP);
    printf("PASS AUDIO64's returns have no limit: twelve in one play, RT %08X, no start over spent\n", O.back);
}
/* Review #11: a take whose own key-off the bus cut short (channel 63's
 * first register read as it is being written for longer than the
 * heartbeat's 3 ms): 63 still keyed, O.keyed still set. The next look of the
 * lent play keys it off, with two stores and none to 62. */
static void audio64_lent_key_off_again(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding() && O.keyed);
    strict = false;
    game_sound(0u);
    torn_address = CHANNELS + 0x80u * 63u;
    torn_left = 2000u;
    const uint32_t timeouts = O.timeouts;
    for(unsigned beats = 0; !O.takes; ++beats) {
        CHECK(beats < 20u);
        beat(5000u);
    }
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.keyed && voice[63].active &&
        O.timeouts == timeouts + 1u);
    const unsigned long stores = register_stores, looks = O.heartbeats;
    while(O.heartbeats == looks)beat(5000u);
    CHECK(!O.keyed && !voice[63].active && register_stores == stores + 2u && reg[62][0] == 0x4003u);
    torn_address = 0u;
    game_sound_ends(0u);
    audio64_run(1200u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(2000u);
    CHECK(sounding() && O.back == (O.back & 0xffff0000u) + 1u && wrong_frames == wrong && O.keys == 2u);
    printf("PASS AUDIO64's lent play keys off at its next look a channel its take's key-off left keyed\n");
}
/* Review #1: a timer reason left behind. A heartbeat finds TMU0 out of its
 * profile and records CLOCK, but a G2 transfer refuses its bus work, so the
 * play is not stopped; the profile is back by the next. A later take is a
 * take all the same, and the play comes back. */
static void audio64_stale_clock(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    tcr = 3u;
    dma_enable[1] = 1u;
    beat(14000u);
    tcr = 2u;
    dma_enable[1] = 0u;
    CHECK(O.why == KUI_TOY_CDDA_OUT_WHY_CLOCK && O.phase == KUI_TOY_CDDA_OUT_RUN && O.skipped_dma == 1u);
    audio64_run(2000u);
    CHECK(sounding() && O.why == KUI_TOY_CDDA_OUT_WHY_CLOCK);
    strict = false;
    game_play(0u);
    audio64_run(300u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 1u);
    game_end(0u);
    audio64_run(1200u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(2000u);
    CHECK(sounding() && (O.back & 0xffffu) == 1u && wrong_frames == wrong && !O.why);
    printf("PASS AUDIO64's take after a timer reason left behind by a refused heartbeat: a take, and back\n");
}
/* AUDIO64's group play (0x9C) of a port: its registers, its first register
 * keyed on with no strobe, then one strobe (no key-off strobe first, as
 * its 0x93 makes). And its poll's end of a port whose sound is over: from
 * 1.80d.2 only one whose first register's loop bit is clear (and whose
 * voice no longer moves), with no strobe, then the byte 0. */
static void game_group(unsigned side) {
    const unsigned c = 62u + side;
    game_owns = true;
    port_byte(c, 0xffu);
    reg[c][1] = 0x1234u;
    reg[c][3] = 0x0100u;
    reg[c][0] = 0x4004u;
    strobe();
}
static void game_poll(void) {
    for(unsigned c = 62u; c < 64u; ++c)
        if(ram[ports_at + c] && !voice[c].active && !(reg[c][0] & 0x0200u)) {
            reg[c][0] &= 0x07ffu;
            port_byte(c, 0u);
            game_owns = false;
        }
}
/* A play lent run on with the poll at work, a heartbeat's worth at a time. */
static void lent_run(uint32_t milliseconds) {
    for(uint64_t until = now + (uint64_t)milliseconds * SECOND / 1000u; now < until;) {
        audio64_run(20u);
        game_poll();
    }
}
/* Review #5: a play of port 62 the sound CPU runs inside the key-on
 * heartbeat, behind its last read (the driver's count). Where the bus
 * refuses that heartbeat's stores from the ninth on, the strobe has keyed
 * the game's voice off and left 62's first register 0, no loop: the poll
 * ends the port, its byte is 0 again, and the music comes back a second
 * later; for the 0x93 and for the 0x9C. Known limits beside it (Test 93's
 * key-on race, two stores wider: the ring's first register on 62 is the
 * 37th of AUDIO64's 38 key-on stores, the 35th of 36 before Test 94, by
 * the second review's run over the 18 images): where the key-on is made
 * whole in that heartbeat, its own first register (the ring's, with the
 * loop bit) is on 62, which then loops the ring, and the port is not ended
 * until the game stops it (0x94); where the play runs behind the look,
 * ahead of held(), the PRIME re-key keys both off with the ring's word,
 * loop bit and all, and the same holds, with nothing sounding. */
static unsigned race_command;
static void race_play(void) {
    if(race_command)game_group(0u);
    else game_play(0u);
}
static void audio64_race(void) {
    for(unsigned kind = 0; kind < 4u; ++kind) {
        fresh();
        toy_audio64();
        ppm = 2489;
        play(1000u, 9000u, 0u, 0);
        for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME || O.written < 4410u; ++beats) {
            CHECK(beats < 200u);
            beat(5000u);
        }
        race_command = kind == 1u;
        racing = true;
        strict = false;
        const unsigned long stores = register_stores;
        if(kind < 2u) {
            /* (Behind the last read; the bus refusing from the ninth store.) */
            behind_count = race_play;
            stuck_at_register = stores + 2u;
            beat(5000u);
            fifo_stuck = false;
            stuck_at_register = 0u;
            CHECK(!behind_count && !O.keys && register_stores == stores + 8u && !voice[62].active && !reg[62][0] &&
                ram[ports_at + 62u] == 0xffu);
        } else {
            /* (Behind the last read, the key-on whole; behind the look.) */
            if(kind == 2u)behind_count = race_play;
            else behind_look = race_play;
            beat(5000u);
            CHECK(!behind_count && !behind_look && ram[ports_at + 62u] == 0xffu &&
                (kind == 2u ? O.keys == 1u && reg[62][0] == (0x4380u | (O.ring + 32u) >> 16) && voice[62].active :
                    O.rekeys == 1u && !O.keys && !voice[62].active && (reg[62][0] & 0x0200u)));
        }
        racing = false;
        if(kind < 2u) {
            lent_run(500u);
            CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE &&
                !ram[ports_at + 62u] && !O.back);
            lent_run(1500u);
            CHECK((O.back & 0xffffu) == 1u);
        } else {
            /* (The port stays the game's, the music silent, until the game
             * stops it.) */
            lent_run(2000u);
            CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE &&
                ram[ports_at + 62u] == 0xffu && !O.back && (reg[62][0] & 0x0200u) && voice[62].active == (kind == 2u));
            game_stop(0u);
            lent_run(1200u);
            CHECK(!ram[ports_at + 62u] && (O.back & 0xffffu) == 1u);
        }
        lent_run(500u);
        strict = true;
        const unsigned long wrong = wrong_frames;
        audio64_run(2000u);
        CHECK(sounding() && wrong_frames == wrong && voice[62].keyed_at == voice[63].keyed_at);
    }
    printf("PASS AUDIO64's key-on race: a 0x93 or 0x9C of 62 behind the key-on's last read, the key-on stopped behind "
        "its strobe: the port ends and the music comes back; whole key-on, or behind the look: the port waits for the "
        "game's stop (known limit)\n");
}
/* Review #4 (a known limit, no change): the game's group play of a port the
 * music holds keyed on. Its strobe starts only channels that are keyed
 * off, so its sound does not start on 62: the output's voice runs on under
 * the game's registers. The output sees the byte and gives the play up
 * (TK, detail 1), keying 63 off. Once the game stops the port the poll ends
 * it, and the music is back a second later. */
static void audio64_group_play_held(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding());
    const uint64_t keyed = voice[62].keyed_at;
    strict = false;
    game_group(0u);
    CHECK(voice[62].active && voice[62].keyed_at == keyed && voice[63].active);
    lent_run(1000u);
    CHECK(O.takes == 1u && O.why_detail == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && voice[62].active &&
        voice[62].keyed_at == keyed && !voice[63].active && ram[ports_at + 62u] == 0xffu && reg[62][1] == 0x1234u);
    game_stop(0u);
    lent_run(1200u);
    CHECK(!ram[ports_at + 62u] && (O.back & 0xffffu) == 1u);
    lent_run(500u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(2000u);
    CHECK(sounding() && wrong_frames == wrong && voice[62].keyed_at == voice[63].keyed_at);
    printf("PASS AUDIO64's group play of a held port (known limit): the game's sound does not start, the play is given "
        "up and back once the game stops the port\n");
}
/* Review #2: the game's one-shot on 62 made and ended inside one gap of
 * looks while the ring primes. No look saw its byte (no take), and its end
 * cleared the key bit with no strobe, so held() finds nothing keyed: only
 * the key-on's own strobe keys 62 off, and both planes start together.
 * Then the same with the bus refusing the key-on heartbeat's stores from
 * the ninth on (it is asked before every eight: the strobe's two and 62's
 * first six registers behind them are made): 62 is keyed off, its first
 * register 0, key and loop bits clear, and nothing keyed on; the next
 * heartbeat makes the strobe and the key-on whole. */
static void audio64_strobe_at_key_on(void) {
    for(unsigned refused = 0; refused < 2u; ++refused) {
        fresh();
        toy_audio64();
        ppm = 2489;
        play(1000u, 9000u, 0u, 0);
        for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_PRIME; ++beats) {
            CHECK(beats < 100u);
            beat(5000u);
        }
        game_play(0u);
        game_end(0u);
        CHECK(voice[62].active && !O.takes && !(reg[62][0] & 0x4000u));
        if(refused) {
            /* (To the key-on heartbeat, then the FIFO full from its second
             * register store on: the bus refuses from the ninth.) */
            while(O.written < 4410u) {
                CHECK(O.phase == KUI_TOY_CDDA_OUT_PRIME);
                beat(5000u);
            }
            const uint32_t timeouts = O.timeouts;
            stuck_at_register = register_stores + 2u;
            beat(5000u);
            fifo_stuck = false;
            stuck_at_register = 0u;
            CHECK(O.phase == KUI_TOY_CDDA_OUT_PRIME && !O.keys && !O.keyed && O.timeouts == timeouts + 1u &&
                register_stores == 8u && !voice[62].active && !voice[63].active && !reg[62][0] && !reg[63][0]);
        }
        for(unsigned beats = 0; !O.keys; ++beats) {
            CHECK(beats < 200u);
            beat(5000u);
        }
        CHECK(sounding() && voice[62].keyed_at == voice[63].keyed_at && !O.rekeys && !O.takes &&
            register_stores == (refused ? 46u : 38u));
        audio64_run(3000u);
        CHECK(sounding() && !wrong_frames && O.keys == 1u);
    }
    printf("PASS AUDIO64's key-on strobe: a one-shot of the game's made and ended between two looks of a prime is keyed "
        "off at the key-on; a key-on the bus stops behind its strobe is made whole at the next heartbeat\n");
}
#endif

#if KUI_TOY_CDDA_LEND
/* ---- Test 95 (LEND): a register of the ring the game moves under AUDIO64 ---- */
/* The game's pitch command for its idle port 62 + side (0x98 or 0xAC, as
 * tests/test_toy_cdda_output_audio64_pitch.py holds every standalone image
 * to them): a word in the channel's pitch register, +0x18, and nothing else
 * of the channel. (The model's chip applies no pitch.) */
static void game_pitch(unsigned side, uint32_t word) {
    reg[62u + side][6] = word;
}
/* Heartbeats until a look of a ring that runs has counted the chip that
 * many frames into it. */
static void until_played(uint32_t frames) {
    for(unsigned beats = 0; O.phase != KUI_TOY_CDDA_OUT_RUN || O.played < frames; ++beats) {
        CHECK(beats < 4000u);
        beat(4000u);
    }
}
/* Heartbeats until the next look. */
static void next_look(void) {
    const uint32_t looks = O.heartbeats;
    for(unsigned beats = 0; O.heartbeats == looks; ++beats) {
        CHECK(beats < 10u);
        beat(4000u);
    }
}
/* Twelve pitch writes 1.5 s apart, more than a play's eight starts over,
 * each a second and more into its ring: each put back and the ring begun
 * again, none spending a start over; MV's low half counts them, its high
 * half the last pitch word with its side. A level the game writes is put
 * back with no restart, and is no pitch word. */
static void audio64_lend_old(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding() && O.keys == 1u && !O.lend.word[0] && !O.lend.word[1] && !O.lends);
    for(unsigned times = 1; times <= 12u; ++times) {
        const unsigned side = times & 1u;
        game_pitch(side, 0x7800u | times);
        strict = false;
        audio64_run(100u);
        strict = true;
        CHECK(!reg[62][6] && !reg[63][6] && O.lend.half[0] == times && O.lend.half[1] == ((0x7800u | times) | side << 10) &&
            !O.rearms && !O.lends && O.restarts == times);
        const unsigned long wrong = wrong_frames;
        audio64_run(1400u);
        CHECK(sounding() && O.keys == times + 1u && O.phase == KUI_TOY_CDDA_OUT_RUN && wrong_frames == wrong);
    }
    CHECK(!O.takes && !O.back && O.fixes == 12u && !late_reads && O.lend.word[0] == ((0x7800u | 12u) << 16 | 12u));
    /* (A level the game wrote: put back, no restart.) */
    reg[63][9] = 0x0500u;
    audio64_run(100u);
    CHECK(sounding() && O.restarts == 12u && reg[63][9] == O.level[1] && O.fixes == 13u && !O.lends &&
        O.lend.half[1] == (0x7800u | 12u));
    printf("PASS LEND: twelve pitch words written a second and more into their rings: each put back, the ring begun again, "
        "no start over spent, MV %08X; a level put back with no restart\n", O.lend.word[0]);
}
/* A pitch word written within a second of the ring's key-on lends the play
 * (TAKE, detail 0x10), no start over spent. The game goes on writing both
 * channels' pitch, one a frame of video, for five seconds: lent all the
 * while, no ring store, the only stores of the lent looks the pitch words
 * put back; then back a second after the last, the hold in RT's high half. */
static void audio64_lend_young(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    /* (An old ring's write begins it again; the next, within a second of
     * the new ring's key-on, lends the play.) */
    game_pitch(0u, 0x7800u);
    strict = false;
    audio64_run(100u);
    CHECK(O.lend.half[0] == 1u && O.restarts == 1u && !O.lends);
    audio64_run(200u);
    CHECK(sounding() && O.keys == 2u && O.played < 44100u);
    game_pitch(0u, 0x7801u);
    audio64_run(60u);
    CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.why_detail == 0x10u &&
        O.lends == 1u && O.restarts == 1u && O.lend.half[0] == 1u && !O.rearms && !O.takes && !reg[62][6] &&
        O.lend.half[1] == 0x7801u);
    const unsigned long ring_lent = ring_stores, registers_lent = register_stores;
    unsigned long writes = 0u;
    for(uint64_t until = now + 5u * SECOND, next = now; now < until;) {
        if(now >= next) {
            game_pitch(writes & 1u, 0x7000u + (uint32_t)writes);
            ++writes;
            next += SECOND / 60u;
        }
        beat(4000u + (uint32_t)(writes * 37u % 1000u));
        CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_SILENT);
    }
    CHECK(ring_stores == ring_lent && register_stores - registers_lent == O.lend.half[3] && O.lend.half[3] >= 150u &&
        O.lend.half[2] >= O.lend.half[3] && !O.back);
    /* Quiet: back a second (and a look or two) after the last write. */
    audio64_run(900u);
    CHECK(silent() && !O.back);
    const uint32_t found = O.lend.half[3];
    audio64_run(300u);
    CHECK((O.back & 0xffffu) == 1u && !O.why && O.phase != KUI_TOY_CDDA_OUT_SILENT);
    /* (The hold: from the lend's look to the last look that found a word,
     * about 5 s, 60 steps of 2^16 ticks.) */
    CHECK((O.back >> 16) >= 58u && (O.back >> 16) <= 62u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(2000u);
    CHECK(sounding() && O.keys == 3u && !O.rearms && O.lend.half[3] == found && !late_reads && !O.takes &&
        wrong_frames == wrong);
    printf("PASS LEND: a pitch word within a second of the key-on lends the play (detail 0x10); five seconds of the game's "
        "words keep it lent, %u of %u looks finding one, put back; back a second after the last, RT %08X\n",
        O.lend.half[3], O.lend.half[2], O.back);
}
/* The second: a word written 0.85 s into a ring (the chip's frames as the
 * look before counted them) lends it; one 1.15 s into a ring begins it
 * again. */
static void audio64_lend_second(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    game_pitch(0u, 0x7800u);
    strict = false;
    audio64_run(40u);
    CHECK(O.lend.half[0] == 1u && !O.lends);
    until_played(44100u * 85u / 100u);
    CHECK(O.played < 44100u);
    game_pitch(0u, 0x7800u);
    next_look();
    CHECK(O.lends == 1u && O.lend.half[0] == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why_detail == 0x10u);
    audio64_run(1500u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_RUN && (O.back & 0xffffu) == 1u);
    until_played(44100u * 115u / 100u);
    game_pitch(0u, 0x7800u);
    next_look();
    CHECK(O.lends == 1u && O.lend.half[0] == 2u && O.phase == KUI_TOY_CDDA_OUT_OFF && O.restarts == 2u);
    audio64_run(1000u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(1000u);
    CHECK(sounding() && !O.rearms && wrong_frames == wrong);
    printf("PASS LEND: a pitch word 0.85 s into a ring lends it, one 1.15 s into a ring begins it again\n");
}
/* A look whose read of the pitch the bus does not finish (a word that reads
 * otherwise each time, for longer than the heartbeat's 3 ms) holds the
 * return back, as a port played does. */
static void audio64_lend_torn(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    game_pitch(0u, 0x7800u);
    strict = false;
    audio64_run(40u);
    until_played(4410u);
    game_pitch(0u, 0x7800u);
    next_look();
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.lends == 1u);
    audio64_run(950u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back);
    const uint32_t timeouts = O.timeouts;
    torn_address = CHANNELS + 0x80u * 62u + 0x18u;
    torn_left = 100000000u;
    for(unsigned n = 0; n < 30u; ++n)beat(13021u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back && O.timeouts >= timeouts + 15u);
    torn_left = 0u;
    torn_address = 0u;
    audio64_run(1200u);
    CHECK((O.back & 0xffffu) == 1u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(1000u);
    CHECK(sounding() && wrong_frames == wrong);
    printf("PASS LEND: a look whose read of the pitch the bus did not finish holds the return back\n");
}
/* A take whose sound leaves its own pitch on 62: nothing of the channel is
 * read or stored while its byte is the game's; at the first look of 62
 * once both bytes are 0 the word is put back, once, and the play is back a
 * second after that look. */
static void audio64_lend_take(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    game_sound(0u);
    reg[62][6] = 0x7800u;
    strict = false;
    audio64_run(2000u);
    CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && reg[62][6] == 0x7800u && !O.lend.word[1]);
    const unsigned long quieted = register_stores;
    game_sound_ends(0u);
    audio64_run(100u);
    CHECK(!reg[62][6] && register_stores == quieted + 1u && O.lend.half[3] == 1u);
    audio64_run(900u);
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back);
    audio64_run(200u);
    CHECK((O.back & 0xffffu) == 1u && !O.lends && !O.lend.half[0]);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(2000u);
    CHECK(sounding() && O.keys == 2u && !late_reads && wrong_frames == wrong);
    printf("PASS LEND: a take's port, ended with its pitch on the channel: put back at a look once both bytes are 0, back "
        "a second later\n");
}
/* The right channel's pitch alone: each word found and put back within two
 * looks (one channel a look, the two in turn). */
static void audio64_lend_right(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    game_pitch(1u, 0x7800u);
    strict = false;
    audio64_run(60u);
    until_played(4410u);
    game_pitch(1u, 0x7800u);       /* (the new ring, young) */
    next_look();
    CHECK(O.phase == KUI_TOY_CDDA_OUT_SILENT && O.lends == 1u && O.lend.half[1] == (0x7800u | 1u << 10));
    for(unsigned n = 0; n < 50u; ++n) {
        const uint32_t found = O.lend.half[3];
        game_pitch(1u, 0x7800u + n);
        beat(13021u);
        if(O.lend.half[3] == found)beat(13021u);
        CHECK(O.lend.half[3] == found + 1u && !reg[63][6] && !reg[62][6] && O.phase == KUI_TOY_CDDA_OUT_SILENT);
    }
    CHECK(!O.back);
    audio64_run(1300u);
    CHECK((O.back & 0xffffu) == 1u);
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(1000u);
    CHECK(sounding() && wrong_frames == wrong);
    printf("PASS LEND: the right channel's pitch alone, each word found within two looks; WR %08X\n", O.lend.word[1]);
}
/* A ring begun again for a moved register is marked until the next start
 * over: one begun again when the card handed nothing on for longer than the
 * ring holds, then written 0.5 s into its run, is begun again, not lent;
 * the ring that write begins is marked, and a write 0.1 s into it lends. */
static void audio64_lend_mark(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    game_pitch(0u, 0x7800u);
    strict = false;
    audio64_run(100u);
    CHECK(O.lend.half[0] == 1u && O.restarts == 1u && !O.lends && O.why_detail);
    audio64_run(10000u);
    const uint32_t restarts = O.restarts;
    card_idle = true;
    audio64_run(2500u);
    card_idle = false;
    CHECK(O.underruns >= 1u && O.restarts > restarts && !O.why_detail);
    until_played(22050u);
    CHECK(O.played < 44100u);
    game_pitch(0u, 0x7801u);
    next_look();
    CHECK(!O.lends && O.lend.half[0] == 2u && O.phase == KUI_TOY_CDDA_OUT_OFF && O.why_detail);
    until_played(4410u);
    game_pitch(0u, 0x7802u);
    next_look();
    CHECK(O.lends == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why_detail == 0x10u && !O.rearms);
    printf("PASS LEND: a ring begun again for the card's silence, written 0.5 s into, begun again, not lent; a write "
        "0.1 s into the ring that began lends it\n");
}
/* Test 95's review: a game that writes its idle port's pitch every 1.2, 1.5
 * or 1.8 s. A take's return keys a ring on at a phase of its own against
 * the writes; the next write, within a second of that key-on, begins the
 * ring again (it was not begun for a moved register), and each write after
 * finds a ring a second and more into its run. At either phase of the take:
 * no play lent, RT the take's return alone, the music on for 95% and more of
 * the 30 s after the return. */
static void lend_writes(uint32_t ms, uint64_t period, uint64_t *next, unsigned long *count, uint64_t *heard) {
    for(const uint64_t until = now + (uint64_t)ms * SECOND / 1000u; now < until;) {
        if(now >= *next) {
            if(!ram[ports_at + 62u])game_pitch(0u, 0x7800u);
            ++*count;
            *next += period;
        }
        const uint64_t before = now;
        const bool on = sounding();
        beat(4000u + (uint32_t)(*count * 37u % 1000u));
        if(on)*heard += now - before;
    }
}
static void audio64_lend_writer(void) {
    static const uint32_t periods[] = {1200u, 1500u, 1800u};
    uint64_t least = 100u;
    for(unsigned p = 0; p < sizeof(periods) / sizeof(periods[0]); ++p) {
        for(unsigned phase = 0; phase < 2u; ++phase) {
            const uint64_t period = (uint64_t)periods[p] * SECOND / 1000u;
            fresh();
            toy_audio64();
            ppm = 2489;
            play(1000u, 900000u, 0u, 0);
            strict = false;
            audio64_run(3000u);
            uint64_t next = now, heard = 0u;
            unsigned long count = 0u;
            lend_writes(5000u + phase * periods[p] / 2u, period, &next, &count, &heard);
            CHECK(!O.lends && !O.back && O.lend.half[0] >= 3u);
            game_sound(0u);
            lend_writes(500u, period, &next, &count, &heard);
            game_sound_ends(0u);
            for(unsigned n = 0; !O.back; ++n) {
                CHECK(n < 300u);
                lend_writes(10u, period, &next, &count, &heard);
            }
            const uint32_t moved = O.lend.half[0];
            heard = 0u;
            lend_writes(30000u, period, &next, &count, &heard);
            const uint64_t music = heard * 100u / (30u * SECOND);
            if(music < least)least = music;
            CHECK(!O.lends && (O.back & 0xffffu) == 1u && O.takes == 1u && !O.rearms &&
                O.lend.half[0] + 1u >= moved + 30000u / periods[p] && music >= 95u);
        }
    }
    printf("PASS LEND: a pitch written every 1.2, 1.5 or 1.8 s, a take's return at two phases of it: no play lent, RT "
        "the take's alone, the music on for %u%% and more of the 30 s after\n", (unsigned)least);
}
/* MANATEE 2 keeps its rule: the ninth moved register gives the play up, and
 * nothing of LEND's is counted but the pitch word, which every family keeps
 * for the report. */
static void lend_manatee(void) {
    fresh();
    manatee2();
    play(1000u, 9000u, 0u, 0);
    run(1000u);
    for(unsigned times = 1; times <= 9u; ++times) {
        reg[62][6] = 0x0800u;
        strict = false;
        run(40u);
        strict = true;
        run(1000u);
    }
    CHECK(silent() && O.why == KUI_TOY_CDDA_OUT_WHY_FLAP && O.restarts == 8u && !O.lends && !O.lend.half[0] &&
        O.lend.half[1] == 0x0800u && !O.lend.word[1]);
    run(3000u);
    CHECK(silent() && !O.back && !O.lend.word[1]);
    printf("PASS LEND: MANATEE 2's ninth moved register gives the play up, as before; nothing of LEND's counted\n");
}
#endif

#if KUI_TOY_CDDA_RESERVE
/* ---- Test 99: the reserve kept through the music's silences ---- */
static bool marked(unsigned side) { return ram[ports_at + 62u + side] == 0xffu && !game_holds[side]; }
/* Ports 62 and 63 marked from the first look, kept through a pause and the
 * play's start again, ports 60 and 61 left as they stand. */
static void reserve_marks(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    ram[ports_at + 61u] = 0xffu;               /* a sound of the game's on 61 */
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding() && marked(0u) && marked(1u) && marks == 2u && !ram[ports_at + 60u] && ram[ports_at + 61u] == 0xffu);
    D.state = KUI_TOY_CDDA_PAUSED;
    audio64_run(2000u);
    CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_OFF && marked(0u) && marked(1u) && !O.places && marks == 2u);
    D.base_counter = tcnt();
    D.state = KUI_TOY_CDDA_PLAYING;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK(sounding() && !O.takes && O.keys == 2u && marks == 2u && wrong_frames == wrong && !O.places);
    printf("PASS RESERVE (Test 99): 62 and 63 marked from the first look and through a pause, 60 and 61 as they stand\n");
}
/* The game's 0x93 of a marked port while the music is paused: seen by its
 * key (PL 1), the music waits for it, never stores to its channel (the
 * model's own check), leaves its end at 0 for the game to see until the
 * music's next prime, then marks it again and plays on. */
static void reserve_silent_play(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    D.state = KUI_TOY_CDDA_PAUSED;
    audio64_run(500u);
    CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_OFF && marked(0u));
    strict = false;
    game_play(0u);
    audio64_run(100u);
    /* (In a pause the output rests: no look is made until the play goes on.) */
    CHECK(!O.places && !O.place_at && game_holds[0] && voice[62].active && ram[ports_at + 62u] == 0xffu);
    D.base_counter = tcnt();
    D.state = KUI_TOY_CDDA_PLAYING;
    audio64_run(2000u);
    CHECK(O.places == 1u && (O.place_at & UINT32_C(0xff0000)) && O.phase == KUI_TOY_CDDA_OUT_SILENT &&
        O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.takes == 1u && voice[62].active && reg[62][1] == 0x1234u && marked(1u));
    game_end(0u);
    audio64_run(500u);
    CHECK(!ram[ports_at + 62u] && marked(1u) && O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.back);
    audio64_run(1500u);
    CHECK((O.back & 0xffffu) == 1u && marked(0u) && marked(1u));
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK(sounding() && wrong_frames == wrong && O.places == 1u && O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_RUN);
    printf("PASS RESERVE: the game's play of a marked port in a pause is seen by its key, waited for, its end left at 0 "
        "until the music primes again\n");
}
/* A game sound over the mark that begins and ends inside a pause: its 0
 * stood for the rest of the pause; the first look of the play's going on
 * marks the port again, and the music plays on with no take. */
static void reserve_pause_sound(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    D.state = KUI_TOY_CDDA_PAUSED;
    audio64_run(500u);
    strict = false;
    game_play(1u);
    audio64_run(300u);
    game_end(1u);
    audio64_run(700u);
    CHECK(!ram[ports_at + 63u] && marked(0u) && !O.places);
    D.base_counter = tcnt();
    D.state = KUI_TOY_CDDA_PLAYING;
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK(sounding() && marked(0u) && marked(1u) && !O.takes && !O.places && wrong_frames == wrong && O.keys == 2u);
    printf("PASS RESERVE: a sound of the game's over the mark, begun and ended in a pause, leaves its 0 for the pause; "
        "the music goes on\n");
}
/* The game's 0x93 over the mark while the music is keyed: a take by the
 * first register (detail 8), PL 0; the end at 0 for the game, then back. */
static void reserve_run_take(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    CHECK(sounding() && marked(0u) && marked(1u));
    strict = false;
    game_play(1u);
    audio64_run(100u);
    CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && O.why_detail == 8u && (O.place_at & UINT32_C(0xff000000)) &&
        !O.places && voice[63].active && !voice[62].active && marked(0u));
    game_end(1u);
    audio64_run(500u);
    CHECK(!ram[ports_at + 63u] && marked(0u) && !O.back);
    audio64_run(1500u);
    CHECK((O.back & 0xffffu) == 1u && marked(0u) && marked(1u));
    strict = true;
    const unsigned long wrong = wrong_frames;
    audio64_run(3000u);
    CHECK(sounding() && wrong_frames == wrong && O.takes == 1u && !O.places);
    printf("PASS RESERVE: the game's play over the mark of a keyed port is a take by its first register, its end left "
        "at 0, then back\n");
}
/* A sound of the game's on 62 at the first look: the game's (not counted
 * in PL), only 63 marked, until its end and the music's prime. */
static void reserve_first_look(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    game_play(0u);
    play(1000u, 9000u, 0u, 0);
    strict = false;
    audio64_run(1000u);
    CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.keys && marked(1u) && game_holds[0] && marks == 1u &&
        !O.places);
    game_end(0u);
    audio64_run(500u);
    CHECK(!ram[ports_at + 62u] && !O.back);
    audio64_run(1500u);
    CHECK((O.back & 0xffffu) == 1u && marked(0u) && marks == 2u);
    audio64_run(3000u);
    CHECK(sounding() && O.keys == 1u);
    printf("PASS RESERVE: a sound of the game's at the first look is its own until its end and the music's prime\n");
}
/* A lent play whose other, marked channel the game plays while silent: seen
 * by its key (PL 1), both waited for, each end left at 0, then back. */
static void reserve_lent_other(void) {
    fresh();
    toy_audio64();
    ppm = 2489;
    play(1000u, 9000u, 0u, 0);
    audio64_run(3000u);
    strict = false;
    game_play(1u);
    audio64_run(200u);
    CHECK(O.takes == 1u && O.phase == KUI_TOY_CDDA_OUT_SILENT && marked(0u));
    game_play(0u);
    audio64_run(200u);
    CHECK(O.places == 1u && game_holds[0] && game_holds[1]);
    game_end(1u);
    voice[63].active = false;                  /* (its one-shot played out: the poll's end saw it stand) */
    game_owns = true;                          /* (one flag for both: the game still plays 62) */
    audio64_run(1500u);
    CHECK(!ram[ports_at + 63u] && !O.back && O.phase == KUI_TOY_CDDA_OUT_SILENT);
    game_end(0u);
    voice[62].active = false;
    audio64_run(500u);
    CHECK(!ram[ports_at + 62u] && !ram[ports_at + 63u] && !O.back);
    audio64_run(1500u);
    CHECK((O.back & 0xffffu) == 1u && marked(0u) && marked(1u));
    audio64_run(3000u);
    CHECK(sounding());
    printf("PASS RESERVE: the other channel of a lent play, played by the game while silent, is waited for as well\n");
}
/* ---- Test 100: slots 62 and 63 reserved in Toy Commander's own table ---- */
static void reserve_slots(void) {
    /* Both programs, both slots free, stale owners: reserved at the first
     * heartbeat, music or none, the owners set to -1 first; then no store. */
    for(unsigned us = 0; us < 2u; ++us) {
        fresh();
        toy_audio64();
        ppm = 2489;
        game_word = us ? GAME_US : GAME_PAL;
        game_code_at = us ? UINT32_C(0x8c04a868) : UINT32_C(0x8c04a860);
        game_owner[0] = 0x1e3eu;
        game_owner[1] = 0x1f3fu;
        kui_toy_cdda_consumer_heartbeat();
        CHECK(game_flag[0] == 0xffu && game_flag[1] == 0xffu && game_owner[0] == UINT32_MAX && game_owner[1] == UINT32_MAX &&
            game_stores == 4u && O.lend.half[1] == 0x83u && !stores);
        play(1000u, 9000u, 0u, 0);
        audio64_run(3000u);
        CHECK(sounding() && game_stores == 4u && O.lend.half[1] == 0x83u && game_reads > 1000u);
    }
    /* Slot 62 the game's: left alone while its wanted entry has a number,
     * and while its flag still stands behind the game's stop; reserved once
     * the game's commit has cleared the flag. */
    fresh();
    toy_audio64();
    game_word = GAME_PAL;
    game_code_at = UINT32_C(0x8c04a860);
    game_wanted[0] = 7u;
    game_flag[0] = 0xffu;
    game_owner[0] = 0x1e3eu;
    kui_toy_cdda_consumer_heartbeat();
    CHECK(game_stores == 2u && game_owner[0] == 0x1e3eu && game_flag[1] == 0xffu && O.lend.half[1] == 0x82u);
    game_wanted[0] = 0u;
    game_owner[0] = UINT32_MAX;                /* (the game's stop: entry cleared, owner -1) */
    kui_toy_cdda_consumer_heartbeat();
    CHECK(game_stores == 2u && O.lend.half[1] == 0x83u);
    game_flag[0] = 0u;                         /* (its commit closed the port) */
    game_owner[0] = 0x1e3eu;                   /* (or a stale owner behind a stop of all) */
    kui_toy_cdda_consumer_heartbeat();
    CHECK(game_stores == 4u && game_flag[0] == 0xffu && game_owner[0] == UINT32_MAX && O.lend.half[1] == 0x83u);
    /* The game takes a slot in the look's own gap (set up behind its
     * allocator's read): it is the game's again, and nothing is stored. */
    game_wanted[1] = 9u;
    game_owner[1] = 0x2f3fu;
    kui_toy_cdda_consumer_heartbeat();
    CHECK(game_stores == 4u && game_owner[1] == 0x2f3fu && O.lend.half[1] == 0x81u);
    /* Another program: no read, no store. Toy Commander's digest over other
     * code (its allocator's words not there): read, never stored. */
    fresh();
    toy_audio64();
    play(1000u, 9000u, 0u, 0);
    audio64_run(1000u);
    CHECK(sounding() && !game_reads && !game_stores && !O.lend.half[1]);
    for(unsigned wrong = 0; wrong < 4u; ++wrong) {
        fresh();
        toy_audio64();
        game_word = GAME_US;
        /* (0: its code nowhere; 1 to 3: one of the three words another's.) */
        game_code_at = wrong ? UINT32_C(0x8c04a868) : 0u;
        game_code_wrong = wrong;
        play(1000u, 9000u, 0u, 0);
        audio64_run(1000u);
        CHECK(sounding() && game_reads && !game_stores && !O.lend.half[1]);
    }
    printf("PASS RESERVE (Test 100): slots 62 and 63 reserved in Toy Commander's own table, PAL and US, from the first "
        "heartbeat; a slot the game holds left until it lets go; no store once reserved; nothing for any other program\n");
}
#endif

/* Plays wholly inside a track the card does not hold, as every play of a game
 * that K-UI starts on its own reader with CD music Off
 * (docs/cdda-music-off.md): silence from the first frame, the drive let go on
 * at once and left to its own end. One piece after another, as NBA Showtime
 * asks for them, one for ever, and a pause in it. (The last scenario: it moves
 * no other one's heartbeats.) */
static void unheld(void) {
    for(unsigned build = 0; build < (KUI_TOY_CDDA_AUDIO64 ? 3u : 2u); ++build) {
        fresh();
        if(build == 0u)manatee2();
        else if(build == 1u)manatee1(false);
#if KUI_TOY_CDDA_AUDIO64
        else toy_audio64();
#endif
        refuse_track = 4u;
        for(unsigned piece = 0; piece < 20u; ++piece) {
            const uint32_t first = 7000u + 90u * piece, sectors = 75u + 5u * (piece % 4u);
            const unsigned long before = heard_frames;
            play(first, first + sectors, 1u, 0);
            run(300u);
            CHECK(!D.hold && O.phase == KUI_TOY_CDDA_OUT_RUN && sounding() && starts == piece + 1u);
            run(sectors * 40u / 3u + 400u);
            /* From where the play was held for its ring to its end, and what
             * the chip plays until the output sees that. (The test ends the
             * drive's play itself.) */
            const unsigned long rest = (unsigned long)(heard_play.end - heard_play.base) * 588u, played = heard_frames - before;
            CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_SILENT && !O.why && played >= rest && played < rest + 4096u);
            D.state = KUI_TOY_CDDA_ENDED;
            ++D.generation;
            run(100u);
            CHECK(O.phase == KUI_TOY_CDDA_OUT_OFF && !O.asked);
        }
        play(7000u, 9000u, 0u, 0);
        run(60000u);
        CHECK(sounding() && O.phase == KUI_TOY_CDDA_OUT_RUN);
        D.state = KUI_TOY_CDDA_PAUSED;
        run(200u);
        CHECK(silent() && O.phase == KUI_TOY_CDDA_OUT_OFF);
        D.base_counter = tcnt();
        D.base_offset = 0;
        D.state = KUI_TOY_CDDA_PLAYING;
        run(1000u);
        /* (ADPCM: the chip's decoder swings by its least step about nothing.) */
        CHECK(sounding() && !D.hold && loudest < 32 && !wrong_frames && !O.underruns && !O.restarts && !card_bytes && O.refusals >= 21u);
        printf("PASS a track the card does not hold, on %s: 20 pieces, a play for ever and a pause: %lu frames, every one silence\n",
            build == 0u ? "MANATEE 2.00.09" : build == 1u ? "MANATEE 1.01.3b" : "AUDIO64 1.80d.2", heard_frames);
    }
}

int main(void) {
    (void)sizes;
    for(unsigned build = 0; build < 3u; ++build)plays_through(build, false);
    if(KUI_TOY_CDDA_SPARE)
        for(unsigned build = 0; build < 3u; ++build)plays_through(build, true);
    pieces();
    drifting(2450);
    drifting(-6000);
    clocked();
    framed();
    families();
    refused();
    placing();
    contested();
    starved();
    volume();
    endings();
    last_frames();
    aligned();
    ends_together();
    /* (L2's scenario is the spare ring's: its dips are measured against a ring of a fifth of a second.) */
    /* (Test 96, RESERVE: L2 is not kept.) */
    if(KUI_TOY_CDDA_SPARE && !KUI_TOY_CDDA_RESERVE)leads();
#if KUI_TOY_CDDA_AUDIO64
    audio64_builds();
#if !KUI_TOY_CDDA_RESERVE
    /* (Under RESERVE the bytes of 62 and 63 are the output's marks: its own
     * scenarios below replace the channels' and the return's and lend's,
     * which hold the bytes to be the game's alone; those run in ways 11111
     * and 111111.) */
    audio64_channels();
#else
    (void)audio64_channels;
#endif
    audio64_stops();
    audio64_guards();
    audio64_history();
    audio64_clock();
    audio64_f1();
#if KUI_TOY_CDDA_RESERVE
    reserve_marks();
    reserve_silent_play();
    reserve_pause_sound();
    reserve_run_take();
    reserve_first_look();
    reserve_lent_other();
    reserve_slots();
    unheld();
    printf("CD-music output: %lu checks passed (VOLUME %d, ADPCM %d, SPARE %d, AUDIO64 1, RETURN 1, LEND 1, RESERVE 1); host "
        "model only\n", checks, KUI_TOY_CDDA_VOLUME, KUI_TOY_CDDA_ADPCM, KUI_TOY_CDDA_SPARE);
    return 0;
#endif
#if KUI_TOY_CDDA_RETURN
    audio64_return();
    audio64_return_both();
    manatee_keeps_take();
    audio64_return_ends();
    audio64_return_prime();
    audio64_return_stray();
    audio64_return_new_play();
    audio64_return_faithful();
    audio64_first_after_game();
    others_start_unchanged();
    audio64_stray_hold();
    audio64_return_first_look();
    audio64_strobe_at_key_on();
    audio64_return_second();
    audio64_many_returns();
    audio64_lent_key_off_again();
    audio64_stale_clock();
    audio64_race();
    audio64_group_play_held();
    audio64_return_wrap();
#endif
#if KUI_TOY_CDDA_LEND
    audio64_lend_old();
    audio64_lend_young();
    audio64_lend_second();
    audio64_lend_torn();
    audio64_lend_take();
    audio64_lend_right();
    audio64_lend_mark();
    audio64_lend_writer();
    lend_manatee();
    unheld();
    printf("CD-music output: %lu checks passed (VOLUME %d, ADPCM %d, SPARE %d, AUDIO64 1, RETURN %d, LEND 1); host model "
        "only\n", checks, KUI_TOY_CDDA_VOLUME, KUI_TOY_CDDA_ADPCM, KUI_TOY_CDDA_SPARE, KUI_TOY_CDDA_RETURN);
#else
    unheld();
    printf("CD-music output: %lu checks passed (VOLUME %d, ADPCM %d, SPARE %d, AUDIO64 1, RETURN %d); host model only\n",
        checks, KUI_TOY_CDDA_VOLUME, KUI_TOY_CDDA_ADPCM, KUI_TOY_CDDA_SPARE, KUI_TOY_CDDA_RETURN);
#endif
#else
    unheld();
    printf("CD-music output: %lu checks passed (VOLUME %d, ADPCM %d, SPARE %d); host model only\n", checks, KUI_TOY_CDDA_VOLUME,
        KUI_TOY_CDDA_ADPCM, KUI_TOY_CDDA_SPARE);
#endif
    return 0;
}
