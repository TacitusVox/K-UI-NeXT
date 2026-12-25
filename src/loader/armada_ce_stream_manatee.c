/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/target.h"
#include "kui/armada_ce_stream_manatee.h"
#include <stddef.h>

#if !defined(KUI_ARMADA_CE_STREAM_MANATEE) || KUI_ARMADA_CE_STREAM_MANATEE != 1
#error "Only a stream module built with KUI_CE_CDDA_OUTPUT=manatee plays through the game's sound driver"
#endif

/* Windows CE CD music through a game's MANATEE driver, for a worker thread
 * (kernel mode, interrupts open) in place of a DirectSound buffer.
 *
 * Every store goes to one of two places: the ring in the driver's spare sound
 * RAM, or registers +0x00..+0x44 of the two channels its records show unused.
 * Each stretch on the sound bus runs with interrupts masked, begins only when
 * no G2 DMA channel is enabled or running and the card receives nothing,
 * proves the driver again, and does at most eight accesses for each time the
 * G2 FIFO is seen empty. Coding the audio, the larger part of the work, is
 * done with interrupts open. */

struct kui_ce_manatee kui_ce_manatee;
#define M kui_ce_manatee

#define SOUND UINT32_C(0xa0800000)
#define CHANNELS UINT32_C(0xa0700000)
#define MIXER UINT32_C(0xa0702040)
#define ARM_RESET UINT32_C(0xa0702c00)
#define FIFO UINT32_C(0xa05f688c)
#define FIFO_MASK 0x31u
#define G2_DMA UINT32_C(0xa05f7800)
#define CARD_COUNT UINT32_C(0xffa00018)   /* DMA channel 1: bytes the card still sends */
#define CARD_CONTROL UINT32_C(0xffa0001c)
#define CARD_BLOCK 520u           /* no more than one block of the card's */
#define CARD_STILL 256u           /* looks without a byte: this reception has stopped */
#define CARD_LEAD 5292u           /* the ring can wait while 120 ms of it are left */
#define CARD_WAITS 4u             /* visits in a row that a silent ring waits */
#define EXEC UINT32_C(0x43455845) /* 'EXEC', MANATEE 2 running */
#define SEGA UINT32_C(0x41474553) /* 'SEGA', MANATEE 1 running */
#define RING_GEN2 UINT32_C(0x16000)
#define RING_GEN1 UINT32_C(0x15000)
#define COUNT_GEN2 UINT32_C(0x12418)
#define COUNT_GEN1 UINT32_C(0x13418)
#define CD_SHADOW UINT32_C(0x12470) /* MANATEE 2's copy of the CD levels and pans */
#define GUARD_BYTES 32u
#define GUARD UINT32_C(0x4b434452)
#define UNIT 8u                   /* frames a 32-bit word of one side holds */
#define WIPE UINT32_C(0x80808080) /* a step up, a step down: silence at any step */
#define COUNT_FRAMES 177u         /* the driver's count moves every 176.4 frames */
#define EDGE 64u
#define MARGIN (COUNT_FRAMES + EDGE)
#define PRIME_FRAMES 4410u        /* a tenth of a second written before a key-on */
#define CHUNK_UNITS 32u           /* 64 words a masked stretch */
#define CHUNKS 48u                /* at most 12,288 frames a visit: the whole ring */
#define PAD_FRAMES 4096u          /* 93 ms of silence after audio that has run out */
#define LOW_BYTES 37632u          /* a dry ring with less than one batch waiting: the supply */
#define REFILL_BYTES 132300u      /* then three quarters of a second must wait before a key-on */
#define POLL_LIMIT 1000u
#define REARMS 8u                 /* rings begun again within a second each; then a rest */
#define REST_MS 1000u
#define STILL_MS 200u             /* the driver's count standing still that long is no clock */
#define KEY_ON 0x4380u            /* key, loop, ADPCM that runs on across the loop */
#define KEY_BIT 0x4000u
#define KEY_EXECUTE 0x8000u
#define LEVEL_LEFT 0x0f1fu
#define LEVEL_RIGHT 0x0f0fu

