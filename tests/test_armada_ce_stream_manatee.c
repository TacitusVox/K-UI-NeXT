/* SPDX-License-Identifier: GPL-3.0-only */
/* The MANATEE output of the Windows CE CD music (docs/wince-cdda-manatee.md)
 * against a model of the sound chip, its RAM, the two driver generations'
 * records and a game that uses them, under seeded delays of the worker. */
#include "kui/armada_ce_stream_manatee.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define M kui_ce_manatee
#define R 277440u
#define SOUND 0xa0800000u
#define REGS 0xa0700000u

static uint32_t ram[0x200000 / 4], regs[0x2800 / 4], arm_reset, dma_on, fifo_stuck;
static bool dma_set_only;
static uint64_t now;                    /* in tenths of a microsecond */
/* The card's reception by DMA channel 1: its end, the time of a byte in
 * tenths of a microsecond (6 for the 0.64 of full speed), whether the reader
 * starts the next block as soon as interrupts are open, and the receptions
 * that a read of the sound chip has cost. */
static uint64_t card_end;static uint32_t card_byte = 6u;static bool card_streams, card_stuck;
static unsigned card_lost, card_blocks;static uint32_t card_control = 0x4911u;
static uint32_t card_left(void) {
    return card_stuck ? 100u : card_end > now ? (uint32_t)((card_end - now + card_byte - 1u) / card_byte) : 0u;
}
static void card_sends(uint32_t bytes) {card_end = now + (uint64_t)bytes * card_byte;}
static unsigned family, masked, stores, stray, dma_stores, foreign_stores;
static uint64_t driver_start; static uint32_t count_base; static bool frozen;
static uint32_t frozen_count; static uint64_t mask_since, mask_longest;
struct voice {bool on;uint32_t at;int32_t signal;uint32_t step;};
static struct voice voice[2];
static uint64_t voice_start, voice_done, source_base, last_source;
static unsigned long bad, heard; static unsigned keyons; static bool checking;
static int64_t resume_slip_max;
static unsigned seed = 1u;
static uint32_t rnd(uint32_t n) {seed = seed * 1103515245u + 12345u;return (seed >> 8) % n;}

/* Two triangles of different periods: a frame lost, doubled or out of place
 * is a step of many times the coder's error. */
static int triangle(uint64_t frame, unsigned leg) {
    unsigned at = (unsigned)(frame % (2u * leg));
    return (int)(at < leg ? at : 2u * leg - at) * 100 - (int)leg * 50;
}
static int source(uint64_t frame, unsigned side) {return triangle(frame, side ? 509u : 400u);}
/* What should be heard at a frame of the play; the player's test
 * (tests/test_armada_ce_stream_player_manatee.c) has a disc instead. */
