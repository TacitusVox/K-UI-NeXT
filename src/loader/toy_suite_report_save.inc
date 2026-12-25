/* SPDX-License-Identifier: GPL-3.0-only */
/* Terminal-only: the private issued Maple chain is retired before this
 * code borrows its first three sectors. Gameplay has no SD write path. */
#if !KUI_TOY_FMV_COMPARE
static void toy_report_string(char **at,const char *text) {
    while(*text)*(*at)++=*text++;
}

#if !KUI_TOY_WIRE_STREAM
static void toy_report_row(char **at,const char *label,const uint32_t *values,unsigned count) {
    toy_report_string(at,label);
    *(*at)++='\n';
    for(unsigned i=0;i<count;i++) {
        if(i)*(*at)++=' ';
        for(unsigned shift=32u;shift;shift-=4u)
            *(*at)++="0123456789ABCDEF"[(values[i]>>(shift-4u))&15u];
    }
    *(*at)++='\n';
}
#endif

#if KUI_TOY_WIRE_STREAM
#include "kui/toy_wire_report.h"
#if KUI_TOY_CDDA_DRIVE
#include "kui/toy_cdda_player.h"
#endif
#if KUI_TOY_CDDA_SURVEY
#include "kui/toy_cdda_survey.h"
#endif
#if KUI_TOY_CDDA_CARD
#include "kui/toy_cdda_mail.h"
#endif
#if KUI_TOY_CDDA_OUTPUT
#include "kui/toy_cdda_output.h"
#if defined(KUI_TOY_CDDA_ADPCM) && KUI_TOY_CDDA_ADPCM
#define TOY_CDDA_RING_ADPCM 1u
#else
#define TOY_CDDA_RING_ADPCM 0u
#endif
#endif
#if KUI_TOY_CDDA_SURVEY || KUI_TOY_CDDA_CARD
static uint32_t toy_cdda_cap(uint32_t value,uint32_t most) {
    return value>most?most:value;
}
#endif
/* Test 68 has more to say than fixed-width rows leave room for in the two
 * report sectors. A row whose values are written without leading zeros,
 * and only if all of it fits before `end`: a row is never cut short and
 * nothing is ever written past the end marker's place. */
static void toy_report_short(char **at,const char *end,const char *label,
    const uint32_t *values,unsigned count) {
    char row[104],*p=row;
    while(*label && p<row+40)*p++=*label++;
    *p++='\n';
    for(unsigned i=0;i<count && i<6u;i++) {
        if(i)*p++=' ';
        unsigned shift=32u;
        while(shift>4u && !(values[i]>>(shift-4u)))shift-=4u;
        for(;shift;shift-=4u)*p++="0123456789ABCDEF"[(values[i]>>(shift-4u))&15u];
    }
    *p++='\n';
    const uint32_t bytes=(uint32_t)(p-row);
    if(bytes>(uint32_t)(end-*at))return;
    memcpy(*at,row,bytes);
    *at+=bytes;
}

#if KUI_NATIVE_LATE_ROUTE
#include "kui/native_sdk_sci_late.h"
#endif
#ifndef KUI_TOY_WIRE_REPORT_HOST_TEST
/* The auxiliary keeps its stream counters in the reader arena and writes
 * them through the cached view; read them the same way. */
static const struct kui_toy_wire_report *toy_wire_report_block(void) {
    const uint32_t lease=(config.lease.payload&UINT32_C(0x1fffffff))|UINT32_C(0x80000000);
    return (const void *)(uintptr_t)(lease+KUI_NATIVE_RA_DATA_OFFSET+KUI_TOY_WIRE_REPORT_OFFSET);
}
#endif

#if KUI_TOY_WIRE_WORDS && !KUI_TOY_WIRE_ANY
/* One row of the second movie's course: each piece's count, or its ticks,
 * shifted down and held to a byte, four pieces to a word. */
static void toy_report_course(char **at,const char *end,const char *label,
    const uint16_t *counts,const uint32_t *ticks,unsigned shift) {
    uint32_t words[KUI_TOY_WIRE_BUCKETS/4u];
    for(unsigned i=0;i<KUI_TOY_WIRE_BUCKETS;i++) {
        const uint32_t value=(counts?counts[i]:ticks[i])>>shift;
        if(!(i&3u))words[i/4u]=0u;
        words[i/4u]|=(value<255u?value:255u)<<(24u-8u*(i&3u));
    }
    toy_report_short(at,end,label,words,KUI_TOY_WIRE_BUCKETS/4u);
}
#endif
static void toy_report_wire(char **at,const char *end,const struct kui_native_ra_public *ra,
    const struct kui_sci_stream_stats *sd) {
    const struct kui_toy_wire_report *w=toy_wire_report_block();
#if defined(KUI_TOY_CDDA_OUTPUT) && KUI_TOY_CDDA_OUTPUT
    /* Test 89: a block that is not the stream's reads as zeros, as before,
     * but the zeros are no longer 768 bytes of the worker's own image, which
     * the sound output needs. They are made where the audio's bytes passed:
     * the shared block's sink, which nothing reads once the report is being
     * written (the worker's heartbeat, the sink's only reader, has ended). */
    if(w->magic!=KUI_TOY_WIRE_REPORT_MAGIC) {
        _Static_assert(sizeof(*w)<=sizeof(kui_toy_cdda_mail.sink),"the sink holds a stream report of zeros");
        memset(kui_toy_cdda_mail.sink,0,sizeof(*w));
        w=(const void *)kui_toy_cdda_mail.sink;
    }
#else
    static const struct kui_toy_wire_report none;
    if(w->magic!=KUI_TOY_WIRE_REPORT_MAGIC)w=&none;
#endif
    const uint32_t *ahead=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
#if KUI_TOY_WIRE_MEASURE
#if KUI_TOY_WIRE_FLUID
    /* Test 76: Test 75's rows, less the two that have served (the game's
     * GD calls timed whole, the reasons windows were given up) and with
     * the reader's time by piece in one row, for three things Test 75's
     * report could not say: the ticks spent ending streams, and by piece
     * of the second movie's course the most of the player's own buffer
     * that was free and how long the wire stood still for timer waits. */
    /* PT: the parts this build has (1 STAY, 2 LATER, 4 RING, 8 QUIT, 10 HOT, 20 COPY, 40 GAP, 80 APART,
     * 100 SEQ, 200 ANY, 400 TITLES, 800 QUERY, 1000 TIMER, 2000 STAND). */
#if defined(KUI_TOY_CDDA_RESERVE) && KUI_TOY_CDDA_RESERVE
    /* Test 99 (RESERVE): PIPE, AHEAD and X, the movie reader's rows of
     * Tests 76 to 79, are left out for the room of the game's plays over
     * the marks (toy_cdda_output.c, records()). SD BLK stays. */
    (void)ahead;
#else
    toy_report_short(at,end,"PIPE B I CALLS IRQ STAY PT",
        (uint32_t[]){ahead[2],ahead[3],ahead[4],ahead[5],w->stays,(uint32_t)KUI_TOY_WIRE_PARTS},6u);
#endif
#if KUI_TOY_WIRE_SEQ
    /* Test 77: PIPE's and AHEAD's B and I are the windows opened by a read
     * inside a movie's file and the sectors served from them, as before.
     * OS: the sectors served from windows opened by any other read. X: how
     * many such windows were opened (OW), and why windows were given up,
     * by the first reason that held: error, request state no longer a
     * finished read, a command that is not a read, a read the game waited
     * for where the window stood and had the sectors left for it (STAY
     * ran out, or there was no clock), any other read the window does not
     * serve. In their room the wire's standstill
     * by piece and the capacity of the player's buffer are left out: both
     * have served. */
#if !(defined(KUI_TOY_CDDA_RESERVE) && KUI_TOY_CDDA_RESERVE)
    toy_report_short(at,end,"AHEAD B I HIT EDC STOP OS",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned,w->other_sectors},6u);
    toy_report_short(at,end,"X OW E I C W O",
        (uint32_t[]){w->other_windows,w->drops[KUI_TOY_WIRE_DROP_ERROR],w->drops[KUI_TOY_WIRE_DROP_IDLE],
            w->drops[KUI_TOY_WIRE_DROP_COMMAND],w->drops[KUI_TOY_WIRE_DROP_WAITING],
            w->drops[KUI_TOY_WIRE_DROP_OTHER]},6u);
#endif
#if KUI_TOY_WIRE_ANY
    /* Test 78: requests of more than sixty sectors a window served to
     * their end, their sectors, and requests a window had begun to serve
     * that went back to the low reader. AHEAD's sectors and HIT include
     * them. */
#if KUI_TOY_WIRE_TITLES
    /* Test 79 adds whose disc it is: 1 the verified Toy Commander, with
     * its hooks and its movie policy; 0 any other title. */
#if !KUI_TOY_CDDA_DRIVE
    toy_report_short(at,end,"BIG N S BACK TOY",
        (uint32_t[]){w->large_requests,w->large_sectors,w->large_returned,ra->demand.owner_verified},4u);
#endif
    /* And the low reader's own totals, which the two fixed pages show and
     * a report on the screen alone would not: the blocks it read, those
     * of them by programmed transfers, its receive overruns and its CRC16
     * failures. Whatever no window serves is its to read, and in another
     * title that may be most of the game's reading. DECL: the times the
     * stream was not let take the card over from it (no interrupt route,
     * or the bus or the channel not free). */
#if defined(KUI_TOY_CDDA_RESERVE) && KUI_TOY_CDDA_RESERVE
    /* Test 100 (RESERVE): SD BLK is left out too, for the room of the two
     * slots reserved in Toy Commander's own table. The card rows stay. */
    (void)sd;
#elif KUI_TOY_WIRE_STAND
    /* Test 92: SS, the windows' streams the standing-stream rule ended
     * (toy_wire_stand). */
    toy_report_short(at,end,"SD BLK PIO OVR CRC DECL SS",
        (uint32_t[]){sd->blocks,sd->polled,sd->overruns,sd->crc_errors,w->declined,w->stands},6u);
#else
    toy_report_short(at,end,"SD BLK PIO OVR CRC DECL",
        (uint32_t[]){sd->blocks,sd->polled,sd->overruns,sd->crc_errors,w->declined},5u);
#endif
#if KUI_TOY_WIRE_QUERY
    /* Test 80: the commands that are no reads which a window stood
     * through, each counted once, and every such command a window met,
     * a bit to a command number: LO for 0 to 31, HI for 32 to 63. (C of
     * the row X counts the windows given up for one.) */
#if defined(KUI_TOY_CDDA_OUTPUT) && KUI_TOY_CDDA_OUTPUT
    /* Test 89, in XC's place (it has served): why the audio's own stream
     * ended at a block, as the stream counts it (kui_wire_counters, the
     * shared block's). BL: parse stops for a block whose CRC16 fails and for
     * a lost start token, AH: for a block two readings fit, and blocks that
     * came with lost bytes the CRC16 does not mend; CU: overruns inside a
     * run, and runs not started again for want of room. 16 bits each, the
     * second of a pair above the first. TB: the sound chip's timers B and
     * C as the output read them (include/kui/toy_cdda_output.h, timers).
     * Test 93 (AUDIO64): the row without TB, whose reads the output leaves
     * out. */
    {
        const struct kui_wire_counters *n=&kui_toy_cdda_mail.wire;
#if KUI_TOY_CDDA_OUTPUT_AUDIO64
        toy_report_short(at,end,"CD W BL AH CU",(uint32_t[]){
            toy_cdda_cap(n->bad_crc,0xffffu)|toy_cdda_cap(n->lost_frame,0xffffu)<<16,
            toy_cdda_cap(n->ambiguous,0xffffu)|toy_cdda_cap(n->holed,0xffffu)<<16,
            toy_cdda_cap(n->cuts,0xffffu)|toy_cdda_cap(n->fulls,0xffffu)<<16},3u);
#else
        toy_report_short(at,end,"CD W BL AH CU TB",(uint32_t[]){
            toy_cdda_cap(n->bad_crc,0xffffu)|toy_cdda_cap(n->lost_frame,0xffffu)<<16,
            toy_cdda_cap(n->ambiguous,0xffffu)|toy_cdda_cap(n->holed,0xffffu)<<16,
            toy_cdda_cap(n->cuts,0xffffu)|toy_cdda_cap(n->fulls,0xffffu)<<16,
            kui_toy_cdda_output.timers},4u);
#endif
    }