#ifdef KUI_CE_MANATEE_HOST_TEST
extern uint32_t kui_ce_manatee_test_read(uint32_t address);
extern void kui_ce_manatee_test_write(uint32_t address, uint32_t value);
extern uint32_t kui_ce_manatee_test_mask(void);
extern void kui_ce_manatee_test_unmask(uint32_t saved);
#define read32 kui_ce_manatee_test_read
#define write32 kui_ce_manatee_test_write
#define mask_begin kui_ce_manatee_test_mask
#define mask_end kui_ce_manatee_test_unmask
#else
static uint32_t read32(uint32_t address) {return *(volatile const uint32_t *)(uintptr_t)address;}
static void write32(uint32_t address, uint32_t value) {*(volatile uint32_t *)(uintptr_t)address = value;}
static uint32_t mask_begin(void) {
    uint32_t sr = 0;
#if defined(KUI_ON_CONSOLE)
    __asm__ __volatile__("stc sr,%0" : "=r"(sr));
    __asm__ __volatile__("ldc %0,sr" : : "r"(sr | 0xf0u) : "memory");
#endif
    return sr;
}
static void mask_end(uint32_t sr) {
#if defined(KUI_ON_CONSOLE)
    __asm__ __volatile__("ldc %0,sr" : : "r"(sr) : "memory");
#else
    (void)sr;
#endif
}
#endif

struct bus {uint32_t polls, burst; bool ok;};
/* The card sends a byte every 0.64 us, or every 1.28, into DMA channel 1, and
 * waits for nobody. A read of the sound chip keeps the bus for longer than
 * that: the byte is lost, its block comes again, and the next ones come at half
 * speed. While interrupts are masked nothing new begins, so the rest of a
 * block is waited for, two thirds of a millisecond at most. A longer
 * reception, a run of the music's own, goes first as long as the ring can
 * wait. False: not now. */
static bool card_done(void) {
    uint32_t last = UINT32_MAX, still = 0u;
    for(;;) {
        const uint32_t control = read32(CARD_CONTROL), left = read32(CARD_COUNT);
        if((control & 0x0f03u) != 0x0901u || !left)return true;
        if(left > CARD_BLOCK)return M.pressed != 0u;
        if(left == last && ++still >= CARD_STILL)return true;
        if(left != last)still = 0u;
        last = left;
    }
}
/* A stretch on the sound bus. False: a G2 DMA is set up or running, and the
 * bus is its own; or the card goes first. */
static bool stretch(struct bus *b, uint32_t *sr) {
    *sr = mask_begin();
    if(!card_done()) {
        M.waiting = 1u;
        mask_end(*sr);
        return false;
    }
    for(uint32_t at = G2_DMA; at < G2_DMA + 0x80u; at += 0x20u)
        if(((M.over ? 0u : read32(at + 0x14u)) | read32(at + 0x18u)) & 1u) {
            ++M.skipped;
            mask_end(*sr);
            return false;
        }
    *b = (struct bus){0u, 0u, true};
    return true;
}
static bool drain(struct bus *b) {
    b->burst = 0u;
    while(b->ok) {
        if(!(read32(FIFO) & FIFO_MASK))return true;
        if(++b->polls >= POLL_LIMIT)b->ok = false;
    }
    return false;
}
/* The end of a stretch. (Not "finish": the build's checker finds the
 * controller's functions by name, and the card's transport has that one.) */
static bool leave(struct bus *b, uint32_t sr) {
    if(b->ok)(void)drain(b);
    if(!b->ok)++M.timeouts;
    mask_end(sr);
    return b->ok;
}
static bool turn(struct bus *b) {
    if((!b->burst || b->burst == 8u) && !drain(b))return false;
    ++b->burst;
    return b->ok;
}
/* A word the sound CPU may be writing: two reads that agree. */
static bool stable(struct bus *b, uint32_t address, uint32_t *value) {
    while(drain(b)) {
        const uint32_t first = read32(address), second = read32(address);
        if(first == second) {
            *value = first;
            return true;
        }
        if(++b->polls >= POLL_LIMIT)b->ok = false;
    }
    return false;
}
static bool sound(struct bus *b, uint32_t offset, uint32_t *value) {return stable(b, SOUND + offset, value);}
static uint32_t ring_bytes(void) {return M.frames + 2u * GUARD_BYTES;}
static uint32_t plane(unsigned side) {return M.ring + GUARD_BYTES + side * (M.frames / 2u);}
static uint32_t channel(unsigned side) {return CHANNELS + 0x80u * M.channel[side];}
/* The only places a store of this file may reach. */
static bool put(struct bus *b, uint32_t address, uint32_t value) {
    bool ours = M.placed && address - (SOUND + M.ring) < ring_bytes();
    for(unsigned side = 0; side < 2u; ++side)
        if(M.channel[side] && address - channel(side) <= 0x44u)ours = true;
    if(!ours || (address & 3u)) {
        ++M.faults;
        b->ok = false;
        return false;
    }
    if(!turn(b))return false;
    write32(address, value);
    return true;
}

