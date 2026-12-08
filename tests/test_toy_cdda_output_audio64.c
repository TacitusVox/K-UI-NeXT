/* SPDX-License-Identifier: GPL-3.0-only */
/* Test 93: the CD-music output (src/loader/toy_cdda_output.c), unmodified,
 * over sound memory as an original AUDIO64 image leaves it: the image loaded
 * at 0 and its own start-up run on an ARM7 model
 * (tests/test_toy_cdda_output_audio64.py, tools/manatee_read.py). Nothing of
 * the driver's state is authored here.
 *
 * usage: test-toy-cdda-output-audio64 COUNTS STOP63 STOP62 [TAKE_OFF TAKE_ON END | SET BENT] < MEMORY
 *
 * MEMORY: the first 0x10000 bytes of sound memory after the start-up, on
 * stdin; they are never written anywhere. The other arguments are what the
 * caller found the image's own code to do, none of it this file's or the
 * output's: whether its start-up asks for timer A's interrupt (its word
 * 0x18C then counts one every 44 frames of the chip's time), and the two
 * values its own group stop (command 0x9D, the ports 62 and 63 in its masks)
 * writes to the first register of channels 63 and 62, in that order (0 0:
 * no stop, for a driver the output refuses). Test 94
 * (tests/test_toy_cdda_output_audio64_take.py): and the image's own take
 * of port 62, its command 0x93 for a one-shot there (its playing byte set,
 * then the two values it writes to channel 62's first register) at 30 s,
 * and the value its poll writes there at the one-shot's end at 32 s, before
 * it sets the byte 0 again; with the heartbeats from that end (its own the
 * first) to the play's return. Test 95 (LEND,
 * tests/test_toy_cdda_output_audio64_pitch.py): or the image's own pitch
 * words for its idle port 62, the one its 0xAC (the pitch set) and the one
 * its 0x98 (the pitch bent) write to channel 62's pitch register, nothing
 * else of the channel and the playing byte left 0: the 0xAC's at 30 s, into
 * a ring a second and more into its run; the 0x98's half a second after the
 * next key-on; and the 0xAC's again before each of the 300 heartbeats behind
 * the look that lent the play (five seconds); with the account of the lent
 * looks, their stores and the return. Built without LEND, the account's AT
 * and TM (count, ticks) are the report's; with it they are not kept (-).
 *
 * The model: the sound chip runs 2,489 parts in a million fast of TMU0's
 * nominal rate (the console's measured 2,483 slow of TMU0 against the chip,
 * Test 87); the drive plays one long track and the card always has its
 * audio. A store may go only to 0xD040..0xFFFF and to registers +0x00..+0x44
 * of channels 62 and 63. A minute into the play the driver's group stop
 * keys both channels off as the image's code does. After every heartbeat of a
 * ring that runs the frames the output takes the chip to have played are
 * held against the frames the chip has played; and no heartbeat reads the
 * chip behind a visit of the card's (Rule F1). The chip keys a channel on
 * or off only at an execute strobe; no store may go to the channel of a
 * port whose playing byte is not 0, and every key-on of the output's is
 * held to start both planes at one strobe. One line of the output's own
 * account on stdout; exit 1 with the reason where the model was not kept to. */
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
#define SOUND UINT32_C(0xa0800000)
#define CHANNELS UINT32_C(0xa0700000)
#define KEPT 0x10000u
#define REST UINT32_C(0x40000000)
#define TCNT_START UINT32_C(0xf0000000)
#define RING_FIRST 0xd040u   /* fix A: past the command history's reach */
#define RING_END 0x10000u
#define PPM 2489u

static uint8_t ram[0x200000];
static uint32_t reg[64][18], sr = REST;
static uint32_t stop_value[2], take_value[2], end_value, ports;
static bool counts;
static uint64_t now, keyed_at, side_at[2];
static bool keyed[2];
static unsigned long ring_stores, register_stores, key_ons, card_calls_now, late_reads, mixed;
/* Test 95 (LEND): the image's pitch words (its 0xAC's, its 0x98's); whether
 * the heartbeat being made began with the play lent; and that heartbeat's
 * stores: a pitch put back (0 to +0x18 of 62 or 63), any other. */
