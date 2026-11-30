/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_TOY_CDDA_OUTPUT_H
#define KUI_TOY_CDDA_OUTPUT_H
/* Test 85 (OUTPUT, VOLUME): the CD music of Test 84's drive, heard
 * (src/loader/toy_cdda_output.c, docs/cdda-background-test-85.md). */
#include <stdint.h>

/* Test 93 (AUDIO64, src/loader/toy_cdda_output.c): the output's state for
 * a build with it, which every part that reads the state is compiled with. */
#if defined(KUI_TOY_CDDA_AUDIO64) && KUI_TOY_CDDA_AUDIO64
#define KUI_TOY_CDDA_OUTPUT_AUDIO64 1
#else
#define KUI_TOY_CDDA_OUTPUT_AUDIO64 0
#endif
/* Test 94 (RETURN): likewise. */
#if defined(KUI_TOY_CDDA_RETURN) && KUI_TOY_CDDA_RETURN
#define KUI_TOY_CDDA_OUTPUT_RETURN 1
#else
#define KUI_TOY_CDDA_OUTPUT_RETURN 0
#endif
/* Test 95 (LEND): likewise. */
#if defined(KUI_TOY_CDDA_LEND) && KUI_TOY_CDDA_LEND
#define KUI_TOY_CDDA_OUTPUT_LEND 1
#else
#define KUI_TOY_CDDA_OUTPUT_LEND 0
#endif

enum kui_toy_cdda_output_phase {
    KUI_TOY_CDDA_OUT_OFF = 0u,     /* no play, or between plays: nothing of ours sounds */
    KUI_TOY_CDDA_OUT_PRIME = 1u,   /* the ring is being filled from its first frame */
    KUI_TOY_CDDA_OUT_RUN = 2u,     /* both channels loop the ring */
    KUI_TOY_CDDA_OUT_SILENT = 3u   /* this play stays silent: why says why (NONE: it has ended) */
};
/* Why a play is silent, the first reason of the play. */
enum kui_toy_cdda_output_why {
    KUI_TOY_CDDA_OUT_WHY_NONE = 0u,
    KUI_TOY_CDDA_OUT_WHY_DRIVER = 1u,  /* no admitted sound driver runs */
    KUI_TOY_CDDA_OUT_WHY_ARM = 2u,     /* the sound CPU is held in reset */
    KUI_TOY_CDDA_OUT_WHY_ID = 3u,      /* the driver's identity changed under the play */
    KUI_TOY_CDDA_OUT_WHY_PROOF = 4u,   /* the driver's records do not prove the two channels (detail 1: they leave none) */
    KUI_TOY_CDDA_OUT_WHY_RING = 5u,    /* no free place for the ring, or it was lost (detail) */
    KUI_TOY_CDDA_OUT_WHY_TAKE = 6u,    /* the driver took a channel (detail: which) */
    KUI_TOY_CDDA_OUT_WHY_FLAP = 7u,    /* keyed off behind our back too often in one play */
    KUI_TOY_CDDA_OUT_WHY_CLOCK = 8u    /* the timer left the Toy profile; detail 2: the driver's count is no clock */
};
/* RING's detail: no place among the table's pairs; a pair the reading does
 * not explain (0x100 + its index); a pair came to lie in the ring; a guard
 * line was overwritten. */
/* PROOF's detail: MANATEE 2's split of the 64 channels, as the game set it,
 * has fewer than two stream ports; (Test 93, AUDIO64) the driver is the
 * MIDI/DA hybrid of the version bytes AUDIO64's builds share, whose ports
 * are not the standalone builds' (its ports' base word 0x00801800). */
#define KUI_TOY_CDDA_OUT_PROOF_SPLIT 1u
#define KUI_TOY_CDDA_OUT_PROOF_HYBRID 2u
#define KUI_TOY_CDDA_OUT_RING_NONE 1u
#define KUI_TOY_CDDA_OUT_RING_TABLE 2u
#define KUI_TOY_CDDA_OUT_RING_GUARD 3u
#define KUI_TOY_CDDA_OUT_RING_PAIR 0x100u