/* 882 frames in five of the driver's counts, in every build admitted here. */
static uint32_t frames_counted(uint32_t counts) {return counts / 5u * 882u + counts % 5u * 882u / 5u;}
static uint32_t milliseconds(uint32_t frames) {return frames / 441u * 10u + frames % 441u * 10u / 441u;}
static uint32_t apart(uint32_t a, uint32_t b) {return a > b ? a - b : b - a;}
static uint32_t lead(void) {return M.written > M.played ? M.written - M.played : 0u;}
/* The same by the time since the last look, for a visit that has not looked. */
static uint32_t lead_by(uint32_t now) {
    const uint32_t gone = (now - M.look_ms) * 441u / 10u, ahead = lead();
    return ahead > gone ? ahead - gone : 0u;
}
/* Bytes from the frame at the speaker to the next to be taken, that frame's
 * whole unit of eight included: a ring begun again begins with a whole unit. */
static uint32_t behind(void) {return 4u * ((lead() + UNIT - 1u) & ~(UNIT - 1u));}

/* The driver's version bytes and running mark: MANATEE 2 (2.x), MANATEE 1
 * from 1.01.37. The builds the Windows CE games carry are among them. */
static uint32_t family_of(uint32_t version, uint32_t state) {
    if(version >> 24)return 0u;
    if((version & 255u) == 2u)return state == EXEC ? 2u : 0u;
    return (version & 0xffffu) == 0x0101u && (version >> 16) >= 0x37u && state == SEGA ? 1u : 0u;
}
/* The driver running now: 1 the admitted one (or one admitted now), 0 none or
 * another, -1 the bus. */
static int driver(struct bus *b) {
    uint32_t reset, version, state, date, hash = UINT32_C(0x811c9dc5);
    if(!stable(b, ARM_RESET, &reset))return -1;
    if(reset & 1u)return 0;
    if(!sound(b, 0x20u, &version) || !sound(b, 0xf8u, &state))return -1;
    const uint32_t family = family_of(version, state);
    if(!family)return 0;
    for(uint32_t at = 0x50u; at < 0x5cu; at += 4u) {
        if(!sound(b, at, &date))return -1;
        for(unsigned i = 0; i < 4u; ++i)hash = (hash ^ (date >> 8 * i & 255u)) * UINT32_C(0x01000193);
    }
    if(M.family)return version == M.version && hash == M.hash && family == M.family;
    M.version = version;
    M.hash = hash;
    M.family = family;
    M.channel[0] = family == 2u ? 62u : 61u;
    M.channel[1] = family == 2u ? 63u : 62u;
    return 1;
}
/* The admitted driver still runs: asked again by each stretch that stores. */
static bool same(struct bus *b) {
    uint32_t reset, version, state;
    return stable(b, ARM_RESET, &reset) && !(reset & 1u) && sound(b, 0x20u, &version) && version == M.version &&
        sound(b, 0xf8u, &state) && family_of(version, state) == M.family;
}
/* The two channels by the driver's own records: 1 read, with whether the game
 * uses each; 0 the records do not prove them, or leave no two; -1 the bus. A
 * game may take the two stream ports away while the ring sounds: neither
 * channel is then called the game's, and one that still names the ring is
 * keyed off (quiet). */