#else
    toy_report_short(at,end,"XC KEPT LO HI",
        (uint32_t[]){w->queries,w->command_seen[0],w->command_seen[1]},3u);
#endif
#endif
#if KUI_TOY_CDDA_DRIVE
    /* Test 84 (DRIVE), the drive's audio. What the game asked: PLAYs, PLAY2s,
     * PAUSEs, RELEASEs; plays that ended once; repeats played (laps). The
     * rows BIG, K and P of Test 83 have served and make room. */
    {
        const struct kui_toy_cdda_drive *cd=&kui_toy_cdda_drive;
        toy_report_short(at,end,"CD P P2 PA RE END LAP",
            (uint32_t[]){cd->plays,cd->play2s,cd->pauses,cd->releases,cd->ends,cd->laps},6u);
        /* ST: the play's state (1 playing, 2 paused, 3 ended, 4 clock lost),
         * its generation's low byte <<8, the repeat word's low byte <<16 and
         * its first track <<24. RD: data reads made while a play stood. KEEP:
         * read progress published with the status kept at 3. REF: plays the
         * player could not place. LOST: plays the clock lost. PJ: positions
         * answered from the play. */
        toy_report_short(at,end,"CD ST RD KEEP REF LOST PJ",
            (uint32_t[]){cd->state|(cd->generation&255u)<<8|(cd->repeat&255u)<<16|(cd->track&255u)<<24,
                cd->reads_in_play,cd->keeps,cd->refused,cd->lost,cd->projections},6u);
    }
#endif
#if KUI_TOY_CDDA_SURVEY
    /* Test 84 (SURVEY), the sound chip as read while the drive played. SV:
     * the driver's version bytes (sound memory 0x20..0x23). DT: its family
     * <<28 (1 MANATEE 2, 2 MANATEE 1 from 1.01.37, 3 older MANATEE 1, 4
     * NAMIHEI, 5 AUDIO64, 6 AUDIO64 hybrid, 7 the sound CPU in reset), the
     * identity's changes (its version or date) <<24 (to 15), MANATEE's state
     * word's first byte <<16 (0 for the others) and a hash of its build date. B: surveys that found the first and the second
     * candidate channel in use by the game, 16 bits each. N: surveys that read
     * the candidates <<16, and those whose records proved no layout. WIN
     * (AUDIO64 only): a non-zero word in the first pass of 0x1F4000.. <<31,
     * passes <<16, KiB changed since the first pass. SKIP: surveys not made
     * for SR.BL <<24, heartbeats with TMU0 out of the Toy profile <<16, surveys
     * cut by the bus's budget <<8, surveys not made for G2 DMA; each to 255. */
    {
        const struct kui_toy_cdda_survey *sv=&kui_toy_cdda_survey;
        uint32_t changed=0u;
        for(unsigned i=0;i<2u;i++)
            for(uint32_t bits=sv->window_changed[i];bits;bits&=bits-1u)++changed;
        toy_report_short(at,end,"CD SV DT B N WIN SKIP",
            (uint32_t[]){sv->version,
                (sv->family&15u)<<28|toy_cdda_cap(sv->changes,15u)<<24|(sv->state_word&255u)<<16|
                    (sv->date_hash&0xffffu),
                toy_cdda_cap(sv->busy[0],0xffffu)<<16|toy_cdda_cap(sv->busy[1],0xffffu),
                toy_cdda_cap(sv->proved,0xffffu)<<16|toy_cdda_cap(sv->unproved,0xffffu),
                (sv->window_nonzero?UINT32_C(0x80000000):0u)|toy_cdda_cap(sv->window_passes,0x7fffu)<<16|changed,
                toy_cdda_cap(sv->skipped_bl,255u)<<24|toy_cdda_cap(sv->skipped_clock,255u)<<16|
                    toy_cdda_cap(sv->timeouts,255u)<<8|toy_cdda_cap(sv->skipped_dma,255u)},6u);
    }
#endif
#if KUI_TOY_CDDA_OUTPUT
    /* Test 85 (OUTPUT), the CD music's sound. O ST: the phase (0 off, 1
     * priming, 2 playing, 3 silent), the first reason a play is silent <<4
     * (1 no admitted driver, 2 the sound CPU held, 3 another driver came,
     * 4 its records prove nothing, 5 the ring, 6 a channel taken, 7 a key
     * dropped too often, 8 the timer), the driver's family <<8, keys
     * dropped in this play <<12, the reason's detail <<16. V: the version
     * word of the driver last looked at. ID: its date hash, the left
     * plane's channel <<16, the right's <<24. RING: the ring's place in
     * sound memory. N: a plane's frames, places taken <<16, and <<24 the
     * ring's kind: 1 ADPCM, 2 in the driver's spare memory.
     * KEY: key-ons. RST: rings begun again. UND: of those, for a ring run
     * dry. CLK: for a count of the driver's that TMU0 did not bear out
     * (the ring's clock is that count). DRP: keys the driver dropped, and
     * channels found keyed on before a key-on <<16. TK: channels taken,
     * and registers put back <<16.
     * HB: heartbeats that used the bus. LONG: the longest in ticks, the
     * card's time in it. TICK: all of them. KB: KiB written to the ring.
     * SKIP: heartbeats not made for SR.BL <<24 and a G2 transfer <<16, bus
     * waits that ran out <<8, stores refused. LV: the last levels written
     * that were levels, the left plane's and the right's <<16.
     * MX: the CD mixers as last read, the first and the second <<16. LD:
     * the least frames a look found the ring ahead of the chip (the ring
     * has run dry under 241), and <<16 the longest time between two looks
     * at a ring that runs, in 64 ticks. FB: MANATEE 2's own level
     * bytes (the first, the second <<8) and heartbeats they stood in <<16.
     * AT: the driver's count of 4 ms of the sound chip's time since it was
     * first looked at in a play that ran. TM: TMU0's ticks in that time
     * (3,125 to one of the driver's where the two clocks agree). Test 93,
     * under AUDIO64 (family 5): AT is its word 0x18C, one for each of its
     * interrupts, read only (one for 44 frames where it asks for timer A's
     * alone, 779.5 of TMU0's ticks), and the ring's clock is TMU0's.
     * O ST's detail 2 under reason 4: AUDIO64's MIDI/DA hybrid.
     * LOST: rings lost to a pair of the table, segments the card refused
     * <<8, rings lost to a guard <<16, heartbeats not made for want of
     * stack <<24.
     * Test 95 (LEND): O ST's detail 0x10 under reason 6: lent for a
     * register the game moved within a second of the key-on of a ring begun
     * again for a moved register.
     * N's places byte is 0. CD O MX MV L2 WR LOST in LD's, AT's and TM's
     * places: MV, rings begun again for a register the game moved a second
     * and more into the ring, and <<16 the last pitch word the running look
     * found the game had written (bit 31: the right plane's channel); WR,
     * looks of a lent play with both ports' playing bytes 0, and <<16 those
     * that found a pitch the game had written (each 16 bits, modulo); LOST's
     * low byte the plays lent for a register moved. */
    {
        const struct kui_toy_cdda_output *o=&kui_toy_cdda_output;
#if KUI_TOY_CDDA_OUTPUT_RETURN
        /* Test 94 (RETURN): RT in RING's place, which the driver's family
         * names in every build with the spare ring (0xD040 under AUDIO64,
         * 0x16000 under MANATEE 2, 0x15000 under the others): plays that
         * came back to the channels AUDIO64's game took, and <<16 the sum
         * of the game's holds before them, each from the take's look to
         * the last look that found a port playing, in whole 2^16 ticks of
         * TMU0 (83.9 ms). A return clears the reason and its detail: they
         * are the present silence's. The HB row goes without LV, whose
         * stores RETURN leaves out (MX gives the levels, by levels()'s
         * rule). */
#if KUI_TOY_CDDA_OUTPUT_LEND
        /* Test 95 (LEND): N's places byte is 0 (not counted; the spare ring
         * has one place). */
        toy_report_short(at,end,"CD O ST V ID RT N",
            (uint32_t[]){o->phase|o->why<<4|o->family<<8|toy_cdda_cap(o->rearms,15u)<<12|(o->why_detail&0xffffu)<<16,
                o->seen_version,o->seen_hash|o->channel[0]<<16|o->channel[1]<<24,o->back,
                o->frames|(TOY_CDDA_RING_ADPCM|(o->spare?2u:0u))<<24},5u);
#else
        toy_report_short(at,end,"CD O ST V ID RT N",
            (uint32_t[]){o->phase|o->why<<4|o->family<<8|toy_cdda_cap(o->rearms,15u)<<12|(o->why_detail&0xffffu)<<16,
                o->seen_version,o->seen_hash|o->channel[0]<<16|o->channel[1]<<24,o->back,
                o->frames|toy_cdda_cap(o->places,255u)<<16|(TOY_CDDA_RING_ADPCM|(o->spare?2u:0u))<<24},5u);
#endif
#else
        toy_report_short(at,end,"CD O ST V ID RING N",
            (uint32_t[]){o->phase|o->why<<4|o->family<<8|toy_cdda_cap(o->rearms,15u)<<12|(o->why_detail&0xffffu)<<16,
                o->seen_version,o->seen_hash|o->channel[0]<<16|o->channel[1]<<24,o->ring,
                o->frames|toy_cdda_cap(o->places,255u)<<16|(TOY_CDDA_RING_ADPCM|(o->spare?2u:0u))<<24},5u);
#endif
        toy_report_short(at,end,"CD O KEY RST UND CLK DRP TK",
            (uint32_t[]){o->keys,o->restarts,o->underruns,o->clock_faults,
                toy_cdda_cap(o->drops,0xffffu)|toy_cdda_cap(o->rekeys,0xffffu)<<16,
                toy_cdda_cap(o->takes,0xffffu)|toy_cdda_cap(o->fixes,0xffffu)<<16},6u);
#if defined(KUI_TOY_CDDA_RESERVE) && KUI_TOY_CDDA_RESERVE
        /* Test 96 (RESERVE): LONG and TICK are not kept. */
        toy_report_short(at,end,"CD O HB KB SKIP",
            (uint32_t[]){o->heartbeats,o->bytes>>10,
                toy_cdda_cap(o->skipped_bl,255u)<<24|toy_cdda_cap(o->skipped_dma,255u)<<16|
                    toy_cdda_cap(o->timeouts,255u)<<8|toy_cdda_cap(o->faults,255u)},3u);
#elif KUI_TOY_CDDA_OUTPUT_RETURN
        toy_report_short(at,end,"CD O HB LONG TICK KB SKIP",
            (uint32_t[]){o->heartbeats,o->longest,o->bus_ticks,o->bytes>>10,
                toy_cdda_cap(o->skipped_bl,255u)<<24|toy_cdda_cap(o->skipped_dma,255u)<<16|
                    toy_cdda_cap(o->timeouts,255u)<<8|toy_cdda_cap(o->faults,255u)},5u);
#else
        toy_report_short(at,end,"CD O HB LONG TICK KB SKIP LV",
            (uint32_t[]){o->heartbeats,o->longest,o->bus_ticks,o->bytes>>10,
                toy_cdda_cap(o->skipped_bl,255u)<<24|toy_cdda_cap(o->skipped_dma,255u)<<16|
                    toy_cdda_cap(o->timeouts,255u)<<8|toy_cdda_cap(o->faults,255u),
                o->level_last[0]|o->level_last[1]<<16},6u);
#endif
        /* Test 89: L2 in FB's place. Its low half: the least lead of the
         * looks a second and more into their ring (LD's low half counts a
         * play's start too). Its high half: FB's count, the times MANATEE
         * 2's level bytes stood in for mixers that read nothing. */
#if defined(KUI_TOY_CDDA_RESERVE) && KUI_TOY_CDDA_RESERVE
        /* Test 96 (RESERVE): MV, L2 and WR are not kept, for the room of
         * the ports' marks: CD O MX LOST. Test 100: LOST's second byte is the
         * state of the two slots reserved in Toy Commander's own table
         * (lend.half[1]: 0x80 its program, 1 and 2 slots 62 and 63), in the
         * refusals' place (the card rows count its refusals too). */
        toy_report_short(at,end,"CD O MX LOST",
            (uint32_t[]){o->mixer[0]|o->mixer[1]<<16,
                toy_cdda_cap(o->lends,255u)|toy_cdda_cap(o->lend.half[1],255u)<<8|
                    toy_cdda_cap(o->lost_guard,255u)<<16|toy_cdda_cap(o->skipped_stack,255u)<<24},2u);
#elif KUI_TOY_CDDA_OUTPUT_LEND
        /* Test 95 (LEND): MV in LD's place and WR in AT's, TM's gone, LOST's
         * low byte the plays lent for a register moved. MV: rings begun
         * again for a register of the ring the game moved a second and more
         * into it, and <<16 the last pitch word the running look found the
         * game had written (bit 31: the right plane's channel). WR: looks of
         * a lent play with both ports' bytes 0, and <<16 those that found a
         * pitch the game had written. */
        toy_report_short(at,end,"CD O MX MV L2 WR LOST",
            (uint32_t[]){o->mixer[0]|o->mixer[1]<<16,o->lend.word[0],
                toy_cdda_cap(o->lead_run,0xffffu)|toy_cdda_cap(o->fallbacks,0xffffu)<<16,o->lend.word[1],
                toy_cdda_cap(o->lends,255u)|toy_cdda_cap(o->refusals,255u)<<8|
                    toy_cdda_cap(o->lost_guard,255u)<<16|toy_cdda_cap(o->skipped_stack,255u)<<24},5u);
#else
        toy_report_short(at,end,"CD O MX LD L2 AT TM LOST",
            (uint32_t[]){o->mixer[0]|o->mixer[1]<<16,
                toy_cdda_cap(o->lead_least,0xffffu)|toy_cdda_cap(o->gap_longest>>6,0xffffu)<<16,
                toy_cdda_cap(o->lead_run,0xffffu)|toy_cdda_cap(o->fallbacks,0xffffu)<<16,
                o->chip_ticks,o->tmu_ticks,
                toy_cdda_cap(o->lost_table,255u)|toy_cdda_cap(o->refusals,255u)<<8|
                    toy_cdda_cap(o->lost_guard,255u)<<16|toy_cdda_cap(o->skipped_stack,255u)<<24},6u);
#endif
    }