/* One plane's ADPCM decoder as the chip's stands behind the frames written. */
struct kui_toy_cdda_coder {
    int32_t signal;
    uint32_t step;
};
struct kui_toy_cdda_output {
    uint32_t phase, why, why_detail;
    /* The drive's play this output follows (started: it follows one), the
     * driver it was admitted for (its version word, its build date's hash,
     * its family), and the version word and date hash of the driver last
     * looked at, admitted or not. */
    uint32_t generation, started, version, hash, family, seen_version, seen_hash;
    /* The two channels (the left plane's, the right plane's), the ring's
     * place in sound memory (its first guard line), a plane's frames, and
     * the search for a place: its step, its candidate, the bytes cleared;
     * spare: the place is the driver's spare memory, not one of the table's. */
    uint32_t channel[2], ring, frames, placed, place_try, place_at, wiped, spare;
    /* The audio still to come: the next sector to ask the card for, the end
     * of the piece being read, passes left (0: for ever), whether the last
     * pass's end is written and at which frame. segment names the piece to
     * the card; track its track (0: a gap); got its bytes so far; card the
     * card's last answer for it; asked: the card holds a wish of ours;
     * broken: bytes were lost on the way into the ring. */
    uint32_t sector, piece_end, passes, finished, audio_end, segment, track, got, card, asked, broken;
    /* Frames written into the ring since its first frame and where in the
     * ring the next go, TMU0 and the driver's count at key-on, frames
     * played when last looked and TMU0 at that look, the same for the look
     * that last saw the count move, and the bytes of a unit of frames not
     * yet whole (16-bit samples: two frames; ADPCM: eight, with each
     * plane's coder). */
    uint32_t written, at, key_tick, key_count, played, played_tick, moved, moved_tick, carried;
    uint8_t carry[32];
    struct kui_toy_cdda_coder coder[2];
    /* What each channel's level and pan word should be now, what was last
     * written, the CD mixers as last read, heartbeats they read nothing,
     * and MANATEE 2's own level bytes when they stood in for them (Test 94,
     * RETURN: not kept, as no report reads them). For the report: the
     * least frames a look found the ring ahead of the chip (from the first
     * key-on), and the longest TMU0 time between two looks at a ring that
     * runs. */
#if KUI_TOY_CDDA_OUTPUT_LEND
    /* (Test 95, LEND: MANATEE 2's own level bytes, which no report has read
     * since Test 94's, the least lead of every look and the longest wait
     * between two looks are not kept: LD's place holds MV.) */
    uint32_t level[2], level_set[2], mixer[2], mixer_zero;
#else
    uint32_t level[2], level_set[2], mixer[2], mixer_zero, shadow, lead_least, gap_longest;
#endif
    /* Test 89, for the report: the same least, of the looks a second and
     * more into their ring alone. A ring is keyed on with a tenth of a
     * second written and fills from there: lead_least is mostly a play's
     * start, this one its run. */
    uint32_t lead_run;
#if !KUI_TOY_CDDA_OUTPUT_AUDIO64
    /* Test 89, read only, for the report: the sound chip's timers B and C
     * as this side of the bus reads them. Their counts as first read in
     * bytes 3 and 1, and in bytes 2 and 0 the bits of each seen to differ
     * from that at a later look (timed: one look has been made). Test 93
     * (AUDIO64) leaves them out: Test 90 answered what they asked (neither
     * reads back as a count), and its room is AUDIO64's. */
    uint32_t timed, timers;
#endif
    /* For the report: the last level written that was one (Test 94,
     * RETURN: none kept); and the two clocks: the driver's count of 4 ms of
     * the chip's time and TMU0 when first looked at in a play that ran, and
     * how far each has gone since. */
#if KUI_TOY_CDDA_OUTPUT_LEND
    /* Test 95 (LEND), in the places of the last levels (RETURN keeps none)
     * and of the two clocks' look (AT and TM, answered since Test 87), for
     * the report, 16 bits each, modulo: half 0, rings begun again under
     * AUDIO64 for a register of the ring the game moved a second and more
     * into it; half 1, the last pitch word the running look found the game
     * had written (bit 10, which the chip does not use: the right plane's channel); half 2, the looks of
     * a lent play with both ports' bytes 0; half 3, those of them that found
     * a pitch the game had written. Word 0 is MV, word 1 WR. */
    union { uint16_t half[4]; uint32_t word[2]; } lend;
#else
    uint32_t level_last[2], clocked, chip_first, tmu_first, chip_ticks, tmu_ticks;
#endif
    uint32_t last_tick, keyed, rearms;
    /* Counted for the report: heartbeats that used the bus, the longest and
     * all of their TMU0 ticks (the card's time included), bytes written to
     * the ring, key-ons, starts over (after an underrun, a lost byte, a
     * count TMU0 does not bear out or a key dropped), and the reasons one
     * by one. */
    uint32_t heartbeats, longest, bus_ticks, bytes, keys, restarts;
    uint32_t takes, drops, fixes, underruns, clock_faults, rekeys, fallbacks;
#if KUI_TOY_CDDA_OUTPUT_RETURN
    /* Test 94 (RETURN), in the place of the frames of silence written, which
     * no report has read since Test 85's: plays that came back to their
     * channels under AUDIO64, and <<16 the sum of the game's holds before
     * them, in whole 2^16 ticks of TMU0. */
    uint32_t skipped_bl, skipped_dma, skipped_stack, timeouts, places, back, refusals;
#else
    uint32_t skipped_bl, skipped_dma, skipped_stack, timeouts, places, silence_frames, refusals;
#endif
#if KUI_TOY_CDDA_OUTPUT_LEND
    /* (Test 95, LEND: in the place of the rings lost to a pair of the
     * table, which the spare ring is in none of: plays lent for a register
     * the game moved within a second of the key-on of a ring begun again for
     * a moved register.) */
    uint32_t faults, lost_guard, lends;
#else
    uint32_t faults, lost_guard, lost_table;
#endif
#if !KUI_TOY_CDDA_OUTPUT_AUDIO64
    /* (TMU0 from a ring's start to its key-on: no report has read it since
     * Test 85's. Test 93 (AUDIO64) leaves it out.) */
    uint32_t prime_ticks;
#endif
};
extern struct kui_toy_cdda_output kui_toy_cdda_output;
/* The completion that calls the audio's consumer admits as little as 256
 * bytes of the worker's private stack below it (stack_valid,
 * src/loader/vmu_native_passive.c). The output goes deeper: it asks the
 * worker how much of that stack lies below its caller, and a heartbeat with
 * less than this is counted and not made
 * (tests/test_toy_cdda_card_linked.py holds the output's depth to it). */
#define KUI_TOY_CDDA_OUTPUT_STACK 768u
uint32_t kui_vmu_native_passive_stack_room(void);
/* The worker's heartbeat, after the survey's. */
void kui_toy_cdda_output_heartbeat(void);
/* Before the terminal report's pages and loan: nothing of ours sounds on. */
void kui_toy_cdda_output_terminal(void);
#endif