static int records(struct bus *b, bool busy[2]) {
    uint32_t word, other;
    busy[0] = busy[1] = false;
    if(M.family == 2u) {
        /* MIDI voices, one-shot ports and stream ports, 64 in all, the stream
         * ports the top channels from the base word on. */
        if(!sound(b, 0x12060u, &word) || !sound(b, 0x12068u, &other))return -1;
        const uint32_t streams = word >> 16 & 255u;
        if(streams < 2u || streams > 16u || (word & 255u) + (word >> 8 & 255u) + streams != 64u ||
           other != UINT32_C(0x00800000) + 0x80u * (64u - streams))return 0;
        for(unsigned side = 0; side < 2u; ++side) {
            if(!sound(b, 0x13800u + 0x40u * (streams - 2u + side), &word))return -1;
            busy[side] = word & 1u;
        }
        return 1;
    }
    bool used[2];
    for(unsigned side = 0; side < 2u; ++side) {
        const uint32_t at = 0x12080u + 12u * (M.channel[side] - 48u);
        if(!sound(b, at + 8u, &word) || !sound(b, at + 4u, &other))return -1;
        if(word != UINT32_C(0x00800000) + 0x80u * M.channel[side])return 0;
        used[side] = other != 0u;
    }
    busy[0] = used[0];
    busy[1] = used[1];
    return 1;
}
static bool guards(struct bus *b, bool store) {
    for(unsigned line = 0; line < 2u; ++line) {
        const uint32_t at = SOUND + M.ring + line * (ring_bytes() - GUARD_BYTES);
        for(uint32_t word = 0; word < GUARD_BYTES; word += store ? 4u : GUARD_BYTES - 4u) {
            uint32_t value;
            if(store) {
                if(!put(b, at + word, GUARD))return false;
            } else if(!stable(b, at + word, &value) || value != GUARD)return false;
        }
    }
    return true;
}
static uint32_t key_word(unsigned side) {return KEY_ON | (plane(side) >> 16 & 0x7fu);}
/* Whether a channel's first register still names the ring's plane (1; 0 not),
 * and its key bit. -1 the bus. */
static int held(struct bus *b, unsigned side, bool *on) {
    uint32_t word;
    if(!stable(b, channel(side), &word))return -1;
    *on = (word & KEY_BIT) != 0u;
    return ((word ^ key_word(side)) & 0x07ffu) == 0u;
}
/* The levels first, then both keys, with one execute strobe. */
static bool off(struct bus *b, const bool ours[2]) {
    for(unsigned side = 0; side < 2u; ++side)
        if(ours[side]) {
            if(!put(b, channel(side) + 0x24u, 0u))return false;
            M.level_set[side] = 0u;
        }
    for(unsigned side = 0; side < 2u; ++side)
        if(ours[side] && !put(b, channel(side),
            (key_word(side) & ~KEY_BIT) | (side || !ours[1] ? KEY_EXECUTE : 0u)))return false;
    return b->ok;
}
/* What was keyed on is keyed off, on the channels that are still ours: free by
 * the driver's records and naming the ring. */
static bool quiet(struct bus *b, const bool busy[2]) {
    if(!M.keyed)return true;
    bool ours[2], on;
    for(unsigned side = 0; side < 2u; ++side)ours[side] = !busy[side] && held(b, side, &on) == 1;
    if(b->ok && off(b, ours))M.keyed = 0u;
    return !M.keyed;
}
/* The ring's frames that did not sound go back to the PCM ring, which still
 * holds them: a ring begun again begins there, its coder as the chip's decoder
 * stands at a key-on. */
static void rewind_ring(void) {
    const uint32_t back = behind();
    M.taken -= back;
    M.take_at = M.take_at >= back ? M.take_at - back : M.take_at + M.pcm_bytes - back;
    M.at = M.written = M.played = M.wiped = M.padded = 0u;
    M.coder[0] = M.coder[1] = (struct kui_ce_manatee_coder){0, 127u};
}
/* Another driver, or this one being started again: the channels and the memory
 * are its own, and nothing more is written. */