#if KUI_TOY_CDDA_OUTPUT_LEND
static uint32_t pitch_word[2];
#endif
static bool lent_look;
static unsigned long pitch_puts, lent_stores;

static void fail(const char *why) {
    fprintf(stderr, "test_toy_cdda_output_audio64: %s\n", why);
    exit(1);
}
/* The chip's frames in that many of TMU0's ticks. */
static uint64_t chip_frames(uint64_t ticks) { return ticks * 882u * (1000000u + PPM) / (15625u * UINT64_C(1000000)); }
uint32_t kui_vmu_native_passive_stack_room(void) { return 2048u; }
void kui_toy_cdda_consumer_heartbeat(void);
uint32_t kui_toy_cdda_output_test_sr(void) { return sr; }
void kui_toy_cdda_output_test_set_sr(uint32_t value) { sr = value; }
void kui_toy_cdda_output_test_even(const void *address) {
    if((uintptr_t)address & 1u)fail("samples read at an odd address");
}
uint32_t kui_toy_cdda_output_test_read(uint32_t address, unsigned width) {
    switch(address) {
    case UINT32_C(0xffc00000): return 0x0e0au;
    case UINT32_C(0xffd80004): return 1u;
    case UINT32_C(0xffd80008): return UINT32_MAX;
    case UINT32_C(0xffd80010): return 2u;
    case UINT32_C(0xffd8000c): return TCNT_START - (uint32_t)now;
    case UINT32_C(0xa05f688c): ++now; return 0u;
    case UINT32_C(0xa0702c00): return 0u;
    case UINT32_C(0xa0702040): return 0x0f0fu;
    case UINT32_C(0xa0702044): return 0x0f1fu;
    default: break;
    }
    if(address - UINT32_C(0xa05f7800) < 0x80u)return 0u;
    if(width != 4u || (address & 3u) || (sr & 0xf0u) != 0xf0u)fail("a read the output may not make");
    /* Rule F1: no read of the chip behind a visit of the card's. */
    if(card_calls_now) {
        ++late_reads;
        fail("a read of the chip behind a visit of the card's in one heartbeat (Rule F1)");
    }
    ++now;
    /* The driver's interrupts: one every 44 frames where it asks for timer
     * A's, none where it asks for none. */
    if(address == SOUND + 0x18cu)return counts ? (uint32_t)(chip_frames(now) / 44u) : 0u;
    if(address - SOUND < sizeof(ram)) {
        uint32_t value;
        memcpy(&value, ram + (address - SOUND), 4u);
        return value;
    }
    const uint32_t c = (address - CHANNELS) / 0x80u, at = (address - CHANNELS) % 0x80u;
    if(address - CHANNELS >= 64u * 0x80u || at > 0x44u || (c != 62u && c != 63u))fail("a register of another channel read");
    return reg[c][at / 4u];
}
static void strobe(void) {
    for(unsigned side = 0; side < 2u; ++side) {
        const bool on = (reg[62u + side][0] & 0x4000u) != 0u;
        if(on && !keyed[side]) {
            keyed_at = side_at[side] = now;
            ++key_ons;
        }
        keyed[side] = on;
    }
}
void kui_toy_cdda_output_test_write(uint32_t address, uint32_t value) {
    if((address & 3u) || (sr & 0xf0u) != 0xf0u)fail("a store the output may not make");
    ++now;
    if(address - SOUND < sizeof(ram)) {
        const uint32_t at = address - SOUND;
        if(at < RING_FIRST || at >= RING_END)fail("a store outside 0xD040..0xFFFF");
        memcpy(ram + at, &value, 4u);
        ++ring_stores;
        lent_stores += lent_look;
        return;
    }
    const uint32_t c = (address - CHANNELS) / 0x80u, at = (address - CHANNELS) % 0x80u;
    if(address - CHANNELS >= 64u * 0x80u || at > 0x44u || (c != 62u && c != 63u))fail("a store to another channel's registers");
    if(ports && ram[ports + c])fail("a store to the channel of a port the driver plays");
    if(lent_look) {
        if(at == 0x18u && !value)++pitch_puts;
        else ++lent_stores;
    }
    reg[c][at / 4u] = value & (at ? 0xffffu : 0x7fffu);
    ++register_stores;
    if(!at && (value & 0x8000u))strobe();
}
/* The player's hold (Test 89), as src/loader/toy_cdda_player.c keeps it
 * for a ring that is primed within its second, as this model's is. */
