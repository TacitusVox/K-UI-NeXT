/* SPDX-License-Identifier: GPL-3.0-only */
/* The reader's sound output under AICADRV (docs/cdda-unknown-sound-driver-study.md 5.2, KUI_TOY_CDDA_AICADRV), in the form
 * of tests/test_toy_cdda_output_audio64.c, whose bus, clock and card this model has.
 * usage: test CASE, over made-up sound memory: "marked" the driver's list with channels 62 and 63 taken out and the mark
 * there; "plain" as the driver makes it; "unmarked" taken out without the mark; "one" the mark with one channel left out;
 * "memory" takes the first 0x10000 bytes of a real driver's memory on stdin instead, and only prints.
 * Two minutes of a play at 60 heartbeats a second:
 *   30 s  the driver writes 0 to register +0x20 of all 64 channels, the only write of its that reaches 62 and 63;
 *   60 s  the game sets another CD level (its library's command A3 ends in the two mixers);
 *   80 s  the card gives nothing for a quarter of a second, and at 100 s for half a second.
 * A store may go only to 0x1DC400..0x1DFFFF and to registers +0x00..+0x44 of channels 62 and 63, and the two channels
 * must start at the two halves of the ring there. */
/* The reader's sound output with this study's AICADRV form (trial copy, sound_trial.py) over sound memory as the game's own
 * driver left it: its first 0x10000 bytes on stdin. In the form of tests/test_toy_cdda_output_audio64.c, whose bus, clock
 * and card this model has. Two minutes of a play at 60 heartbeats a second:
 *   30 s  the driver writes 0 to register +0x20 of all 64 channels, the only write of its that reaches 62 and 63;
 *   60 s  the game sets another CD level (its library's command A3 ends in the two mixers);
 *   80 s  the card gives nothing for a quarter of a second, and at 100 s for half a second.
 * A store may go only to 0x1DC400..0x1DFFFF and to registers +0x00..+0x44 of channels 62 and 63, and the two channels
 * must start at the two halves of the ring there. */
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
#define REST UINT32_C(0x40000000)
#define TCNT_START UINT32_C(0xf0000000)
#define PPM 2489u
#define SECOND UINT64_C(781250)
static uint8_t ram[0x200000];
static uint32_t reg[64][18], sr = REST, mixer = 0x0f0fu;
static uint64_t now, keyed_at;
static bool keyed[2], stalled;
static unsigned long ring_stores, register_stores;
static void fail(const char *why) {
    printf("STOPPED: %s\n", why);
    exit(1);
}
static uint64_t chip_frames(uint64_t ticks) { return ticks * 882u * (1000000u + PPM) / (15625u * UINT64_C(1000000)); }
uint32_t kui_vmu_native_passive_stack_room(void) { return 2048u; }
/* The program is Guilty Gear X's (its SHA-256's first word): Toy Commander's table is nothing to it. */
uint32_t kui_vmu_native_passive_image_word(void) { return UINT32_C(0xe900d8bf); }
uint32_t kui_toy_cdda_output_test_game_read(uint32_t address, unsigned width) { (void)address; (void)width; fail("a read of the game's memory"); return 0u; }
void kui_toy_cdda_output_test_game_write(uint32_t address, uint32_t value, unsigned width) { (void)address; (void)value; (void)width; fail("a store to the game's memory"); }
void kui_toy_cdda_consumer_heartbeat(void);
uint32_t kui_toy_cdda_output_test_sr(void) { return sr; }
void kui_toy_cdda_output_test_set_sr(uint32_t value) { sr = value; }
void kui_toy_cdda_output_test_even(const void *address) { if((uintptr_t)address & 1u)fail("samples read at an odd address"); }
uint32_t kui_toy_cdda_output_test_read(uint32_t address, unsigned width) {
    switch(address) {
    case UINT32_C(0xffc00000): return 0x0e0au;
    case UINT32_C(0xffd80004): return 1u;
    case UINT32_C(0xffd80008): return UINT32_MAX;
    case UINT32_C(0xffd80010): return 2u;
    case UINT32_C(0xffd8000c): return TCNT_START - (uint32_t)now;
    case UINT32_C(0xa05f688c): ++now; return 0u;
    case UINT32_C(0xa0702c00): return 0u;
    case UINT32_C(0xa0702040): case UINT32_C(0xa0702044): return mixer;
    default: break;
    }
    if(address - UINT32_C(0xa05f7800) < 0x80u)return 0u;
    if(width != 4u || (address & 3u) || (sr & 0xf0u) != 0xf0u)fail("a read the output may not make");
    ++now;
    if(address - SOUND < sizeof(ram)) {
        uint32_t value;
        memcpy(&value, ram + (address - SOUND), 4u);
        return value;
    }
    const uint32_t c = (address - CHANNELS) / 0x80u, at = (address - CHANNELS) % 0x80u;
    if(address - CHANNELS >= 64u * 0x80u || at > 0x44u || (c != 62u && c != 63u))fail("a register of another channel read");
    return reg[c][at / 4u];
}
void kui_toy_cdda_output_test_write(uint32_t address, uint32_t value) {
    if((address & 3u) || (sr & 0xf0u) != 0xf0u)fail("a store the output may not make");
    ++now;
    if(address - SOUND < sizeof(ram)) {
        const uint32_t at = address - SOUND;
        if(at < 0x1dc400u || at >= 0x1e0000u)fail("a store outside the ring's place");
        memcpy(ram + at, &value, 4u);
        ++ring_stores;
        return;
    }
    const uint32_t c = (address - CHANNELS) / 0x80u, at = (address - CHANNELS) % 0x80u;
    if(address - CHANNELS >= 64u * 0x80u || at > 0x44u || (c != 62u && c != 63u))fail("a store to another channel's registers");
    reg[c][at / 4u] = value & (at ? 0xffffu : 0x7fffu);
    ++register_stores;
    if(!at && (value & 0x8000u))for(unsigned side = 0; side < 2u; ++side) {
        const bool on = (reg[62u + side][0] & 0x4000u) != 0u;
        if(on && !keyed[side])keyed_at = now;
        keyed[side] = on;
    }
}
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
uint32_t kui_toy_cdda_track_of(uint32_t lba, uint32_t *start, uint32_t *end) {
    if(lba < 1000u || lba >= 500000u)return 0u;
    *start = 1000u;
    *end = 500000u;
    return 2u;
}
static uint32_t card_generation, card_offset;
uint32_t kui_toy_cdda_card_heartbeat(const struct kui_toy_cdda_want *want, uint32_t room, kui_toy_cdda_take take, void *context) {
    static uint8_t bytes[1024];
    if(!want->generation) {
        card_generation = 0u;
        return KUI_TOY_CDDA_CARD_IDLE;
    }
    if(want->generation != card_generation) {
        card_generation = want->generation;
        card_offset = 0u;
    }
    for(uint32_t give = stalled ? 0u : room / 512u * 512u > 8192u ? 8192u : room / 512u * 512u; give;) {
        const uint32_t count = give < sizeof(bytes) ? give : (uint32_t)sizeof(bytes);
        for(uint32_t i = 0; i < count; ++i)bytes[i] = (uint8_t)((card_offset + i) * 37u >> 3);
        now += 40u;
        take(context, bytes, count, card_offset);
        card_offset += count;
        give -= count;
    }
    return KUI_TOY_CDDA_CARD_STREAMING;
}
static void word(uint32_t at, uint32_t value) { memcpy(ram + at, &value, 4u); }
int main(int argc, char **argv) {
    const char *name = argc == 2 ? argv[1] : "";
    memset(ram, 0x5a, sizeof(ram));
    if(!strcmp(name, "memory")) {
        if(fread(ram, 1, 0x10000u, stdin) != 0x10000u)fail("sound memory: 0x10000 bytes on stdin");
    } else {
        const uint32_t list = !strcmp(name, "marked") ? UINT32_C(0x4b003e02) : !strcmp(name, "plain") ? UINT32_C(0x00004000) :
            !strcmp(name, "unmarked") ? UINT32_C(0x00003e02) : !strcmp(name, "one") ? UINT32_C(0x4b003f01) : 0u;
        if(!list)fail("no such case");
        word(0x20u, UINT32_C(0x2f324d41));
        word(0xb238u, 0u);
        word(0xb300u, list);
    }
    D.first = 1000u;
    D.end = 500000u;
    D.passes = 0u;
    D.base_counter = TCNT_START;
    D.state = KUI_TOY_CDDA_PLAYING;
    D.generation = 1u;
    uint32_t worst = 0u, least = UINT32_MAX, before = 0u, after = 0u, quarter = 0u, start[2] = {0u, 0u};
    bool swept = false;
    while(now < 120u * SECOND) {
        now += 13021u;
        if(!swept && now >= 30u * SECOND) {
            swept = true;
            for(unsigned c = 0; c < 64u; ++c)reg[c][8] = 0u;
        }
        if(now < 60u * SECOND)before = reg[62][9];
        else mixer = 0x070fu;
        if(now > 62u * SECOND)after = reg[62][9];
        stalled = (now >= 80u * SECOND && now < 80u * SECOND + SECOND / 4u) || (now >= 100u * SECOND && now < 100u * SECOND + SECOND / 2u);
        if(now < 99u * SECOND)quarter = O.underruns;
        kui_toy_cdda_consumer_heartbeat();
        if(sr != REST)fail("SR not given back");
        if(O.phase != KUI_TOY_CDDA_OUT_RUN || !keyed[0] || !keyed[1])continue;
        for(unsigned side = 0; side < 2u; ++side) {
            start[side] = (reg[62u + side][0] & 0x7fu) << 16 | reg[62u + side][1];
            if(start[side] != O.ring + 32u + side * O.frames / 2u)fail("a channel starts at another place");
        }
        const uint64_t played = chip_frames(TCNT_START - O.played_tick) - chip_frames(keyed_at);
        const uint32_t apart = (uint32_t)(played > O.played ? played - O.played : O.played - played);
        if(apart > worst)worst = apart;
        if(O.played > 88200u && !stalled && O.written - O.played < least)least = O.written - O.played;
    }
    printf("family=%u version=%08x hash=%04x channels=%u,%u ring=%05x starts=%05x,%05x frames=%u phase=%u why=%u detail=%u keys=%u drops=%u "
           "takes=%u fixes=%u clock_faults=%u faults=%u ring_stores=%lu register_stores=%lu worst=%u least_lead=%u "
           "level=%04x->%04x underruns_after_quarter=%u underruns=%u restarts=%u\n",
           (unsigned)O.family, (unsigned)O.seen_version, (unsigned)O.seen_hash, (unsigned)O.channel[0], (unsigned)O.channel[1], (unsigned)O.ring,
           (unsigned)start[0], (unsigned)start[1],
           (unsigned)O.frames, (unsigned)O.phase, (unsigned)O.why, (unsigned)O.why_detail, (unsigned)O.keys, (unsigned)O.drops,
           (unsigned)O.takes, (unsigned)O.fixes, (unsigned)O.clock_faults, (unsigned)O.faults, ring_stores, register_stores,
           (unsigned)worst, least == UINT32_MAX ? 0u : (unsigned)least, (unsigned)before, (unsigned)after, (unsigned)quarter,
           (unsigned)O.underruns, (unsigned)O.restarts);
    if(!strcmp(name, "memory"))return 0;
    if(O.family != KUI_TOY_CDDA_FAMILY_AICADRV)fail("another family");
    if(strcmp(name, "marked")) {
        /* The music stays silent, says so, and stores nothing anywhere. */
        if(O.phase == KUI_TOY_CDDA_OUT_RUN || O.why != KUI_TOY_CDDA_OUT_WHY_PROOF || ring_stores || register_stores)fail("not silent");
        return 0;
    }
    if(O.phase != KUI_TOY_CDDA_OUT_RUN || O.why || O.ring != 0x1dc400u || O.frames != 15296u || O.takes || O.faults || O.clock_faults)fail("not playing");
    if(quarter || !O.underruns || !O.restarts)fail("the two gaps");
    if(before == after)fail("the level");
    return 0;
}