static void forget(void) {
    rewind_ring();
    M.family = M.placed = M.keyed = M.channel[0] = M.channel[1] = 0u;
    if(M.phase != KUI_CE_MANATEE_OFF)M.phase = KUI_CE_MANATEE_WAIT;
}
static void rest(uint32_t now) {
    M.phase = KUI_CE_MANATEE_WAIT;
    M.resting = 1u;
    M.rest_ms = now;
    M.rearms = 0u;
}
/* The ring begins again from what has not sounded. */
static void begin_again(struct bus *b, uint32_t now) {
    static const bool none[2] = {false, false};
    if(!quiet(b, none))return;
    ++M.again;
    rewind_ring();
    M.phase = KUI_CE_MANATEE_PRIME;
    if(++M.rearms > REARMS)rest(now);
}
/* The level and the sides the game gives the disc, from the CD input's two
 * mixers, exactly as the native reader takes them. */
static void levels(struct bus *b) {
    uint32_t value[2];
    if(!stable(b, MIXER, &value[0]) || !stable(b, MIXER + 4u, &value[1]))return;
    uint32_t level = value[0] & 0x0f00u;
    if((value[1] & 0x0f00u) > level)level = value[1] & 0x0f00u;
    uint32_t pan[2] = {LEVEL_LEFT & 0x1fu, LEVEL_RIGHT & 0x1fu};
    if(((value[0] ^ value[1]) & 0x10u) && (value[0] & 0x0fu) && (value[1] & 0x0fu)) {
        pan[0] = value[1] & 0x1fu;
        pan[1] = value[0] & 0x1fu;
    }
    M.level[0] = level ? level | pan[0] : 0u;
    M.level[1] = level ? level | pan[1] : 0u;
    if((value[0] | value[1]) & 0xffffu) {
        M.mixer_zero = 0u;
        return;
    }
    /* Mixers that read nothing at eight looks while MANATEE 2's own copy says
     * a level stand for registers that do not read back. */
    if(M.family != 2u || ++M.mixer_zero < 8u)return;
    M.mixer_zero = 8u;
    if(!sound(b, CD_SHADOW, &value[0]) || !(value[0] & UINT32_C(0x00ff00ff)))return;
    M.level[0] = LEVEL_LEFT;
    M.level[1] = LEVEL_RIGHT;
    ++M.fallbacks;
}
/* A ring that sounds: true when it does so as it was left. */
static bool running(struct bus *b, uint32_t now) {
    static const uint8_t at[] = {0x04u, 0x0cu, 0x18u, 0x20u, 0x24u};
    bool moved = false;
    if(!guards(b, false)) {
        if(b->ok) {
            ++M.lost;
            begin_again(b, now);
            M.placed = 0u;
        }
        return false;
    }
    for(unsigned side = 0; side < 2u; ++side) {
        bool on;
        const int holds = held(b, side, &on);
        if(holds < 0)return false;
        if(!holds) {
            /* The channel is the game's now; the other is still ours. */
            bool busy[2] = {side == 0u, side == 1u};
            ++M.takes;
            if(quiet(b, busy)) {
                rewind_ring();
                rest(now);
            }
            return false;
        }
        if(!on) {
            ++M.drops;
            begin_again(b, now);
            return false;
        }
        const uint32_t want[] = {plane(side) & 0xffffu, M.frames, 0u, 0u, M.level[side]};
        for(unsigned i = 0; i < sizeof(at); ++i) {
            uint32_t value;
            if(!stable(b, channel(side) + at[i], &value))return false;
            if((value & 0xffffu) == want[i])continue;
            if(!put(b, channel(side) + at[i], want[i]))return false;
            if(i == 4u)M.level_set[side] = want[i];
            if(i < 3u)moved = true;
        }
    }
    if(moved) {
        ++M.moved;
        begin_again(b, now);
        return false;
    }
    uint32_t count;
    if(!sound(b, M.family == 2u ? COUNT_GEN2 : COUNT_GEN1, &count))return false;
    if(count != M.count) {
        M.count = count;
        M.count_ms = now;
    }
    const uint32_t counted = frames_counted(count - M.key_count), timed = now - M.key_ms;
    if(now - M.count_ms > STILL_MS || apart(milliseconds(counted), timed) > timed / 64u + STILL_MS) {
        ++M.clock;
        begin_again(b, now);
        return false;
    }
    M.played = counted;
    M.look_ms = now;
    if(counted >= 44100u)M.rearms = 0u;
    const uint32_t ahead = lead();
    if(ahead < M.lead_least)M.lead_least = ahead;
    if(ahead < MARGIN) {
        /* The chip is at the end of what was written, or past it. */
        ++M.dry;
        M.hungry = 1u;
        begin_again(b, now);
        return false;
    }
    return true;
}
static bool examine(struct bus *b, uint32_t now) {
    bool busy[2];
    const int known = driver(b);
    if(known < 0)return false;
    if(!known) {
        forget();
        return false;
    }
    const int read = records(b, busy);
    if(read < 0)return false;
    if(read != 1 || busy[0] || busy[1]) {
        if(M.phase == KUI_CE_MANATEE_RUN)++M.takes;
        if(quiet(b, busy)) {
            rewind_ring();
            M.phase = KUI_CE_MANATEE_WAIT;
        }
        return false;
    }
    levels(b);
    if(!b->ok)return false;
    if(M.phase == KUI_CE_MANATEE_RUN)return running(b, now);
    if(!quiet(b, busy))return false;
    if(M.phase == KUI_CE_MANATEE_WAIT) {
        if(M.resting && now - M.rest_ms < REST_MS)return false;
        M.resting = 0u;
        M.phase = KUI_CE_MANATEE_PRIME;
    }
    if(!M.placed) {
        M.ring = M.family == 2u ? RING_GEN2 : RING_GEN1;
        M.frames = M.family == 2u ? KUI_CE_MANATEE_FRAMES_GEN2 : KUI_CE_MANATEE_FRAMES_GEN1;
        M.placed = 1u;
        M.wiped = 0u;
        if(!guards(b, true)) {
            M.placed = 0u;
            return false;
        }
    }
    return true;
}
/* Eight frames of one side as a word: eight codes, the first in its lowest
 * four bits, and the coder as the chip's decoder will stand behind them. */