#endif
#if KUI_TOY_CDDA_CARD
    /* Test 85 (CARD), the audio from the card (include/kui/toy_cdda_mail.h).
     * BLK: card blocks of the stream handed on. RB: of those, rebuilt from
     * their CRC. RR: blocks read again. PIO: blocks read by programmed
     * transfers. WAIT: visits that left such a read waiting. YLD: idle
     * read-ahead windows given up.
     * HD: streams and waiting reads ended for a read of the game's. HO: by
     * the audio itself. HX: found ended by the reader. REF: segments
     * refused, the last one's reason <<16. DCL: streams that could not be
     * begun. ERR: the first such stream's error, its detail <<16.
     * VIS: visits for the audio. TICK: their ticks. HB: heartbeats that
     * made one. LONG: the longest in ticks. RND: the longest visit that
     * only read the stream. SEEK: ticks in programmed reads. */
    {
        const struct kui_toy_cdda_mail *m=&kui_toy_cdda_mail;
        toy_report_short(at,end,"CD C BLK RB RR PIO WAIT YLD",
            (uint32_t[]){m->blocks,m->rebuilt,m->rereads,m->seek_blocks,m->seek_waits,m->yields},6u);
        toy_report_short(at,end,"CD C HD HO HX REF DCL ERR",
            (uint32_t[]){m->data_halts,m->other_halts,m->external_halts,
                toy_cdda_cap(m->refused,0xffffu)|(m->why&0xffffu)<<16,m->declined,
                (m->first_error&0xffffu)|(m->first_detail&0xffffu)<<16},6u);
        toy_report_short(at,end,"CD C VIS TICK HB LONG RND SEEK",
            (uint32_t[]){m->visits,m->visit_ticks,m->heartbeats,m->longest,m->round_longest,m->seek_ticks},6u);
    }
#endif
#if KUI_TOY_WIRE_WHOSE
    /* Test 104 (WHOSE), what the session remembers of the title's two spare
     * timers (include/kui/toy_wire_report.h, struct kui_wire_timers). ON:
     * streams begun with a timer. OFF: without one. ST: its state word:
     * timers not taken again, timers a stream has had, why and which the
     * first was let go, timers let go, waits under a timer that the clock
     * ended, entries of the callback outside a wait. LS COR CNT: at the
     * first let-go, the start bits with the control <<8, the reload and the
     * count as read before anything was written.
     * TF: at the session's first stream start. A: the start bits, the
     * priorities <<8, and the marks from bit 24. B: both timers' controls. */
    toy_report_short(at,end,"CD T ON OFF ST LS COR CNT",
        (uint32_t[]){w->timers.begun&0xffffu,w->timers.begun>>16,w->timers.state,
            w->timers.lost[0],w->timers.lost[1],w->timers.lost[2]},6u);
    toy_report_short(at,end,"CD TF A B",(uint32_t[]){w->timers.first[0],w->timers.first[1]},2u);
#endif
#if KUI_NATIVE_LATE_ROUTE && !defined(KUI_TOY_WIRE_REPORT_HOST_TEST)
    /* The waiting route (docs/cdda-f1-later-round-3-spec.md, 3.6): a row
     * only on a launch whose stage left its record in the region's first
     * words. ST: the record's state word
     * (include/kui/native_sdk_sci_late.h). */
    {
        const uint32_t *late=(const void *)(uintptr_t)(((config.lease.payload&UINT32_C(0x1fffffff))|
            UINT32_C(0x80000000))+KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET+KUI_NATIVE_SDK_SCI_LATE_OFFSET);
        if(late[KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD]==KUI_NATIVE_SDK_SCI_LATE_MAGIC)
            toy_report_short(at,end,"CD RL ST",(uint32_t[]){late[KUI_NATIVE_SDK_SCI_LATE_STATE]},1u);
    }
#endif
#if KUI_NATIVE_HEAP_RESTART_DIRECT && !defined(KUI_TOY_WIRE_REPORT_HOST_TEST)
    /* The heap restarts (docs/cdda-f1-later-round-2b-spec.md 3.6): a row
     * only on a launch whose stage filled the restart block's slot. N: the
     * restarts that passed step 8. */
    if(kui_native_heap_restart_block.slot)
        toy_report_short(at,end,"CD HR N",(uint32_t[]){kui_native_heap_restart_block.count},1u);
#endif
#if KUI_TOY_WIRE_SHUT
    /* Test 105 (SHUT). OW: windows opened for ordinary reads. ER:
     * windows given up for an error of any kind. WT: windows given
     * up because a read waited at them and they did not grow. BAD:
     * sectors that failed their check. ST: the rule's word
     * (include/kui/toy_wire_report.h). SRC: 1 while the disc is a
     * source of windows, 0 once the rule has ended that (or it
     * never was one). The forced launch's row is CD EC. */
    toy_report_short(at,end,KUI_TOY_WIRE_SHUT_CONTROL?"CD EC OW ER WT BAD ST SRC":"CD E OW ER WT BAD ST SRC",
        (uint32_t[]){w->other_windows,w->drops[KUI_TOY_WIRE_DROP_ERROR]+ra->stats.abandoned,
            w->drops[KUI_TOY_WIRE_DROP_WAITING],w->check_bad,w->shut,ra->suite_source},6u);
#endif
#if KUI_TOY_FREEZE_ROWS && !defined(KUI_TOY_WIRE_REPORT_HOST_TEST)
    /* What the game was doing (vmu_native_passive.c, toy_freeze_take). A: when
     * the buttons were first held, about three seconds before; B: now. PC PR
     * SR SP: the main program where it was interrupted. N LBA: disc requests
     * so far and the last read's first sector. S: the first six words above
     * SP that follow a call. Q: the last disc call: the function, and the
     * drive's answers owed <<8; its command; the read's sectors; its result;
     * the read in progress's error; heartbeats. */
    {
        struct toy_freeze_at now;
        toy_freeze_take(&now);
        toy_report_short(at,end,"A PC PR SR SP N LBA",(const uint32_t *)&toy_freeze_first,6u);
        toy_report_short(at,end,"B PC PR SR SP N LBA",(const uint32_t *)&now,6u);
        uint32_t calls[6];
        unsigned n=0u;
        const uint32_t *p=toy_freeze_word(now.sp),*const base=toy_freeze_word(toy_freeze_vbr());
        for(unsigned i=0u;i<1024u && n<6u && p<base;i++) {
            const uint32_t word=*p++;
            if(((word^UINT32_C(0x8c000000))&UINT32_C(0xff000001)) || (word&UINT32_C(0x00ffffff))<UINT32_C(0x10004)) continue;
            const uint16_t op=*(const uint16_t *)(uintptr_t)(word-4u);
            if((op&0xf0ffu)==0x400bu || (op&0xf000u)==0xb000u || (op&0xf0ffu)==0x0003u) calls[n++]=word;
        }
        toy_report_short(at,end,"S C C C C C C",calls,n);
        const kui_retail_async_region_type *r=reader_capture_region();
        if(r) {
            const struct kui_retail_gd *s=&r->shared.service;
            toy_report_short(at,end,"Q F CMD CNT RES ERR HB",(uint32_t[]){
                s->diag.last_function|s->pending<<8|s->executing<<12|(s->drive_status&255u)<<16,s->diag.last_command,
                s->diag.last_count,(uint32_t)s->diag.last_result,s->error,state.completed},6u);
        }
    }
#endif
#else
    toy_report_short(at,end,"BIG N S BACK",
        (uint32_t[]){w->large_requests,w->large_sectors,w->large_returned},3u);
#endif
#endif
#else
    toy_report_short(at,end,"AHEAD B I HIT EDC STOP",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned},5u);
#endif
    const struct kui_toy_movie_present_trace *intro=&ra->present[1],*bumper=&ra->present[0];
#if KUI_TOY_WIRE_QUERY
    /* Test 80: a title that is not the verified Toy Commander has no
     * movie player the reader knows. Its five rows were zeros in Test
     * 79's reports; they are left out, and the report is three pages on
     * the screen. */
    const bool movies=ra->demand.owner_verified!=0u;
    if(movies) {
#endif
    toy_report_short(at,end,"I SUBMIT CADENCE MAX AT",
        (uint32_t[]){intro->submitted,intro->on_time,intro->max_gap,intro->max_gap_frame},4u);
    toy_report_short(at,end,"I FIRST LAST SKIP EXIT SF",
        (uint32_t[]){intro->first_gap,intro->last_frame,ra->movie_exit[1].skipped_frames,
            ra->movie_exit[1].status,w->skip_first},5u);
    toy_report_short(at,end,"B SUBMIT CADENCE MAX AT",
        (uint32_t[]){bumper->submitted,bumper->on_time,bumper->max_gap,bumper->max_gap_frame},4u);
    /* Test 77 writes the first movie's player behind every other row:
     * see the end. */
    for(unsigned n=0;n<(KUI_TOY_WIRE_SEQ?1u:2u);n++) {
        const struct kui_toy_wire_player *p=&w->player[1u-n];
        toy_report_short(at,end,n?"BP ON OT OC OI SN ST":"IP ON OT OC OI SN ST",
            (uint32_t[]){p->out,p->out_ticks,p->out_cycle,p->out_interrupt,p->skip,p->skip_ticks},6u);
    }
#if KUI_TOY_WIRE_QUERY
    }
#endif
#if !KUI_TOY_CDDA_DRIVE
    toy_report_short(at,end,"K LIGHT EDC MEND MB LB ORD",
        (uint32_t[]){w->light,w->edc,w->mends,w->mend_bad,w->light_bad,w->n.order},6u);
#endif
#if !KUI_TOY_CDDA_CARD
    /* Test 85 (CARD): the window stream's rows, from V to W FILL, have
     * served and make room for the audio's. */
    toy_report_short(at,end,"V SCI TMR GAME N TICKS",
        (uint32_t[]){w->visit_calls[0],w->visit_calls[1],w->visit_calls[2],
            w->visit_ticks[0],w->visit_ticks[1],w->visit_ticks[2]},6u);
