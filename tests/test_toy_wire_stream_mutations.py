#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check that the Test 68, 69 and 70 host tests notice deliberate defects.

Each mutation changes one behaviour of the card stream, its ring reader, or
the glue that feeds the verified movie window: a position, a lost-byte
rule, a register that must be given back, the CRC, the flow control, the
re-read of a failed sector. Stream mutants are built against
tests/test_toy_wire_stream.c; glue mutants against the reader integration
test (tests/test_toy_wire_integration.c) through its make target. A
mutation that no test fails is a gap in the tests. This checks the tests,
not the Dreamcast.

The tests are built as the delivered reader is: Test 70's switch
(TOY_WIRE_CACHED=1) unless the environment says otherwise. TOY_WIRE_TICK=1
checks Test 69's recipe with the mutations of its timer; both at 0 check
Test 68's and leave out the mutations of the report's measurements. Test
70's own change is in the visit gate's assembly, which no host test can
run: tests/test_toy_wire_cached_stack.py reads the linked module for it.
"""
import os
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
STREAM = "src/loader/toy_wire_stream.c"
STREAM_H = "src/loader/toy_wire_stream.h"
GLUE = "src/loader/toy_wire_ahead.inc"
AHEAD = "src/loader/toy_movie_ahead.inc"
TICK = os.environ.get("TOY_WIRE_TICK", "0")
CACHED = os.environ.get("TOY_WIRE_CACHED", "0" if TICK == "1" else "1")
WORDS = os.environ.get("TOY_WIRE_WORDS", CACHED)
PACE = os.environ.get("TOY_WIRE_PACE", WORDS)
IDLE = os.environ.get("TOY_WIRE_IDLE", PACE)
LEAN = os.environ.get("TOY_WIRE_LEAN", IDLE)
STEADY = os.environ.get("TOY_WIRE_STEADY", LEAN)
FLUID = os.environ.get("TOY_WIRE_FLUID", STEADY)
# Test 77 is asked for by name: the commands recorded for earlier tests keep
# checking what they checked.
SEQ = os.environ.get("TOY_WIRE_SEQ", "0")
ANY = os.environ.get("TOY_WIRE_ANY", "0")
TITLES = os.environ.get("TOY_WIRE_TITLES", "0")
QUERY = os.environ.get("TOY_WIRE_QUERY", "0")
TIMER = os.environ.get("TOY_WIRE_TIMER", "0")
VMU = os.environ.get("TOY_WIRE_VMU", "0")
# Test 104 (WHOSE): the timer rule's own list and nothing else, built with
# the switches its make target hands over (toy-wire-whose-mutation-check).
WHOSE = os.environ.get("TOY_WIRE_WHOSE", "0")
ZERO = "-DKUI_TOY_WIRE_TIMER_ZERO=1" in os.environ.get("TOY_WIRE_DEFINES", "").split()
AUX = "src/loader/native_readahead_aux.c"
# The cold stage's scan: its mutants are run by tests/test_toy_titles_stage.c.
SCAN = "src/loader/toy_movie_iso_stage.inc"
# The worker's report text, its lines for the screen and its pages: run by tests/test_toy_wire_report.c.
REPORT = "src/loader/toy_suite_report_save.inc"
SWITCHES = [f"TOY_WIRE_TICK={TICK}", f"TOY_WIRE_CACHED={CACHED}", f"TOY_WIRE_WORDS={WORDS}", f"TOY_WIRE_PACE={PACE}",
            f"TOY_WIRE_IDLE={IDLE}", f"TOY_WIRE_LEAN={LEAN}", f"TOY_WIRE_STEADY={STEADY}",
            f"TOY_WIRE_FLUID={FLUID}"]
DEFINES = [f"-DKUI_TOY_WIRE_TICK={TICK}", f"-DKUI_TOY_WIRE_CACHED={CACHED}", f"-DKUI_TOY_WIRE_WORDS={WORDS}",
           f"-DKUI_TOY_WIRE_PACE={PACE}", f"-DKUI_TOY_WIRE_IDLE={IDLE}", f"-DKUI_TOY_WIRE_LEAN={LEAN}",
           f"-DKUI_TOY_WIRE_STEADY={STEADY}", f"-DKUI_TOY_WIRE_FLUID={FLUID}"]
MUTATIONS = [
 (STREAM, "resume one byte early", "    w->head = lost + 1u;\n", "    w->head = lost;\n"),
 (STREAM, "resume one byte late", "    w->head = lost + 1u;\n", "    w->head = lost + 2u;\n"),
 (STREAM, "held byte not stored", "    if(held) w->ring[at & MASK] = tail;\n", "    (void)tail;\n"),
 (STREAM, "held byte taken for the lost one", "    const uint32_t lost = at + held;\n", "    const uint32_t lost = at;\n"),
 (STREAM, "lost position not logged", "    w->hole[w->hole_put++ & HOLE_MASK] = lost;\n", "    (void)lost;\n"),
 (STREAM, "no module reset", "        wr8(STBCR, before | 1u);", "        (void)before;"),
 (STREAM, "run started without room for it", "    if(room < RUN_ROOM || w->hole_put", "    if(room < 2u || w->hole_put"),
 (STREAM, "short run for a waiting caller overshoots the ring", "        if(most < length) length = most; /* never beyond the ring's end */", "        length = most;"),
 (STREAM, "ring index ignores the wrap", "    wr32(DAR1, w->ring_physical + index);", "    wr32(DAR1, w->ring_physical + w->head);"),
 (STREAM, "channel not restored at stop", "    if(usable && state != KUI_WIRE_FAULT)\n        for(unsigned i = 0; i < 4u; ++i) wr32(SAR1 + 4u * i, w->saved_dma[i]);", "    (void)usable;"),
 (STREAM, "stop does not wait for a whole byte", "        for(uint32_t n = 0; n < 200000u && !(rd8(SSR) & ORER); ++n) {}\n        uint32_t count, status;", "        uint32_t count, status;"),
 (STREAM, "wrong CRC polynomial", "c >> 1 ^ 0x8408u", "c >> 1 ^ 0x8404u"),
 (STREAM, "clean block not checked", "        else if(!lost_data && !lost_crc) accept = !crc;", "        else if(!lost_data && !lost_crc) accept = true;"),
 (STREAM, "rebuild counts one byte too few behind", "wire_solve(w, crc, FRAME - 1u - w->lost[0])", "wire_solve(w, crc, FRAME - 2u - w->lost[0])"),
 (STREAM, "rebuilt byte not reversed", "                w->block[w->lost[0]] = w->reverse[value];", "                w->block[w->lost[0]] = (uint8_t)value;"),
 (STREAM, "lost data byte not listed", "                w->lost[(*lost_data)++] = (uint16_t)(at - first);\n", "                ++*lost_data;\n"),
 (STREAM, "lost index off by one", "                w->lost[(*lost_data)++] = (uint16_t)(at - first);", "                w->lost[(*lost_data)++] = (uint16_t)(at - first + 1u);"),
 (STREAM, "lost gap byte never the token", "                w->data_at = w->gap_hole;\n                w->alternative = 0;", "                return wire_refuse(w, KUI_WIRE_LOST_FRAME);"),
 (STREAM, "second reading of the gap dropped", "                w->alternative = w->gap_hole;", "                w->alternative = 0;"),
 (STREAM, "reader runs past what has landed", "        if(landed < need) return KUI_WIRE_NEED;", "        if(landed + 64u < need) return KUI_WIRE_NEED;"),
 (STREAM, "data token taken as received", "#define TOKEN_WIRE 0x7fu", "#define TOKEN_WIRE 0xfeu"),
 (STREAM, "block one byte short", "#define FRAME 514u", "#define FRAME 513u"),
 (GLUE, "lost bytes not mapped into the sector", "        if(k->lost_count<=KUI_MODE1_ERASURE_MAX)k->lost[k->lost_count]=(uint16_t)(part+at-from);", "        if(k->lost_count<=KUI_MODE1_ERASURE_MAX)k->lost[k->lost_count]=(uint16_t)(at-from);"),
 (GLUE, "failed sector not read again", "            toy_wire_rewind(r,KUI_TOY_WIRE_STOP_SECTOR);\n            return false;", "            k->bad=0u;++A.verified;\n            return false;"),
 (GLUE, "extent jump ignored", "        if(A.cursor.block!=next) {\n            toy_wire_halt(r,KUI_TOY_WIRE_STOP_JUMP);\n            return false;\n        }", ""),
 (GLUE, "stream state not handed back", "    stream->state=RA_LOST;\n    stream->ready[0]", "    stream->state=RA_PAUSED;\n    stream->ready[0]"),
 (GLUE, "resident not told the stream receives", "    stream->state=RA_DMA;\n    k->on=1u;", "    k->on=1u;"),
 (GLUE, "rewind keeps the old cursor", "       kui_retail_cursor_begin(&A.cursor,A.cursor.manifest,A.verified,end-A.verified,\n           KUI_GAME_SECTOR_RAW,toy_ahead_write,NULL)!=KUI_GAME_OK)A.error=true;", "       false)A.error=true;"),
 (AHEAD, "sector served without its check", "    const bool good=toy_wire_sector(k,raw,lba);", "    const bool good=true;(void)toy_wire_sector;"),
 (AHEAD, "stream left running when the window closes", "    toy_wire_halt(r,KUI_TOY_WIRE_STOP_CLOSE);\n#endif\n    if(A.receiving) {", "#endif\n    if(A.receiving) {"),
]
# What Tests 69 and 70 share: the report's account of the reader's time.
MEASURE_MUTATIONS = [
 (STREAM, "note taken of the byte behind", "    struct kui_wire_counters *n = w->n;\n    const uint8_t value = w->ring[at & MASK];", "    struct kui_wire_counters *n = w->n;\n    const uint8_t value = w->ring[(at + 1u) & MASK];"),
 (STREAM, "note's gap not counted from the block's end", "        w->gap_begin = end;\n", ""),
 (GLUE, "a visit out of time is not told apart", "            } else if(start.counter-clock_read().counter>=ticks) {more=true;break;}", "            } else if(start.counter-clock_read().counter>=ticks) {break;}"),
 (GLUE, "waiting requests not counted", "    ++k->report.wait_calls[movie];\n", ""),
 (GLUE, "restart time not kept", "            k->report.restart_ticks+=spent;\n", ""),
 (GLUE, "visits not counted by caller", "    ++k->report.visit_calls[who];\n", ""),
]
# What only Test 69 has: reading continued from the stream's timer.
TICK_MUTATIONS = [
 (STREAM, "timer call arranged over a running wait", "    if(!w->mode || (w->state != KUI_WIRE_RUN && w->state != KUI_WIRE_FULL)) return false;", "    if(!w->mode || w->state == KUI_WIRE_OFF) return false;"),
 (STREAM, "timer call counted but not arranged", "    timer_arm(w, ticks);\n    ++w->n->ticks;", "    ++w->n->ticks;"),
 (GLUE, "no timer call when a visit runs out of time", "    (void)kui_wire_tick(toy_wire_stream(),TOY_WIRE_TICK_GAP);", ""),
 (GLUE, "timer visit does not read", "        toy_wire_read(r,TOY_WIRE_TICKS_INTERRUPT);\n", ""),
 (GLUE, "timer visit not accounted", "    }\n    toy_wire_visit_time(k,KUI_TOY_WIRE_VISIT_TIMER,entered);", "    }"),
]
# What only Test 70's report has.
CACHED_MUTATIONS = [
 (GLUE, "timer visit not accounted", "    kui_wire_timer(toy_wire_stream());\n    toy_wire_visit_time(k,KUI_TOY_WIRE_VISIT_TIMER,entered);", "    kui_wire_timer(toy_wire_stream());"),
 (GLUE, "visits out of time not counted", "           k->on)++k->report.budget_ends;", "           k->on) {}"),
]
# What only Test 71 has: the block loop a word at a time, and the report's
# course of the second movie and count of positions that were not lost bytes.
WORDS_MUTATIONS = [
 (STREAM, "two-byte CRC table built from the wrong byte", "        w->crc2[i] = (uint16_t)(c >> 8 ^ w->crc[c & 0xffu]);", "        w->crc2[i] = (uint16_t)(c >> 8 ^ w->crc[c >> 8]);"),
 (STREAM, "second pair of a word not shifted down", "        t = (uint32_t)c ^ x >> 16;", "        t = (uint32_t)c ^ x >> 8;"),
 (STREAM, "table halves swapped", "        c = two[t & 0xffu] ^ one[t >> 8 & 0xffu];\n        t = (uint32_t)c ^ x >> 16;", "        c = one[t & 0xffu] ^ two[t >> 8 & 0xffu];\n        t = (uint32_t)c ^ x >> 16;"),
 (STREAM, "third byte of a word reversed from the second", "        out[2] = reverse[x >> 16 & 0xffu];", "        out[2] = reverse[x >> 8 & 0xffu];"),
 (STREAM, "last byte of a word not written", "        out[3] = reverse[x >> 24];\n", ""),
 (STREAM, "sign bits of the table left in the CRC", "    return (uint32_t)c & 0xffffu;", "    return (uint32_t)c;"),
 (STREAM, "bytes behind a word run dropped", "            p += 4u * words; out += 4u * words; piece &= 3u;", "            p += 4u * words; out += 4u * words; piece = 0u;"),
 (STREAM, "register byte not marked in the log", "        if(held) w->held[entry >> 5] |= UINT32_C(1) << (entry & 31u);", "        if(!held) w->held[entry >> 5] |= UINT32_C(1) << (entry & 31u);"),
 (STREAM, "repeated byte looked for one position off", "            if(w->ring[(position - 1u) & MASK] == w->ring[(position - 2u) & MASK]) twice = true;", "            if(w->ring[(position - 2u) & MASK] == w->ring[(position - 3u) & MASK]) twice = true;"),
 (GLUE, "course pieces not counted from the movie's start", "    const uint32_t piece=(toy_present.start_tick-now)>>KUI_TOY_WIRE_BUCKET_SHIFT;", "    const uint32_t piece=now>>KUI_TOY_WIRE_BUCKET_SHIFT;"),
 (GLUE, "course not held to its last piece", "    return piece<KUI_TOY_WIRE_BUCKETS?(int)piece:(int)KUI_TOY_WIRE_BUCKETS-1;", "    return piece<KUI_TOY_WIRE_BUCKETS?(int)piece:-1;"),
 (GLUE, "interrupt and game time swapped in the course", "(who==KUI_TOY_WIRE_VISIT_GAME?k->report.course_game:k->report.course_interrupt)", "(who!=KUI_TOY_WIRE_VISIT_GAME?k->report.course_game:k->report.course_interrupt)"),
 (GLUE, "restarts missing from the course", "        if(piece>=0)++k->report.course_stops[piece];\n", ""),
]
# Test 72 leaves the notes on unexpected bytes out of the build: their
# mutations go with them.
NOTES = {"note taken of the byte behind", "note's gap not counted from the block's end",
         "register byte not marked in the log", "repeated byte looked for one position off"}
# Tests 72 and 73: the player's update calls held back. The stream's side
# and the pump's are the same source for both.
PACE_MUTATIONS = [
 (GLUE, "the clock is never taken as good", "        k->clock_good=entered.valid;", "        k->clock_good=0u;"),
 (STREAM, "an unanswered overrun is not overdue", "    if(w->state == KUI_WIRE_RUN) return (rd8(SSR) & ORER) != 0u;", "    if(w->state == KUI_WIRE_RUN) return false;"),
 (STREAM, "a wait whose timer ran out is not overdue", "    if(w->state == KUI_WIRE_WAIT) return !w->mode || (rd16(w->timer_reg + 8u) & 0x0100u) != 0u;", "    if(w->state == KUI_WIRE_WAIT) return !w->mode;"),
 (STREAM, "a wait without a timer is not overdue", "    if(w->state == KUI_WIRE_WAIT) return !w->mode || (rd16(w->timer_reg + 8u) & 0x0100u) != 0u;", "    if(w->state == KUI_WIRE_WAIT) return w->mode && (rd16(w->timer_reg + 8u) & 0x0100u) != 0u;"),
]
# Test 72's own rule for the update calls.
PACE_ONLY_MUTATIONS = [
 (GLUE, "update calls never held back", "    if(!A.error && k->clock_good && k->update_tick-now<TOY_WIRE_UPDATE_TICKS)return false;", "    if(false)return false;"),
 (GLUE, "update calls visit without a window", "    if(!A.variant)return false;", "    if(!A.variant)return true;"),
 (GLUE, "a ring that stands full does not call for the foreground", "    if((toy_wire_room() && (!k->on || toy_wire_stream()->state==KUI_WIRE_FULL)) ||", "    if((toy_wire_room() && !k->on) ||"),
 (GLUE, "an overrun left unanswered does not call for the foreground", "       (k->on && kui_wire_overdue(toy_wire_stream()))) {", "       false) {"),
 (GLUE, "update calls not counted", "    ++k->report.updates;\n", ""),
 (GLUE, "due calls not counted", "    ++k->report.update_due;\n", ""),
]
# Test 73: the same rule for the update calls and for the game's GD calls
# that carry no request; and what the report takes from the player itself.
IDLE_MUTATIONS = [
 (GLUE, "calls never held back", "    if(!A.error && k->clock_good && k->update_tick-tick<TOY_WIRE_UPDATE_TICKS)return false;", "    if(false)return false;"),
 (GLUE, "update calls visit without a window", "    if(A.variant==0u)return false;", "    if(A.variant==0u)return true;"),
 (GLUE, "a ring that stands full does not call for the foreground", "    if((toy_wire_room() && (k->on==0u || toy_wire_stream()->state==KUI_WIRE_FULL)) ||", "    if((toy_wire_room() && k->on==0u) ||"),
 (GLUE, "an overrun left unanswered does not call for the foreground", "       (k->on!=0u && kui_wire_overdue(toy_wire_stream()))) {", "       false) {"),
 (GLUE, "calls not counted", "    ++*(idle?&w->idles:&w->updates);\n", ""),
 (GLUE, "due calls not counted", "    ++*(idle?&w->idle_due:&w->update_due);\n", ""),
 (GLUE, "idle calls counted with the update calls", "    ++*(idle?&w->idles:&w->updates);", "    ++w->updates;"),
 (GLUE, "idle work counted with the update calls'", "        ++*(idle?&w->idle_work:&w->update_work);", "        ++w->update_work;"),
 (GLUE, "idle due calls counted with the update calls'", "    ++*(idle?&w->idle_due:&w->update_due);", "    ++w->update_due;"),
 (AHEAD, "the game's idle calls always pump", "    if(demand || e->in_irq || C.current_event!=KUI_NATIVE_RA_DELIVER || toy_wire_idle_due())", "    if(true)"),
 (AHEAD, "a waiting request held to the spacing", "    if(demand || e->in_irq || C.current_event!=KUI_NATIVE_RA_DELIVER || toy_wire_idle_due())", "    if(e->in_irq || C.current_event!=KUI_NATIVE_RA_DELIVER || toy_wire_idle_due())"),
 (AHEAD, "an interrupt visit held to the spacing", "    if(demand || e->in_irq || C.current_event!=KUI_NATIVE_RA_DELIVER || toy_wire_idle_due())", "    if(demand || C.current_event!=KUI_NATIVE_RA_DELIVER || toy_wire_idle_due())"),
 (AHEAD, "an update call passed on is held again", "    if(demand || e->in_irq || C.current_event!=KUI_NATIVE_RA_DELIVER || toy_wire_idle_due())", "    if(demand || e->in_irq || toy_wire_idle_due())"),
 (AUX, "an update visit not told from a delivery", "            C.current_event=event;\n#endif\n            (void)toy_movie_ahead(r,0u,false,0u);", "#endif\n            (void)toy_movie_ahead(r,0u,false,0u);"),
 (AUX, "an interrupt's delivery visit counted with the game's", "    if(event==KUI_NATIVE_RA_DELIVER && !(visit_context>>24) && before.valid && after.valid) {", "    if(event==KUI_NATIVE_RA_DELIVER && before.valid && after.valid) {"),
 (AUX, "delivery visits not counted", "        ++w->deliver_calls;\n", ""),
 (GLUE, "the output counter read at the skip counter's place", "enum { TOY_PLAYER_OUT=0xacu, TOY_PLAYER_SKIP=0x90u };", "enum { TOY_PLAYER_OUT=0x90u, TOY_PLAYER_SKIP=0x90u };"),
 (GLUE, "a movie's first call taken for a frame", "    if(k->seen_start==toy_present.start_tick) {", "    if(true) {"),
 (GLUE, "a call that did both counted as a skip", "        if(out!=k->seen_out) {", "        if(out!=k->seen_out && skip==k->seen_skip) {"),
 (GLUE, "skipped frames not counted", "            ++p->skip;\n", ""),
 (GLUE, "a skip's time counted with the frames put out", "            p->skip_ticks+=spent;", "            p->out_ticks+=spent;"),
 (GLUE, "interrupt time not taken from the call before", "    k->seen_interrupt=interrupt;\n", ""),
 (GLUE, "the cycle not counted from the call before", "    k->seen_tick=now.counter;\n", ""),
 (GLUE, "the first movie counted with the second", "    const unsigned movie=toy_present.trace==&C.present[1];", "    const unsigned movie=1u;"),
 (GLUE, "update time counted outside the second movie", "    if(piece<0)return;\n    w->update_ticks+=spent;", "    w->update_ticks+=spent;\n    if(piece<0)return;"),
 (GLUE, "the buffer's free space not the most", "    if(capacity-used>w->course_free[piece])w->course_free[piece]=capacity-used;", "    w->course_free[piece]=capacity-used;"),
 (GLUE, "the lag not the highest", "    if(lag<=INT32_MAX && lag>w->course_lag[piece])w->course_lag[piece]=lag;", "    w->course_lag[piece]=lag;"),
 (GLUE, "a buffer without capacity taken", "    if(!capacity || capacity>UINT32_C(0x400000) || used>capacity)return;", "    if(capacity>UINT32_C(0x400000) || used>capacity)return;"),
 (GLUE, "more in the buffer than it holds taken", "    if(!capacity || capacity>UINT32_C(0x400000) || used>capacity)return;", "    if(!capacity || capacity>UINT32_C(0x400000))return;"),
 (GLUE, "a pointer outside the game's memory followed", "    if(!toy_chunk_ram(stream,20u))return;\n    const uint32_t channel=toy_chunk_word(stream+4u);\n    if(!toy_chunk_ram(channel,72u))return;\n    const uint32_t avi=toy_chunk_word(channel+68u);\n    if(!toy_chunk_ram(avi,108u))return;\n    const uint32_t capacity=toy_chunk_word(avi+0x14u);\n    const uint32_t used=toy_chunk_word(avi+0x68u)-toy_chunk_word(avi+0x64u);\n    if(!capacity || capacity>UINT32_C(0x400000) || used>capacity)return;\n    w->buffer_capacity=capacity;", "    const uint32_t channel=toy_chunk_word(stream+4u);\n    if(!toy_chunk_ram(channel,72u))return;\n    const uint32_t avi=toy_chunk_word(channel+68u);\n    if(!toy_chunk_ram(avi,108u))return;\n    const uint32_t capacity=toy_chunk_word(avi+0x14u);\n    const uint32_t used=toy_chunk_word(avi+0x68u)-toy_chunk_word(avi+0x64u);\n    if(!capacity || capacity>UINT32_C(0x400000) || used>capacity)return;\n    w->buffer_capacity=capacity;"),
]
# Test 74. What every build of it has: the game's calls timed whole, and the
# runs cut again soon after they began.
LEAN_MUTATIONS = [
 (STREAM, "runs cut again not counted",
  "        ++w->n->again[w->began - 1u][run < 8u ? 0u : run < 32u ? 1u : 2u];", "        (void)run;"),
 (STREAM, "a run behind a wait counted as one behind a cut", "    w->began = 2u;\n", "    w->began = 1u;\n"),
 (GLUE, "a call's time counted without its start", "    if(!enter && k->gd_open) {", "    if(!enter) {"),
 (GLUE, "the game's calls not counted", "        ++k->report.gd_calls;\n", ""),
 (AUX, "the game's calls not timed", "        toy_wire_gd_time(event==KUI_NATIVE_RA_DEMAND_GD_ENTER);\n", ""),
]
# OPEN: the second movie's refills are not held back at its start.
OPEN_MUTATIONS = [
 (AHEAD, "the second movie held back all the same",
  "#if !(KUI_TOY_WIRE_STREAM && KUI_TOY_WIRE_OPEN)\n        /* Test 57's hold on the second movie's refills at its start: the",
  "#if 1\n        /* Test 57's hold on the second movie's refills at its start: the"),
 (AUX, "the player's refills held back", "    (void)avi;(void)file;(void)bytes;\n    return false;", "    (void)avi;(void)file;(void)bytes;\n    return true;"),
]
# CLEAN: a sector taken on its blocks' CRC16, a rebuilt byte on its P code
# word, everything else through the EDC, and the sample that watches it.
# Three of its conditions have no mutation here, because no test can fail
# on them: the count of rebuilt bytes kept for a sector is held to six, and
# a sector cannot have more (four blocks lie whole inside it and two reach
# into it); a sector is taken the lighter way only behind the one accepted
# before it, and a rewound sector's marks are cleared, where every stream's
# first sector is the low reader's and takes the EDC whatever its marks say.
CLEAN_MUTATIONS = [
 (STREAM, "a rebuilt block called clean",
  "        out->kind = rebuilt ? KUI_WIRE_REBUILT : lost_data || lost_crc ? KUI_WIRE_LOOSE : KUI_WIRE_CLEAN;",
  "        out->kind = rebuilt ? KUI_WIRE_CLEAN : lost_data || lost_crc ? KUI_WIRE_LOOSE : KUI_WIRE_CLEAN;"),
 (STREAM, "a block with lost bytes called clean",
  "        out->kind = rebuilt ? KUI_WIRE_REBUILT : lost_data || lost_crc ? KUI_WIRE_LOOSE : KUI_WIRE_CLEAN;",
  "        out->kind = rebuilt ? KUI_WIRE_REBUILT : KUI_WIRE_CLEAN;"),
 (STREAM, "the rebuilt byte's place given wrong", "        out->rebuilt_at = w->lost[0];", "        out->rebuilt_at = w->lost[0] + 1u;"),
 (GLUE, "a rebuilt byte taken without its code word",
  "        for(uint32_t i=0u;i<mends && light;i++)light=toy_wire_mend_holds(raw,k->mend[i]);", "        (void)toy_wire_mend_holds;"),
 (GLUE, "the code word summed one byte off", "    uint32_t word=at-12u,sum=0u;", "    uint32_t word=at-11u,sum=0u;"),
 (GLUE, "the code word summed short of its last byte",
  "    for(const uint8_t *p=raw+12u+word,*end=raw+TOY_WIRE_P_END;p<end;p+=86u)sum^=*p;",
  "    for(const uint8_t *p=raw+12u+word,*end=raw+TOY_WIRE_P_END-86u;p<end;p+=86u)sum^=*p;"),
 (GLUE, "a byte no code word reaches taken as covered",
  "        } else if(part+at-first>=TOY_WIRE_P_END || k->mend_count==TOY_WIRE_MENDS) {",
  "        } else if(k->mend_count==TOY_WIRE_MENDS) {"),
 (GLUE, "a block never confirmed taken as checked in the next sector", "            if(k->block_open)k->loose=1u;", "            (void)0;"),
 (GLUE, "a block confirmed by a sector that was not asked", "            k->block_open=0u;\n            goto accepted;",
  "            goto accepted;"),
 (GLUE, "a block the stream could not check taken on trust", "    } else if(k->block_kind!=KUI_WIRE_CLEAN)k->loose=1u;", "    }"),
 (GLUE, "the low reader's blocks taken as the stream's", "        k->block_kind=KUI_WIRE_LOOSE;", "        k->block_kind=KUI_WIRE_CLEAN;"),
 (GLUE, "the lighter check without the address",
  "    return (raw[12]|(uint32_t)raw[13]<<8|(uint32_t)raw[14]<<16)==next && raw[15]==1u;", "    (void)next;return raw[15]==1u;"),
 (GLUE, "the address not carried on to the next sector", "    k->head[2]=raw[14];\n", ""),
 (GLUE, "the sample never taken",
  "            if(!(++k->light_run%TOY_WIRE_SAMPLE) && !kui_sector_edc_valid_at(raw,lba+150u)) {",
  "            if(!++k->light_run) {"),
 (GLUE, "a failed sample leaves the lighter check on", "                k->light_off=1u;\n", ""),
 (GLUE, "a failed sample's sector taken all the same",
  "                k->light_off=1u;\n                return false;", "                k->light_off=1u;"),
 (GLUE, "the lighter check not switched off", "    bool light=!lost && !k->loose && !k->light_off && k->head_fad+1u==lba+150u;",
  "    bool light=!lost && !k->loose && k->head_fad+1u==lba+150u;"),
]
# MSB: the bit order asked of the receiver and read from the first token.
MSB_MUTATIONS = [

 (STREAM, "the bit order left changed for the module reset", "    if(w->asked) wr8(SCMR, 0);\n", ""),
 (STREAM, "MSB first asked again after the receiver's answer",
  "    w->asked = w->msb = counters->order != KUI_WIRE_ORDER_LSB && counters->order != KUI_WIRE_ORDER_BACK;",
  "    w->asked = w->msb = true;"),
 (STREAM, "the bit not written for a run", "    if(w->msb) wr8(SCMR, SDIR);\n", ""),
 (STREAM, "wrong polynomial for bytes as sent", "c << 1 ^ 0x1021u", "c << 1 ^ 0x1001u"),
 (STREAM, "the remainder for bytes as sent not byte-swapped", "            c = (c >> 8 | c << 8) & 0xffffu;\n", ""),
 (STREAM, "bytes as sent stored reversed all the same", "            w->reverse[i] = (uint8_t)i;",
  "            w->reverse[i] = (uint8_t)(((i * 0x0802u & 0x22110u) | (i * 0x8020u & 0x88440u)) * 0x10101u >> 16);"),
 (STREAM, "the order settled with a lost byte ahead of the token",
  "                if(w->gap_hole || (value != TOKEN_TRUE && value != TOKEN_WIRE)) {",
  "                if(value != TOKEN_TRUE && value != TOKEN_WIRE) {"),
 (STREAM, "the question never given up",
  "                    if(++w->n->undecided >= KUI_WIRE_ASKS) w->n->order = KUI_WIRE_ORDER_LSB;",
  "                    ++w->n->undecided;"),
 (STREAM, "a token the old way round not believed",
  "                    w->n->order = KUI_WIRE_ORDER_LSB;\n                    w->msb = 0u;",
  "                    w->n->order = KUI_WIRE_ORDER_SEEN;\n                    w->msb = 0u;"),
 (STREAM, "the old tables not rebuilt for a token the old way round",
  "                    wire_tables(w, w->reverse);\n", ""),
 (STREAM, "a byte rebuilt before the order is confirmed", "            && w->n->order != KUI_WIRE_ORDER_SEEN\n", ""),
 (STREAM, "a first block's failed check does not end the asking",
  "                w->n->order = KUI_WIRE_ORDER_BACK;", "                (void)0;"),
 (STREAM, "the order confirmed by a block with lost bytes",
  "        if(w->n->order == KUI_WIRE_ORDER_SEEN && !lost_data && !lost_crc) w->n->order = KUI_WIRE_ORDER_MSB;",
  "        if(w->n->order == KUI_WIRE_ORDER_SEEN) w->n->order = KUI_WIRE_ORDER_MSB;"),
 (STREAM, "bytes as sent: second pair of a word not shifted down", "        index = (uint32_t)remainder ^ word >> 16;",
  "        index = (uint32_t)remainder ^ word >> 8;"),
 (STREAM, "bytes as sent: table halves swapped",
  "        remainder = pair[index & 0xffu] ^ step[index >> 8 & 0xffu];\n        index = (uint32_t)remainder ^ word >> 16;",
  "        remainder = step[index & 0xffu] ^ pair[index >> 8 & 0xffu];\n        index = (uint32_t)remainder ^ word >> 16;"),
 (STREAM, "bytes as sent: third byte of a word stored from the second", "        out[2] = (uint8_t)(word >> 16);",
  "        out[2] = (uint8_t)(word >> 8);"),
 (STREAM, "bytes as sent: last byte of a word not written", "        out[3] = (uint8_t)(word >> 24);\n", ""),
 (STREAM, "bytes as sent: sign bits of the table left in the CRC", "    return (uint32_t)remainder & 0xffffu;",
  "    return (uint32_t)remainder;"),
]
# QUICK: the short way through the dispatcher, and each term of the
# condition under which it may be taken. Two terms have no mutation here,
# because no test can fail on them: a request under way and a wait asked
# for, which the request's status, not yet "completed", rules out as well.
QUICK_MUTATIONS = [
 (AHEAD, "the short way while the region is lent out",
  "        e->native_loan_state==KUI_VMU_NATIVE_ASYNC_LOAN_IDLE &&\n        r->shared.stream.state!=RA_RESUME &&",
  "        r->shared.stream.state!=RA_RESUME &&"),
 (AHEAD, "the short way with the low reader mid-resume",
  "        e->native_loan_state==KUI_VMU_NATIVE_ASYNC_LOAN_IDLE &&\n        r->shared.stream.state!=RA_RESUME &&",
  "        e->native_loan_state==KUI_VMU_NATIVE_ASYNC_LOAN_IDLE &&"),
 (AHEAD, "the short way after the movie", "        !A.error && toy_ahead_live() && s->status==KUI_GD_COMPLETED &&",
  "        !A.error && s->status==KUI_GD_COMPLETED &&"),
 (AHEAD, "the short way after a request that did not complete",
  "        !A.error && toy_ahead_live() && s->status==KUI_GD_COMPLETED &&", "        !A.error && toy_ahead_live() &&"),
 (AHEAD, "the short way for a window in error", "        !A.error && toy_ahead_live() && s->status==KUI_GD_COMPLETED &&",
  "        toy_ahead_live() && s->status==KUI_GD_COMPLETED &&"),
 (AHEAD, "the short way under a command that is not a read",
  "        (!s->command || s->command==KUI_GD_PIOREAD || s->command==KUI_GD_DMAREAD) &&\n        e->opened",
  "        e->opened"),
 (AHEAD, "the short way with the reader closed", "        e->opened && !r->shared.port.fault && r->shared.port.acquired;",
  "        !r->shared.port.fault && r->shared.port.acquired;"),
 (AHEAD, "the short way on a faulted bus", "        e->opened && !r->shared.port.fault && r->shared.port.acquired;",
  "        e->opened && r->shared.port.acquired;"),
 (AHEAD, "the short way on a released bus", "        e->opened && !r->shared.port.fault && r->shared.port.acquired;",
  "        e->opened && !r->shared.port.fault;"),
 (AUX, "an idle call always pumps on the short way", "        if(!r->engine.in_irq && !toy_wire_idle_due())return 1u;\n", ""),
 (AUX, "an interrupt held to the idle rule on the short way",
  "        if(!r->engine.in_irq && !toy_wire_idle_due())return 1u;", "        if(!toy_wire_idle_due())return 1u;"),
 (AUX, "a pump's error on the short way leaves the window", "        if(!KUI_TOY_AHEAD.error)return 1u;\n        ++C.stats.abandoned;",
  "        return 1u;\n        ++C.stats.abandoned;"),
 (AUX, "a window given up on the short way not counted", "        if(!KUI_TOY_AHEAD.error)return 1u;\n        ++C.stats.abandoned;",
  "        if(!KUI_TOY_AHEAD.error)return 1u;"),
]
# Test 75. What every build of it has: the reader's time taken apart by the
# clock, and the frame at which the second movie's player first skipped.
STEADY_MUTATIONS = [
 (GLUE, "a block's time in the ring taken backwards", "        k->report.parse_ticks+=parse_tick-feed_tick;",
  "        k->report.parse_ticks+=feed_tick-parse_tick;"),
 (GLUE, "a block's feeding added to its time in the ring",
  "        k->report.feed_ticks+=feed_tick-toy_wire_phase();", "        k->report.parse_ticks+=feed_tick-toy_wire_phase();"),
 (GLUE, "the feeding timed from the block before", "        const uint32_t feed_tick=toy_wire_phase();\n        k->report.parse_ticks+=parse_tick-feed_tick;",
  "        const uint32_t feed_tick=parse_tick;toy_wire_phase();\n        k->report.parse_ticks+=parse_tick-feed_tick;"),
 (GLUE, "a reopening's time not kept", "        k->report.seek_ticks+=seek_tick-toy_wire_phase();", "        (void)seek_tick;"),
 (AHEAD, "the copying out not timed", "    toy_wire_keep()->report.publish_ticks+=publish_tick-toy_wire_phase();", "    (void)publish_tick;"),
 (AHEAD, "the copying out timed twice over",
  "    toy_wire_keep()->report.publish_ticks+=publish_tick-toy_wire_phase();",
  "    toy_wire_keep()->report.publish_ticks+=2u*(publish_tick-toy_wire_phase());"),
 (GLUE, "the stream's service not timed", "    k->report.service_ticks+=tick-toy_wire_phase();", "    (void)tick;"),
 (GLUE, "the stream's service timed backwards", "    k->report.service_ticks+=tick-toy_wire_phase();",
  "    k->report.service_ticks+=toy_wire_phase()-tick;"),
 (AHEAD, "the sectors' checks not timed", "    k->report.check_ticks+=check_tick-toy_wire_phase();", "    (void)check_tick;"),
 (AHEAD, "the sectors' checks added to the copying out",
  "    k->report.check_ticks+=check_tick-toy_wire_phase();", "    k->report.publish_ticks+=check_tick-toy_wire_phase();"),
 (GLUE, "the first movie's skip taken for the second's",
  "        if(movie && skip!=k->seen_skip && !w->skip_first)", "        if(skip!=k->seen_skip && !w->skip_first)"),
 (GLUE, "a later skip takes the first one's place",
  "        if(movie && skip!=k->seen_skip && !w->skip_first)", "        if(movie && skip!=k->seen_skip)"),
 (GLUE, "the first skip's frame counted from nought",
  "w->skip_first=toy_chunk_word(ctx+0x1c0u)+1u;", "w->skip_first=toy_chunk_word(ctx+0x1c0u);"),
 (GLUE, "a frame put out taken for a skip",
  "        if(movie && skip!=k->seen_skip && !w->skip_first)", "        if(movie && out!=k->seen_out && !w->skip_first)"),
]
# STAY: a request the game waits for in a loop of its own keeps its window.
# (That the window must stand at the request's first sector has no mutation:
# a request's first visit is never a waiting one, and that visit already
# gives up a window standing elsewhere. The fixture checks the outcome.)
STAY_MUTATIONS = [
 (AHEAD, "a waited request gives the window up all the same",
  "         (A.variant==variant && s->lba==A.first && !A.error && toy_wire_stay(s->token)))", "         false)"),
 (GLUE, "a wait in vain never ends", "return k->stay_tick-now.counter<TOY_WIRE_STAY_TICKS;", "return true;"),
 (GLUE, "a wait given up at once", "return k->stay_tick-now.counter<TOY_WIRE_STAY_TICKS;", "return false;"),
 (GLUE, "a wait the window grows under is given up all the same",
  "    } else if(k->stay_verified==A.verified)return", "    } else return"),
 (GLUE, "a wait renewed although the window has not grown",
  "    } else if(k->stay_verified==A.verified)return", "    } else if(false)return"),
 (GLUE, "the window's end at a wait's start not kept",
  "    k->stay_verified=A.verified;\n    k->stay_tick=now.counter;\n    return true;", "    k->stay_tick=now.counter;\n    return true;"),
 (GLUE, "a wait in vain ends a tenth too late", "enum { TOY_WIRE_STAY_TICKS=195312u };", "enum { TOY_WIRE_STAY_TICKS=215312u };"),
 (GLUE, "a wait given up a tenth too early", "enum { TOY_WIRE_STAY_TICKS=195312u };", "enum { TOY_WIRE_STAY_TICKS=175000u };"),
 (GLUE, "a request's waiting calls each counted as a request",
  "    if(k->stay_token!=token) {\n        k->stay_token=token;", "    if(k->stay_token!=token || true) {\n        k->stay_token=token;"),
 (GLUE, "waits kept not counted", "        ++k->report.stays;\n", ""),
 (GLUE, "a wait kept without a clock", "    if(!now.valid)return false;\n    if(k->stay_token!=token) {",
  "    if(k->stay_token!=token) {"),
]
# LATER: an interrupt visit answers the stream and leaves the reading.
LATER_MUTATIONS = [
 (GLUE, "an interrupt visit never leaves the reading",
  "    return (w->state==KUI_WIRE_RUN || w->state==KUI_WIRE_WAIT) &&\n        w->head-w->tail<TOY_WIRE_LATER_BYTES && w->hole_put-w->hole_get<TOY_WIRE_LATER_HOLES;",
  "    return false;"),
 (GLUE, "the reading left with the ring half unread",
  "        w->head-w->tail<TOY_WIRE_LATER_BYTES && w->hole_put-w->hole_get<TOY_WIRE_LATER_HOLES;",
  "        w->hole_put-w->hole_get<TOY_WIRE_LATER_HOLES;"),
 (GLUE, "the reading left with the log of lost positions half full",
  "        w->head-w->tail<TOY_WIRE_LATER_BYTES && w->hole_put-w->hole_get<TOY_WIRE_LATER_HOLES;",
  "        w->head-w->tail<TOY_WIRE_LATER_BYTES;"),
 (GLUE, "the reading left with the stream standing still",
  "    return (w->state==KUI_WIRE_RUN || w->state==KUI_WIRE_WAIT) &&\n        w->head-w->tail",
  "    return w->state!=KUI_WIRE_OFF &&\n        w->head-w->tail"),
 (GLUE, "the ring's mark at three quarters",
  "enum { TOY_WIRE_LATER_BYTES=KUI_WIRE_RING_BYTES/2u, TOY_WIRE_LATER_HOLES=KUI_WIRE_HOLES/2u };",
  "enum { TOY_WIRE_LATER_BYTES=3u*KUI_WIRE_RING_BYTES/4u, TOY_WIRE_LATER_HOLES=KUI_WIRE_HOLES/2u };"),
 (GLUE, "the log's mark one entry late",
  "enum { TOY_WIRE_LATER_BYTES=KUI_WIRE_RING_BYTES/2u, TOY_WIRE_LATER_HOLES=KUI_WIRE_HOLES/2u };",
  "enum { TOY_WIRE_LATER_BYTES=KUI_WIRE_RING_BYTES/2u, TOY_WIRE_LATER_HOLES=KUI_WIRE_HOLES/2u+1u };"),
 (GLUE, "a wait just begun not looked at again by a visit that leaves",
  "    if(w->state==KUI_WIRE_WAIT)toy_wire_serve(k,w);\n", ""),
 (GLUE, "the stream not served by a visit that leaves",
  "static bool toy_wire_later(struct toy_wire_keep *k,struct kui_wire_stream *w) {\n    toy_wire_serve(k,w);\n",
  "static bool toy_wire_later(struct toy_wire_keep *k,struct kui_wire_stream *w) {\n"),
 (GLUE, "the reading left while a request waits",
  "        if(interrupt && !waiting && toy_wire_later(k,w))++k->report.later;",
  "        if(interrupt && toy_wire_later(k,w))++k->report.later;"),
 (GLUE, "a call of the game's leaves the reading too",
  "        if(interrupt && !waiting && toy_wire_later(k,w))++k->report.later;",
  "        if(!waiting && toy_wire_later(k,w))++k->report.later;"),
 (GLUE, "visits that left not counted",
  "        if(interrupt && !waiting && toy_wire_later(k,w))++k->report.later;",
  "        if(interrupt && !waiting && toy_wire_later(k,w)) {}"),
 (GLUE, "visits out of time not counted where interrupt visits may leave",
  "        else if(toy_wire_drain(r,TOY_WIRE_TICKS_FOREGROUND) && k->on)++k->report.budget_ends;",
  "        else if(toy_wire_drain(r,TOY_WIRE_TICKS_FOREGROUND) && k->on) {}"),
 (GLUE, "an interrupt visit that reads keeps to the short time",
  "        else if(toy_wire_drain(r,TOY_WIRE_TICKS_FOREGROUND) && k->on)++k->report.budget_ends;",
  "        else if(toy_wire_drain(r,interrupt && !waiting?TOY_WIRE_TICKS_INTERRUPT:TOY_WIRE_TICKS_FOREGROUND) && k->on)++k->report.budget_ends;"),
]
# RING: the block loop reads the ring through the cache, every line of a
# run dropped from it first. The fixtures' view of the ring keeps what
# memory held at a line's last drop.
RING_MUTATIONS = [
 (STREAM, "a run's last line read without being dropped",
  "line < end; line += 32) wire_drop(line);", "line + 32 < end; line += 32) wire_drop(line);"),
 (STREAM, "lines dropped from the run's own address on",
  "    for(const uint8_t *line = view - ((uintptr_t)view & 31u); line < end;", "    for(const uint8_t *line = view; line < end;"),
 (STREAM, "every other line dropped", "line < end; line += 32) wire_drop(line);", "line < end; line += 64) wire_drop(line);"),
 (STREAM, "no line dropped", "line < end; line += 32) wire_drop(line);", "line < end; line += 32) (void)line;"),
 (STREAM, "lines dropped up to a run's first word only",
  "*const end = view + 4u * words;", "*const end = view + 4u;"),
 (STREAM, "a short run read through the cache as it stands",
  "    if(words < WIRE_FRESH_WORDS) return p;", "    if(words < WIRE_FRESH_WORDS) return wire_view(ring) + (p - ring);"),
 (STREAM, "the cache's view taken a line further on",
  "    const uint8_t *const view = wire_view(ring) + (p - ring), ", "    const uint8_t *const view = wire_view(ring) + (p - ring) + 32, "),
]
# Test 76. What every build of it has: the ending of streams timed, the
# wire's standstill placed in the course, and the player's buffer looked at
# again, in the calls in which the player took a frame.
FLUID_MUTATIONS = [
 (GLUE, "the ending of a stream not timed", "    k->report.halt_ticks+=halt_tick-toy_wire_phase();", "    (void)halt_tick;"),
 (GLUE, "the ending of a stream timed backwards", "    k->report.halt_ticks+=halt_tick-toy_wire_phase();",
  "    k->report.halt_ticks+=toy_wire_phase()-halt_tick;"),
 (GLUE, "the wire's standstill placed in no piece",
  "    if(piece>=0)k->report.course_pause[piece]+=k->report.n.wait_ticks-k->seen_pause;\n", ""),
 (GLUE, "the wire's standstill counted again at every visit", "    k->seen_pause=k->report.n.wait_ticks;\n#endif\n}", "#endif\n}"),
 (GLUE, "the wire's standstill before the movie placed in its first piece",
  "    if(piece>=0)k->report.course_pause[piece]+=k->report.n.wait_ticks-k->seen_pause;\n    k->seen_pause=k->report.n.wait_ticks;",
  "    if(piece>=0) {k->report.course_pause[piece]+=k->report.n.wait_ticks-k->seen_pause;\n    k->seen_pause=k->report.n.wait_ticks;}"),
 (GLUE, "the buffer looked at in a call that took no frame", "    if(piece<0 || !frame)return;", "    if(piece<0)return;"),
 (GLUE, "the buffer looked at in a movie's first call",
  "    const bool frame=k->seen_start==toy_present.start_tick && (out!=k->seen_out || skip!=k->seen_skip);",
  "    const bool frame=out!=k->seen_out || skip!=k->seen_skip;"),
 (GLUE, "the buffer not looked at for a frame skipped",
  "    const bool frame=k->seen_start==toy_present.start_tick && (out!=k->seen_out || skip!=k->seen_skip);",
  "    const bool frame=k->seen_start==toy_present.start_tick && out!=k->seen_out;"),
 (GLUE, "the first movie's buffer placed in the course", "    if(piece<0 || !frame)return;", "    if(!frame)return;"),
]
# The corner the stream leaves to its caller, as tests/test_toy_wire_stream.c
# makes it by construction since Test 76: two readings of a block's
# beginning open, and what decides between them.
CORNER_MUTATIONS = [
 (STREAM, "a reading that cannot be checked taken without the look behind it",
  "        } else if(w->alternative) accept = wire_gap_like(w, end);", "        } else if(w->alternative) accept = true;"),
 (STREAM, "the choice between two readings not held for the byte behind",
  "        const uint32_t need = w->alternative ? end + 1u : end;", "        const uint32_t need = end;"),
 (STREAM, "a first reading whose lost byte the CRC16 cannot explain handed on",
  "            } else if(w->alternative) accept = false;\n            else ++w->n->unsolved;", "            } else ++w->n->unsolved;"),
 (STREAM, "a block whose CRC16 lost a byte called clean",
  "        out->kind = rebuilt ? KUI_WIRE_REBUILT : lost_data || lost_crc ? KUI_WIRE_LOOSE : KUI_WIRE_CLEAN;",
  "        out->kind = rebuilt ? KUI_WIRE_REBUILT : lost_data ? KUI_WIRE_LOOSE : KUI_WIRE_CLEAN;"),
 (STREAM, "the rebuilt byte's place reported one off",
  "        out->rebuilt_at = w->lost[0];", "        out->rebuilt_at = w->lost[0] ^ 1u;"),
]
# QUIT: a stream given up while it receives is ended at once.
# (Clearing the channel's end flag with its enable bit has no mutation: a
# stop asks only for the count, and the flag matters to a run that is
# accounted, which a stopped one is not.)
QUIT_MUTATIONS = [
 (STREAM, "a stream that receives is waited out",
  "                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));\n        }\n#endif", "                (void)address;\n        }\n#endif"),
 (STREAM, "the receiver switched off in mid byte",
  "                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));\n        }\n#endif", "                wr8(SCR, 0);\n        }\n#endif"),
 (STREAM, "the channel taken off and the byte not waited for",
  "                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));\n        }\n#endif\n        for(uint32_t n = 0; n < 200000u && !(rd8(SSR) & ORER); ++n) {}",
  "                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));\n        }\n#endif"),
 (STREAM, "the byte waited for two looks long",
  "                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));\n        }\n#endif\n        for(uint32_t n = 0; n < 200000u && !(rd8(SSR) & ORER); ++n) {}",
  "                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));\n        }\n#endif\n        for(uint32_t n = 0; n < 2u && !(rd8(SSR) & ORER); ++n) {}"),
 (STREAM, "the channel's end flag written where its enable bit should go",
  "                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));\n        }\n#endif", "                wr32(CHCR1, rd32(CHCR1) | UINT32_C(2));\n        }\n#endif"),
 (STREAM, "a channel that is no longer the stream's switched off",
  "            if(rd32(SAR1) == RDR_PHYSICAL && address >= start && address <= start + w->seg_len)\n                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));",
  "            (void)start; (void)address;\n                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));"),
 (STREAM, "a channel pointed elsewhere switched off",
  "            if(rd32(SAR1) == RDR_PHYSICAL && address >= start && address <= start + w->seg_len)\n                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));",
  "            if(rd32(SAR1) == RDR_PHYSICAL)\n                wr32(CHCR1, rd32(CHCR1) & ~UINT32_C(1));"),
]
# COPY: a block goes into the window by the hand-written copy. The routine
# itself is SH-4 code no host test runs: tests/test_toy_wire_linked_copy.py
# runs it as linked. Here: when it is used. (That the source and the length
# are multiples of four have no mutations of their own. A raw sector and a
# block both are whole words, and the blocks the reader is handed begin on
# one: a piece whose source or length is not comes only with a destination
# or a length that is not, which the mutation below takes away with them.)
COPY_MUTATIONS = [
 (AHEAD, "a place that is not a multiple of four given to the word copy",
  "    if(((uintptr_t)out|(uintptr_t)in|bytes)&3u)memcpy(out,in,bytes);", "    if(false)memcpy(out,in,bytes);"),
 (AHEAD, "the window's copy left to the library",
  "    if(((uintptr_t)out|(uintptr_t)in|bytes)&3u)memcpy(out,in,bytes);", "    if(true)memcpy(out,in,bytes);"),
 (AHEAD, "a piece copied to the sector's start",
  "    toy_wire_copy(raw+part,data,bytes);", "    toy_wire_copy(raw,data,bytes);"),
]
# GAP: the search for a block's token reads the ring through the cache,
# each line dropped before the call's first read of it.
GAP_MUTATIONS = [
 (STREAM, "a gap's line read as the cache has it",
  "                fresh = index >> 5;\n                wire_drop(view + (index & ~UINT32_C(31)));", "                fresh = index >> 5;"),
 (STREAM, "only the search's first line dropped",
  "            if(index >> 5 != fresh) {\n                fresh = index >> 5;", "            if(fresh == NONE) {\n                fresh = index >> 5;"),
 (STREAM, "the line behind the gap's dropped",
  "                wire_drop(view + (index & ~UINT32_C(31)));", "                wire_drop(view + ((index + 32u & MASK) & ~UINT32_C(31)));"),
 (STREAM, "a gap's byte read a line further on",
  "            const uint8_t value = view[index];", "            const uint8_t value = view[(index + 32u) & MASK];"),
 (STREAM, "a line taken as dropped from the call before",
  "        uint32_t fresh = NONE;\n#endif\n        for(; at < landed; ++at) {",
  "        static uint32_t fresh = NONE;\n#endif\n        for(; at < landed; ++at) {"),
]
# APART: a block is taken into a buffer that shares no place in the cache
# with its bytes in the ring.
APART_MUTATIONS = [
 (STREAM, "a block always taken into the first buffer",
  "    if(((run - own + 17u) & 511u) < 17u + 16u) return w->blocks + KUI_WIRE_BLOCK_BYTES + KUI_WIRE_TABLE_BYTES;",
  "    (void)run; (void)own;"),
 (STREAM, "the second buffer used for the wrong blocks",
  "    if(((run - own + 17u) & 511u) < 17u + 16u) return", "    if(((run - own + 17u) & 511u) >= 17u + 16u) return"),
 (STREAM, "a block's last line in the ring left out",
  "    if(((run - own + 17u) & 511u) < 17u + 16u) return", "    if(((run - own + 16u) & 511u) < 16u + 16u) return"),
 (STREAM, "the buffer's last line left out",
  "    if(((run - own + 17u) & 511u) < 17u + 16u) return", "    if(((run - own + 17u) & 511u) < 17u + 15u) return"),
 (STREAM, "the first buffer taken for the second's room",
  "    w->block = w->blocks = tables - KUI_WIRE_BLOCK_BYTES;", "    w->block = w->blocks = tables + KUI_WIRE_TABLE_BYTES;"),
 (STREAM, "the block's place taken from where the ring was read before",
  "    const uintptr_t run = (uintptr_t)(wire_view(w->ring) + (first & MASK)) >> 5,",
  "    const uintptr_t run = (uintptr_t)(wire_view(w->ring) + (w->tail & MASK)) >> 5,"),
]
# Test 77 (SEQ): the window is opened by a read that begins where the read
# before it ended and is given up for a read elsewhere, not with the movie.
# The lines of the movie's rule are not compiled in it and their mutations
# go with them (SEQ_GONE); the same defects are made in the lines that take
# their place. One has no successor: the short way after the movie, whose
# end is no reason any more.
# Without a mutation, because no test can fail on them:
# - suite_raw's two tests of the track each by itself. The fixture's other
#   kind of track fails both, its sector size and its header, so a build
#   that asks only one of them still refuses it: the mutation takes both.
# - that the low reader is not still receiving when a stop command has
#   failed: the stop itself waits a reception out.
# - that a read counted as waited begins at the window's first sector and
#   is no larger than a window takes: one that is not is given up for by
#   the request's first call, which the game never waits in.
# - that a request is not for whole 2,352-byte sectors. suite_raw asks it
#   twice, of the service's sector size and of the cursor's format, as
#   suite_movie did, and either says it alone. The fixture asks for such
#   sectors at an open window's first sector, which both together refuse.
# - that a file's variant is not given to a read that begins ahead of the
#   file: the test that follows it, in unsigned arithmetic, refuses the
#   same reads.
SEQ_GONE = {"the short way after the movie", "the short way after a request that did not complete",
            "the short way for a window in error", "a waited request gives the window up all the same"}
SEQ_MUTATIONS = [
 (AHEAD, "the short way after a request that did not complete",
  "        !A.error && s->status==KUI_GD_COMPLETED &&\n#else", "        !A.error &&\n#else"),
 (AHEAD, "the short way for a window in error",
  "        !A.error && s->status==KUI_GD_COMPLETED &&\n#else", "        s->status==KUI_GD_COMPLETED &&\n#else"),
 (AHEAD, "a waited request gives the window up all the same",
  "         (A.variant && s->lba==A.first && !A.error && toy_wire_stay(s->token)))", "         false)"),
 (AHEAD, "a window for any read, consecutive or not",
  "        if(s->lba!=s->position_lba+1u || !e->release.armed || r->shared.stream.state>RA_RESUME)return false;",
  "        if(!e->release.armed || r->shared.stream.state>RA_RESUME)return false;"),
 (AHEAD, "consecutive counted from the last sector read, not from behind it",
  "        if(s->lba!=s->position_lba+1u || !e->release.armed || r->shared.stream.state>RA_RESUME)return false;",
  "        if(s->lba!=s->position_lba || !e->release.armed || r->shared.stream.state>RA_RESUME)return false;"),
 (AHEAD, "a window where the stream cannot take the card over",
  "        if(s->lba!=s->position_lba+1u || !e->release.armed || r->shared.stream.state>RA_RESUME)return false;",
  "        if(s->lba!=s->position_lba+1u || r->shared.stream.state>RA_RESUME)return false;"),
 (AHEAD, "a window on top of a token search the low reader left standing",
  "        if(s->lba!=s->position_lba+1u || !e->release.armed || r->shared.stream.state>RA_RESUME)return false;",
  "        if(s->lba!=s->position_lba+1u || !e->release.armed)return false;"),
 (AHEAD, "a stop command that failed once fails the game's read",
  "        if(!C.config.ops->busy()) {\n            A.variant=0u;", "        if(false) {\n            A.variant=0u;"),
 (AHEAD, "a window left marked open when its stop command failed",
  "        if(!C.config.ops->busy()) {\n            A.variant=0u;\n", "        if(!C.config.ops->busy()) {\n"),
 (AHEAD, "a read over the track's end counted as one the game waited for",
  "            wait && !kick && !warm && s->count<=A.cursor.lba+A.cursor.count-A.first?",
  "            wait && !kick && !warm?"),
 (AUX, "a window on a track that is not raw",
  "    return kui_retail_track_sector_bytes(track)==KUI_GAME_RAW_BYTES &&\n        kui_retail_track_header_bytes(track)==16u;\n}\n/* And which",
  "    (void)track;return true;\n}\n/* And which"),
 (AHEAD, "the window ends a sector before its track's end",
  "    const uint32_t end=e->manifest->slots[e->cursor.track].track.end_lba;",
  "    const uint32_t end=e->manifest->slots[e->cursor.track].track.end_lba-1u;"),
 (AHEAD, "the window reaches a sector into the next track",
  "    const uint32_t end=e->manifest->slots[e->cursor.track].track.end_lba;",
  "    const uint32_t end=e->manifest->slots[e->cursor.track].track.end_lba+1u;"),
 (AHEAD, "a window outside the movie files left unmarked",
  "    A.variant=(uint8_t)(variant?variant:AHEAD_OTHER);", "    A.variant=(uint8_t)variant;"),
 (AHEAD, "the other windows' sectors counted as a movie's",
  "        if(A.variant==AHEAD_OTHER)toy_wire_keep()->report.other_sectors+=s->count;",
  "        if(false)toy_wire_keep()->report.other_sectors+=s->count;"),
 (AHEAD, "a movie's sectors counted with the other windows'",
  "        if(A.variant==AHEAD_OTHER)toy_wire_keep()->report.other_sectors+=s->count;",
  "        if(true)toy_wire_keep()->report.other_sectors+=s->count;"),
 (AHEAD, "the other windows not counted", "        else ++toy_wire_keep()->report.other_windows;", "        else (void)0;"),
 (AHEAD, "a movie's window counted with the others",
  "        if(variant)++C.diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE][2u+(variant-1u)/2u];\n        else",
  "        if(false)++C.diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE][2u+(variant-1u)/2u];\n        else"),
 (AHEAD, "a request served in an interrupt visit taken for a failed one",
  "    const bool idle=!demand && !s->pending && s->status!=KUI_GD_COMPLETED;",
  "    const bool idle=!demand && s->status!=KUI_GD_COMPLETED;"),
 (AHEAD, "a request served in an interrupt visit taken for a failed one by the interrupt visits behind it",
  "    const bool idle=!demand && !s->pending && s->status!=KUI_GD_COMPLETED;",
  "    const bool idle=!demand && (!s->pending || e->in_irq) && s->status!=KUI_GD_COMPLETED;"),
 (AHEAD, "a request that did not complete keeps its window",
  "    const bool idle=!demand && !s->pending && s->status!=KUI_GD_COMPLETED;", "    const bool idle=false;"),
 (AHEAD, "a read elsewhere served from the window",
  "       (demand && (!selected || s->lba!=A.first ||\n", "       (demand && (!selected ||\n"),
 (AHEAD, "a read the window may not serve keeps the window",
  "       (demand && (!selected || s->lba!=A.first ||\n", "       (demand && (s->lba!=A.first ||\n"),
 (AHEAD, "a read beyond the window's end waits for it",
  "           s->count>A.cursor.lba+A.cursor.count-A.first)))) {", "           false)))) {"),
 (AHEAD, "a read to the window's last sector given up for",
  "           s->count>A.cursor.lba+A.cursor.count-A.first)))) {",
  "           s->count>=A.cursor.lba+A.cursor.count-A.first)))) {"),
 (AHEAD, "a window counted as given up before it is gone",
  "        if(toy_ahead_fallback(r))return true;\n        ++toy_wire_keep()->report.drops[why];",
  "        ++toy_wire_keep()->report.drops[why];\n        if(toy_ahead_fallback(r))return true;"),
 (AHEAD, "windows given up not counted", "        ++toy_wire_keep()->report.drops[why];\n", ""),
 (AHEAD, "a window in error counted as one whose request did not complete",
  "        const unsigned why=A.error?KUI_TOY_WIRE_DROP_ERROR:", "        const unsigned why=A.error?KUI_TOY_WIRE_DROP_IDLE:"),
 (AHEAD, "a window whose request did not complete counted as given up for a read",
  "            idle?KUI_TOY_WIRE_DROP_IDLE:", "            idle?KUI_TOY_WIRE_DROP_OTHER:"),
 (AHEAD, "a window given up for a command counted as given up for a read",
  "s->command!=KUI_GD_DMAREAD?KUI_TOY_WIRE_DROP_COMMAND:\n            wait && !kick && !warm && s->count",
  "s->command!=KUI_GD_DMAREAD?KUI_TOY_WIRE_DROP_OTHER:\n            wait && !kick && !warm && s->count"),
 (AHEAD, "a window given up for a waited request counted as given up for another read",
  "            KUI_TOY_WIRE_DROP_WAITING:KUI_TOY_WIRE_DROP_OTHER;", "            KUI_TOY_WIRE_DROP_OTHER:KUI_TOY_WIRE_DROP_OTHER;"),
 (AHEAD, "a window given up for a read counted as given up for a waited request",
  "            KUI_TOY_WIRE_DROP_WAITING:KUI_TOY_WIRE_DROP_OTHER;", "            KUI_TOY_WIRE_DROP_WAITING:KUI_TOY_WIRE_DROP_WAITING;"),
 (AUX, "a window in another title",
  "    if(toy_movie_ahead(r,variant,raw && C.config.toy_poll_owner,wait))return;",
  "    if(toy_movie_ahead(r,variant,raw,wait))return;"),
 (AUX, "a window on a source the stage did not find raw",
  "    if(C.suite_source!=1u || !e->active || e->failed || !s->pending || e->token!=s->token ||\n"
  "       s->sector_bytes!=KUI_GAME_DATA_BYTES || !s->count ||\n       !e->cursor.manifest",
  "    if(!e->active || e->failed || !s->pending || e->token!=s->token ||\n"
  "       s->sector_bytes!=KUI_GAME_DATA_BYTES || !s->count ||\n       !e->cursor.manifest"),
 (AUX, "the movie's rule for the window after all",
  "    if(toy_movie_ahead(r,variant,raw && C.config.toy_poll_owner,wait))return;",
  "    if(toy_movie_ahead(r,variant,in_play,wait))return;"),
 (AUX, "a file's variant for a read that reaches beyond its end",
  "    return s->lba<movie->lba || s->lba-movie->lba>=movie->count ||\n        s->count>movie->count-(s->lba-movie->lba)?0u:variant;",
  "    return s->lba<movie->lba || s->lba-movie->lba>=movie->count?0u:variant;"),
 (AUX, "no file's variant for a read inside the file",
  "    unsigned variant=raw?suite_file(&r->shared.service):0u;", "    unsigned variant=0u;(void)suite_file;"),
]
# What Test 76 samples again of what Test 74 gave up: the buffer, not the lag
# and not the update calls' time.
FLUID_BACK = {"the buffer's free space not the most", "a buffer without capacity taken",
              "more in the buffer than it holds taken", "a pointer outside the game's memory followed"}
# What Test 76 no longer times: the game's GD calls, whole.
FLUID_GONE = {"a call's time counted without its start", "the game's calls not counted", "the game's calls not timed"}
# With LATER the pump's call of the reading is another line: the same
# mutation is made there instead.
LATER_GONE = {"visits out of time not counted"}
# What Test 75 no longer counts: the runs cut again soon after they began.
STEADY_GONE = {"runs cut again not counted", "a run behind a wait counted as one behind a cut"}
# SWIFT, the hand-written block loops, is SH-4 code no host test runs:
# tests/test_toy_wire_linked_loops.py runs them as linked.
# What Test 74 no longer samples or times.
LEAN_GONE = {"update time counted outside the second movie", "the buffer's free space not the most",
             "the lag not the highest", "a buffer without capacity taken", "more in the buffer than it holds taken",
             "a pointer outside the game's memory followed", "waiting requests not counted"}
# With the short way, a call or an interrupt visit without a request no longer reaches Test 73's rule in
# toy_movie_ahead: the same two mutations are made on the short way instead.
QUICK_GONE = {"the game's idle calls always pump", "an interrupt visit held to the spacing"}
# Test 73 does not time restarts or place them in the course.
RESTARTS = {"restart time not kept", "restarts missing from the course"}
# Test 79: the same for TOY_WIRE_TITLES.
TITLES_GONE = {"a window in another title", "the movie's rule for the window after all",
               # The line that says when a wait is due for a call is another in Test 79.
               "a wait whose timer ran out is not overdue", "a wait without a timer is not overdue"}
TITLES_MUTATIONS = [
 (AUX, "the window for the verified title alone",
  "    if(toy_movie_ahead(r,variant,raw,wait))return;",
  "    if(toy_movie_ahead(r,variant,raw && C.config.toy_poll_owner,wait))return;"),
 (AUX, "the movie's rule for the window after all",
  "    if(toy_movie_ahead(r,variant,raw,wait))return;",
  "    if(toy_movie_ahead(r,variant,in_play,wait))return;"),
 # The stage: which disc is a source for the window.
 (SCAN, "an audio track taken for a raw data track",
  "        if(kui_retail_track_control(track) &&\n", "        if(\n"),
 (SCAN, "a track with its subcode taken for a raw one",
  "        if(kui_retail_track_control(track) &&\n           kui_retail_track_sector_bytes(track)==KUI_GAME_RAW_BYTES &&\n",
  "        if(kui_retail_track_control(track) &&\n"),
 (SCAN, "a Mode 2 track taken for Mode 1",
  "           kui_retail_track_header_bytes(track)==16u)return true;", "           true)return true;"),
 (SCAN, "a source on another card adapter",
  "        if(manifest.storage_transport==KUI_STORAGE_SCI && toy_suite_raw_track())toy_suite_source=1u;",
  "        if(toy_suite_raw_track())toy_suite_source=1u;"),
 (SCAN, "a source with no raw track",
  "        if(manifest.storage_transport==KUI_STORAGE_SCI && toy_suite_raw_track())toy_suite_source=1u;",
  "        if(manifest.storage_transport==KUI_STORAGE_SCI)toy_suite_source=1u;"),
 (SCAN, "another title never a source",
  "        if(manifest.storage_transport==KUI_STORAGE_SCI && toy_suite_raw_track())toy_suite_source=1u;",
  "        if(manifest.storage_transport==KUI_STORAGE_SCI && toy_suite_raw_track())toy_suite_source=0u;"),
 (SCAN, "a source with the virtual VMU on",
  "       toy_other_mode() &&\n       (boot_crc!=",
  "       (boot_crc!="),
 (SCAN, "a source for another reader",
  "    if(manifest.reader==KUI_RETAIL_READER_ASYNC &&\n       toy_other_mode() &&\n       (boot_crc!=",
  "    if(toy_other_mode() &&\n       (boot_crc!="),
 (SCAN, "Toy Commander taken for another title",
  "       (boot_crc!=KUI_VMU_LAUNCH_TOY_EXEC_CRC || exec_bytes!=KUI_VMU_LAUNCH_TOY_EXEC_BYTES)) {",
  "       (true)) {"),
 # After the review: which title it is, is the executable's to say.
 (SCAN, "Toy Commander's executable on another boot sector taken for another title",
  "       (boot_crc!=KUI_VMU_LAUNCH_TOY_EXEC_CRC || exec_bytes!=KUI_VMU_LAUNCH_TOY_EXEC_BYTES)) {",
  "       (manifest.ip_crc32!=KUI_VMU_LAUNCH_TOY_IP_CRC || boot_crc!=KUI_VMU_LAUNCH_TOY_EXEC_CRC ||\n"
  "        exec_bytes!=KUI_VMU_LAUNCH_TOY_EXEC_BYTES)) {"),
 (SCAN, "an executable of Toy Commander's size taken for Toy Commander's",
  "       (boot_crc!=KUI_VMU_LAUNCH_TOY_EXEC_CRC || exec_bytes!=KUI_VMU_LAUNCH_TOY_EXEC_BYTES)) {",
  "       (exec_bytes!=KUI_VMU_LAUNCH_TOY_EXEC_BYTES)) {"),
 (SCAN, "an executable with Toy Commander's checksum taken for Toy Commander's",
  "       (boot_crc!=KUI_VMU_LAUNCH_TOY_EXEC_CRC || exec_bytes!=KUI_VMU_LAUNCH_TOY_EXEC_BYTES)) {",
  "       (boot_crc!=KUI_VMU_LAUNCH_TOY_EXEC_CRC)) {"),
 # A stream that has no timer: its waits last their time.
 (STREAM, "a wait without a timer ended by whatever looks next",
  "    return !(rd8(TSTR) & 1u) || w->wait_tick - rd32(TCNT0) >= w->wait_ticks;", "    (void)w; return true;"),
 (STREAM, "a wait without a timer that lasts twice its time",
  "    return !(rd8(TSTR) & 1u) || w->wait_tick - rd32(TCNT0) >= w->wait_ticks;",
  "    return !(rd8(TSTR) & 1u) || w->wait_tick - rd32(TCNT0) >= 2u * w->wait_ticks;"),
 (STREAM, "a wait without a timer reckoned backwards",
  "    return !(rd8(TSTR) & 1u) || w->wait_tick - rd32(TCNT0) >= w->wait_ticks;",
  "    return !(rd8(TSTR) & 1u) || rd32(TCNT0) - w->wait_tick >= w->wait_ticks;"),
 (STREAM, "the visit's own look ends a wait without a timer",
  "            if(wire_waited(w)) wire_resume(w);", "            wire_resume(w);"),
 # The same two defects as TITLES_GONE's, in the line Test 79 compiles.
 (STREAM, "a wait whose timer ran out is not overdue",
  "    if(w->state == KUI_WIRE_WAIT) return w->mode ? (rd16(w->timer_reg + 8u) & 0x0100u) != 0u : wire_waited(w);",
  "    if(w->state == KUI_WIRE_WAIT) return w->mode ? false : wire_waited(w);"),
 (STREAM, "a wait without a timer is not overdue",
  "    if(w->state == KUI_WIRE_WAIT) return w->mode ? (rd16(w->timer_reg + 8u) & 0x0100u) != 0u : wire_waited(w);",
  "    if(w->state == KUI_WIRE_WAIT) return w->mode ? (rd16(w->timer_reg + 8u) & 0x0100u) != 0u : false;"),
 (STREAM, "a wait without a timer always due for a call",
  "    if(w->state == KUI_WIRE_WAIT) return w->mode ? (rd16(w->timer_reg + 8u) & 0x0100u) != 0u : wire_waited(w);",
  "    if(w->state == KUI_WIRE_WAIT) return w->mode ? (rd16(w->timer_reg + 8u) & 0x0100u) != 0u : true;"),
 (STREAM, "a wait with a timer taken for one without",
  "    if(w->state == KUI_WIRE_WAIT) return w->mode ? (rd16(w->timer_reg + 8u) & 0x0100u) != 0u : wire_waited(w);",
  "    if(w->state == KUI_WIRE_WAIT) return wire_waited(w);"),
 # The report on the screen.
 (REPORT, "a line for the screen cut in the middle of a value",
  "    if(at+n<end && at[n]!='\\n' && space)n=space;\n", ""),
 (REPORT, "a line for the screen of fifty-one places",
  "    while(at+n<end && at[n]!='\\n' && n<TOY_PAGE_PLACES) {", "    while(at+n<end && at[n]!='\\n' && n<=TOY_PAGE_PLACES) {"),
 (REPORT, "the space behind a cut shown on the next line",
  "    if(at<end && (*at=='\\n' || *at==' '))at++;", "    if(at<end && *at=='\\n')at++;"),
 (REPORT, "the text's padding shown as lines",
  "    if(at>=end || *at==' ')return false;", "    if(at>=end)return false;"),
 (REPORT, "thirteen lines of the text to a page",
  "            for(unsigned line=0u;line<TOY_PAGE_LINES && toy_report_screen_line(&at,end,row);line++)",
  "            for(unsigned line=0u;line<=TOY_PAGE_LINES && toy_report_screen_line(&at,end,row);line++)"),
 (REPORT, "the screen not put back behind a page",
  "            toy_report_pause(frames,&start_released,&reboot_refused);\n            retail_display_restore(display);",
  "            toy_report_pause(frames,&start_released,&reboot_refused);"),
 (REPORT, "a page without its heading",
  "            retail_display_line(\"REPORT NOT SAVED / FILM EVERY PAGE\");\n", ""),
 (REPORT, "the page never says that Start was refused",
  "            retail_display_line(reboot_refused?\"RESTART BUSY / TRY AGAIN OR POWER OFF\":\"START / REBOOT TO K-UI CD\");",
  "            retail_display_line(\"START / REBOOT TO K-UI CD\");"),
 (REPORT, "the pages shown once and no more",
  "    for(;;) {\n        const char *at=text;\n        while(at<end && *at!=' ') {\n            char row[TOY_PAGE_PLACES+1u];",
  "    {\n        const char *at=text;\n        while(at<end && *at!=' ') {\n            char row[TOY_PAGE_PLACES+1u];"),
 (REPORT, "no card asked for where there is no report file",
  "    if(!state.armed || state.pending ||\n#else", "    if(!config.toy_report.test || !state.armed || state.pending ||\n#else"),
 (REPORT, "the card asked for by an unarmed worker",
  "    if(!state.armed || state.pending ||\n#else", "    if(state.pending ||\n#else"),
 (REPORT, "the low reader's overruns and its programmed blocks changed places",
  "        (uint32_t[]){sd->blocks,sd->polled,sd->overruns,sd->crc_errors,w->declined},5u);",
  "        (uint32_t[]){sd->blocks,sd->overruns,sd->polled,sd->crc_errors,w->declined},5u);"),
 (REPORT, "the stream's refused take-overs left out of the report",
  "        (uint32_t[]){sd->blocks,sd->polled,sd->overruns,sd->crc_errors,w->declined},5u);",
  "        (uint32_t[]){sd->blocks,sd->polled,sd->overruns,sd->crc_errors,0u},5u);"),
 (REPORT, "every title reported as Toy Commander",
  "w->large_returned,ra->demand.owner_verified},4u);", "w->large_returned,1u},4u);"),
]
# Test 78: mutations on lines the build with TOY_WIRE_ANY no longer compiles
# go (ANY_GONE), and the same defects are made in the lines that take their
# place; then the defects of the change itself.
# Test 81: the same for TOY_WIRE_TIMER.
# With the timer's switch on, the report's number is the timer's. The arm
# below it in that expression, which the entry of Test 80's list takes out,
# decides nothing: the compiled code is the same with and without it, and
# no test could tell them apart.
TIMER_GONE = {"the report names Test 79"}
TIMER_MUTATIONS = [
 (STREAM, "a timer taken with no table admitted",
  "    if(!callback || !vbr || vector_base() != vbr) return;", "    if(!callback || vector_base() != vbr) return;"),
 (STREAM, "a timer taken at a vector base that is not the admitted one",
  "    if(!callback || !vbr || vector_base() != vbr) return;", "    if(!callback || !vbr) return;"),
 (STREAM, "a timer taken without a callback for it",
  "    if(!callback || !vbr || vector_base() != vbr) return;", "    if(!vbr || vector_base() != vbr) return;"),
 (STREAM, "the timer's entry looked for in Toy Commander's table",
  "        const uint32_t slot = vbr + (slot_of(event) - SDK_VBR);", "        const uint32_t slot = slot_of(event);"),
 (STREAM, "the timer's entry looked for a word off",
  "        const uint32_t slot = vbr + (slot_of(event) - SDK_VBR);",
  "        const uint32_t slot = vbr + (slot_of(event) - SDK_VBR) + 4u;"),
 (STREAM, "a running timer taken",
  "        if((running & (1u << k)) || (rd16(reg + 8u) & 0x0020u) || ((levels >> shift) & 15u) ||\n           word_read(slot) != fallback) continue;",
  "        if((rd16(reg + 8u) & 0x0020u) || ((levels >> shift) & 15u) ||\n           word_read(slot) != fallback) continue;"),
 (STREAM, "a timer with its underflow interrupt on taken",
  "        if((running & (1u << k)) || (rd16(reg + 8u) & 0x0020u) || ((levels >> shift) & 15u) ||\n           word_read(slot) != fallback) continue;",
  "        if((running & (1u << k)) || ((levels >> shift) & 15u) ||\n           word_read(slot) != fallback) continue;"),
 (STREAM, "a timer with a priority taken",
  "        if((running & (1u << k)) || (rd16(reg + 8u) & 0x0020u) || ((levels >> shift) & 15u) ||\n           word_read(slot) != fallback) continue;",
  "        if((running & (1u << k)) || (rd16(reg + 8u) & 0x0020u) ||\n           word_read(slot) != fallback) continue;"),
 (STREAM, "a timer taken behind the title's own handler",
  "           word_read(slot) != fallback) continue;", "           false) continue;"),
 (STREAM, "Toy Commander's default asked of every title's table",
  "           word_read(slot) != fallback) continue;", "           word_read(slot) != SDK_DEFAULT) continue;"),
 (STREAM, "the title's default not kept for giving the entry back",
  "        w->timer_default = fallback;\n", ""),
 (STREAM, "the timer's entry given back Toy Commander's default",
  "        word_publish(w->timer_slot, w->timer_default);", "        word_publish(w->timer_slot, SDK_DEFAULT);"),
 (STREAM, "the timer's entry not given back",
  "        word_publish(w->timer_slot, w->timer_default);\n", ""),
 (STREAM, "the stream's priority left behind",
  "        if(((rd16(IPRA) >> w->timer_shift) & 15u) == 1u) wr16(IPRA, rd16(IPRA) & ~(1u << w->timer_shift));\n", ""),
 (STREAM, "a priority of the title's own taken away with the stream's",
  "        if(((rd16(IPRA) >> w->timer_shift) & 15u) == 1u) wr16(IPRA, rd16(IPRA) & ~(1u << w->timer_shift));",
  "        wr16(IPRA, rd16(IPRA) & ~(15u << w->timer_shift));"),
 # The timer as it was found: its reload, count and control.
 (STREAM, "the timer's reload not kept at the stream's start",
  "        w->timer_saved[0] = rd32(w->timer_reg);\n", ""),
 (STREAM, "the timer's count not kept at the stream's start",
  "        w->timer_saved[1] = rd32(w->timer_reg + 4u);\n", ""),
 (STREAM, "the timer's control not kept at the stream's start",
  "        w->timer_saved[2] = rd16(w->timer_reg + 8u);\n", ""),
 (STREAM, "the timer not stopped before it goes back",
  "            timer_cancel(w);\n            wr32(w->timer_reg, w->timer_saved[0]);", "            wr32(w->timer_reg, w->timer_saved[0]);"),
 (STREAM, "the timer's reload not put back",
  "            wr32(w->timer_reg, w->timer_saved[0]);\n", ""),
 (STREAM, "the timer's count not put back",
  "            wr32(w->timer_reg + 4u, w->timer_saved[1]);\n", ""),
 (STREAM, "the timer's control not put back",
  "            wr16(w->timer_reg + 8u, w->timer_saved[2]);\n", ""),
 (STREAM, "a timer under a wait of the stream's left armed at the stream's end",
  "        if(armed || !(rd8(TSTR) & w->timer_bit)) {", "        if(!(rd8(TSTR) & w->timer_bit)) {"),
 (STREAM, "the stream's end takes no wait of its own for armed",
  "    if(w->mode) timer_release(w, state == KUI_WIRE_WAIT);", "    if(w->mode) timer_release(w, false);"),
 # A title that takes the timer while the stream has it.
 (STREAM, "a timer, its priority and its entry put back that are the title's by now",
  "    if(entry == w->timer_callback || entry == w->timer_default) {\n        if(armed", "    {\n        if(armed"),
 (STREAM, "a timer the title has started stopped and written at the stream's end",
  "        if(armed || !(rd8(TSTR) & w->timer_bit)) {", "        {"),
 (STREAM, "the stream's end takes a timer the title has started for armed",
  "    if(w->mode) timer_release(w, state == KUI_WIRE_WAIT);", "    if(w->mode) timer_release(w, true);"),
 (STREAM, "a timer armed that the title has taken for itself",
  "    if(w->mode && (word_read(w->timer_slot) != w->timer_callback || (rd8(TSTR) & w->timer_bit)))\n        timer_release(w, false);\n", ""),
 (STREAM, "a timer armed behind the title's own handler",
  "    if(w->mode && (word_read(w->timer_slot) != w->timer_callback || (rd8(TSTR) & w->timer_bit)))\n        timer_release",
  "    if(w->mode && (rd8(TSTR) & w->timer_bit))\n        timer_release"),
 (STREAM, "a timer armed that the title has started",
  "    if(w->mode && (word_read(w->timer_slot) != w->timer_callback || (rd8(TSTR) & w->timer_bit)))\n        timer_release",
  "    if(w->mode && word_read(w->timer_slot) != w->timer_callback)\n        timer_release"),
 (STREAM, "a timer the title has started stopped and written at the stream's next wait",
  "        timer_release(w, false);\n#endif\n    if(w->mode) timer_arm(w, w->backoff);",
  "        timer_release(w, true);\n#endif\n    if(w->mode) timer_arm(w, w->backoff);"),
 (STREAM, "the entry of a timer the title has started kept by the stream",
  "        timer_release(w, false);\n#endif\n    if(w->mode) timer_arm(w, w->backoff);",
  "        w->mode = 0;\n#endif\n    if(w->mode) timer_arm(w, w->backoff);"),
 # An underflow that is not of the stream's arming.
 (STREAM, "an underflow outside a wait answered as the stream's own: the title's timer stopped",
  "    if(w->state != KUI_WIRE_WAIT) {\n        timer_release(w, false);\n        return;\n    }\n#endif\n    timer_cancel(w);",
  "#endif\n    timer_cancel(w);"),
 (STREAM, "an underflow outside a wait takes the timer for armed",
  "    if(w->state != KUI_WIRE_WAIT) {\n        timer_release(w, false);", "    if(w->state != KUI_WIRE_WAIT) {\n        timer_release(w, true);"),
 (STREAM, "an underflow outside a wait leaves the entry with the stream",
  "    if(w->state != KUI_WIRE_WAIT) {\n        timer_release(w, false);\n        return;", "    if(w->state != KUI_WIRE_WAIT) {\n        return;"),
 # A stream that ends in a fault.
 (STREAM, "a fault stops a timer the title has taken, and keeps its entry",
  "    if(w->mode) timer_release(w, w->state == KUI_WIRE_WAIT);\n#else\n    if(w->mode) timer_cancel(w);\n#endif",
  "    if(w->mode) timer_cancel(w);\n#else\n    if(w->mode) timer_cancel(w);\n#endif"),
 (STREAM, "a fault takes a timer the title has started for armed",
  "    if(w->mode) timer_release(w, w->state == KUI_WIRE_WAIT);", "    if(w->mode) timer_release(w, true);"),
 (STREAM, "a wait's timer answered that the title took under it",
  "        else if(word_read(w->timer_slot) != w->timer_callback) timer_release(w, true);\n", ""),
 # The title's table set up anew under a wait that stands armed.
 (STREAM, "a timer left armed with nothing to answer it when the title's table is set up anew, at the stream's end",
  "    if(entry == w->timer_callback || entry == w->timer_default) {", "    if(entry == w->timer_callback) {"),
 (STREAM, "a timer left armed with nothing to answer it when the title's table is set up anew, at a look",
  "        else if(word_read(w->timer_slot) != w->timer_callback) timer_release(w, true);",
  "        else if(word_read(w->timer_slot) != w->timer_callback) w->mode = 0;"),
 (STREAM, "a look at a wait takes the stream's own armed timer for one the title started",
  "        else if(word_read(w->timer_slot) != w->timer_callback) timer_release(w, true);",
  "        else if(word_read(w->timer_slot) != w->timer_callback) timer_release(w, false);"),
 (STREAM, "the title's table not asked of the stream at its start",
  "    timer_select(w, timer_callback, timer_vbr, timer_default);", "    timer_select(w, timer_callback, 0u, timer_default);"),
 (GLUE, "the vector base and the default handed over exchanged",
  "           r->vector600[KUI_NATIVE_SDK_SCI_VBR_INDEX],\n           r->vector600[KUI_NATIVE_SDK_SCI_DEFAULT_INDEX])) {",
  "           r->vector600[KUI_NATIVE_SDK_SCI_DEFAULT_INDEX],\n           r->vector600[KUI_NATIVE_SDK_SCI_VBR_INDEX])) {"),
 (GLUE, "Toy Commander's vector base handed to the stream for every title",
  "           r->vector600[KUI_NATIVE_SDK_SCI_VBR_INDEX],\n", "           UINT32_C(0x8c00f400),\n"),
 (GLUE, "no vector base handed to the stream",
  "           r->vector600[KUI_NATIVE_SDK_SCI_VBR_INDEX],\n", "           0u,\n"),
 (GLUE, "the resident's callback handed over for the title's default",
  "           r->vector600[KUI_NATIVE_SDK_SCI_DEFAULT_INDEX])) {",
  "           r->vector600[KUI_NATIVE_SDK_SCI_COOKIE_INDEX])) {"),
 (REPORT, "the report names Test 80",
  "KUI_TOY_WIRE_TIMER?81u:KUI_TOY_WIRE_QUERY?80u:", "KUI_TOY_WIRE_QUERY?80u:"),
]
# Test 80: the same for TOY_WIRE_QUERY.
# Why a window was given up for a command is said by another line there.
# Test 82: the installed worker, with the virtual VMU, in the Toy worker's
# place. The low residents and the auxiliary are Test 81's, and so is every
# entry above for them. Of the compiled code the list reaches, the change is
# in the cold stage's scan: another title is a source with the virtual VMU on
# or off, so the entry that made it one with the VMU on changes nothing there.
VMU_GONE = {"a source with the virtual VMU on"}
VMU_MUTATIONS = [
 (SCAN, "another title is a source with the virtual VMU off only",
  "#define toy_other_mode() true", "#define toy_other_mode() (native_runtime_mode()==KUI_VMU_NATIVE_MODE_READER_ONLY)"),
 (SCAN, "another title is a source with the virtual VMU on only",
  "#define toy_other_mode() true", "#define toy_other_mode() (native_runtime_mode()!=KUI_VMU_NATIVE_MODE_READER_ONLY)"),
 (SCAN, "Toy Commander a source in the module that has the installed worker",
  "#define toy_own_source() false", "#define toy_own_source() true"),
]
QUERY_GONE = {"a window given up for a command counted as given up for a read"}
QUERY_MUTATIONS = [
 (AHEAD, "a command that stops the drive leaves the window",
  "    if(!(asks[command>>5]&bit))return true;", "    if(!(asks[command>>5]&bit))return false;"),
 (AHEAD, "a command that only asks gives the window up",
  "    if(!(asks[command>>5]&bit))return true;", "    return true;"),
 (AHEAD, "a number no command has leaves the window",
  "    if(command>=64u)return true;", "    if(command>=64u)return false;"),
 (AHEAD, "the subcode is not among the commands that ask",
  "        UINT32_C(1)<<(KUI_RETAIL_GD_GETSCD-32u)|UINT32_C(1)<<(KUI_RETAIL_GD_REQ_STAT-32u)|",
  "        UINT32_C(1)<<(KUI_RETAIL_GD_REQ_STAT-32u)|"),
 (AHEAD, "the drive's status is not among the commands that ask",
  "        UINT32_C(1)<<(KUI_RETAIL_GD_GETSCD-32u)|UINT32_C(1)<<(KUI_RETAIL_GD_REQ_STAT-32u)|",
  "        UINT32_C(1)<<(KUI_RETAIL_GD_GETSCD-32u)|"),
 (AHEAD, "the drive's version is not among the commands that ask",
  "            UINT32_C(1)<<(KUI_RETAIL_GD_GET_VERS-32u)};", "            0u};"),
 (AHEAD, "the first table of contents is not among the commands that ask",
  "        UINT32_C(1)<<KUI_RETAIL_GD_GETTOC|UINT32_C(1)<<KUI_GD_GETTOC2|UINT32_C(1)<<KUI_GD_NOP|",
  "        UINT32_C(1)<<KUI_GD_GETTOC2|UINT32_C(1)<<KUI_GD_NOP|"),
 (AHEAD, "the second table of contents is not among the commands that ask",
  "        UINT32_C(1)<<KUI_RETAIL_GD_GETTOC|UINT32_C(1)<<KUI_GD_GETTOC2|UINT32_C(1)<<KUI_GD_NOP|",
  "        UINT32_C(1)<<KUI_RETAIL_GD_GETTOC|UINT32_C(1)<<KUI_GD_NOP|"),
 (AHEAD, "the command that does nothing is not among the commands that ask",
  "        UINT32_C(1)<<KUI_RETAIL_GD_GETTOC|UINT32_C(1)<<KUI_GD_GETTOC2|UINT32_C(1)<<KUI_GD_NOP|",
  "        UINT32_C(1)<<KUI_RETAIL_GD_GETTOC|UINT32_C(1)<<KUI_GD_GETTOC2|"),
 (AHEAD, "the drive's mode is not among the commands that ask",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE,", "            0u,"),
 (AHEAD, "the command that stops the drive is among those that ask",
  "            UINT32_C(1)<<(KUI_RETAIL_GD_GET_VERS-32u)};",
  "            UINT32_C(1)<<(KUI_RETAIL_GD_GET_VERS-32u)|UINT32_C(1)<<(KUI_GD_STOP-32u)};"),
 (AHEAD, "a seek is among the commands that ask",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE,",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE|UINT32_C(1)<<KUI_RETAIL_GD_SEEK,"),
 (AHEAD, "the INIT command is among the commands that ask",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE,",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE|UINT32_C(1)<<KUI_GD_COMMAND_INIT,"),
 (AHEAD, "setting the drive's mode is among the commands that ask",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE,",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE|UINT32_C(1)<<KUI_RETAIL_GD_SET_MODE,"),
 (AHEAD, "playing audio is among the commands that ask",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE,",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE|UINT32_C(1)<<KUI_RETAIL_GD_PLAY,"),
 (AHEAD, "playing audio by the second command is among the commands that ask",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE,",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE|UINT32_C(1)<<KUI_RETAIL_GD_PLAY2,"),
 (AHEAD, "pausing the audio is among the commands that ask",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE,",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE|UINT32_C(1)<<KUI_RETAIL_GD_PAUSE,"),
 (AHEAD, "releasing the audio's pause is among the commands that ask",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE,",
  "            UINT32_C(1)<<KUI_RETAIL_GD_REQ_MODE|UINT32_C(1)<<KUI_RETAIL_GD_RELEASE,"),
 (AHEAD, "the table's last place leaves the window",
  "    if(command>=64u)return true;", "    if(command>=63u)return false;\n    if(command>=64u)return true;"),
 (AHEAD, "a command that only asks ends the stream where an interrupt visit meets it",
  "        s->command!=KUI_GD_DMAREAD && toy_ahead_foreign(s);",
  "        s->command!=KUI_GD_DMAREAD && (toy_ahead_foreign(s) || r->engine.in_irq);"),
 (AHEAD, "a command the window stood through counted with every visit",
  "    if(k->query_token!=s->token) {", "    if(true) {"),
 (AHEAD, "commands the window stood through not counted",
  "        ++k->report.queries;\n", ""),
 (AHEAD, "the token of a command the window stood through not kept",
  "        k->query_token=s->token;\n", ""),
 (AHEAD, "commands a window met not noted",
  "    k->report.command_seen[command>>5]|=bit;\n", ""),
 (AHEAD, "a command noted under another number's bit",
  "    const uint32_t bit=UINT32_C(1)<<(command&31u);", "    const uint32_t bit=UINT32_C(1)<<(command&15u);"),
 (AHEAD, "a command from 32 on noted in the first word",
  "    k->report.command_seen[command>>5]|=bit;", "    k->report.command_seen[0]|=bit;"),
 (AHEAD, "the rule for commands that ask not applied",
  "    if(A.variant && (A.error || idle || foreign ||",
  "    if(A.variant && (A.error || idle || (s->command && s->command!=KUI_GD_PIOREAD && s->command!=KUI_GD_DMAREAD) ||"),
 (AHEAD, "no command gives a window up",
  "    if(A.variant && (A.error || idle || foreign ||", "    if(A.variant && (A.error || idle ||"),
 (AHEAD, "a window given up for a command counted as for a read elsewhere",
  "            foreign?KUI_TOY_WIRE_DROP_COMMAND:", "            foreign?KUI_TOY_WIRE_DROP_OTHER:"),
 (AHEAD, "a command met without a window counted",
  "    const bool foreign=A.variant && s->command && s->command!=KUI_GD_PIOREAD &&",
  "    const bool foreign=s->command && s->command!=KUI_GD_PIOREAD &&"),
 (AHEAD, "a read by programmed transfer taken for a command",
  "    const bool foreign=A.variant && s->command && s->command!=KUI_GD_PIOREAD &&",
  "    const bool foreign=A.variant && s->command &&"),
 (AHEAD, "a read by DMA taken for a command",
  "        s->command!=KUI_GD_DMAREAD && toy_ahead_foreign(s);", "        toy_ahead_foreign(s);"),
 # The worker's report.
 (REPORT, "the commands the window stood through and those it met exchanged",
  "        (uint32_t[]){w->queries,w->command_seen[0],w->command_seen[1]},3u);",
  "        (uint32_t[]){w->command_seen[0],w->queries,w->command_seen[1]},3u);"),
 (REPORT, "the commands from 32 on left out of the row",
  "        (uint32_t[]){w->queries,w->command_seen[0],w->command_seen[1]},3u);",
  "        (uint32_t[]){w->queries,w->command_seen[0],w->command_seen[1]},2u);"),
 (REPORT, "the report names Test 79",
  "KUI_TOY_WIRE_QUERY?80u:KUI_TOY_WIRE_TITLES?79u:", "KUI_TOY_WIRE_TITLES?79u:"),
 # The report's own: the longest visits, and no movie rows for another title.
 (GLUE, "the longest pump not kept",
  "    if(spent>k->report.visit_longest[who])k->report.visit_longest[who]=spent;\n", ""),
 (GLUE, "the last pump kept for the longest",
  "    if(spent>k->report.visit_longest[who])k->report.visit_longest[who]=spent;",
  "    k->report.visit_longest[who]=spent;"),
 (GLUE, "the shortest pump kept for the longest",
  "    if(spent>k->report.visit_longest[who])k->report.visit_longest[who]=spent;",
  "    if(spent<k->report.visit_longest[who] || !k->report.visit_longest[who])k->report.visit_longest[who]=spent;"),
 (GLUE, "the longest pump kept under one caller",
  "    if(spent>k->report.visit_longest[who])k->report.visit_longest[who]=spent;",
  "    if(spent>k->report.visit_longest[0])k->report.visit_longest[0]=spent;"),
 (AUX, "the longest delivery visit not kept",
  "        if(elapsed>w->deliver_longest)w->deliver_longest=elapsed;\n", ""),
 (AUX, "the last delivery visit kept for the longest",
  "        if(elapsed>w->deliver_longest)w->deliver_longest=elapsed;", "        w->deliver_longest=elapsed;"),
 (REPORT, "the movie player's rows shown for another title",
  "    const bool movies=ra->demand.owner_verified!=0u;", "    const bool movies=true;"),
 (REPORT, "the movie player's rows left out for Toy Commander",
  "    const bool movies=ra->demand.owner_verified!=0u;", "    const bool movies=false;"),
 (REPORT, "the first movie's player shown for another title",
  "#if KUI_TOY_WIRE_QUERY\n    if(movies)\n#endif\n    toy_report_short(at,end,\"BP ON OT OC OI SN ST\",",
  "    toy_report_short(at,end,\"BP ON OT OC OI SN ST\","),
 (REPORT, "the longest visits under the wrong callers",
  "        (uint32_t[]){w->visit_longest[0],w->visit_longest[1],w->visit_longest[2],w->deliver_longest},4u);",
  "        (uint32_t[]){w->visit_longest[1],w->visit_longest[0],w->visit_longest[2],w->deliver_longest},4u);"),
 (REPORT, "the longest delivery visit left out of its row",
  "        (uint32_t[]){w->visit_longest[0],w->visit_longest[1],w->visit_longest[2],w->deliver_longest},4u);",
  "        (uint32_t[]){w->visit_longest[0],w->visit_longest[1],w->visit_longest[2],w->deliver_longest},3u);"),
]
ANY_GONE = {"course pieces not counted from the movie's start", "course not held to its last piece",
            "the copying out not timed", "the copying out timed twice over",
            "a waited request gives the window up all the same",
            "a read over the track's end counted as one the game waited for",
            "the other windows' sectors counted as a movie's", "a movie's sectors counted with the other windows'",
            "a read elsewhere served from the window", "a read the window may not serve keeps the window",
            "a read beyond the window's end waits for it", "a read to the window's last sector given up for",
            "a window given up for a command counted as given up for a read",
            "a window in error counted as one whose request did not complete",
            "a window whose request did not complete counted as given up for a read",
            "a window given up for a waited request counted as given up for another read",
            "a window given up for a read counted as given up for a waited request",
            # The course by piece and the player's buffer behind it. Test 78 still compiles
            # these lines, but every one of them lies behind toy_wire_course(), which in
            # Test 78 names no piece: nothing they compute is kept, printed or checked.
            # (Found by the list's first whole run under Test 79: ten entries not caught.)
            "interrupt and game time swapped in the course",
            "the buffer's free space not the most", "a buffer without capacity taken",
            "more in the buffer than it holds taken", "a pointer outside the game's memory followed",
            "the wire's standstill placed in no piece", "the wire's standstill counted again at every visit",
            "the wire's standstill before the movie placed in its first piece",
            "the buffer looked at in a movie's first call", "the buffer not looked at for a frame skipped"}
ANY_MUTATIONS = [
 # After the review: what a waiting request asks of the wire.
 (GLUE, "a request in slices asks the wire for the whole of itself",
  "    const uint32_t owed=demand?s->count-r->engine.cursor.done:0u;", "    const uint32_t owed=demand?s->count:0u;"),
 # The same defects as the entries of ANY_GONE, in the lines Test 78 compiles.
 # (The course by piece has none: it is not kept.)
 (AHEAD, "the copying out not timed",
  "    w->publish_ticks+=publish_tick-toy_wire_phase();", "    (void)publish_tick;"),
 (AHEAD, "the copying out timed twice over",
  "    w->publish_ticks+=publish_tick-toy_wire_phase();", "    w->publish_ticks+=2u*(publish_tick-toy_wire_phase());"),
 (AHEAD, "a waited request gives the window up all the same",
  "         (A.variant && at==A.first && !A.error && toy_wire_stay(s->token)))", "         false)"),
 (AHEAD, "a read over the track's end counted as one the game waited for",
  "            wait && !kick && !warm && !beyond?KUI_TOY_WIRE_DROP_WAITING:",
  "            wait && !kick && !warm?KUI_TOY_WIRE_DROP_WAITING:"),
 (AHEAD, "a window in error counted as one whose request did not complete",
  "            A.error?KUI_TOY_WIRE_DROP_ERROR:idle?", "            A.error?KUI_TOY_WIRE_DROP_IDLE:idle?"),
 (AHEAD, "a window whose request did not complete counted as given up for a read",
  "ERROR:idle?KUI_TOY_WIRE_DROP_IDLE:", "ERROR:idle?KUI_TOY_WIRE_DROP_OTHER:"),
 (AHEAD, "a window given up for a waited request counted as given up for another read",
  "!beyond?KUI_TOY_WIRE_DROP_WAITING:", "!beyond?KUI_TOY_WIRE_DROP_OTHER:"),
 (AHEAD, "a window given up for a read counted as given up for a waited request",
  "            KUI_TOY_WIRE_DROP_OTHER;", "            KUI_TOY_WIRE_DROP_WAITING;"),
 (AHEAD, "the other windows' sectors counted as a movie's",
  "        if(A.variant==AHEAD_OTHER)w->other_sectors+=give;", "        if(false)w->other_sectors+=give;"),
 (AHEAD, "a movie's sectors counted with the other windows'",
  "        if(A.variant==AHEAD_OTHER)w->other_sectors+=give;", "        if(true)w->other_sectors+=give;"),
 (AHEAD, "a read elsewhere served from the window",
  "       (demand && (!selected || at!=A.first || beyond)))) {", "       (demand && (!selected || beyond)))) {"),
 (AHEAD, "a read the window may not serve keeps the window",
  "       (demand && (!selected || at!=A.first || beyond)))) {", "       (demand && (at!=A.first || beyond)))) {"),
 (AHEAD, "a read beyond the window's end waits for it",
  "    const bool beyond=left>A.cursor.lba+A.cursor.count-A.first;", "    const bool beyond=false;"),
 (AHEAD, "a read to the window's last sector given up for",
  "    const bool beyond=left>A.cursor.lba+A.cursor.count-A.first;",
  "    const bool beyond=left>=A.cursor.lba+A.cursor.count-A.first;"),
 (AHEAD, "a window given up for a command counted as given up for a read",
  "                s->command!=KUI_GD_DMAREAD?KUI_TOY_WIRE_DROP_COMMAND:",
  "                s->command!=KUI_GD_DMAREAD?KUI_TOY_WIRE_DROP_OTHER:"),
 # The change itself.
 (AHEAD, "a large request waits for all of itself in the window",
  "        if(!large)return false;\n        give=have;", "        return false;"),
 (AHEAD, "a small request handed over in pieces",
  "        if(!large)return false;\n        give=have;", "        give=have;"),
 (AHEAD, "a slice of any length",
  "    if(large && give>AHEAD_SLICE)give=AHEAD_SLICE;", "    (void)large;"),
 (AHEAD, "every slice written at the request's start",
  "        e->cursor.write(e->cursor.context,(had+i)*KUI_GAME_DATA_BYTES,",
  "        e->cursor.write(e->cursor.context,i*KUI_GAME_DATA_BYTES,"),
 (AHEAD, "a slice not counted in the request's cursor",
  "        e->cursor.done=had+give;", "        e->cursor.done=give;"),
 (AHEAD, "a request complete with its first slice",
  "        if(e->cursor.done<s->count)return false;\n", ""),
 (AHEAD, "a large request not counted",
  "            ++w->large_requests;\n", ""),
 (AHEAD, "a large request's last slice counted for its sectors",
  "            w->large_sectors+=s->count;", "            w->large_sectors+=give;"),
 (AHEAD, "a request of sixty sectors counted as large",
  "    const bool large=s->count>AHEAD_REQUEST_MAX;", "    const bool large=s->count>=AHEAD_REQUEST_MAX;"),
 (AHEAD, "a returned request not counted",
  "    ++toy_wire_keep()->report.large_returned;\n", ""),
 (AHEAD, "a returned request read one sector short",
  "    if(kui_retail_cursor_begin(&e->cursor,e->manifest,s->lba,s->count,\n           KUI_GAME_SECTOR_MODE1,write,context)",
  "    if(kui_retail_cursor_begin(&e->cursor,e->manifest,s->lba,s->count-1u,\n           KUI_GAME_SECTOR_MODE1,write,context)"),
 (AHEAD, "a returned request read on from where the window stopped",
  "    if(kui_retail_cursor_begin(&e->cursor,e->manifest,s->lba,s->count,\n           KUI_GAME_SECTOR_MODE1,write,context)",
  "    if(kui_retail_cursor_begin(&e->cursor,e->manifest,s->lba+e->cursor.done,s->count-e->cursor.done,\n           KUI_GAME_SECTOR_MODE1,write,context)"),
 (AHEAD, "a request the window began goes back with its cursor as it stood",
  "    if(toy_ahead_clear(r)) {\n        if(begun)toy_ahead_restart(r);\n        return false;\n    }",
  "    if(toy_ahead_clear(r)) {\n        (void)begun;\n        return false;\n    }"),
 (AHEAD, "the same where the stop command had failed",
  "#if AHEAD_ANY\n            if(begun)toy_ahead_restart(r);\n#endif\n            return false;",
  "            return false;"),
 (AHEAD, "a request with nothing delivered begun again all the same",
  "    const bool begun=A.variant && e->active && e->cursor.done &&\n",
  "    const bool begun=A.variant && e->active &&\n"),
 (AHEAD, "the game told of a slice takes the request from the window",
  "        s->completed_bytes<=had*KUI_GAME_DATA_BYTES &&", "        !s->completed_bytes &&"),
 (AHEAD, "a request the window has begun is no longer its own",
  "        (!had || (left && s->count>AHEAD_REQUEST_MAX && A.variant && at==A.first)) &&", "        !had &&"),
 (AHEAD, "the window's place taken by the request's first sector",
  "    const uint32_t at=s->lba+had,left=s->count-had;", "    const uint32_t at=s->lba,left=s->count-had;"),
 (AHEAD, "what is owed taken for the whole request",
  "    const uint32_t at=s->lba+had,left=s->count-had;", "    const uint32_t at=s->lba+had,left=s->count;"),
]
if WORDS == "1":
    MUTATIONS += WORDS_MUTATIONS
if TICK == "1" or CACHED == "1":
    MUTATIONS += MEASURE_MUTATIONS
if TICK == "1":
    MUTATIONS += TICK_MUTATIONS
if CACHED == "1":
    MUTATIONS += CACHED_MUTATIONS
if PACE == "1":
    MUTATIONS = [m for m in MUTATIONS if m[1] not in NOTES] + PACE_MUTATIONS
    MUTATIONS += IDLE_MUTATIONS if IDLE == "1" else PACE_ONLY_MUTATIONS
if IDLE == "1":
    MUTATIONS = [m for m in MUTATIONS if m[1] not in RESTARTS]
if LEAN == "1":
    MUTATIONS = [m for m in MUTATIONS if m[1] not in LEAN_GONE - (FLUID_BACK if FLUID == "1" else set())] + LEAN_MUTATIONS
    for part, mutations in (("OPEN", OPEN_MUTATIONS), ("CLEAN", CLEAN_MUTATIONS), ("MSB", MSB_MUTATIONS),
                            ("QUICK", QUICK_MUTATIONS)):
        # A part left out of the build under test is left out here too.
        if os.environ.get(f"TOY_WIRE_{part}", "1") == "1":
            MUTATIONS += mutations
            if part == "QUICK":
                MUTATIONS = [m for m in MUTATIONS if m[1] not in QUICK_GONE]
        else:
            SWITCHES.append(f"TOY_WIRE_{part}=0")
            DEFINES.append(f"-DKUI_TOY_WIRE_{part}=0")
if STEADY == "1":
    MUTATIONS = [m for m in MUTATIONS if m[1] not in STEADY_GONE] + STEADY_MUTATIONS
    for part, mutations in (("STAY", STAY_MUTATIONS), ("LATER", LATER_MUTATIONS), ("RING", RING_MUTATIONS)):
        # Test 76 leaves LATER out unless a build asks for it.
        if os.environ.get(f"TOY_WIRE_{part}", "0" if part == "LATER" and FLUID == "1" else "1") == "1":
            MUTATIONS += mutations
            if part == "LATER":
                MUTATIONS = [m for m in MUTATIONS if m[1] not in LATER_GONE]
        else:
            SWITCHES.append(f"TOY_WIRE_{part}=0")
            DEFINES.append(f"-DKUI_TOY_WIRE_{part}=0")
if FLUID == "1":
    MUTATIONS = [m for m in MUTATIONS if m[1] not in FLUID_GONE] + FLUID_MUTATIONS
    # The two about a block's kind need a build that names kinds.
    MUTATIONS += [m for m in CORNER_MUTATIONS if os.environ.get("TOY_WIRE_CLEAN", "1") == "1" or "KUI_WIRE_" not in m[2] and "rebuilt_at" not in m[2]]
    # HOT changes which address the linked module uses for the window's
    # state and nothing a host build can see: tests/test_toy_wire_linked_hot.py
    # reads the linked module for it, and fails either way round.
    for part, mutations in (("QUIT", QUIT_MUTATIONS), ("HOT", []), ("COPY", COPY_MUTATIONS), ("GAP", GAP_MUTATIONS),
                            ("APART", APART_MUTATIONS)):
        # GAP reads as RING reads: a build without RING has no GAP either.
        # Test 77 leaves it out unless it is asked for.
        if os.environ.get(f"TOY_WIRE_{part}", ("0" if SEQ == "1" else os.environ.get("TOY_WIRE_RING", "1"))
                          if part == "GAP" else "1") == "1":
            MUTATIONS += mutations
            if part == "QUIT":
                # With the channel taken off, the old wait's own mutation is this part's last.
                MUTATIONS = [m for m in MUTATIONS if m[1] != "stop does not wait for a whole byte"]
        else:
            SWITCHES.append(f"TOY_WIRE_{part}=0")
            DEFINES.append(f"-DKUI_TOY_WIRE_{part}=0")
if SEQ == "1" and os.environ.get("TOY_WIRE_GAP", "0") == "1":
    # A Test 77 build that asks for GAP has to say so: it is out by default there.
    SWITCHES.append("TOY_WIRE_GAP=1")
    DEFINES.append("-DKUI_TOY_WIRE_GAP=1")
if SEQ == "1":
    SWITCHES.append("TOY_WIRE_SEQ=1")
    DEFINES.append("-DKUI_TOY_WIRE_SEQ=1")
    # Those of its mutations that take the place of STAY's and QUICK's go
    # with those parts.
    MUTATIONS = [m for m in MUTATIONS if m[1] not in SEQ_GONE] + [
        m for m in SEQ_MUTATIONS
        if not (m[1].startswith("the short way") and os.environ.get("TOY_WIRE_QUICK", "1") != "1")
        and not (m[1].startswith("a waited request") and os.environ.get("TOY_WIRE_STAY", "1") != "1")]
if ANY == "1":
    SWITCHES.append("TOY_WIRE_ANY=1")
    DEFINES.append("-DKUI_TOY_WIRE_ANY=1")
    MUTATIONS = [m for m in MUTATIONS if m[1] not in ANY_GONE] + ANY_MUTATIONS
if TITLES == "1":
    SWITCHES.append("TOY_WIRE_TITLES=1")
    DEFINES.append("-DKUI_TOY_WIRE_TITLES=1")
    MUTATIONS = [m for m in MUTATIONS if m[1] not in TITLES_GONE] + TITLES_MUTATIONS
if QUERY == "1":
    SWITCHES.append("TOY_WIRE_QUERY=1")
    DEFINES.append("-DKUI_TOY_WIRE_QUERY=1")
    MUTATIONS = [m for m in MUTATIONS if m[1] not in QUERY_GONE] + QUERY_MUTATIONS
if TIMER == "1":
    SWITCHES.append("TOY_WIRE_TIMER=1")
    DEFINES.append("-DKUI_TOY_WIRE_TIMER=1")
    MUTATIONS = [m for m in MUTATIONS if m[1] not in TIMER_GONE] + TIMER_MUTATIONS
if VMU == "1":
    SWITCHES.append("TOY_WIRE_VMU=1")
    DEFINES.append("-DKUI_TOY_WIRE_VMU=1")
    MUTATIONS = [m for m in MUTATIONS if m[1] not in VMU_GONE] + VMU_MUTATIONS
# Test 104 (WHOSE): whose the stream's timer is. Each comparison of a look,
# each row's writes and the order of a look's reads, by the scenarios of
# whose_rule() in tests/test_toy_wire_stream.c and the earlier timer
# scenarios run with the rule.
WHOSE_MUTATIONS = [
 (STREAM, "a look reads the control before the count",
  "    const uint32_t start = rd8(TSTR), reload = rd32(reg), count = rd32(reg + 4u), control = rd16(reg + 8u);",
  "    const uint32_t start = rd8(TSTR), reload = rd32(reg), control = rd16(reg + 8u), count = rd32(reg + 4u);"),
 (STREAM, "a look reads the entry of a table the title has left",
  "    const uint32_t entry = moved ? w->timer_callback : word_read(w->timer_slot);",
  "    const uint32_t entry = word_read(w->timer_slot);"),
 (STREAM, "the vector base is not asked again",
  "    const bool moved = vector_base() != w->timer_vbr;", "    const bool moved = false;"),
 (STREAM, "under a wait any control is taken for the stream's",
  "        ours = !((control ^ armed) & 0xfeffu);", "        ours = true;"),
 (STREAM, "the stream's control is a constant, not what read back",
  "        ours = !((control ^ armed) & 0xfeffu);", "        ours = control == 0x0022u || control == 0x0122u;"),
 (STREAM, "the stream's control must not show the flag",
  "        ours = !((control ^ armed) & 0xfeffu);", "        ours = !((control ^ armed) & 0xffffu);"),
 (STREAM, "a timer stopped under a wait is taken for armed",
  "        const bool whole = ours && runs && reload == ONES;", "        const bool whole = ours && reload == ONES;"),
 (STREAM, "a reload of the title's under a wait is not seen",
  "        const bool whole = ours && runs && reload == ONES;", "        const bool whole = ours && runs;"),
 (STREAM, "a set flag does not make the count the stream's",
  "        mine = flag || count <= w->wait_ticks || (how == ENTERED && whole);",
  "        mine = count <= w->wait_ticks || (how == ENTERED && whole);"),
 (STREAM, "any count under a wait is the stream's",
  "        mine = flag || count <= w->wait_ticks || (how == ENTERED && whole);", "        mine = true;"),
 (STREAM, "the callback's event does not stand for the flag",
  "        mine = flag || count <= w->wait_ticks || (how == ENTERED && whole);",
  "        mine = flag || count <= w->wait_ticks;"),
 (STREAM, "the callback's event waves a reload of the title's through",
  "        mine = flag || count <= w->wait_ticks || (how == ENTERED && whole);",
  "        mine = flag || count <= w->wait_ticks || how == ENTERED;"),
 (STREAM, "a count of the title's under a wait is not seen",
  "        sound = whole && mine;", "        sound = whole;"),
 (STREAM, "outside a wait a running timer is taken for the stream's",
  "        sound = !runs && reload == w->timer_left[0] &&", "        sound = reload == w->timer_left[0] &&"),
 (STREAM, "outside a wait the reload is not compared",
  "        sound = !runs && reload == w->timer_left[0] &&", "        sound = !runs &&"),
 (STREAM, "outside a wait the count is not compared",
  " count == w->timer_left[1] && control == w->timer_left[2];", " control == w->timer_left[2];"),
 (STREAM, "outside a wait the control is not compared",
  " count == w->timer_left[1] && control == w->timer_left[2];", " count == w->timer_left[1];"),
 (STREAM, "outside a wait the count is compared with what was found, not with what read back",
  " count == w->timer_left[1] && control == w->timer_left[2];", " count == w->timer_saved[1] && control == w->timer_left[2];"),
 (STREAM, "outside a wait the control is compared with what was found, not with what read back",
  " count == w->timer_left[1] && control == w->timer_left[2];", " count == w->timer_left[1] && control == w->timer_saved[2];"),
 (STREAM, "a running timer is recorded as a changed one",
  "        reason = runs ? KUI_WIRE_LOST_RUNNING : KUI_WIRE_LOST_CHANGED;", "        reason = KUI_WIRE_LOST_CHANGED;"),
 (STREAM, "a control of the title's is recorded as the stream's",
  "        reason = ours ? KUI_WIRE_LOST_PARTLY : KUI_WIRE_LOST_CONTROL;", "        reason = KUI_WIRE_LOST_PARTLY;"),
 (STREAM, "a handler of the title's in the entry is not seen",
  "    else if(entry != w->timer_callback && entry != w->timer_default) reason = KUI_WIRE_LOST_HANDLER;\n", ""),
 (STREAM, "a table set up anew is not seen",
  "    else if(sound) reason = entry == w->timer_default ? KUI_WIRE_LOST_TABLE : 0u;", "    else if(sound) reason = 0u;"),
 (STREAM, "a moved base is recorded by the registers",
  "    if(moved) reason = KUI_WIRE_LOST_BASE;\n    else if(entry", "    if(moved) {}\n    else if(entry"),
 (STREAM, "a set flag does not end the wait",
  "        if(flag || how == ENTERED || how == ENDING) over = true;", "        if(how == ENTERED || how == ENDING) over = true;"),
 (STREAM, "the callback's event does not end the wait",
  "        if(flag || how == ENTERED || how == ENDING) over = true;", "        if(flag || how == ENDING) over = true;"),
 (STREAM, "a stream ended under an armed wait leaves its timer armed",
  "        if(flag || how == ENTERED || how == ENDING) over = true;", "        if(flag || how == ENTERED) over = true;"),
 (STREAM, "the priority the SDK cleared does not come back",
  "            if(!((rd16(IPRA) >> w->timer_shift) & 15u)) wr16(IPRA, rd16(IPRA) | 1u << w->timer_shift);\n            if(wire_clock_twice(w)) {",
  "            if(wire_clock_twice(w)) {"),
 (STREAM, "the clock does not end an armed wait",
  "            if(wire_clock_twice(w)) {", "            if(false) {"),
 (STREAM, "a wait the clock ended is not counted",
  "                if((t->state >> 24 & 15u) != 15u) t->state += UINT32_C(1) << 24;\n", ""),
 (STREAM, "the clock ends an armed wait after its length, not twice it",
  "        w->wait_tick - rd32(TCNT0) >= 2u * w->wait_ticks;", "        w->wait_tick - rd32(TCNT0) >= w->wait_ticks;"),
 (STREAM, "the clock is believed off its profile",
  "    return kui_toy_pilot_clock_profile(rd16(FRQCR), rd32(TCOR0), rd16(TCOR0 + 8u), rd8(TSTR)) &&\n        w->wait_tick",
  "    return w->wait_tick"),
 (STREAM, "a wait the clock has ended is not overdue",
  "        return w->mode ? (rd16(w->timer_reg + 8u) & UNF) != 0u || wire_clock_twice(w) : wire_waited(w);",
  "        return w->mode ? (rd16(w->timer_reg + 8u) & UNF) != 0u : wire_waited(w);"),
 (STREAM, "a wait whose timer ran out is not overdue",
  "        return w->mode ? (rd16(w->timer_reg + 8u) & UNF) != 0u || wire_clock_twice(w) : wire_waited(w);",
  "        return w->mode ? wire_clock_twice(w) : wire_waited(w);"),
 (STREAM, "the put-back writes over a control of the title's",
  "    if(ours && reason != KUI_WIRE_LOST_HANDLER && (reason || over)) {",
  "    if(armed && reason != KUI_WIRE_LOST_HANDLER && (reason || over)) {"),
 (STREAM, "the put-back writes a timer the title took by a handler",
  "    if(ours && reason != KUI_WIRE_LOST_HANDLER && (reason || over)) {", "    if(ours && (reason || over)) {"),
 (STREAM, "a timer let go under a wait is not put back",
  "    if(ours && reason != KUI_WIRE_LOST_HANDLER && (reason || over)) {",
  "    if(ours && reason != KUI_WIRE_LOST_HANDLER && over) {"),
 (STREAM, "the put-back stops a timer that does not run",
  "        if(runs) wr8(TSTR, start & ~bit);\n        wr16(reg + 8u, w->timer_saved[2]);",
  "        wr8(TSTR, start & ~bit);\n        wr16(reg + 8u, w->timer_saved[2]);"),
 (STREAM, "the put-back does not stop the timer",
  "        if(runs) wr8(TSTR, start & ~bit);\n        wr16(reg + 8u, w->timer_saved[2]);",
  "        wr16(reg + 8u, w->timer_saved[2]);"),
 (STREAM, "the put-back leaves the stream's control without its interrupt, not the control found",
  "        wr16(reg + 8u, w->timer_saved[2]);\n        (void)rd16(reg + 8u);",
  "        wr16(reg + 8u, 0x0002u);\n        (void)rd16(reg + 8u);"),
 (STREAM, "the put-back writes the reload before the control",
  "        wr16(reg + 8u, w->timer_saved[2]);\n        (void)rd16(reg + 8u);\n        if(reload == ONES) wr32(reg, w->timer_saved[0]);",
  "        if(reload == ONES) wr32(reg, w->timer_saved[0]);\n        wr16(reg + 8u, w->timer_saved[2]);\n        (void)rd16(reg + 8u);"),
 (STREAM, "the put-back writes over a reload of the title's",
  "        if(reload == ONES) wr32(reg, w->timer_saved[0]);", "        wr32(reg, w->timer_saved[0]);"),
 (STREAM, "the put-back does not write the reload back",
  "        if(reload == ONES) wr32(reg, w->timer_saved[0]);\n", ""),
 (STREAM, "the put-back writes over a count of the title's",
  "        if(mine) wr32(reg + 4u, w->timer_saved[1]);\n        else if(runs) wr8(TSTR, start);",
  "        wr32(reg + 4u, w->timer_saved[1]);"),
 (STREAM, "the put-back does not write the count back",
  "        if(mine) wr32(reg + 4u, w->timer_saved[1]);\n        else if(runs) wr8(TSTR, start);",
  "        if(!mine && runs) wr8(TSTR, start);"),
 (STREAM, "a timer the title started with its own count is left stopped",
  "        if(mine) wr32(reg + 4u, w->timer_saved[1]);\n        else if(runs) wr8(TSTR, start);",
  "        if(mine) wr32(reg + 4u, w->timer_saved[1]);"),
 (STREAM, "a timer the title stopped with its own count is started",
  "        else if(runs) wr8(TSTR, start);", "        else wr8(TSTR, start | bit);"),
 (STREAM, "a stream's end does not give the entry and the priority back",
  "    if(reason || how == ENDING) {\n        /* The entry and the priority go back", "    if(reason) {\n        /* The entry and the priority go back"),
 (STREAM, "the priority is taken from a title that took the timer by a handler",
  "        if(reason != KUI_WIRE_LOST_HANDLER) {\n            if(((rd16(IPRA)", "        if(true) {\n            if(((rd16(IPRA)"),
 (STREAM, "a priority of the title's own is taken away",
  "            if(((rd16(IPRA) >> w->timer_shift) & 15u) == 1u) wr16(IPRA, rd16(IPRA) & ~(1u << w->timer_shift));\n            if(word_read",
  "            if(((rd16(IPRA) >> w->timer_shift) & 15u) != 0u) wr16(IPRA, rd16(IPRA) & ~(15u << w->timer_shift));\n            if(word_read"),
 (STREAM, "the stream's priority is not given back",
  "            if(((rd16(IPRA) >> w->timer_shift) & 15u) == 1u) wr16(IPRA, rd16(IPRA) & ~(1u << w->timer_shift));\n            if(word_read",
  "            if(word_read"),
 (STREAM, "an entry that is not the stream's is written",
  "            if(word_read(w->timer_slot) == w->timer_callback) word_publish(w->timer_slot, w->timer_default);\n        }\n        if(reason) {",
  "            word_publish(w->timer_slot, w->timer_default);\n        }\n        if(reason) {"),
 (STREAM, "the stream's entry is not given back",
  "            if(word_read(w->timer_slot) == w->timer_callback) word_publish(w->timer_slot, w->timer_default);\n        }\n        if(reason) {",
  "        }\n        if(reason) {"),
 (STREAM, "the entry goes back before the priority",
  "            if(((rd16(IPRA) >> w->timer_shift) & 15u) == 1u) wr16(IPRA, rd16(IPRA) & ~(1u << w->timer_shift));\n            if(word_read(w->timer_slot) == w->timer_callback) word_publish(w->timer_slot, w->timer_default);\n        }\n        if(reason) {",
  "            if(word_read(w->timer_slot) == w->timer_callback) word_publish(w->timer_slot, w->timer_default);\n            if(((rd16(IPRA) >> w->timer_shift) & 15u) == 1u) wr16(IPRA, rd16(IPRA) & ~(1u << w->timer_shift));\n        }\n        if(reason) {"),
 (STREAM, "a later let-go writes over the first one's record",
  "            if(!(state & 0xf00u)) {\n                /* The first let-go", "            if(true) {\n                /* The first let-go"),
 (STREAM, "the record does not say that a wait stood armed",
  "                state |= reason << 8 | (w->mode | (armed ? 8u : 0u)) << 12;", "                state |= reason << 8 | w->mode << 12;"),
 (STREAM, "the record does not name the timer",
  "                state |= reason << 8 | (w->mode | (armed ? 8u : 0u)) << 12;", "                state |= reason << 8 | (armed ? 8u : 0u) << 12;"),
 (STREAM, "the record does not hold the control",
  "                t->lost[0] = start | control << 8;", "                t->lost[0] = start;"),
 (STREAM, "the record does not hold the reload",
  "                t->lost[1] = reload;\n", ""),
 (STREAM, "the record holds the reload for the count",
  "                t->lost[2] = count;", "                t->lost[2] = reload;"),
 (STREAM, "a let-go is not counted",
  "            if((state >> 16 & 0xffu) != 0xffu) state += UINT32_C(1) << 16;\n", ""),
 (STREAM, "a timer the title took by a handler, its registers as left, is taken again",
  "            if(reason == KUI_WIRE_LOST_HANDLER || !sound) state |= bit;", "            if(!sound) state |= bit;"),
 (STREAM, "a timer let go for a moved base or a table set up anew is not taken again",
  "            if(reason == KUI_WIRE_LOST_HANDLER || !sound) state |= bit;", "            state |= bit;"),
 (STREAM, "a timer with the title's hand on its registers is taken again",
  "            if(reason == KUI_WIRE_LOST_HANDLER || !sound) state |= bit;", "            if(reason == KUI_WIRE_LOST_HANDLER) state |= bit;"),
 (STREAM, "arming does not stop the timer first",
  "            wr8(TSTR, start & ~bit);\n            wr32(reg, ONES);", "            wr32(reg, ONES);"),
 (STREAM, "arming leaves the reload as found",
  "            wr32(reg, ONES);\n", ""),
 (STREAM, "a control that read back other than written is not marked",
  "            if(back != 0x0022u) t->first[0] |= KUI_WIRE_TIMERS_ARMED;\n", ""),
 (STREAM, "the stream's control is what was written, not what read back",
  "            w->timer_armed = back | ARMED;", "            w->timer_armed = 0x0022u | ARMED;"),
 (STREAM, "the callback outside a wait is not counted",
  "        else if((t->state >> 28) != 15u) t->state += UINT32_C(1) << 28;", ""),
 (STREAM, "the next look compares the count with what was written back, not with what read back",
  "    w->timer_left[1] = rd32(reg + 4u);", "    w->timer_left[1] = w->timer_saved[1];"),
 (STREAM, "the next look compares the control with what was written back, not with what read back",
  "    w->timer_left[2] = rd16(reg + 8u);", "    w->timer_left[2] = w->timer_saved[2];"),
 (STREAM, "a put-back that read back other than found is not marked",
  "        t->first[0] |= KUI_WIRE_TIMERS_PICTURE;", "        (void)0;"),
 (STREAM, "a flag gone with a wait cut short is marked as a register that read back wrong",
  "       ((w->timer_left[2] ^ w->timer_saved[2]) & 0xfeffu))", "       (w->timer_left[2] ^ w->timer_saved[2]))"),
 (STREAM, "a count that read back other than found is not looked at for the mark",
  "    if(w->timer_left[0] != w->timer_saved[0] || w->timer_left[1] != w->timer_saved[1] ||", "    if(w->timer_left[0] != w->timer_saved[0] ||"),
 (STREAM, "a timer in the title's use at a start is not remembered",
  "            t->state |= 1u << k;\n            continue;", "            continue;"),
 (STREAM, "a timer not to be taken again is taken where it looks free",
  "        if((t->state & (1u << k)) || w->mode) continue;", "        if(w->mode) continue;"),
 (STREAM, "the first timer chosen is replaced by the second",
  "        if((t->state & (1u << k)) || w->mode) continue;", "        if(t->state & (1u << k)) continue;"),
 (STREAM, "timers are judged at a vector base that is not the admitted one",
  "        if(!here) continue;\n#if KUI_TOY_WIRE_TIMER_ZERO\n",
  "        const uint32_t found = here ? word_read(slot) : fallback;\n        const bool untouched = found == fallback" + (" || !found" if ZERO else "") + ";\n#if 1\n#elif 0\n"),
 (STREAM, "a later start writes over the first start's record",
  "    if(!(t->first[0] & KUI_WIRE_TIMERS_FIRST)) {", "    if(true) {"),
 (STREAM, "the first start's record does not say whose the entries were",
  "        if(!untouched) first |= UINT32_C(1) << (23u + k);\n", ""),
 (STREAM, "the first start's record does not say the base was another",
  "    uint32_t first = running | levels << 8 | (here ? 0u : UINT32_C(1) << 26), controls = 0;",
  "    uint32_t first = running | levels << 8, controls = 0;"),
 (STREAM, "the first start's record lacks the priorities",
  "    uint32_t first = running | levels << 8 | (here ? 0u : UINT32_C(1) << 26), controls = 0;",
  "    uint32_t first = running | (here ? 0u : UINT32_C(1) << 26), controls = 0;"),
 (STREAM, "the first start's record lacks the controls",
  "        controls |= control << (16u * (k - 1u));\n", ""),
 (STREAM, "the first start's record does not say the reload was all ones",
  "            if(rd32(w->timer_reg) == ONES) first |= UINT32_C(1) << 27;\n", ""),
 (STREAM, "the first start's record does not say the count was all ones",
  "            if(rd32(w->timer_reg + 4u) == ONES) first |= UINT32_C(1) << 28;\n", ""),
 (STREAM, "a stream begun without a timer is not counted",
  "    const uint32_t half = w->mode ? 0u : 16u;", "    const uint32_t half = 0u;"),
 (STREAM, "a stream begun with a timer is not counted",
  "    const uint32_t half = w->mode ? 0u : 16u;", "    const uint32_t half = 16u;"),
 (STREAM, "no stream begun is counted",
  "    if((t->begun >> half & 0xffffu) != 0xffffu) t->begun += UINT32_C(1) << half;\n", ""),
 (STREAM, "a count of streams begun runs past 65,535 into its neighbour",
  "    if((t->begun >> half & 0xffffu) != 0xffffu) t->begun += UINT32_C(1) << half;", "    t->begun += UINT32_C(1) << half;"),
 (STREAM, "the timers a stream has had are not recorded",
  "    t->state |= UINT32_C(16) << w->mode;\n", ""),
 (STREAM, "a stream's start stops its timer and writes its control, as before the rule",
  "    word_publish(w->timer_slot, w->timer_callback);\n    wr16(IPRA, rd16(IPRA) | 1u << w->timer_shift);",
  "    word_publish(w->timer_slot, w->timer_callback);\n    timer_cancel(w);\n    wr16(IPRA, rd16(IPRA) | 1u << w->timer_shift);"),
 (STREAM, "the first look compares with nothing: what was found is not kept as the picture",
  "    for(unsigned i = 0; i < 2u; ++i) w->timer_saved[i] = w->timer_left[i] = rd32(w->timer_reg + 4u * i);",
  "    for(unsigned i = 0; i < 2u; ++i) w->timer_saved[i] = rd32(w->timer_reg + 4u * i);"),
 (STREAM, "the callback's entry is looked at as a passing visit",
  "    if(timer_look(w, ENTERED) && w->state == KUI_WIRE_WAIT) wire_resume(w);",
  "    if(timer_look(w, LOOK) && w->state == KUI_WIRE_WAIT) wire_resume(w);"),
 (STREAM, "a passing visit is looked at as the callback's entry",
  "        else if(timer_look(w, LOOK)) wire_resume(w);", "        else if(timer_look(w, ENTERED)) wire_resume(w);"),
 (STREAM, "a wait is begun without arming the timer",
  "    if(w->mode) (void)timer_look(w, BEGIN);", "    if(w->mode) (void)timer_look(w, LOOK);"),
 (STREAM, "a fault leaves the timer, its entry and its priority the stream's",
  "#if KUI_TOY_WIRE_WHOSE\n    if(w->mode) (void)timer_look(w, ENDING);\n#else\n    if(w->mode) timer_release(w, w->state == KUI_WIRE_WAIT);",
  "#if KUI_TOY_WIRE_WHOSE\n    if(w->mode) w->mode = 0;\n#else\n    if(w->mode) timer_release(w, w->state == KUI_WIRE_WAIT);"),
 (STREAM, "a stream's end looks at its timer as a passing visit",
  "#if KUI_TOY_WIRE_WHOSE\n    if(w->mode) (void)timer_look(w, ENDING);\n#else\n    if(w->mode) timer_release(w, state == KUI_WIRE_WAIT);",
  "#if KUI_TOY_WIRE_WHOSE\n    if(w->mode) (void)timer_look(w, LOOK);\n    w->mode = 0;\n#else\n    if(w->mode) timer_release(w, state == KUI_WIRE_WAIT);"),
 (STREAM, "a stream's start takes the armed control from whatever its memory held",
  "    w->timer_armed = 0;\n    w->timer_vbr = vbr;\n", "    w->timer_vbr = vbr;\n"),
 # The independent read's list (docs/evidence/cdda-background-test-104/host-tests.txt).
 (STREAM, "at the callback's entry under a wait any control is the stream's",
  "        ours = !((control ^ armed) & 0xfeffu);", "        ours = how == ENTERED || !((control ^ armed) & 0xfeffu);"),
 (STREAM, "a moved vector base is not seen at the callback's entry",
  "    if(moved) reason = KUI_WIRE_LOST_BASE;", "    if(moved && how != ENTERED) reason = KUI_WIRE_LOST_BASE;"),
 (STREAM, "a timer the title stopped is taken for armed at the callback's entry",
  "        const bool whole = ours && runs && reload == ONES;",
  "        const bool whole = ours && (runs || how == ENTERED) && reload == ONES;"),
 (STREAM, "every let-go at the callback's entry bars the timer",
  "            if(reason == KUI_WIRE_LOST_HANDLER || !sound) state |= bit;",
  "            if(reason == KUI_WIRE_LOST_HANDLER || !sound || how == ENTERED) state |= bit;"),
 (STREAM, "a level of the title's under a wait is written over with the stream's",
  "            if(!((rd16(IPRA) >> w->timer_shift) & 15u)) wr16(IPRA, rd16(IPRA) | 1u << w->timer_shift);",
  "            if(((rd16(IPRA) >> w->timer_shift) & 15u) != 1u)\n"
  "                wr16(IPRA, (rd16(IPRA) & ~(15u << w->timer_shift)) | 1u << w->timer_shift);"),
 (STREAM, "the count of waits the clock ended runs past 15 into its neighbour",
  "                if((t->state >> 24 & 15u) != 15u) t->state += UINT32_C(1) << 24;",
  "                t->state += UINT32_C(1) << 24;"),
 (STREAM, "the count of let-goes runs past 255 into its neighbour",
  "            if((state >> 16 & 0xffu) != 0xffu) state += UINT32_C(1) << 16;", "            state += UINT32_C(1) << 16;"),
 (STREAM, "the count of callback entries outside a wait runs past 15 out of the word",
  "        else if((t->state >> 28) != 15u) t->state += UINT32_C(1) << 28;", "        else t->state += UINT32_C(1) << 28;"),
 (STREAM, "the picture's reload is what was written, not what read back",
  "    w->timer_left[0] = rd32(reg);\n", "    w->timer_left[0] = w->timer_saved[0];\n"),
 (STREAM, "the control is not read back after the put-back's write",
  "        wr16(reg + 8u, w->timer_saved[2]);\n        (void)rd16(reg + 8u);\n", "        wr16(reg + 8u, w->timer_saved[2]);\n"),
 (STREAM, "a start that failed is counted as a stream begun without a timer",
  "        w->mode = 0;\n        return false;\n    }\n#if KUI_TOY_WIRE_WHOSE\n    /* Test 104: nothing of the timer's registers is written here. */",
  "        w->mode = 0;\n#if KUI_TOY_WIRE_WHOSE\n        timer_take(w);\n#endif\n        return false;\n    }\n#if KUI_TOY_WIRE_WHOSE\n    /* Test 104: nothing of the timer's registers is written here. */"),
 (STREAM, "a wait the flag ended is counted as the clock's where the look came late",
  "        if(flag || how == ENTERED || how == ENDING) over = true;\n        else {",
  "        if(flag || how == ENTERED || how == ENDING) {\n            over = true;\n"
  "            if(how == LOOK && wire_clock_twice(w) && (t->state >> 24 & 15u) != 15u) t->state += UINT32_C(1) << 24;\n"
  "        } else {"),
 (STREAM, "a cleared level is restored at the callback's entry and at the stream's end too",
  "        if(flag || how == ENTERED || how == ENDING) over = true;\n        else {",
  "        if(!((rd16(IPRA) >> w->timer_shift) & 15u)) wr16(IPRA, rd16(IPRA) | 1u << w->timer_shift);\n"
  "        if(flag || how == ENTERED || how == ENDING) over = true;\n        else {"),
 (GLUE, "a gesture's statistics window zeroes what the session remembers of the timers",
  "    memset(k,0,all?sizeof(*k):offsetof(struct kui_toy_wire_report,timers));",
  "    memset(k,0,all?sizeof(*k):sizeof(k->report));"),
 (GLUE, "the reader's start keeps what the session before remembered of the timers",
  "    memset(k,0,all?sizeof(*k):offsetof(struct kui_toy_wire_report,timers));",
  "    if(all)memset((char *)k+sizeof(k->report),0,sizeof(*k)-sizeof(k->report));\n"
  "    memset(k,0,offsetof(struct kui_toy_wire_report,timers));"),
]
if ZERO:
    # The entry of zero (docs/evidence/cdda-ggs-gap-study), behind its own switch.
    WHOSE_MUTATIONS += [
        (STREAM, "an entry of zero is the title's handler",
         "        const bool untouched = found == fallback || !found;", "        const bool untouched = found == fallback;"),
        (STREAM, "any entry is no handler",
         "        const bool untouched = found == fallback || !found;", "        const bool untouched = true;"),
        (STREAM, "the entry found zero gets the default back",
         "        w->timer_default = found;", "        w->timer_default = fallback;"),
    ]
if WHOSE == "1":
    SWITCHES = os.environ["TOY_WIRE_SWITCHES"].split()
    DEFINES = os.environ["TOY_WIRE_DEFINES"].split()
    MUTATIONS = WHOSE_MUTATIONS
if os.environ.get("TOY_WIRE_ONLY"):
    # A named part of the list, for running it in pieces: "from:to" of the list's positions.
    low, high = (int(v) for v in os.environ["TOY_WIRE_ONLY"].split(":"))
    MUTATIONS = MUTATIONS[low:high]


# How many courses of the stream test the list runs. Eight was enough up to
# Test 78. Test 79's wait without a timer is first met in the tenth, the
# first course with no timer free whose bus cuts runs.
COURSES = "10" if TITLES == "1" else "8"
if WHOSE == "1":
    # The rule's scenarios come behind the courses; four courses are the
    # fewest the test passes with.
    COURSES = "4"


def run(cmd, cwd, timeout):
    try:
        return subprocess.run(cmd, cwd=cwd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                              timeout=timeout).returncode
    except subprocess.TimeoutExpired:
        return 124  # a mutant that hangs is caught too


def main():
    cc = os.environ.get("CC", "cc")
    survived = []
    with TemporaryDirectory(prefix="kui-wire-mutants-") as tmp:
        tree = Path(tmp) / "tree"
        # A private copy of what the tests build from; the working tree is never touched.
        for part in ("src", "include", "tests", "fatfs"):
            shutil.copytree(ROOT / part, tree / part, symlinks=True)
        for makefile in ROOT.glob("Makefile*"):
            shutil.copy(makefile, tree / makefile.name)
        if os.environ.get("TOY_WIRE_BASELINE", "1") == "1":
            # The tests have to pass as they stand: where they fail without
            # a mutation, every mutation would count as caught.
            binary = Path(tmp) / "stream"
            code = run([cc, "-std=c11", "-O1", "-g", "-w", "-fsanitize=address,undefined",
                        "-DKUI_WIRE_STREAM_TEST=1", *DEFINES, "-Iinclude", "-Isrc/loader",
                        "tests/test_toy_wire_stream.c", STREAM, "-o", str(binary)], tree, 120)
            if code == 0:
                code = run([str(binary), COURSES], tree, 300)
            if code == 0 and (WHOSE != "1" or any(m[0] not in (STREAM, STREAM_H) for m in MUTATIONS)):
                code = run(["make", "-f", "Makefile.vmu-native-toy-suite", "TOY_SUITE_MODE=66",
                            "TOY_WIRE_STREAM=1", *SWITCHES, f"BUILD={tmp}/build",
                            "toy-wire-integration-host-test"], tree, 900)
            if code:
                print("FAILS   the tests without a mutation: nothing can be said of the list", flush=True)
                return 2
            print("passes  the tests without a mutation", flush=True)
        for path, name, old, new in MUTATIONS:
            original = (ROOT / path).read_text()
            if original.count(old) != 1:
                print(f"STALE   {name}: its source text occurs {original.count(old)} times", flush=True)
                survived.append(name)
                continue
            (tree / path).write_text(original.replace(old, new))
            if path == SCAN:
                binary = Path(tmp) / "scan"
                code = run([cc, "-std=c11", "-O1", "-g", "-w", "-fsanitize=address,undefined",
                            *[d for d in DEFINES if d.startswith(("-DKUI_TOY_WIRE_TITLES", "-DKUI_TOY_WIRE_VMU"))], "-Iinclude", "-Isrc/loader",
                            "tests/test_toy_titles_stage.c", "-o", str(binary)], tree, 120)
                if code == 0:
                    code = run([str(binary)], tree, 60)
                code = code or 0
                (tree / path).write_text(original)
                print(("caught  " if code else "MISSED  ") + name, flush=True)
                if not code:
                    survived.append(name)
                continue
            if path == REPORT:
                binary = Path(tmp) / "report"
                code = run([cc, "-std=c11", "-O1", "-g", "-w", "-fsanitize=address,undefined", *DEFINES,
                            "-Iinclude", "-Isrc/loader", "tests/test_toy_wire_report.c", "-o", str(binary)], tree, 120)
                if code == 0:
                    code = run([str(binary)], tree, 60)
                (tree / path).write_text(original)
                print(("caught  " if code else "MISSED  ") + name, flush=True)
                if not code:
                    survived.append(name)
                continue
            if path in (STREAM, STREAM_H):
                binary = Path(tmp) / "stream"
                code = run([cc, "-std=c11", "-O1", "-g", "-w", "-fsanitize=address,undefined",
                            "-DKUI_WIRE_STREAM_TEST=1", *DEFINES, "-Iinclude", "-Isrc/loader",
                            "tests/test_toy_wire_stream.c", STREAM, "-o", str(binary)], tree, 120)
                if code == 0:
                    code = run([str(binary), COURSES], tree, 300)
                if code == 0 and WHOSE != "1":  # the stream mutant may still be caught end to end
                    code = run(["make", "-f", "Makefile.vmu-native-toy-suite", "TOY_SUITE_MODE=66",
                                "TOY_WIRE_STREAM=1", *SWITCHES, f"BUILD={tmp}/build",
                                "toy-wire-integration-host-test"], tree, 900)
            else:
                code = run(["make", "-f", "Makefile.vmu-native-toy-suite", "TOY_SUITE_MODE=66",
                            "TOY_WIRE_STREAM=1", *SWITCHES, f"BUILD={tmp}/build",
                            "toy-wire-integration-host-test"], tree, 900)
            (tree / path).write_text(original)
            print(("caught  " if code else "MISSED  ") + name, flush=True)
            if not code:
                survived.append(name)
    print(f"{len(MUTATIONS) - len(survived)} of {len(MUTATIONS)} mutations caught")
    return 1 if survived else 0


if __name__ == "__main__":
    sys.exit(main())