static uint32_t squeeze(const int16_t *sample, struct kui_ce_manatee_coder *c) {
    static const uint16_t scale[8] = {230u, 230u, 230u, 230u, 307u, 409u, 512u, 614u};
    int32_t signal = c->signal;
    uint32_t step = c->step, word = 0u;
    for(unsigned shift = 0; shift < 32u; shift += 4u, sample += 2) {
        int32_t delta = *sample - signal;
        uint32_t code = 0u, sign = 0u;
        if(delta < 0) {
            sign = 8u;
            delta = -delta;
        }
        uint32_t rest_of = (uint32_t)delta, part = step;
        if(rest_of >= part) {
            code = 4u;
            rest_of -= part;
        }
        part >>= 1;
        if(rest_of >= part) {
            code |= 2u;
            rest_of -= part;
        }
        part >>= 1;
        if(rest_of >= part)code |= 1u;
        uint32_t move = step * (2u * code + 1u) >> 3;
        while(move > 0x7fffu) {
            --code;
            move = step * (2u * code + 1u) >> 3;
        }
        signal += sign ? -(int32_t)move : (int32_t)move;
        if(signal > 32767)signal = 32767;
        if(signal < -32768)signal = -32768;
        step = step * scale[code] >> 8;
        if(step < 127u)step = 127u;
        if(step > 24576u)step = 24576u;
        word |= (code | sign) << shift;
    }
    c->signal = signal;
    c->step = step;
    return word;
}
static bool store(const uint32_t *words, uint32_t units) {
    struct bus b;
    uint32_t sr, at = M.at;
    if(!stretch(&b, &sr))return false;
    bool ok = same(&b);
    for(uint32_t i = 0; ok && i < units; ++i) {
        ok = put(&b, SOUND + plane(0) + at / 2u, words[2u * i]) &&
            put(&b, SOUND + plane(1) + at / 2u, words[2u * i + 1u]);
        at += UNIT;
        if(at >= M.frames)at = 0u;
    }
    if(!leave(&b, sr) || !ok)return false;
    M.at = at;
    return true;
}
static bool wipe(void) {
    while(M.wiped < M.frames) {
        struct bus b;
        uint32_t sr;
        if(!stretch(&b, &sr))return false;
        bool ok = same(&b);
        for(uint32_t i = 0; ok && i < 2u * CHUNK_UNITS && M.wiped < M.frames; ++i) {
            ok = put(&b, SOUND + M.ring + GUARD_BYTES + M.wiped, WIPE);
            if(ok)M.wiped += 4u;
        }
        if(!leave(&b, sr) || !ok)return false;
    }
    return true;
}
/* The supply has run out while the ring sounds: silence after its last frame,
 * so that the chip does not come round to what it played a ring ago before the
 * next visit. Audio that arrives in time is written over it. */