#if KUI_TOY_WIRE_QUERY
    /* The longest single pump from the SCI's interrupt, from the stream's
     * timer and from one of the game's calls, and the longest whole
     * delivery visit from one of the game's disc calls (D's N and T are
     * their count and their sum). A frame of the display is 32DD ticks. */
    toy_report_short(at,end,"VMAX SCI TMR GAME D",
        (uint32_t[]){w->visit_longest[0],w->visit_longest[1],w->visit_longest[2],w->deliver_longest},4u);
#endif
    /* The reader's ticks by what it was doing, as Test 75; then the ticks
     * spent ending streams. */
#if !KUI_TOY_CDDA_DRIVE
    toy_report_short(at,end,"P RING FEED CHK OUT SVC HALT",
        (uint32_t[]){w->parse_ticks,w->feed_ticks,w->check_ticks,w->publish_ticks,w->service_ticks,
            w->halt_ticks},6u);
#endif
    /* CAP: the capacity of the player's own buffer as TB's sampling found
     * it, in bytes (Test 73's console run: C9120). Zero: it was never
     * found, and TB says nothing. */
#if KUI_TOY_WIRE_SEQ
    toy_report_short(at,end,"D N T SEEK",
        (uint32_t[]){w->deliver_calls,w->deliver_ticks,w->seek_ticks},3u);
#else
    toy_report_short(at,end,"D N T SEEK CAP",
        (uint32_t[]){w->deliver_calls,w->deliver_ticks,w->seek_ticks,w->buffer_capacity},4u);
#endif
#if !KUI_TOY_WIRE_ANY
    /* Test 78 keeps none of the rows by piece (TF, TD, TW, TB, TR). */
    toy_report_course(at,end,"TF",w->course_frames,NULL,0u);
    toy_report_course(at,end,"TD",w->course_sectors,NULL,4u);
    toy_report_course(at,end,"TW",NULL,w->course_wait,14u);
    /* The player's buffer: the most of it that was free, in units of
     * 4 KiB (all of the C9120 bytes Test 73 found is C9). The wire
     * standing still, as TW. */
    toy_report_course(at,end,"TB",NULL,w->course_free,12u);
#if !KUI_TOY_WIRE_SEQ
    toy_report_course(at,end,"TP",NULL,w->course_pause,14u);
#endif
#endif
    toy_report_short(at,end,"W START SEG CUT WAIT FULL",
        (uint32_t[]){w->n.starts,w->n.segments,w->n.cuts,w->n.waits,w->n.fulls},5u);
    toy_report_short(at,end,"W BYTES WTICK TMR ERR DET",
        (uint32_t[]){w->n.bytes,w->n.wait_ticks,w->timer_mode,w->first_error,w->first_detail},5u);
    toy_report_short(at,end,"W BLK FIX UNFIX HOLED NOCRC SEEK",
        (uint32_t[]){w->n.blocks,w->n.rebuilt,w->n.unsolved,w->n.holed,w->n.unchecked,
            w->seek_blocks},6u);
    toy_report_short(at,end,"S C S F LF AM BC",
        (uint32_t[]){w->stops[KUI_TOY_WIRE_STOP_CLOSE],w->stops[KUI_TOY_WIRE_STOP_SECTOR],
            w->stops[KUI_TOY_WIRE_STOP_FRAME],w->n.lost_frame,w->n.ambiguous,w->n.bad_crc},6u);
    toy_report_short(at,end,"W FILL REF BAD",
        (uint32_t[]){w->filled,w->refused,w->check_bad},3u);
#endif
#if !KUI_TOY_WIRE_ANY
    /* The reader's pumps by piece, interrupt visits and the game's calls
     * together. */
    uint32_t reader[KUI_TOY_WIRE_BUCKETS];
    for(unsigned i=0;i<KUI_TOY_WIRE_BUCKETS;i++)reader[i]=w->course_interrupt[i]+w->course_game[i];
    toy_report_course(at,end,"TR",NULL,reader,14u);
#endif
#if KUI_TOY_WIRE_SEQ
    /* Test 77: the first movie's player last. A run in which ordinary
     * reads open thousands of windows widens the counts above, and of all
     * rows this one says least about what the test asks: it is the one to
     * go for room. */
#if KUI_TOY_WIRE_QUERY
    if(movies)
#endif
    toy_report_short(at,end,"BP ON OT OC OI SN ST",
        (uint32_t[]){w->player[0].out,w->player[0].out_ticks,w->player[0].out_cycle,
            w->player[0].out_interrupt,w->player[0].skip,w->player[0].skip_ticks},6u);
#endif
#if KUI_TOY_CDDA_RUN
    /* docs/cdda-run-spec.md 9: runs armed, runs that brought fewer than
     * four blocks, blocks taken from runs, runs ended by a bad block. The
     * last row of all: the card's reader writes no D N T SEEK row to stand
     * behind, and here the row leaves out no row written before it (11.6). */
    toy_report_short(at,end,"RUN ARM SHORT BLK BAD",kui_toy_cdda_run_counts(),4u);