#ifndef HEARD
#define HEARD source
#endif
static uint32_t drv_count(void) {
    return frozen ? frozen_count : count_base + (uint32_t)((now - driver_start) / 40000u);
}
static uint32_t count_word(void) {return family == 2u ? 0x12418u : 0x13418u;}
static uint32_t chan(unsigned side) {return family == 2u ? 62u + side : 61u + side;}
static uint32_t *reg(uint32_t channel, uint32_t offset) {return &regs[(0x80u * channel + offset) / 4u];}
/* The chip plays what lies in sound RAM at the time it gets there. */
static void chip(void) {
    static const uint16_t scale[8] = {230u, 230u, 230u, 230u, 307u, 409u, 512u, 614u};
    if(!voice[0].on && !voice[1].on)return;
    const uint64_t due = (now - voice_start) * 441u / 100000u;
    for(; voice_done < due; ++voice_done) {
        for(unsigned side = 0; side < 2u; ++side) {
            struct voice *v = &voice[side];
            if(!v->on)continue;
            const uint32_t base = (*reg(chan(side), 0u) & 0x7fu) << 16 | (*reg(chan(side), 4u) & 0xffffu);
            const uint32_t frames = *reg(chan(side), 0x0cu) & 0xffffu;
            const uint32_t at = base + v->at / 2u;
            const unsigned code = ram[at / 4u] >> (8u * (at & 3u) + 4u * (v->at & 1u)) & 15u;
            int32_t move = (int32_t)(v->step * (2u * (code & 7u) + 1u) >> 3);
            if(move > 32767)move = 32767;
            v->signal += code & 8u ? -move : move;
            if(v->signal > 32767)v->signal = 32767;
            if(v->signal < -32768)v->signal = -32768;
            v->step = v->step * scale[code & 7u] >> 8;
            if(v->step < 127u)v->step = 127u;
            if(v->step > 24576u)v->step = 24576u;
            if(++v->at >= frames)v->at = 0u;
            if(checking && voice_done >= 96u) {
                if(abs(v->signal - HEARD(source_base + voice_done, side)) > 500)++bad;
                ++heard;
            }
        }
        last_source = source_base + voice_done + 1u;
    }
}
static void pass(uint64_t tenths) {now += tenths;chip();}
uint32_t kui_ce_manatee_test_mask(void) {assert(!masked);masked = 1u;mask_since = now;return 0x40000000u;}
void kui_ce_manatee_test_unmask(uint32_t saved) {
    assert(masked && saved == 0x40000000u);
    masked = 0u;
    if(now - mask_since > mask_longest)mask_longest = now - mask_since;
    if(card_streams && !card_left()) {
        card_sends(513u);
        ++card_blocks;
    }
}
uint32_t kui_ce_manatee_test_read(uint32_t address) {
    assert(masked && !(address & 3u));
    if(address == 0xffa00018u || address == 0xffa0001cu) {
        pass(1u);
        const uint32_t left = card_left();
        return address == 0xffa00018u ? left : left ? card_control : card_control | 2u;
    }
    pass(3u);
    if(card_left() && !card_stuck && address < 0xa0800000u + 0x200000u && (address >> 16) != 0xa05fu) {
        ++card_lost;                    /* the byte that came meanwhile */
        card_end = now;
    }
    if(address >= SOUND && address < SOUND + 0x200000u) {
        const uint32_t offset = address - SOUND;
        if(family && offset == count_word() && !arm_reset)return drv_count();
        return ram[offset / 4u];
    }
    if(address == 0xa0702c00u)return arm_reset;
    if(address >= REGS && address < REGS + sizeof(regs))return regs[(address - REGS) / 4u];
    if(address == 0xa05f688cu)return fifo_stuck ? 0x20u : 0u;
    if(address >= 0xa05f7800u && address < 0xa05f7880u)
        return dma_on && address == (dma_set_only ? 0xa05f7814u : 0xa05f7818u);
    abort();
}
void kui_ce_manatee_test_write(uint32_t address, uint32_t value) {
    assert(masked && !(address & 3u));
    chip();
    pass(3u);
    ++stores;
    if(dma_on && !(dma_set_only && M.over))++dma_stores;
    if(!family || arm_reset)++foreign_stores;
    const uint32_t low = family == 2u ? 0x16000u : 0x15000u;
    if(address >= SOUND + low && address < SOUND + 0x18000u) {
        ram[(address - SOUND) / 4u] = value;
        return;
    }
    for(unsigned side = 0; side < 2u; ++side) {
        const uint32_t at = REGS + 0x80u * chan(side);
        if(address >= at && address <= at + 0x44u) {
            *reg(chan(side), address - at) = value & 0x7fffu;
            if(address == at && (value & 0x8000u)) {
                const bool was = voice[0].on || voice[1].on;
                for(unsigned i = 0; i < 2u; ++i) {
                    const bool on = (*reg(chan(i), 0u) & 0x4000u) != 0u;
                    if(on && !voice[i].on)voice[i] = (struct voice){true, 0u, 0, 127u};
                    if(!on)voice[i].on = false;
                }
                if(!was && voice[0].on) {
                    assert(voice[1].on);
                    assert((*reg(chan(0), 0u) & 0x0380u) == 0x0380u && (*reg(chan(1), 0u) & 0x0380u) == 0x0380u);
                    voice_start = now;
                    voice_done = 0u;
                    source_base = (M.taken - 4u * (uint64_t)M.written) / 4u;
                    if(keyons && checking) {
                        int64_t slip = (int64_t)source_base - (int64_t)last_source;
                        if(slip < 0)slip = -slip;
                        if(slip > resume_slip_max)resume_slip_max = slip;
                    }
                    ++keyons;
                }
            }
            return;
        }
    }
    ++stray;
}
static void poke(uint32_t offset, uint32_t value) {ram[offset / 4u] = value;}
/* A driver loaded and started: its own memory cleared, its channels off. */
static void load(unsigned which, uint32_t version) {
    chip();
    family = which;
    memset(ram, 0, 0x18000u);
    memset(regs, 0, sizeof(regs));
    voice[0].on = voice[1].on = false;
    regs[0x2040 / 4] = 0x0f0fu;
    regs[0x2044 / 4] = 0x0f1fu;
    poke(0x20u, version);
    memcpy((char *)ram + 0x50, "1999.09.20\0\0", 12);
    if(which == 2u) {
        poke(0xf8u, 0x43455845u);
        poke(0x12060u, 48u | 8u << 8 | 8u << 16);
        poke(0x12068u, 0x00801c00u);
        for(uint32_t at = 0x17000u; at < 0x18000u; at += 4u)poke(at, 0x5a5a5a5au);
    } else if(which == 1u) {
        poke(0xf8u, 0x41474553u);
        for(unsigned c = 48u; c < 64u; ++c)poke(0x12080u + 12u * (c - 48u) + 8u, 0x00800000u + 0x80u * c);
    }
    driver_start = now;
    count_base = 0u;
    arm_reset = 0u;
}
/* The stream model's part: the PCM ring kept full behind the play cursor. */
static uint8_t pcm[R] __attribute__((aligned(32)));
static uint64_t produced, consumed;static uint32_t cursor;static bool starved;
static void feed_ring(void) {
    const uint32_t at = kui_ce_manatee_play_cursor();
    consumed += at >= cursor ? at - cursor : R - cursor + at;
    cursor = at;
    assert(consumed <= produced);
    if(starved)return;
    while(produced - consumed + 4096u + 64u <= R) {
        for(unsigned i = 0; i < 16u; ++i) {
            const uint64_t frame = produced / 4u + i;
            int16_t *to = (int16_t *)(void *)(pcm + produced % R + 4u * i);
            to[0] = (int16_t)source(frame, 0u);
            to[1] = (int16_t)source(frame, 1u);
        }
        produced += 64u;
    }
}
static void begin(void) {
    produced = consumed = 0u;
    cursor = 0u;
    starved = false;
    memset(pcm, 0, sizeof(pcm));
    kui_ce_manatee_start(pcm, R);
    feed_ring();
    keyons = 0u;
}
static void visit(void) {
    kui_ce_manatee_pump(produced, (uint32_t)(now / 10000u / 25u * 25u));   /* a 25 ms clock */
    assert(!masked);
    feed_ring();
}
static void run(unsigned ms, unsigned low, unsigned high) {
    const uint64_t end = now + (uint64_t)ms * 10000u;
    while(now < end) {
        pass(10000u * (uint64_t)low + rnd(10000u * (high - low) + 1u));
        visit();
    }
}
static void reset(unsigned which, uint32_t version) {
    memset(&M, 0, sizeof(M));
    memset(ram, 0, sizeof(ram));
    dma_on = fifo_stuck = arm_reset = 0u;
    frozen = false;
    bad = heard = 0u;
    stores = stray = dma_stores = foreign_stores = 0u;
    card_end = 0u;
    card_byte = 6u;
    card_streams = card_stuck = false;
    card_lost = card_blocks = 0u;
    mask_longest = 0u;
    resume_slip_max = 0;
    load(which, version);
    checking = true;
}
static const struct {unsigned family;uint32_t version;unsigned ring_ms;} build[] = {
    {2u, 0x00020102u, 184u}, {2u, 0x000b0002u, 184u}, {2u, 0x00020202u, 184u}, {1u, 0x00400101u, 277u}};