static void pad(uint32_t room) {
    const uint32_t end = M.written + (room < PAD_FRAMES ? room & ~(UNIT - 1u) : PAD_FRAMES);
    if(M.padded < M.written)M.padded = M.written;
    while(M.padded < end) {
        struct bus b;
        uint32_t sr, at = M.at + (M.padded - M.written), laid = 0u;
        if(at >= M.frames)at -= M.frames;
        if(!stretch(&b, &sr))return;
        bool ok = same(&b);
        for(; ok && laid < CHUNK_UNITS * UNIT && M.padded + laid < end; laid += UNIT) {
            ok = put(&b, SOUND + plane(0) + at / 2u, WIPE) && put(&b, SOUND + plane(1) + at / 2u, WIPE);
            at += UNIT;
            if(at >= M.frames)at = 0u;
        }
        if(!leave(&b, sr) || !ok)return;
        M.padded += laid;
    }
}
/* The PCM ring's next frames into the sound RAM's, as far as both allow. */
static void fill(uint64_t produced) {
    uint32_t words[2u * CHUNK_UNITS];
    for(unsigned chunk = 0; chunk < CHUNKS; ++chunk) {
        const uint32_t most = M.frames - MARGIN - EDGE, ahead = lead();
        uint32_t frames = ahead < most ? most - ahead : 0u;
        const uint64_t left = produced > M.taken ? (produced - M.taken) / 4u : 0u;
        if(left < frames)frames = (uint32_t)left;
        uint32_t units = frames / UNIT;
        if(units > CHUNK_UNITS)units = CHUNK_UNITS;
        if(units > (M.pcm_bytes - M.take_at) / (4u * UNIT))units = (M.pcm_bytes - M.take_at) / (4u * UNIT);
        if(!units) {
            if(left < UNIT && ahead < most && M.phase == KUI_CE_MANATEE_RUN)pad(most - ahead);
            return;
        }
        const struct kui_ce_manatee_coder saved[2] = {M.coder[0], M.coder[1]};
        const int16_t *pcm = (const int16_t *)(const void *)(M.pcm + M.take_at);
        for(uint32_t i = 0; i < units; ++i, pcm += 2u * UNIT) {
            words[2u * i] = squeeze(pcm, &M.coder[0]);
            words[2u * i + 1u] = squeeze(pcm + 1, &M.coder[1]);
        }
        if(!store(words, units)) {
            /* The same frames come again: nothing is counted for them. */
            M.coder[0] = saved[0];
            M.coder[1] = saved[1];
            return;
        }
        M.written += UNIT * units;
        M.taken += 4u * UNIT * units;
        M.take_at += 4u * UNIT * units;
        if(M.take_at >= M.pcm_bytes)M.take_at = 0u;
    }
}
static void key(uint32_t now) {
    static const uint16_t image[] = {0x1fu, 0x1fu, 0u, 0x4210u, 0u, 0u, 4u,
        0x1fffu, 0x1fffu, 0x1fffu, 0x1fffu, 0x1fffu, 0u, 0u};
    static const bool both[2] = {true, true};
    struct bus b;
    uint32_t sr, count;
    bool busy[2], on[2];
    if(!stretch(&b, &sr))return;
    if(!same(&b) || records(&b, busy) != 1 || busy[0] || busy[1])goto done;
    /* A key-on starts only a channel that is keyed off: one left keyed on is
     * keyed off now, and the ring keyed on at the next visit. */
    if(held(&b, 0u, &on[0]) < 0 || held(&b, 1u, &on[1]) < 0)goto done;
    if(on[0] || on[1]) {
        (void)off(&b, both);
        goto done;
    }
    for(unsigned side = 0; side < 2u; ++side) {
        const uint32_t at = channel(side);
        if(!put(&b, at + 4u, plane(side) & 0xffffu) || !put(&b, at + 8u, 0u) ||
           !put(&b, at + 0x0cu, M.frames))goto done;
        for(unsigned i = 0; i < sizeof(image) / sizeof(image[0]); ++i)
            if(!put(&b, at + 0x10u + 4u * i, i == 5u ? M.level[side] : image[i]))goto done;
        M.level_set[side] = M.level[side];
    }
    if(!sound(&b, M.family == 2u ? COUNT_GEN2 : COUNT_GEN1, &count))goto done;
    M.keyed = 1u;
    if(!put(&b, channel(0), key_word(0)) || !put(&b, channel(1), key_word(1) | KEY_EXECUTE))goto done;
    M.key_count = M.count = count;
    M.key_ms = M.count_ms = M.look_ms = now;
    M.played = 0u;
    M.phase = KUI_CE_MANATEE_RUN;
    ++M.keys;
done:
    (void)leave(&b, sr);
}