#endif
    (void)sd;
}
#elif KUI_TOY_WIRE_STEADY
    /* Test 75, most telling first: a row that no longer fits is left out
     * whole. What the game showed; what its player did; how the sectors
     * were checked; where the reader's time went, by caller and by what it
     * was doing; the second movie's course; the stream, and why streams
     * and windows were given up. */
    /* PT: the parts this build has (1 STAY, 2 LATER, 4 RING). */
    toy_report_short(at,end,"PIPE B I CALLS IRQ STAY PT",
        (uint32_t[]){ahead[2],ahead[3],ahead[4],ahead[5],w->stays,
            (uint32_t)(KUI_TOY_WIRE_STAY|KUI_TOY_WIRE_LATER<<1|KUI_TOY_WIRE_RING<<2)},6u);
    toy_report_short(at,end,"AHEAD B I HIT EDC STOP",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned},5u);
    const struct kui_toy_movie_present_trace *intro=&ra->present[1],*bumper=&ra->present[0];
    toy_report_short(at,end,"I SUBMIT CADENCE MAX AT",
        (uint32_t[]){intro->submitted,intro->on_time,intro->max_gap,intro->max_gap_frame},4u);
    toy_report_short(at,end,"I FIRST LAST SKIP EXIT SF",
        (uint32_t[]){intro->first_gap,intro->last_frame,ra->movie_exit[1].skipped_frames,
            ra->movie_exit[1].status,w->skip_first},5u);
    toy_report_short(at,end,"B SUBMIT CADENCE MAX AT",
        (uint32_t[]){bumper->submitted,bumper->on_time,bumper->max_gap,bumper->max_gap_frame},4u);
    for(unsigned n=0;n<2u;n++) {
        const struct kui_toy_wire_player *p=&w->player[1u-n];
        toy_report_short(at,end,n?"BP ON OT OC OI SN ST":"IP ON OT OC OI SN ST",
            (uint32_t[]){p->out,p->out_ticks,p->out_cycle,p->out_interrupt,p->skip,p->skip_ticks},6u);
    }
    toy_report_short(at,end,"K LIGHT EDC MEND MB LB ORD",
        (uint32_t[]){w->light,w->edc,w->mends,w->mend_bad,w->light_bad,w->n.order},6u);
    toy_report_short(at,end,"V SCI TMR GAME N TICKS",
        (uint32_t[]){w->visit_calls[0],w->visit_calls[1],w->visit_calls[2],
            w->visit_ticks[0],w->visit_ticks[1],w->visit_ticks[2]},6u);
    /* The reader's ticks by what it was doing: blocks out of the ring,
     * blocks into the window, streams opened by the low reader, requests
     * copied out; and the interrupt visits that left the reading. */
    toy_report_short(at,end,"P RING FEED CHK OUT SVC LATER",
        (uint32_t[]){w->parse_ticks,w->feed_ticks,w->check_ticks,w->publish_ticks,w->service_ticks,
            w->later},6u);
    toy_report_short(at,end,"D N T G N T SEEK",
        (uint32_t[]){w->deliver_calls,w->deliver_ticks,w->gd_calls,w->gd_ticks,w->seek_ticks},5u);
    toy_report_course(at,end,"TF",w->course_frames,NULL,0u);
    toy_report_course(at,end,"TD",w->course_sectors,NULL,4u);
    toy_report_course(at,end,"TW",NULL,w->course_wait,14u);
    toy_report_short(at,end,"W START SEG CUT WAIT FULL",
        (uint32_t[]){w->n.starts,w->n.segments,w->n.cuts,w->n.waits,w->n.fulls},5u);
    toy_report_short(at,end,"W BYTES WTICK TMR ERR DET",
        (uint32_t[]){w->n.bytes,w->n.wait_ticks,w->timer_mode,w->first_error,w->first_detail},5u);
    toy_report_short(at,end,"W BLK FIX UNFIX HOLED NOCRC SEEK",
        (uint32_t[]){w->n.blocks,w->n.rebuilt,w->n.unsolved,w->n.holed,w->n.unchecked,
            w->seek_blocks},6u);
    /* Streams ended: range done, a sector, the stream not followed; and
     * of the not followed: a stray byte between blocks, too many lost
     * bytes, a whole block failing its CRC16. (A jump on the card and a
     * fault are the rest of W START; a fault is also in W BYTES.) */
    toy_report_short(at,end,"S C S F LF AM BC",
        (uint32_t[]){w->stops[KUI_TOY_WIRE_STOP_CLOSE],w->stops[KUI_TOY_WIRE_STOP_SECTOR],
            w->stops[KUI_TOY_WIRE_STOP_FRAME],w->n.lost_frame,w->n.ambiguous,w->n.bad_crc},6u);
    /* Windows given up: error, movie over, idle, command, waited for,
     * other. */
    toy_report_short(at,end,"X E N I C W O",
        (uint32_t[]){w->drops[0],w->drops[1],w->drops[2],w->drops[3],w->drops[4],w->drops[5]},6u);
    toy_report_short(at,end,"W FILL REF BAD",
        (uint32_t[]){w->filled,w->refused,w->check_bad},3u);
    toy_report_course(at,end,"TI",NULL,w->course_interrupt,14u);
    toy_report_course(at,end,"TG",NULL,w->course_game,14u);
    (void)sd;
}
#elif KUI_TOY_WIRE_LEAN
    /* Test 74, most telling first: a row that no longer fits is left out
     * whole. What the game showed; what its player did; how the sectors
     * were checked and which bit order the receiver gave; where the
     * reader's time went; the second movie's course; the stream. */
    toy_report_short(at,end,"PIPE B I CALLS IRQ",
        (uint32_t[]){ahead[2],ahead[3],ahead[4],ahead[5]},4u);
    toy_report_short(at,end,"AHEAD B I HIT EDC STOP",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned},5u);
    const struct kui_toy_movie_present_trace *intro=&ra->present[1],*bumper=&ra->present[0];
    const struct kui_toy_movie_onset_trace *onset=&ra->onset[1];
    const struct kui_toy_movie_chunk_trace *chunk=&ra->movie_chunk[1];
    toy_report_short(at,end,"I SUBMIT CADENCE MAX AT",
        (uint32_t[]){intro->submitted,intro->on_time,intro->max_gap,intro->max_gap_frame},4u);
    toy_report_short(at,end,"I FIRST LAST SKIP EXIT WF SF",
        (uint32_t[]){intro->first_gap,intro->last_frame,ra->movie_exit[1].skipped_frames,
            ra->movie_exit[1].status,onset->wait_frame,onset->skip_frame},6u);
    toy_report_short(at,end,"B SUBMIT CADENCE MAX AT",
        (uint32_t[]){bumper->submitted,bumper->on_time,bumper->max_gap,bumper->max_gap_frame},4u);
    /* The player's update calls by what its own counters say they did. */
    for(unsigned n=0;n<2u;n++) {
        const struct kui_toy_wire_player *p=&w->player[1u-n];
        toy_report_short(at,end,n?"BP ON OT OC OI SN ST":"IP ON OT OC OI SN ST",
            (uint32_t[]){p->out,p->out_ticks,p->out_cycle,p->out_interrupt,p->skip,p->skip_ticks},6u);
    }
    toy_report_short(at,end,"IC RDY WGD NOGD",
        (uint32_t[]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd},3u);
    /* Sectors taken on their blocks' CRC16 and sectors passed through the
     * EDC; rebuilt bytes their P parity confirmed, and did not; sectors the
     * EDC refused after the lighter check (must be 0); the bit order. */
    toy_report_short(at,end,"K LIGHT EDC MEND MB LB ORD",
        (uint32_t[]){w->light,w->edc,w->mends,w->mend_bad,w->light_bad,w->n.order},6u);
    toy_report_short(at,end,"V SCI TMR GAME N TICKS",
        (uint32_t[]){w->visit_calls[0],w->visit_calls[1],w->visit_calls[2],
            w->visit_ticks[0],w->visit_ticks[1],w->visit_ticks[2]},6u);
    toy_report_short(at,end,"U S W D G S W D",
        (uint32_t[]){w->updates,w->update_work,w->update_due,w->idles,w->idle_work,w->idle_due},6u);
    /* Delivery visits that took the whole path, and the game's EXEC and
     * CHECK calls timed whole. */
    toy_report_short(at,end,"D N T G N T",
        (uint32_t[]){w->deliver_calls,w->deliver_ticks,w->gd_calls,w->gd_ticks},4u);
    toy_report_course(at,end,"TF",w->course_frames,NULL,0u);
    toy_report_course(at,end,"TD",w->course_sectors,NULL,4u);
    toy_report_course(at,end,"TW",NULL,w->course_wait,14u);
    toy_report_short(at,end,"W START SEG CUT WAIT FULL",
        (uint32_t[]){w->n.starts,w->n.segments,w->n.cuts,w->n.waits,w->n.fulls},5u);
    toy_report_short(at,end,"W BYTES WTICK TMR ERR DET",
        (uint32_t[]){w->n.bytes,w->n.wait_ticks,w->timer_mode,w->first_error,w->first_detail},5u);
    toy_report_short(at,end,"W BLK FIX UNFIX HOLED NOCRC SEEK",
        (uint32_t[]){w->n.blocks,w->n.rebuilt,w->n.unsolved,w->n.holed,w->n.unchecked,
            w->seek_blocks},6u);
    /* Runs cut again within 8, 32, 128 bytes: begun at once behind a cut,
     * and begun after a wait. */
    toy_report_short(at,end,"R C8 32 128 W8 32 128",
        (uint32_t[]){w->n.again[0][0],w->n.again[0][1],w->n.again[0][2],
            w->n.again[1][0],w->n.again[1][1],w->n.again[1][2]},6u);
    toy_report_short(at,end,"W FILL BYTES MOST REF BAD",
        (uint32_t[]){w->filled,w->filled_bytes,w->most_lost,w->refused,w->check_bad},5u);
    toy_report_course(at,end,"TI",NULL,w->course_interrupt,14u);
    toy_report_course(at,end,"TG",NULL,w->course_game,14u);
    (void)sd;
}
#elif KUI_TOY_WIRE_IDLE
    /* Test 73, most telling first: a row that no longer fits is left out
     * whole. What the game showed; what its player did and had; where the
     * reader's time went; the second movie's course; the stream. */
    toy_report_short(at,end,"PIPE B I CALLS IRQ",
        (uint32_t[]){ahead[2],ahead[3],ahead[4],ahead[5]},4u);
    toy_report_short(at,end,"AHEAD B I HIT EDC STOP",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned},5u);
    const struct kui_toy_movie_present_trace *intro=&ra->present[1],*bumper=&ra->present[0];
    const struct kui_toy_movie_onset_trace *onset=&ra->onset[1];
    const struct kui_toy_movie_chunk_trace *chunk=&ra->movie_chunk[1];
    toy_report_short(at,end,"I SUBMIT CADENCE MAX AT",
        (uint32_t[]){intro->submitted,intro->on_time,intro->max_gap,intro->max_gap_frame},4u);
    toy_report_short(at,end,"I FIRST LAST SKIP EXIT WF SF",
        (uint32_t[]){intro->first_gap,intro->last_frame,ra->movie_exit[1].skipped_frames,
            ra->movie_exit[1].status,onset->wait_frame,onset->skip_frame},6u);
    toy_report_short(at,end,"B SUBMIT CADENCE MAX AT",
        (uint32_t[]){bumper->submitted,bumper->on_time,bumper->max_gap,bumper->max_gap_frame},4u);
    /* The player's update calls by what its own counters say they did. */
    for(unsigned n=0;n<2u;n++) {
        const struct kui_toy_wire_player *p=&w->player[1u-n];
        toy_report_short(at,end,n?"BP ON OT OC OI SN ST":"IP ON OT OC OI SN ST",
            (uint32_t[]){p->out,p->out_ticks,p->out_cycle,p->out_interrupt,p->skip,p->skip_ticks},6u);
    }
    /* Its buffer at the first skip and at the first wait, its capacity,
     * and the ticks inside all the second movie's update calls. */
    toy_report_short(at,end,"IB SKU SKN WTU WTN CAP ALL",
        (uint32_t[]){onset->skip_used,onset->skip_missing,onset->wait_used,onset->wait_missing,
            w->buffer_capacity,w->update_ticks},6u);
    toy_report_short(at,end,"IC RDY WGD NOGD OTH",
        (uint32_t[]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,chunk->other},4u);
    toy_report_short(at,end,"V SCI TMR GAME N TICKS",
        (uint32_t[]){w->visit_calls[0],w->visit_calls[1],w->visit_calls[2],
            w->visit_ticks[0],w->visit_ticks[1],w->visit_ticks[2]},6u);
    toy_report_short(at,end,"U S W D G S W D",
        (uint32_t[]){w->updates,w->update_work,w->update_due,w->idles,w->idle_work,w->idle_due},6u);
    toy_report_short(at,end,"D N TICKS",(uint32_t[]){w->deliver_calls,w->deliver_ticks},2u);
    toy_report_course(at,end,"TF",w->course_frames,NULL,0u);
    toy_report_course(at,end,"TD",w->course_sectors,NULL,4u);
    toy_report_course(at,end,"TW",NULL,w->course_wait,14u);
    toy_report_course(at,end,"TB",NULL,w->course_free,13u);
    toy_report_course(at,end,"TL",NULL,w->course_lag,0u);
    toy_report_short(at,end,"W START SEG CUT WAIT FULL",
        (uint32_t[]){w->n.starts,w->n.segments,w->n.cuts,w->n.waits,w->n.fulls},5u);
    toy_report_short(at,end,"W BYTES WTICK TMR ERR DET",
        (uint32_t[]){w->n.bytes,w->n.wait_ticks,w->timer_mode,w->first_error,w->first_detail},5u);
    toy_report_short(at,end,"W BLK FIX UNFIX HOLED NOCRC SEEK",
        (uint32_t[]){w->n.blocks,w->n.rebuilt,w->n.unsolved,w->n.holed,w->n.unchecked,
            w->seek_blocks},6u);
    toy_report_course(at,end,"TI",NULL,w->course_interrupt,14u);
    toy_report_course(at,end,"TG",NULL,w->course_game,14u);
    (void)sd;
}
#else
    /* Tests 69 and 70, most telling first: a row that no longer fits is left out
     * whole. What the game showed; where the reader's time went and how
     * long requests waited; the stream; then what stopped it. */
    toy_report_short(at,end,"PIPE B I CALLS IRQ",
        (uint32_t[]){ahead[2],ahead[3],ahead[4],ahead[5]},4u);
    toy_report_short(at,end,"AHEAD B I HIT EDC STOP",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned},5u);
    for(unsigned n=0;n<2u;n++) {
        const unsigned i=1u-n;
        const struct kui_toy_movie_present_trace *present=&ra->present[i];
        const struct kui_toy_movie_exit_witness *x=&ra->movie_exit[i];
        const struct kui_toy_movie_onset_trace *onset=&ra->onset[i];
        toy_report_short(at,end,i?"I SUBMIT CADENCE MAX AT":"B SUBMIT CADENCE MAX AT",
            (uint32_t[]){present->submitted,present->on_time,present->max_gap,
                present->max_gap_frame},4u);
        toy_report_short(at,end,i?"I FIRST LAST SKIP EXIT WF SF":"B FIRST LAST SKIP EXIT WF SF",
            (uint32_t[]){present->first_gap,present->last_frame,x->skipped_frames,x->status,
                onset->wait_frame,onset->skip_frame},6u);
    }
    toy_report_short(at,end,"V SCI TMR GAME N TICKS",
        (uint32_t[]){w->visit_calls[0],w->visit_calls[1],w->visit_calls[2],
            w->visit_ticks[0],w->visit_ticks[1],w->visit_ticks[2]},6u);
    toy_report_short(at,end,"V MAX SCI TMR GAME",w->visit_max,KUI_TOY_WIRE_VISITS);
    toy_report_short(at,end,"Q B N T MAX I N T MAX",
        (uint32_t[]){w->wait_calls[0],w->wait_ticks[0],w->wait_max[0],
            w->wait_calls[1],w->wait_ticks[1],w->wait_max[1]},6u);
#if KUI_TOY_WIRE_WORDS
    toy_report_short(at,end,"P BUDGET RT RMAX",
        (uint32_t[]){w->budget_ends,w->restart_ticks,w->restart_max},3u);
    /* The second movie's course: twelve pieces of 5.4 s from its start, a
     * byte each, the earliest in a word's top byte. */
    toy_report_course(at,end,"TF",w->course_frames,NULL,0u);
    toy_report_course(at,end,"TD",w->course_sectors,NULL,4u);
    toy_report_course(at,end,"TW",NULL,w->course_wait,14u);
    toy_report_course(at,end,"TI",NULL,w->course_interrupt,14u);
    toy_report_course(at,end,"TG",NULL,w->course_game,14u);
    toy_report_course(at,end,"TX",w->course_stops,NULL,0u);
#elif KUI_TOY_WIRE_CACHED
    toy_report_short(at,end,"P CCR MMU BUDGET RT RMAX",
        (uint32_t[]){w->ccr,w->mmucr,w->budget_ends,w->restart_ticks,w->restart_max},5u);
#else
    toy_report_short(at,end,"P TICK BUDGET RT RMAX",
        (uint32_t[]){w->n.ticks,w->budget_ends,w->restart_ticks,w->restart_max},4u);
#endif
    toy_report_short(at,end,"W START SEG CUT WAIT FULL",
        (uint32_t[]){w->n.starts,w->n.segments,w->n.cuts,w->n.waits,w->n.fulls},5u);
    toy_report_short(at,end,"W BYTES WTICK TMR ERR DET",
        (uint32_t[]){w->n.bytes,w->n.wait_ticks,w->timer_mode,w->first_error,w->first_detail},5u);
    toy_report_short(at,end,"W BLK FIX UNFIX HOLED NOCRC SEEK",
        (uint32_t[]){w->n.blocks,w->n.rebuilt,w->n.unsolved,w->n.holed,w->n.unchecked,
            w->seek_blocks},6u);
    toy_report_short(at,end,"W GAPI GAPT BADCRC FRAME AMBIG",
        (uint32_t[]){w->n.gap_idle,w->n.gap_token,w->n.bad_crc,w->n.lost_frame,w->n.ambiguous},5u);
    toy_report_short(at,end,"W FILL BYTES MOST REF BAD DECL",
        (uint32_t[]){w->filled,w->filled_bytes,w->most_lost,w->refused,w->check_bad,w->declined},6u);
    toy_report_short(at,end,"W STOP C J S F X",w->stops,KUI_TOY_WIRE_STOPS);