static void sane_end(void) {assert(!stray && !M.faults && !dma_stores);}
static void sane(void) {assert(!stray && !M.faults && !dma_stores && !foreign_stores);}

int main(void) {
    (void)sane_end;
    for(unsigned b = 0; b < 4u; ++b) {
        const uint32_t version = build[b].version;
        const unsigned gen = build[b].family, most = build[b].ring_ms - 24u;
        /* Steady play, from a worker that comes every few to few dozen ms. */
        reset(gen, version);
        begin();
        run(20000u, 1u, 50u);
        assert(keyons == 1u && !bad && heard > 1700000u && M.phase == KUI_CE_MANATEE_RUN);
        assert(M.keys == 1u && !M.again && !M.dry && !M.drops && !M.clock);
        sane();
        const uint64_t longest = mask_longest;
        assert(longest < 500u);         /* 50 us, on a bus of 0.3 us an access */
        /* Delays up to a little less than the ring. */
        run(20000u, 1u, most);
        assert(keyons == 1u && !bad && !M.dry);
        /* One delay longer than the ring: heard as a slip, and the play goes on
         * from where the speaker was, with nothing of it lost for good. */
        checking = false;
        pass(10000u * 400u);
        visit();
        assert(M.dry == 1u);
        run(200u, 1u, 30u);
        assert(keyons == 2u && M.phase == KUI_CE_MANATEE_RUN);
        checking = true;
        run(5000u, 1u, 50u);
        assert(!bad && keyons == 2u);
        /* Stop, silence, start: another play from its own first frame. */
        assert(kui_ce_manatee_stop() && !voice[0].on && !voice[1].on);
        const unsigned before = stores;
        run(500u, 1u, 30u);
        assert(stores == before && M.phase == KUI_CE_MANATEE_OFF);
        begin();
        run(3000u, 1u, 30u);
        assert(keyons == 1u && !bad && source_base == 0u);
        sane();
        /* The game reloads its driver. Nothing is stored while the ARM is held
         * or the memory is another driver's; the play goes on afterwards. */
        for(unsigned round = 0; round < 3u; ++round) {
            arm_reset = 1u;
            voice[0].on = voice[1].on = false;
            run(300u, 1u, 30u);
            assert(M.phase == KUI_CE_MANATEE_WAIT && !M.keyed);
            load(0u, 0x00610150u);          /* another maker's driver */
            run(300u, 1u, 30u);
            assert(M.phase == KUI_CE_MANATEE_WAIT);
            load(gen, version);
            run(2000u, 1u, 30u);
            assert(M.phase == KUI_CE_MANATEE_RUN && !bad);
        }
        assert(resume_slip_max <= 1600);     /* (the delay before the look that found it, at most) */
        sane();
        resume_slip_max = 0;
        /* The driver is loaded again between two looks. */
        load(gen, version);
        run(2000u, 1u, 30u);
        assert(M.phase == KUI_CE_MANATEE_RUN && !bad);
        /* The game plays a sound on one of the two channels, then ends it. */
        const uint32_t record = gen == 2u ? 0x13800u + 0x40u * 7u : 0x12080u + 12u * 14u + 4u;
        poke(record, 1u);
        *reg(chan(1), 0u) = 0x4000u;
        *reg(chan(1), 4u) = 0x1234u;
        checking = false;
        run(1000u, 1u, 30u);
        assert(M.phase == KUI_CE_MANATEE_WAIT && !M.keyed && !voice[0].on);
        assert(*reg(chan(1), 0u) == 0x4000u && *reg(chan(1), 4u) == 0x1234u);
        poke(record, 0u);
        *reg(chan(1), 0u) = 0u;
        voice[1].on = false;
        checking = true;
        run(3000u, 1u, 30u);
        assert(M.phase == KUI_CE_MANATEE_RUN && !bad);
        /* The driver's stop of all sounds keys the channels off. */
        chip();
        for(unsigned side = 0; side < 2u; ++side)*reg(chan(side), 0u) &= ~0x4000u;
        voice[0].on = voice[1].on = false;
        const unsigned drops = M.drops;
        run(2000u, 1u, 30u);
        assert(M.drops == drops + 1u && M.phase == KUI_CE_MANATEE_RUN && !bad);
        /* The game changes the CD volume and side: the levels follow. */
        regs[0x2040 / 4] = 0x0708u;
        regs[0x2044 / 4] = 0x0717u;
        const unsigned keys = keyons;
        run(300u, 1u, 30u);
        assert(*reg(chan(0), 0x24u) == 0x0717u && *reg(chan(1), 0x24u) == 0x0708u && keyons == keys);
        regs[0x2040 / 4] = regs[0x2044 / 4] = 0u;
        run(300u, 1u, 30u);
        assert(!*reg(chan(0), 0x24u) && !*reg(chan(1), 0x24u) && keyons == keys && !bad);
        if(gen == 2u) {
            poke(0x12470u, 0x000f000fu);
            run(300u, 1u, 30u);
            assert(*reg(chan(0), 0x24u) == 0x0f1fu && *reg(chan(1), 0x24u) == 0x0f0fu);
        }
        regs[0x2040 / 4] = 0x0f0fu;
        regs[0x2044 / 4] = 0x0f1fu;
        /* A pitch written to an idle port moves the ring: it begins again. */
        *reg(chan(0), 0x18u) = 0x0400u;
        const unsigned moved = M.moved;
        checking = false;
        visit();
        checking = true;
        run(2000u, 1u, 30u);
        assert(M.moved == moved + 1u && M.phase == KUI_CE_MANATEE_RUN && !bad);
        /* The game loads sound data over the ring. */
        const uint32_t low = gen == 2u ? 0x16000u : 0x15000u;
        checking = false;
        for(uint32_t at = low; at < low + 0x800u; at += 4u)poke(at, 0x77777777u);
        const unsigned lost = M.lost;
        run(100u, 1u, 30u);
        checking = true;
        run(2000u, 1u, 30u);
        assert(M.lost == lost + 1u && M.phase == KUI_CE_MANATEE_RUN && !bad);
        /* A G2 DMA of the game's: no store beside it, and the ring lasts. */
        for(unsigned round = 0; round < 20u; ++round) {
            dma_on = 1u;
            run(60u, 1u, 20u);
            dma_on = 0u;
            run(200u, 1u, 30u);
        }
        assert(!bad && !dma_stores && M.skipped);
        const bool dry_before = M.dry != 0u;
        /* The game loads without a pause: one block after another comes by DMA
         * while the ring is looked at and filled. Not one is lost. */
        card_streams = true;
        card_sends(513u);
        run(4000u, 1u, 30u);
        assert(!bad && !card_lost && card_blocks > 500u && M.phase == KUI_CE_MANATEE_RUN && !M.dry == !dry_before);
        const uint64_t beside = mask_longest;
        card_byte = 13u;                /* half speed */
        run(4000u, 1u, 30u);
        assert(!bad && !card_lost && M.phase == KUI_CE_MANATEE_RUN);
        assert(beside < 500u + 3300u && mask_longest < 500u + 6900u);
        card_streams = false;
        card_byte = 6u;
        /* A run of the music's own, in the way of every second visit: it goes
         * first, and the ring still never runs dry. */
        for(unsigned round = 0; round < 200u; ++round) {
            pass(10000u);
            card_sends(20000u + rnd(18000u));
            visit();
            run(20u, 5u, 20u);
        }
        assert(!bad && !card_lost && M.phase == KUI_CE_MANATEE_RUN);
        /* One that never ends is cut when the ring needs it. */
        const unsigned kept = keyons;
        for(unsigned round = 0; round < 100u; ++round) {
            card_sends(4000000u);
            run(20u, 5u, 20u);
        }
        assert(!bad && card_lost && card_lost < 60u && keyons == kept && M.phase == KUI_CE_MANATEE_RUN);
        card_end = 0u;
        /* A reception that has stopped is not waited for, and another use of
         * the channel is none. */
        card_stuck = true;
        run(300u, 1u, 30u);
        assert(!bad && keyons == kept && mask_longest < 500u + 6900u);
        card_stuck = false;
        card_control = 0x4211u;
        card_sends(4000000u);
        const unsigned looked = stores;
        visit();
        run(30u, 25u, 26u);
        assert(stores > looked && !bad);
        card_control = 0x4911u;
        card_end = 0u;
        /* The FIFO never empty: the look gives up, stores nothing, and the next
         * goes on. */
        fifo_stuck = 1u;
        const unsigned at_stuck = stores;
        visit();
        assert(stores == at_stuck && M.timeouts);
        fifo_stuck = 0u;
        run(1000u, 1u, 30u);
        assert(!bad);
        /* The driver's count stands still: no clock, the ring rests. */
        frozen_count = drv_count();
        frozen = true;
        checking = false;
        const unsigned clock = M.clock;
        run(3000u, 1u, 30u);
        assert(M.clock > clock && M.clock < clock + 30u);
        frozen = false;
        run(3000u, 1u, 30u);
        checking = true;
        run(3000u, 1u, 30u);
        assert(M.phase == KUI_CE_MANATEE_RUN && !bad);
        /* A supply that dries up holds the play; nothing old is repeated for
         * long, and it goes on when there is more. */
        checking = false;
        starved = true;
        run(4000u, 1u, 30u);
        assert(M.phase == KUI_CE_MANATEE_PRIME && !voice[0].on);
        starved = false;
        feed_ring();
        run(300u, 1u, 30u);
        checking = true;
        run(3000u, 1u, 30u);
        assert(M.phase == KUI_CE_MANATEE_RUN && !bad);
        /* A stop while a DMA runs waits for it. */
        dma_on = 1u;
        assert(!kui_ce_manatee_stop() && voice[0].on);
        dma_on = 0u;
        assert(kui_ce_manatee_stop() && !voice[0].on);
        /* A stop after the driver has gone stores nothing. */
        begin();
        run(1000u, 1u, 30u);
        arm_reset = 1u;
        assert(kui_ce_manatee_stop() && !M.keyed);
        sane();
        if(gen == 2u) {
            /* A split without two stream ports, and one that does not add up. */
            load(gen, version);
            poke(0x12060u, 56u | 8u << 8);
            begin();
            const unsigned none = stores;
            run(1000u, 1u, 30u);
            assert(M.phase == KUI_CE_MANATEE_WAIT && stores == none);
            poke(0x12060u, 40u | 8u << 8 | 8u << 16);
            run(1000u, 1u, 30u);
            assert(M.phase == KUI_CE_MANATEE_WAIT && stores == none);
            /* Four stream ports: still the two top channels. */
            poke(0x12060u, 48u | 12u << 8 | 4u << 16);
            poke(0x12068u, 0x00801e00u);
            run(2000u, 1u, 30u);
            assert(M.phase == KUI_CE_MANATEE_RUN && !bad);
            /* The game takes all but one stream port away while the ring
             * sounds. The driver has not touched the two channels: the ring
             * is keyed off and the music waits; a channel that the driver has
             * given to a sound of the game's stays as it is. */
            for(unsigned round = 0; round < 3u; ++round) {
                checking = false;
                poke(0x12060u, 48u | 15u << 8 | 1u << 16);
                poke(0x12068u, 0x00801f80u);
                if(round == 1u)*reg(chan(0), 0u) = 0x4001u;
                if(round == 2u) {
                    assert(kui_ce_manatee_stop() && !voice[0].on && !voice[1].on);
                    begin();
                }
                visit();
                assert(M.phase == KUI_CE_MANATEE_WAIT && !M.keyed && !voice[1].on && voice[0].on == (round == 1u));
                assert(*reg(chan(0), 0u) == (round == 1u ? 0x4001u : *reg(chan(0), 0u)));
                const unsigned after = stores;
                run(300u, 1u, 30u);
                assert(stores == after);
                if(round == 1u) {
                    *reg(chan(0), 0u) = 0u;
                    voice[0].on = false;
                }
                poke(0x12060u, 48u | 12u << 8 | 4u << 16);
                poke(0x12068u, 0x00801e00u);
                run(2000u, 1u, 30u);
                checking = true;
                run(2000u, 1u, 30u);
                assert(M.phase == KUI_CE_MANATEE_RUN && !bad);
            }
            sane();
            assert(kui_ce_manatee_stop());
        }
        printf("PASS MANATEE output on build %06x: %lu frames heard in place, longest masked stretch %.1f us, ring %u ms\n",
            (unsigned)version, heard / 2u, (double)longest / 10.0, build[b].ring_ms);
    }
    return 0;
}