void kui_ce_manatee_start(const uint8_t *pcm, uint32_t bytes) {
    M.pcm = pcm;
    M.pcm_bytes = bytes;
    M.taken = 0u;
    M.take_at = M.written = M.played = 0u;
    M.rearms = M.resting = M.pumped = M.hungry = M.waits = 0u;
    rewind_ring();
    M.phase = KUI_CE_MANATEE_WAIT;
}
static bool release(void) {
    struct bus b;
    uint32_t sr;
    if(M.keyed) {
        M.pressed = 1u;
        if(!stretch(&b, &sr))return false;
        bool busy[2];
        const int known = driver(&b);
        if(!known)forget();
        else if(known > 0 && records(&b, busy) >= 0)(void)quiet(&b, busy);
        if(!leave(&b, sr) || M.keyed)return false;
    }
    M.phase = KUI_CE_MANATEE_OFF;
    return true;
}
bool kui_ce_manatee_stop(void) {return release();}
void kui_ce_manatee_end(void) {
    M.over = 1u;
    for(unsigned tries = 0; tries < 64u && !release(); ++tries) {}
}
void kui_ce_manatee_pump(uint64_t produced, uint32_t now) {
    struct bus b;
    uint32_t sr;
    if(M.phase == KUI_CE_MANATEE_OFF)return;
    if(!M.keys)M.lead_least = UINT32_MAX;
    if(M.pumped && now - M.pump_ms > M.gap_ms)M.gap_ms = now - M.pump_ms;
    M.pumped = 1u;
    M.pump_ms = now;
    M.pressed = M.phase == KUI_CE_MANATEE_RUN ? lead_by(now) < CARD_LEAD : M.waits >= CARD_WAITS;
    M.waiting = 0u;
    if(!stretch(&b, &sr)) {
        M.waits += M.waiting;
        return;
    }
    M.waits = 0u;
    const bool go = examine(&b, now);
    if(!leave(&b, sr) || (!go && M.phase != KUI_CE_MANATEE_PRIME) || !M.placed)return;
    if(M.phase == KUI_CE_MANATEE_PRIME) {
        if(M.keyed || !wipe())return;
        /* A ring that ran dry because a visit came late goes on at once. When
         * the supply ran out, it first collects a reserve, or the music would
         * stutter along with it. */
        if(M.hungry) {
            const uint64_t left = produced > M.taken ? produced - M.taken : 0u;
            if(M.hungry == 1u && left >= LOW_BYTES)M.hungry = 0u;
            else if(left < REFILL_BYTES) {
                M.hungry = 2u;
                return;
            }
            M.hungry = 0u;
        }
        fill(produced);
        if(M.written >= PRIME_FRAMES)key(now);
        return;
    }
    if(M.phase == KUI_CE_MANATEE_RUN)fill(produced);
}
uint32_t kui_ce_manatee_play_cursor(void) {
    const uint32_t back = behind();
    return M.take_at >= back ? M.take_at - back : M.take_at + M.pcm_bytes - back;
}
uint32_t kui_ce_manatee_take_cursor(void) {return M.take_at;}