#if KUI_TOY_WIRE_PACE
    toy_report_short(at,end,"U SEEN WORK DUE",
        (uint32_t[]){w->updates,w->update_work,w->update_due},3u);
    /* The low reader's own rows gave way to the course above. */
    (void)sd;
}
#elif KUI_TOY_WIRE_WORDS
    toy_report_short(at,end,"F END HELD TWICE",
        (uint32_t[]){w->n.frame_end,w->n.frame_held,w->n.frame_twice},3u);
    /* The low reader's own rows gave way to the course above. */
    (void)sd;
}
#else
    toy_report_short(at,end,"W DROP E N I C W O",w->drops,KUI_TOY_WIRE_DROPS);
    toy_report_short(at,end,"F BIT03 BIT47 KIND",
        (uint32_t[]){w->n.frame_bit[0],w->n.frame_bit[1],w->n.frame_kind},3u);
    for(unsigned i=0;i<2u;i++) {
        const struct kui_wire_frame_note *note=&w->n.frame_note[i];
        toy_report_short(at,end,i?"F2":"F1",
            (uint32_t[]){note->before,note->after,note->gap,note->since_lost,note->blocks},5u);
    }
    toy_report_short(at,end,"SD BLK PIO START CRC",
        (uint32_t[]){sd->blocks,sd->polled,sd->starts,sd->crc_errors},4u);
}
#endif
#endif
#else
    toy_report_short(at,end,"PIPE B I CALLS IRQ FAIL",
        (uint32_t[]){ahead[2],ahead[3],ahead[4],ahead[5],
            ra->playback[0].failed+ra->playback[1].failed},5u);
    toy_report_short(at,end,"AHEAD B I HIT EDC STOP",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned},5u);
    toy_report_short(at,end,"SD BLOCKS PIO START CRC",
        (uint32_t[]){sd->blocks,sd->polled,sd->starts,sd->crc_errors},4u);
    toy_report_short(at,end,"W START SEG CUT WAIT FULL",
        (uint32_t[]){w->n.starts,w->n.segments,w->n.cuts,w->n.waits,w->n.fulls},5u);
    toy_report_short(at,end,"W BYTES WTICK TMR ERR DET",
        (uint32_t[]){w->n.bytes,w->n.wait_ticks,w->timer_mode,w->first_error,w->first_detail},5u);
    toy_report_short(at,end,"W BLK FIX UNFIX HOLED NOCRC SEEK",
        (uint32_t[]){w->n.blocks,w->n.rebuilt,w->n.unsolved,w->n.holed,w->n.unchecked,
            w->seek_blocks},6u);
    toy_report_short(at,end,"W GAPI GAPT BADCRC FRAME AMBIG",
        (uint32_t[]){w->n.gap_idle,w->n.gap_token,w->n.bad_crc,w->n.lost_frame,w->n.ambiguous},5u);
    toy_report_short(at,end,"W FILL BYTES MOST REFUSE BAD",
        (uint32_t[]){w->filled,w->filled_bytes,w->most_lost,w->refused,w->check_bad},5u);
    toy_report_short(at,end,"W STOP CLOSE JUMP SECT FRAME FAULT",w->stops,KUI_TOY_WIRE_STOPS);
    toy_report_short(at,end,"W DROP ERR END IDLE CMD WAIT OTHER",w->drops,KUI_TOY_WIRE_DROPS);
    toy_report_short(at,end,"W IRQ TICKS MAX PARITY DECL",
        (uint32_t[]){w->handler_calls,w->handler_ticks,w->handler_max,w->parity,w->declined},5u);
    for(unsigned i=0;i<2u;i++) {
        const struct kui_toy_movie_present_trace *present=&ra->present[i];
        const struct kui_toy_movie_exit_witness *x=&ra->movie_exit[i];
        toy_report_short(at,end,i?"I SUBMIT CADENCE MAX AT TAIL":"B SUBMIT CADENCE MAX AT TAIL",
            (uint32_t[]){present->submitted,present->on_time,present->max_gap,
                present->max_gap_frame,present->tail_gap},5u);
        toy_report_short(at,end,i?"I FIRST LAST CLK OUT SKIP":"B FIRST LAST CLK OUT SKIP",
            (uint32_t[]){present->first_gap,present->last_frame,present->clock_lost,
                x->output_frames,x->skipped_frames},5u);
        toy_report_short(at,end,i?"I ENTER SCENE EXIT FRAME":"B ENTER SCENE EXIT FRAME",
            (uint32_t[]){present->render_entries,present->scene_hits,x->status,x->frame},4u);
    }
    /* Test 66's first-wait rows, as far as room is left. */
    for(unsigned i=0;i<2u;i++) {
        const struct kui_toy_movie_onset_trace *onset=&ra->onset[i];
        const struct kui_toy_movie_wait_trace *wait=&ra->wait[i];
        toy_report_short(at,end,i?"I WAIT USED NEED SKIP LBA":"B WAIT USED NEED SKIP LBA",
            (uint32_t[]){onset->wait_frame,onset->wait_used,onset->wait_missing,
                onset->skip_frame,wait->lba},5u);
        toy_report_short(at,end,i?"I READ N VERIFIED TICK AGE DONE":"B READ N VERIFIED TICK AGE DONE",
            (uint32_t[]){wait->sectors,wait->verified,wait->elapsed,wait->age,wait->to_complete},5u);
    }
    toy_report_short(at,end,"I LAG LIMIT",
        (uint32_t[]){ra->movie_exit[1].lag,ra->movie_exit[1].limit},2u);
}
#endif
#endif

#if KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28
static void toy_report_burst(char **at,const char *label,const struct kui_toy_burst_metrics *m) {
    toy_report_row(at,label,(uint32_t[]){m->arms,m->requested,m->received,m->dma_short,
        m->dma_full,m->checked,m->parse_full_cut,m->bad_token,m->bad_crc,m->timeout,
        m->reset,m->usable,m->command_error},13u);
}

static void toy_report_short(char **at,const char *label,const struct kui_toy_burst_cut *cut) {
    toy_report_row(at,label,(uint32_t[]){cut->tcr,cut->chcr2,cut->c2dst,cut->g2adst},4u);
}

#if KUI_TOY_SUITE_MODE == 28
static void toy_report_rate(char **at,const char *label,const struct kui_toy_burst_rate *rate) {
    toy_report_row(at,label,(uint32_t[]){rate->arms,rate->dma_full,rate->checked},3u);
}
#endif

static void toy_report_compare(char **at,const struct kui_native_ra_public *ra) {
    toy_report_row(at,"MAPPED SOURCE",(uint32_t[]){ra->movie_mask,ra->suite_source},2u);
    toy_report_row(at,"BUMPER SECT SPAN END FAIL CLK",ra->playback[0].progress,5u);
    const struct kui_toy_playback_stats *intro=&ra->playback[1];
    toy_report_row(at,"INTRO SECT SPAN END FAIL CLK",intro->progress,5u);
    toy_report_row(at,"INTRO GD WAIT SCI MAXREQ",(uint32_t[]){intro->costs[0],
        intro->costs[1],intro->costs[2],intro->reads[4]},4u);
    toy_report_row(at,"QUIET STATUS START END LATESTART LATEEND",(uint32_t[]){ra->burst_quiet_status,
        ra->burst_quiet_lba,ra->burst_quiet_end,ra->burst_quiet_late_lba,ra->burst_quiet_late_end},5u);
    toy_report_string(at,"ARM REQB RXB SHORT FULL OK PCUT TOK CRC TIMEOUT RESET USE CMD\n");
    toy_report_burst(at,"QUIET",&ra->burst_quiet);
#if KUI_TOY_SUITE_MODE == 27
    toy_report_burst(at,"MATCH",&ra->burst_match);
#endif
    toy_report_burst(at,"LIVE",&ra->burst_live);
#if KUI_TOY_SUITE_MODE == 28
    toy_report_rate(at,"FAST ARM FULL CHECKED",&ra->burst_fast);
    toy_report_rate(at,"SLOW ARM FULL CHECKED",&ra->burst_slow);
#endif
    toy_report_short(at,"LAST LIVE SHORT TCR CHCR2 C2DST G2ADST",&ra->burst_live.last_short);
    const uint32_t *burst=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    toy_report_row(at,"LIVE REQ FIRST READY FALLBACK LEAD",(uint32_t[]){burst[0],burst[1],
        ra->suite[4],ra->suite[3],burst[2]},5u);
}
#endif

