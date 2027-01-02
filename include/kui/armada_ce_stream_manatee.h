/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_ARMADA_CE_STREAM_MANATEE_H
#define KUI_ARMADA_CE_STREAM_MANATEE_H
#include <stdbool.h>
#include <stdint.h>

/* KUI_CE_CDDA_OUTPUT=manatee: the CD music of a Windows CE game that never
 * opens DirectSound, because it plays all its sound through Sega's
 * MANATEE.DRV (docs/wince-cdda-manatee.md).
 *
 * The music's 16-bit stereo audio lies in a ring in the stream pool. The CE
 * worker thread codes it as 4-bit ADPCM into a small ring in sound RAM that
 * no MANATEE build uses, and plays that ring on the two top channels, which
 * the driver's own records show unused. What is known of the driver, and the
 * order of the register writes, are the native reader's
 * (src/loader/toy_cdda_output.c), proven there on the console. */

/* MANATEE 2: 0x16000..0x17FFF, 8,128 frames a side, 184 ms. MANATEE 1 (from
 * 1.01.37): 0x15000..0x17FFF, 12,224 frames, 277 ms. */
#define KUI_CE_MANATEE_FRAMES_GEN2 8128u
#define KUI_CE_MANATEE_FRAMES_GEN1 12224u

enum kui_ce_manatee_phase {
    KUI_CE_MANATEE_OFF,   /* no play */
    KUI_CE_MANATEE_WAIT,  /* a play, and no driver, no proof of its records, a channel in use, or a rest */
    KUI_CE_MANATEE_PRIME, /* the ring is cleared and filled, nothing keyed on */
    KUI_CE_MANATEE_RUN    /* both channels sound */
};
struct kui_ce_manatee_coder { int32_t signal; uint32_t step; };
struct kui_ce_manatee {
    /* The audio's own ring, in bytes; its size a multiple of 32. */
    const uint8_t *pcm;
    uint32_t pcm_bytes, take_at;
    uint64_t taken;
    uint32_t phase;
    /* The driver admitted, and what follows from its family (2 or 1). */
    uint32_t family, version, hash, channel[2], ring, frames, placed, wiped;
    /* The ring since its key-on: frames written and played; where the next go. */
    uint32_t at, written, played, keyed, key_count, key_ms, count, count_ms;
    struct kui_ce_manatee_coder coder[2];
    uint32_t level[2], level_set[2], mixer_zero;
    uint32_t rearms, resting, rest_ms, pump_ms, pumped;
    uint32_t over;
    uint32_t look_ms, pressed, waiting, waits; /* the ring can wait no longer; this visit left the card alone; how many in a row */
    uint32_t padded, hungry; /* silence stands up to this frame; the ring ran dry (2: for want of audio) */
    /* For the report. */
    uint32_t keys, again, drops, takes, lost, dry, clock, moved, fallbacks;
    uint32_t skipped, timeouts, faults, gap_ms, lead_least;
};
extern struct kui_ce_manatee kui_ce_manatee;

/* A play begins at the first byte of the PCM ring. Nothing sounds yet. */
void kui_ce_manatee_start(const uint8_t *pcm, uint32_t bytes);
/* The play is over: both channels keyed off. False: the bus did not allow it
 * now; call again. */
bool kui_ce_manatee_stop(void);
/* The game is over and its report is about to be drawn: no visit comes any
 * more, and the ring would repeat its last 184 ms until the power goes off.
 * A sound DMA that was set up and never started no longer counts. */
void kui_ce_manatee_end(void);
/* One visit of the worker's: looks at the driver and the ring, puts right what
 * is not as it was left, and fills the ring from the PCM ring as far as it is
 * filled. produced: bytes of the play put into the PCM ring so far. It sleeps
 * never, and leaves the ring for the next visit while the card sends a long
 * run and the ring can wait. Interrupts are masked only for single stretches:
 * the longest look, after the rest of one card block where that is coming. */
void kui_ce_manatee_pump(uint64_t produced, uint32_t now_ms);
/* Where the play stands in the PCM ring: the byte the speaker is at, and the
 * next byte to be taken. Bytes between them may still be read again. */
uint32_t kui_ce_manatee_play_cursor(void);
uint32_t kui_ce_manatee_take_cursor(void);
#endif