void kui_toy_cdda_player_hold(uint32_t hold) {
    hold = hold == KUI_TOY_CDDA_HOLD;
    if(D.state != KUI_TOY_CDDA_PLAYING || !D.hold == !hold)return;
    if(hold) {
        D.held = D.base_counter - (TCNT_START - (uint32_t)now);
        D.hold = 1u;
    } else {
        D.hold = 0u;
        D.base_counter = TCNT_START - (uint32_t)now + D.held;
    }
}
/* One track that does not end within the test, and a card that has it. */
uint32_t kui_toy_cdda_track_of(uint32_t lba, uint32_t *start, uint32_t *end) {
    if(lba < 1000u || lba >= 500000u)return 0u;
    *start = 1000u;
    *end = 500000u;
    return 2u;
}
static uint32_t card_generation, card_offset;
uint32_t kui_toy_cdda_card_heartbeat(const struct kui_toy_cdda_want *want, uint32_t room,
    kui_toy_cdda_take take, void *context) {
    static uint8_t bytes[1024];
    ++card_calls_now;
    if(!want->generation) {
        card_generation = 0u;
        return KUI_TOY_CDDA_CARD_IDLE;
    }
    if(want->generation != card_generation) {
        card_generation = want->generation;
        card_offset = 0u;
    }
    for(uint32_t give = room / 512u * 512u > 8192u ? 8192u : room / 512u * 512u; give;) {
        const uint32_t count = give < sizeof(bytes) ? give : (uint32_t)sizeof(bytes);
        for(uint32_t i = 0; i < count; ++i)bytes[i] = (uint8_t)((card_offset + i) * 37u >> 3);
        now += 40u;
        take(context, bytes, count, card_offset);
        card_offset += count;
        give -= count;
    }
    return KUI_TOY_CDDA_CARD_STREAMING;
}