static void toy_report_format(char *text,const struct kui_native_ra_public *ra,
    const struct kui_sci_stream_stats *sd,unsigned test) {
    /* The terminal format tests also exercise every field at full width. */
    memset(text,' ',KUI_TOY_REPORT_FILE_BYTES);
    char *at=text;
    toy_report_string(&at,"K-UI TOY COMMANDER REPORT\nTEST ");
#if KUI_TOY_WIRE_STREAM
    /* Card Tools starts this reader from its Test 66 entry. */
#if KUI_TOY_CDDA_CARD
    /* Test 85 (CARD): the audio is read from the card. Test 86 (ADPCM): and
     * kept in the sound chip's own 4-bit format; Test 87: by the sound
     * chip's own clock; Test 88: under every MANATEE build; Test 89: the
     * drive on the chip's clock, the game's pans, the stream's reasons;
     * Test 91: Test 89's reader, without Test 90's study, as the CD music
     * reader; Test 92: Test 91's with the standing-stream rule (STAND);
     * Test 93: Test 92's with AUDIO64's standalone builds (AUDIO64); Test
     * 94: Test 93's with the music's return to the channels AUDIO64's game
     * took (RETURN); Test 95: Test 94's with a register the game moves
     * spending no start over (LEND); Test 96: Test 95's with ports 62 and
     * 63 marked playing while the music is keyed (RESERVE); Test 97: marked
     * from the prime on (RESERVE). */
#if KUI_TOY_WIRE_SHUT
    /* Test 105: Test 104's with the rule after windows that fail as stored
     * (SHUT). */
    test=105u;
#elif KUI_TOY_WIRE_WHOSE
    /* Test 104: Test 103's with the rule of whose a borrowed timer is
     * (WHOSE). */
    test=104u;
#elif defined(KUI_TOY_CDDA_SLIM) && KUI_TOY_CDDA_SLIM
    /* Test 103: Test 102's reader with room made (SLIM, and PAGE with it):
     * nothing a game gets changes. */
    test=103u;
#elif defined(KUI_TOY_CDDA_PICKUP) && KUI_TOY_CDDA_PICKUP
    /* Test 102: Test 101's with a play ended by a data read (PICKUP). */
    test=102u;
#elif defined(KUI_TOY_CDDA_WAIT) && KUI_TOY_CDDA_WAIT
    /* Test 101: Test 100's with the fixed wait of the audio's stream (WAIT). */
    test=101u;
#elif defined(KUI_TOY_CDDA_ADPCM) && KUI_TOY_CDDA_ADPCM
    test=100u;
#else
    test=85u;
#endif
#else
    test=KUI_TOY_CDDA_ROOM?84u:KUI_TOY_WIRE_TICK?69u:KUI_TOY_WIRE_TIMER?81u:KUI_TOY_WIRE_QUERY?80u:KUI_TOY_WIRE_TITLES?79u:KUI_TOY_WIRE_ANY?78u:KUI_TOY_WIRE_SEQ?77u:KUI_TOY_WIRE_FLUID?76u:KUI_TOY_WIRE_STEADY?75u:KUI_TOY_WIRE_LEAN?74u:KUI_TOY_WIRE_IDLE?73u:KUI_TOY_WIRE_PACE?72u:KUI_TOY_WIRE_WORDS?71u:KUI_TOY_WIRE_CACHED?70u:68u;
#endif
#endif
    /* (Test 100: three digits.) */
    if(test>=100u) {
        *at++='1';
        test-=100u;
        *at++=(char)('0'+test/10u);
    } else if(test>=10u)*at++=(char)('0'+test/10u);
    *at++=(char)('0'+test%10u);
#if KUI_TOY_SUITE_MOVIE_POLL
    toy_report_string(&at,"\nBUILD " KUI_BUILD_ID "\nHEX / 781250 HZ\n");
#else
    toy_report_string(&at,"\nBUILD " KUI_BUILD_ID "\nVALUES HEX / TIMER 781250 HZ\n");
#endif
#if KUI_TOY_WIRE_STREAM
    toy_report_wire(&at,text+KUI_TOY_REPORT_FILE_BYTES-12u,ra,sd);
#elif KUI_TOY_SUITE_MODE == 27 || KUI_TOY_SUITE_MODE == 28
    (void)sd;
    toy_report_compare(&at,ra);
#elif KUI_TOY_SUITE_FRAME_TIMING
    toy_report_string(&at,ra->demand.owner_verified?"RAW ID1\n":"RAW ID0\n");
#if KUI_TOY_SUITE_MODE == 65
    uint32_t recovery[4],first[4];
    (void)sd;
    toy_ahead_recovery_report(ra,recovery,first);
    toy_report_row(&at,"FIX POLL TAKE FETCH",recovery,4u);
    toy_report_row(&at,"FIRST CARD WHY RAW SERVED",first,4u);
#elif KUI_TOY_SUITE_MODE == 64 || KUI_TOY_SUITE_MODE == 66
    const uint32_t *admission=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    (void)sd;
#if KUI_TOY_SUITE_MODE == 66
    toy_report_row(&at,"PIPE B I CALLS IRQ FAIL",
#else
    toy_report_row(&at,"OPEN B I KICK WAIT FAIL",
#endif
        (uint32_t[]){admission[2],admission[3],admission[4],admission[5],
            ra->playback[0].failed+ra->playback[1].failed},5u);
#elif KUI_TOY_SUITE_MODE >= 61
    toy_report_row(&at,"B I SECT FAIL CRC",
        (uint32_t[]){ra->playback[0].sectors,ra->playback[1].sectors,
            ra->playback[0].failed,ra->playback[1].failed,sd->crc_errors},5u);
#else
    toy_report_row(&at,"SD BLOCKS CRC",(uint32_t[]){sd->blocks,sd->crc_errors},2u);
#endif
#if KUI_TOY_SUITE_MODE == 66
    toy_report_row(&at,"SD BLOCKS PIO OVR CRC",
        (uint32_t[]){sd->blocks,sd->polled,sd->overruns,sd->crc_errors},4u);
#elif KUI_TOY_SUITE_MODE != 65
#if KUI_TOY_SUITE_MODE == 64 || KUI_TOY_SUITE_MODE == 66
    const char *intro_defer_label="I DEFER WHY FIRST END";
#else
    const char *intro_defer_label="INTRO DEFER WHY FIRST END";
#endif
    toy_report_row(&at,intro_defer_label,
        (uint32_t[]){ra->onset[1].quiet_defers,ra->onset[1].quiet_reason,
            ra->suite[4],ra->onset[1].quiet_end_frame},4u);
#endif
#if KUI_TOY_SUITE_MODE >= 62
    const uint32_t *ahead=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    toy_report_row(&at,"AHEAD B I HIT EDC STOP",
        (uint32_t[]){ahead[0],ahead[1],ra->stats.hit_requests,
            ra->stats.producer_blocks,ra->stats.abandoned},5u);
#elif KUI_TOY_SUITE_MODE == 61
    toy_report_row(&at,"B CAP FIRST LAST SECT",
        (uint32_t[]){ra->onset[0].quiet_defers,ra->onset[0].quiet_tick,
            ra->onset[0].quiet_end_frame,ra->onset[0].quiet_reason},4u);
#endif
    for(unsigned i=0;i<2u;i++) {
        const struct kui_toy_movie_onset_trace *onset=&ra->onset[i];
        const struct kui_toy_movie_wait_trace *wait=&ra->wait[i];
        const struct kui_toy_movie_present_trace *present=&ra->present[i];
        const struct kui_toy_movie_exit_witness *w=&ra->movie_exit[i];
#if KUI_TOY_SUITE_MODE == 60
        const struct kui_toy_playback_stats *p=&ra->playback[i];
        toy_report_row(&at,i?"I SECT SPAN END FAIL":"B SECT SPAN END FAIL",p->progress,4u);
        toy_report_row(&at,i?"I READ GAP LBA REQMAX":"B READ GAP LBA REQMAX",
            (uint32_t[]){p->gap,p->gap_lba,p->longest},3u);
#endif
        toy_report_row(&at,i?"I WAIT USED NEED SKIP LBA":"B WAIT USED NEED SKIP LBA",
            (uint32_t[]){onset->wait_frame,onset->wait_used,onset->wait_missing,
                onset->skip_frame,wait->lba},5u);
#if KUI_TOY_SUITE_MODE >= 61
        toy_report_row(&at,i?"I READ N VERIFIED TICK AGE DONE":"B READ N VERIFIED TICK AGE DONE",
            (uint32_t[]){wait->sectors,wait->verified,wait->elapsed,wait->age,wait->to_complete},5u);
#else
        toy_report_row(&at,i?"I READ N VERIFIED TICK":"B READ N VERIFIED TICK",
            (uint32_t[]){wait->sectors,wait->verified,wait->elapsed},3u);
#endif
        toy_report_row(&at,i?"I SUBMIT CADENCE MAX AT TAIL":"B SUBMIT CADENCE MAX AT TAIL",
            (uint32_t[]){present->submitted,present->on_time,present->max_gap,
                present->max_gap_frame,present->tail_gap},5u);
#if KUI_TOY_SUITE_MODE >= 61
        toy_report_row(&at,i?"I FIRST LAST CLK OUT SKIP":"B FIRST LAST CLK OUT SKIP",
            (uint32_t[]){present->first_gap,present->last_frame,present->clock_lost,
                w->output_frames,w->skipped_frames},5u);
        toy_report_row(&at,i?"I ENTER SCENE EXIT FRAME":"B ENTER SCENE EXIT FRAME",
            (uint32_t[]){present->render_entries,present->scene_hits,w->status,w->frame},4u);
#else
        toy_report_row(&at,i?"I FIRST LAST CLOCK LOST":"B FIRST LAST CLOCK LOST",
            (uint32_t[]){present->first_gap,present->last_frame,present->clock_lost},3u);
        toy_report_row(&at,i?"I EXIT FRAME LAG LIMIT":"B EXIT FRAME LAG LIMIT",
            (uint32_t[]){w->status,w->frame,w->lag,w->limit},4u);
#endif
    }
#if KUI_TOY_SUITE_MODE >= 61
    toy_report_row(&at,"I LAG LIMIT",(uint32_t[]){ra->movie_exit[1].lag,ra->movie_exit[1].limit},2u);
#endif
#else
#if !KUI_TOY_SUITE_MOVIE_POLL
    toy_report_row(&at,"MAPPED SEEN",&ra->movie_mask,1u);
#endif
    for(unsigned i=0;i<2u;i++) {
        const struct kui_toy_playback_stats *p=&ra->playback[i];
        toy_report_row(&at,i?"INTRO SECT SPAN END FAIL CLK":"BUMPER SECT SPAN END FAIL CLK",p->progress,5u);
#if KUI_TOY_SUITE_MODE == 34
        toy_report_row(&at,"GD BG",(uint32_t[2]){p->foreground,p->sci_irq},2u);
        toy_report_row(&at,"GAP LBA GDBLK BGBLK REQMAX",p->reads,5u);
#elif KUI_TOY_SUITE_MOVIE_POLL
        toy_report_row(&at,"GD BG MAXGD MAXBG",(uint32_t[4]){
            p->foreground,p->sci_irq,p->foreground_max,p->sci_irq_max},4u);
        toy_report_row(&at,"GAP LBA GDBLK BGBLK REQMAX",p->reads,5u);
#elif KUI_TOY_SUITE_ASYNC_DEMAND
        toy_report_row(&at,"GD WAITARG BG MAX-GD MAX-BG",p->costs,5u);
        toy_report_row(&at,"GAP LBA GD-BLOCKS BG-BLOCKS MAX-REQ",p->reads,5u);
#else
        toy_report_row(&at,"GD WAIT SCI MAX-GD MAX-SCI",p->costs,5u);
        toy_report_row(&at,"GAP LBA GD-BLOCKS SCI-BLOCKS MAX-REQ",p->reads,5u);
#endif
    }
#if KUI_TOY_SUITE_MODE == 1
    toy_report_row(&at,"LOADED CHECKED BAD-LBA BYTE DATA",ra->suite,5u);
#elif KUI_TOY_SUITE_MODE == 2 || KUI_TOY_SUITE_MODE == 6
    toy_report_row(&at,"RAM-BLOCKS HITS FIRST LAST MISS",ra->suite,5u);
#elif KUI_TOY_SUITE_MODE == 3
    toy_report_row(&at,"GUARDED PIO BUMPER INTRO",ra->suite,2u);
#elif KUI_TOY_SUITE_MODE == 4
    toy_report_row(&at,"BUDGET YIELDS BUMPER INTRO",ra->suite,2u);
#elif KUI_TOY_SUITE_MODE == 7
    toy_report_row(&at,"SERIAL BLOCKS BUMPER INTRO",ra->suite,2u);
#elif KUI_TOY_SUITE_MODE == 31
    toy_report_row(&at,"SLOW BLOCK RETRIES BUMPER INTRO",ra->suite,2u);
#elif KUI_TOY_SUITE_MODE == 26
    toy_report_row(&at,"BURST ARM CHECKED CUT FALLBACK READY",ra->suite,5u);
    const uint32_t *burst=ra->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    toy_report_row(&at,"BURST REQUEST FIRST LEAD WIRE",burst,4u);
    toy_report_row(&at,"BURST TICK SUM MAX",burst+4u,2u);
#endif
    toy_report_row(&at,"SD-BLOCKS PIO START OVR CRC",(uint32_t[5]){
        sd->blocks,sd->polled,sd->starts,sd->overruns,sd->crc_errors},5u);
#if KUI_TOY_SUITE_ASYNC_DEMAND
    /* Async demand has no erased-byte repair counters. Keep both movies' timing
     * in the existing two sectors by using that row's space for these data. */
#if KUI_TOY_SUITE_MOVIE_TIMING
    toy_report_string(&at,ra->demand.owner_verified?"RAW ID1\n":"RAW ID0\n");
#elif KUI_TOY_SUITE_MOVIE_POLL
    toy_report_string(&at,ra->demand.owner_verified?"BG=SCI+WAKE RAW2352 ID1\n":"BG=SCI+WAKE RAW2352 ID0\n");
#else
    toy_report_string(&at,"BG=SCI IRQ AND CONTROLLER WAKE / RAW2352\n");
#endif
    for(unsigned i=0;i<2u;i++) {
#if !KUI_TOY_SUITE_MOVIE_CHUNK || (KUI_TOY_SUITE_SEQUENTIAL_PIO && !KUI_TOY_SUITE_DMA_ROUND_ROBIN)
        const struct kui_toy_demand_movie_trace *m=&ra->demand.movie[i];
#endif
#if !KUI_TOY_SUITE_MOVIE_EXIT
#if KUI_TOY_SUITE_MODE == 34
        toy_report_row(&at,i?"INTRO EXEC CHECK N SUM MAX":"BMP EXEC CHECK N SUM MAX",
#elif KUI_TOY_SUITE_MODE == 38
        toy_report_row(&at,i?"INTRO EXEC / CHECK":"BMP EXEC / CHECK",
#else
        toy_report_row(&at,i?"INTRO EXEC N SUM MAX CHECK N SUM MAX":"BMP EXEC N SUM MAX CHECK N SUM MAX",
#endif
            (uint32_t[6]){m->exec.count,m->exec.ticks,m->exec.max,m->check.count,m->check.ticks,m->check.max},6u);
#endif
#if KUI_TOY_SUITE_MODE == 36
        toy_report_row(&at,i?"INTRO DMA PR0 PR1 PR2 PR3 CUT":"BMP DMA PR0 PR1 PR2 PR3 CUT",
            (uint32_t[5]){m->dma_priority[0],m->dma_priority[1],m->dma_priority[2],
                m->dma_priority[3],m->overruns},5u);
#elif KUI_TOY_SUITE_MODE == 38
        toy_report_row(&at,i?"INTRO CUT SLOW OK IDLE SLICES BLKS":"BMP CUT SLOW OK IDLE SLICES BLKS",
            (uint32_t[6]){m->overruns,m->retry_slow,m->retry_ok,m->no_arm.max,
                m->slice_visits,m->slice_blocks},6u);
#elif KUI_TOY_SUITE_MOVIE_EXIT
#if KUI_TOY_SUITE_MOVIE_CHUNK
#if KUI_TOY_SUITE_MOVIE_TIMING
        const struct kui_toy_movie_onset_trace *onset=&ra->onset[i];
#if KUI_TOY_SUITE_DECODE_WINDOW
        if(!i)toy_report_row(&at,"INTRO DEFER WHY FIRST END",
            (uint32_t[4]){ra->onset[1].quiet_defers,ra->onset[1].quiet_reason,
                ra->suite[4],ra->onset[1].quiet_end_frame},4u);
        else
#endif
        toy_report_row(&at,i?"I WAIT USED NEED SKIP LAST":"B WAIT USED NEED SKIP LAST",
            (uint32_t[5]){onset->wait_frame,onset->wait_used,onset->wait_missing,
                onset->skip_frame,onset->last_out_frame},5u);
#else
        const struct kui_toy_movie_chunk_trace *chunk=&ra->movie_chunk[i];
#if KUI_TOY_SUITE_RESUME_WAKE
        toy_report_row(&at,i?"INTRO WK WGD RSM RET EXT":"BMP WK WGD RSM RET EXT",
            (uint32_t[5]){ra->demand.movie[i].wake_resumes,chunk->wait_gd,ra->suite[i],
                ra->suite[2u+i],ra->demand.movie[i].slice_blocks},5u);
#elif KUI_TOY_SUITE_RESUME_SLICE
        toy_report_row(&at,i?"INTRO RDY WGD RSM RET EXT":"BMP RDY WGD RSM RET EXT",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,ra->suite[i],ra->suite[2u+i],
                ra->demand.movie[i].slice_blocks},5u);
#elif KUI_TOY_SUITE_VERIFIED_RESUME
        toy_report_row(&at,i?"INTRO RDY WGD NOGD RSM RET":"BMP RDY WGD NOGD RSM RET",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,ra->suite[i],ra->suite[2u+i]},5u);
#elif KUI_TOY_SUITE_DMA_ROUND_ROBIN
        toy_report_row(&at,i?"INTRO RDY WGD NOGD DMA RR":"BMP RDY WGD NOGD DMA RR",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,ra->suite[2u*i],ra->suite[2u*i+1u]},5u);
#elif KUI_TOY_SUITE_FIRST_CUT_PIO
        toy_report_row(&at,i?"INTRO RDY WGD NOGD PIO OK":"BMP RDY WGD NOGD PIO OK",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,m->window_pio,m->window_ok},5u);
#elif KUI_TOY_SUITE_SEQUENTIAL_PIO
        toy_report_row(&at,i?"INTRO RDY WGD NOGD ARM OK":"BMP RDY WGD NOGD ARM OK",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,ra->suite[i],m->window_ok},5u);
#elif KUI_TOY_SUITE_BOUNDED_DMA
        toy_report_row(&at,i?"INTRO RDY WGD NOGD RUN BLK":"BMP RDY WGD NOGD RUN BLK",
            (uint32_t[5]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,ra->suite[2u*i],ra->suite[2u*i+1u]},5u);
#else
        toy_report_row(&at,i?"INTRO CHUNK READY WAITGD NOGD OTHER":"BMP CHUNK READY WAITGD NOGD OTHER",
            (uint32_t[4]){chunk->ready,chunk->wait_gd,chunk->wait_no_gd,chunk->other},4u);
#endif
#endif
#elif KUI_TOY_SUITE_PIO_WINDOW
        toy_report_row(&at,i?"INTRO CUT PIO OK SLICES BLKS":"BMP CUT PIO OK SLICES BLKS",
            (uint32_t[5]){m->overruns,m->window_pio,m->window_ok,m->slice_visits,m->slice_blocks},5u);
#else
        toy_report_row(&at,i?"INTRO CUT SLOW OK SLICES BLKS":"BMP CUT SLOW OK SLICES BLKS",
            (uint32_t[5]){m->overruns,m->retry_slow,m->retry_ok,m->slice_visits,m->slice_blocks},5u);
#endif
        const struct kui_toy_movie_exit_witness *w=&ra->movie_exit[i];
#if KUI_TOY_SUITE_MODE == 49 || KUI_TOY_SUITE_MODE == 50 || KUI_TOY_SUITE_MODE == 51 || KUI_TOY_SUITE_MODE == 52 || KUI_TOY_SUITE_MODE == 53 || KUI_TOY_SUITE_MODE == 54 || KUI_TOY_SUITE_MODE == 55 || KUI_TOY_SUITE_MODE == 56 || KUI_TOY_SUITE_MODE == 57 || KUI_TOY_SUITE_MODE == 58 || KUI_TOY_SUITE_MODE == 59 || KUI_TOY_SUITE_MODE == 60 || KUI_TOY_SUITE_MODE == 61 || KUI_TOY_SUITE_MODE == 62 || KUI_TOY_SUITE_MODE == 64 || KUI_TOY_SUITE_MODE == 65 || KUI_TOY_SUITE_MODE == 66
        toy_report_row(&at,i?"INTRO FLG START OUT SKIP":"BMP FLG START OUT SKIP",
            (uint32_t[4]){w->flags,w->start_status,w->output_frames,w->skipped_frames},4u);
#else
        toy_report_row(&at,i?"INTRO START FLG CODE FRAME SAMP":"BMP START FLG CODE FRAME SAMP",
            (uint32_t[4]){w->flags,w->start_status,w->start_frame,w->start_samples},4u);
#endif
        toy_report_row(&at,i?"INTRO EXIT CODE FRAME SAMP LAG LIM":"BMP EXIT CODE FRAME SAMP LAG LIM",
            (uint32_t[5]){w->status,w->frame,w->samples,w->lag,w->limit},5u);
#elif KUI_TOY_SUITE_MODE == 37
        toy_report_row(&at,i?"INTRO CUT ORER SLOW OK IDLEMAX":"BMP CUT ORER SLOW OK IDLEMAX",
            (uint32_t[5]){m->overruns,m->retry_orer,m->retry_slow,m->retry_ok,m->no_arm.max},5u);
#elif KUI_TOY_SUITE_MODE != 35
        toy_report_row(&at,i?"INTRO NOARM N SUM MAX WAKE N ARM":"BMP NOARM N SUM MAX WAKE N ARM",
            (uint32_t[5]){m->no_arm.count,m->no_arm.ticks,m->no_arm.max,m->wakes,m->wake_arms},5u);
#endif
    }
#if KUI_TOY_SUITE_MOVIE_TIMING
    toy_report_row(&at,"I SKIP USED NEED",
        (uint32_t[2]){ra->onset[1].skip_used,ra->onset[1].skip_missing},2u);
#endif
#if KUI_TOY_SUITE_MOVIE_POLL && !KUI_TOY_SUITE_MOVIE_EXIT
    const struct kui_toy_demand_movie_trace *bumper=&ra->demand.movie[0],*opening=&ra->demand.movie[1];
    const uint32_t *bmp=bumper->polls,*intro=opening->polls;
    toy_report_row(&at,
#if KUI_TOY_SUITE_MODE == 34
        "POLL OTHER 900 MOVIE BLOCK BMP INTRO",
#else
        "POLL OTHER 900 MOVIE BLOCK / BMP INTRO",
#endif
        (uint32_t[8]){
        bmp[0],bmp[1],bmp[2],bmp[3],intro[0],intro[1],intro[2],intro[3]},8u);
#if KUI_TOY_SUITE_MODE == 34
    toy_report_row(&at,"REC OVR START PIO BMP INTRO",(uint32_t[6]){
        bumper->overruns,bumper->starts,bumper->polled,
        opening->overruns,opening->starts,opening->polled},6u);
#elif KUI_TOY_SUITE_MODE == 35
    const struct kui_toy_window_trace *window=&ra->demand.window;
    toy_report_row(&at,"RAM REQ SECT FIRST END MAXREQ",(uint32_t[5]){
        window->requests,window->sectors,window->first_lba,window->end_lba,window->max_request_ticks},5u);
    toy_report_row(&at,"TARGET 69263 SEED RAM REQ GAP",(uint32_t[4]){
        window->seeded_blocks,window->target_ram,window->target_request_ticks,window->target_gap_ticks},4u);
#endif
#endif
#else
    toy_report_row(&at,"SOURCE TOKEN REPAIR AHEAD DEFER",(uint32_t[5]){
        ra->suite_source,sd->token_errors,sd->repaired,sd->ahead,sd->deferred},5u);
    toy_report_string(&at,"SOURCE 1=RAW2352 2=COOKED2048\n");
#endif
#endif
    /* End marker follows the second physical block even for short reports. */
    memcpy(text+KUI_TOY_REPORT_FILE_BYTES-12u,"\nEND REPORT\n",12u);
}
#endif

#if defined(KUI_TOY_WIRE_TITLES) && KUI_TOY_WIRE_TITLES
/* Test 79: the report's text as lines for the screen, which has fifty
 * places and room for twelve of them beside a page's own two. The next
 * line: a line of the text, or as much of one as fits, cut at its last
 * space and gone on with in the line after. False at the text's end,
 * which is its padding. */
enum { TOY_PAGE_LINES=12u, TOY_PAGE_PLACES=50u };
static bool toy_report_screen_line(const char **text,const char *end,char row[TOY_PAGE_PLACES+1u]) {
    const char *at=*text;
    if(at>=end || *at==' ')return false;
    unsigned n=0u,space=0u;
    while(at+n<end && at[n]!='\n' && n<TOY_PAGE_PLACES) {
        if(at[n]==' ')space=n;
        row[n]=at[n];
        n++;
    }
    if(at+n<end && at[n]!='\n' && space)n=space;
    row[n]=0;
    at+=n;
    if(at<end && (*at=='\n' || *at==' '))at++;
    *text=at;
    return true;
}

/* The report on the screen, for a launch that brought no file to save it
 * in. The text is the one a save writes, twelve of its lines to a page, a
 * page at a time for as long as the console is on. Start restarts the
 * console as it does behind a save. Where it cannot, the page says so and
 * what else to do: a card stream that could not be ended (the game was
 * reading when the report was asked for) keeps Start from ever working. */
static void toy_report_pages(const char *text,const struct retail_display_state *display,unsigned frames) {
    bool start_released=false,reboot_refused=false;
    const char *const end=text+KUI_TOY_REPORT_FILE_BYTES-12u;
    for(;;) {
        const char *at=text;
        while(at<end && *at!=' ') {
            char row[TOY_PAGE_PLACES+1u];
            retail_display_line("REPORT NOT SAVED / FILM EVERY PAGE");
            for(unsigned line=0u;line<TOY_PAGE_LINES && toy_report_screen_line(&at,end,row);line++)
                retail_display_line(row);
            retail_display_line(reboot_refused?"RESTART BUSY / TRY AGAIN OR POWER OFF":"START / REBOOT TO K-UI CD");
            toy_report_pause(frames,&start_released,&reboot_refused);
            retail_display_restore(display);
        }
    }
}
#endif

static bool toy_suite_save_report(const struct kui_native_ra_public *ra,
    const kui_retail_async_region_type *r) {
#if defined(KUI_TOY_WIRE_TITLES) && KUI_TOY_WIRE_TITLES
    /* Test 79: a launch that brought no report file asks for the card all
     * the same. The resident's loan is what ends a card stream still
     * running, with its CMD12 and its channel off; left running, Start
     * could not restart the console from the pages (kui_native_return_
     * quiesce refuses while channel 1 is on). The write refuses for want
     * of a file before it touches the card (toy_suite_report_write), and
     * nothing counts as saved. */
    if(!state.armed || state.pending ||
#else
    if(!config.toy_report.test || !state.armed || state.pending ||
#endif
       state.submitted!=state.completed || !reader_only() ||
       (current_sr()&0xf0u)!=0xf0u || !lease_valid() || !stack_valid())return false;
    _Static_assert(sizeof(issued_chain)>=3u*KUI_TOY_REPORT_SECTOR_BYTES,"terminal report workspace");
#if KUI_TOY_FMV_COMPARE
    (void)r;
    kui_toy_fmv_format((char *)issued_chain,&ra->fmv_trace,"SCI",KUI_BUILD_ID);
#else
    toy_report_format((char *)issued_chain,ra,&r->shared.stream.stats,config.toy_report.test);
#endif
    int (*lease)(kui_vmu_sd_transaction,void *)=(void *)(uintptr_t)config.sd_lease;
    return lease(kui_vmu_native_persistent_sd_transaction,&config.toy_report)==KUI_VMU_SD_LEASE_OK;
}