int main(int argc, char **argv) {
    if(argc != 4 && argc != 6 && argc != 7)fail("usage: COUNTS STOP63 STOP62 [TAKE_OFF TAKE_ON END | SET BENT] < MEMORY");
    counts = strtoul(argv[1], 0, 0) != 0u;
    stop_value[1] = (uint32_t)strtoul(argv[2], 0, 0);
    stop_value[0] = (uint32_t)strtoul(argv[3], 0, 0);
    if(argc == 7) {
        take_value[0] = (uint32_t)strtoul(argv[4], 0, 0);
        take_value[1] = (uint32_t)strtoul(argv[5], 0, 0);
        end_value = (uint32_t)strtoul(argv[6], 0, 0);
        if(!(take_value[0] | take_value[1]))fail("a take with no store to channel 62's first register");
    }
    const bool pitching = argc == 6;
    if(pitching) {
#if KUI_TOY_CDDA_OUTPUT_LEND
        pitch_word[0] = (uint32_t)strtoul(argv[4], 0, 0) & 0xffffu;
        pitch_word[1] = (uint32_t)strtoul(argv[5], 0, 0) & 0xffffu;
        if(!pitch_word[0] || !pitch_word[1])fail("a pitch word of 0, which is the output's own");
#else
        fail("the game's pitch words are Test 95's: build the output with KUI_TOY_CDDA_LEND");
#endif
    }
    memset(ram, 0x5a, sizeof(ram));
    if(fread(ram, 1, KEPT, stdin) != KEPT)fail("sound memory after the start-up: 0x10000 bytes on stdin");
    D.first = 1000u;
    D.end = 500000u;
    D.passes = 0u;
    D.base_counter = TCNT_START;
    D.state = KUI_TOY_CDDA_PLAYING;
    D.generation = 1u;
    uint32_t worst = 0u, keys_seen = 0u;
    unsigned long looks = 0u, gap = 0u;
    bool stopped = false, taken = false, ended = false, returned = false;
#if KUI_TOY_CDDA_OUTPUT_LEND
    /* Test 95: the pitch words' course, by heartbeat: the play lent (its
     * reason and detail then), the last word written, the last look that
     * found one, the return; the most starts over spent at once. */
    unsigned long beats = 0u, writes = 0u, last_write = 0u, last_found = 0u, back_at = 0u;
    uint32_t lent_why = 0u, lent_detail = 0u, rearms = 0u, found = 0u;
    bool written_old = false, written_young = false, lent = false, back = false;
#endif
    /* The playing bytes (header word 0xE0), where the start-up's records
     * place them. */
    memcpy(&ports, ram + 0xe0u, 4u);
    if(ports < 0x104u || ports >= 0xb000u)ports = 0u;
    /* Two minutes of a game's heartbeats, a frame of video apart; the
     * driver's group stop at the first minute. */
    for(uint64_t until = 120u * UINT64_C(781250); now < until;) {
        now += 13021u;
        /* Test 94: the image's own 0x93 for port 62 at 30 s, its playing
         * byte first, then channel 62's first register twice, each with the
         * strobe its execute bit makes; its poll's end of the one-shot at
         * 32 s, the register (with no strobe where the image makes none),
         * then the byte 0. */
        if(!taken && (take_value[0] | take_value[1]) && now >= 30u * UINT64_C(781250)) {
            taken = true;
            if(!ports)fail("a take with no playing bytes");
            ram[ports + 62u] = 0xffu;
            for(unsigned i = 0; i < 2u; ++i) {
                reg[62][0] = take_value[i] & 0x7fffu;
                if(take_value[i] & 0x8000u)strobe();
            }
            if(!keyed[0])fail("the image's 0x93 left channel 62 keyed off");
        }
        if(taken && !ended && now >= 32u * UINT64_C(781250)) {
            ended = true;
            reg[62][0] = end_value & 0x7fffu;
            if(end_value & 0x8000u)strobe();
            ram[ports + 62u] = 0u;
        }
        if(!stopped && (stop_value[0] | stop_value[1]) && now >= 60u * UINT64_C(781250)) {
            stopped = true;
            if(!keyed[0] || !keyed[1])fail("the ring was not sounding at the group stop");
            reg[63][0] = stop_value[1] & 0x7fffu;
            if(stop_value[1] & 0x8000u)strobe();
            reg[62][0] = stop_value[0] & 0x7fffu;
            if(stop_value[0] & 0x8000u)strobe();
            if(keyed[0] || keyed[1])fail("the image's group stop left a channel keyed on");
        }
#if KUI_TOY_CDDA_OUTPUT_LEND
        /* Test 95: the image's 0xAC word at 30 s, the ring a second and
         * more into its run; its 0x98 word half a second after the next
         * key-on; its 0xAC word before each of the 300 heartbeats behind the
         * look that lent the play. */
        if(pitching && !written_old && now >= 30u * UINT64_C(781250)) {
            written_old = true;
            if(O.phase != KUI_TOY_CDDA_OUT_RUN || O.keys != 1u || !keyed[0] || !keyed[1])
                fail("the ring was not sounding at 30 s");
            reg[62][6] = pitch_word[0];
        }
        if(pitching && written_old && !written_young && O.keys == 2u && O.phase == KUI_TOY_CDDA_OUT_RUN &&
           now - keyed_at >= UINT64_C(781250) / 2u) {
            written_young = true;
            reg[62][6] = pitch_word[1];
        }
        if(lent && writes < 300u) {
            reg[62][6] = pitch_word[0];
            ++writes;
            last_write = beats + 1u;
        }
        lent_look = pitching && O.phase == KUI_TOY_CDDA_OUT_SILENT;
#endif
        const uint32_t was = O.phase;
        card_calls_now = 0u;
        kui_toy_cdda_consumer_heartbeat();
        if(sr != REST)fail("SR not given back");
#if KUI_TOY_CDDA_OUTPUT_LEND
        lent_look = false;
        if(pitching) {
            ++beats;
            if(O.rearms > rearms)rearms = O.rearms;
            if(!lent && O.lends) {
                lent = true;
                lent_why = O.why;
                lent_detail = O.why_detail;
                if(was != KUI_TOY_CDDA_OUT_RUN || !written_young)fail("lent but not at a look of a ring that ran");
            }
            if(O.lend.half[3] != found) {
                found = O.lend.half[3];
                last_found = beats;
            }
            if(lent && !back && was == KUI_TOY_CDDA_OUT_SILENT && O.phase != KUI_TOY_CDDA_OUT_SILENT) {
                back = true;
                back_at = beats;
            }
        }
#endif
        /* Test 94: the heartbeats of the lent play from the poll's end on,
         * up to the one that gives the play back. */
        if(ended && !returned && was == KUI_TOY_CDDA_OUT_SILENT) {
            ++gap;
            returned = O.phase != KUI_TOY_CDDA_OUT_SILENT;
        }
        /* Every key-on of the output's starts both planes at one strobe. */
        if(O.keys != keys_seen) {
            keys_seen = O.keys;
            mixed += !keyed[0] || !keyed[1] || side_at[0] != side_at[1];
        }
        if(was != KUI_TOY_CDDA_OUT_RUN || O.phase != KUI_TOY_CDDA_OUT_RUN || !keyed[0] || !keyed[1])continue;
        /* What the chip had played when the output last looked. */
        const uint64_t played = chip_frames(TCNT_START - O.played_tick) - chip_frames(keyed_at);
        const uint32_t apart = (uint32_t)(played > O.played ? played - O.played : O.played - played);
        if(apart > worst)worst = apart;
        ++looks;
    }
    printf("family=%u version=%08x hash=%04x channels=%u,%u ring=%05x frames=%u spare=%u phase=%u why=%u detail=%u "
           "keys=%u key_ons=%lu drops=%u restarts=%u underruns=%u clock_faults=%u takes=%u faults=%u timeouts=%u "
           "ring_stores=%lu register_stores=%lu looks=%lu worst=%u late=%lu mixed=%lu", O.family, O.seen_version,
           O.seen_hash, O.channel[0], O.channel[1], O.ring, O.frames, O.spare, O.phase, O.why, O.why_detail, O.keys,
           key_ons, O.drops, O.restarts, O.underruns, O.clock_faults, O.takes, O.faults, O.timeouts, ring_stores,
           register_stores, looks, worst, late_reads, mixed);
#if KUI_TOY_CDDA_OUTPUT_LEND
    /* (Test 95: AT and TM, 0x18C beside TMU0, not kept.) */
    printf(" count=- ticks=-");
#else
    printf(" count=%u ticks=%u", O.chip_ticks, O.tmu_ticks);
#endif
#if KUI_TOY_CDDA_OUTPUT_RETURN
    /* (Test 94: the report's RT, the returns and the holds before them.) */
    printf(" back=%08x", O.back);
#endif
    printf(" gap=%lu", returned ? gap : 0u);
#if KUI_TOY_CDDA_OUTPUT_LEND
    /* (Test 95: the report's MV and WR, the plays lent and why, the most
     * starts over spent; the 0xAC words written behind the lend, the lent
     * looks' pitch words put back and their other stores; the looks from
     * the last word written to the look that found it, and from that look
     * to the return; channel 62's pitch at the end.) */
    if(pitching)
        printf(" mv=%08x wr=%08x lends=%u lent_why=%u lent_detail=%x rearms=%u writes=%lu puts=%lu lent_stores=%lu "
               "lag=%lu return=%lu pitch=%04x", O.lend.word[0], O.lend.word[1], O.lends, lent_why, lent_detail, rearms, writes,
               pitch_puts, lent_stores, back ? last_found - last_write : 0u, back ? back_at - last_found : 0u, reg[62][6]);
#endif
    printf("\n");
    return 0;
}
