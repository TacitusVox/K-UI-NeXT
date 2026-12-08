#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Whether Test 85's output test notices a defect in the CD-music output:
each of a list, in a copy of src/loader/toy_cdda_output.c, built and run on
its own with tests/test_toy_cdda_output.c.

usage: test_toy_cdda_output_mutations.py [--jobs N] [--work DIR] [--only TEXT] [--needs SWITCH]
                                        [--way 100|110|111|1111|11111|111111]

Every mutation must still compile and must make the test fail. The test is
built with VOLUME and one of six ways: 16-bit samples in a place of the
table's (the default), ADPCM in one (--way 110), ADPCM in the driver's
spare memory (--way 111, Test 86's build), that with AUDIO64's builds
given output too (--way 1111, Test 93's), that with the music's return
to the channels AUDIO64's game took (--way 11111, Test 94's), and that with
a register the game moves spending no start over (--way 111111, Test 95's).
A mutation of code only some builds have names them ({"VOLUME": 0},
{"ADPCM": 1}, {"SPARE": 0}, {"AUDIO64": 1}, {"RETURN": 0}, {"LEND": 0} ...)
and is passed over where another is asked for. A mutation may change
several places at once (its old and new texts tuples of one length, each
old text found once, in turn), as one that moves a line does. Run from the
repository root (Makefile.vmu-native-toy-suite,
toy-cdda-output-mutation-check).

Not in the list, as equivalent: the refusal of the key-on's strobe under
RETURN not seen (its second store's answer ignored). The bus refuses every
store of a heartbeat behind one it refused, so the key-on's next store
answers for it and the key-on ends there all the same.
"""
import argparse
import concurrent.futures
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "src/loader/toy_cdda_output.c"
TEST = ROOT / "tests/test_toy_cdda_output.c"
FLAGS = ["-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-fsanitize=address,undefined",
         "-I" + str(ROOT / "include"), "-DKUI_TOY_CDDA_OUTPUT=1", "-DKUI_TOY_CDDA_OUTPUT_HOST_TEST=1"]
# (name, old, new) or (name, old, new, the switches it needs)
AUDIO64 = {"AUDIO64": 1, "ADPCM": 1, "SPARE": 1}
RETURN = {"RETURN": 1, "AUDIO64": 1, "ADPCM": 1, "SPARE": 1}
LEND = {"LEND": 1, "RETURN": 1, "AUDIO64": 1, "ADPCM": 1, "SPARE": 1}
# (Code LEND leaves out, report only: the least lead of every look, the
# longest wait, the two clocks; and the SILENT branch's call of back(), which
# LEND makes with the bus.)
NOT_LEND = {"LEND": 0}
# (LEND's lines that several of its mutations change.)
LENT = ("            stop(b, busy, KUI_TOY_CDDA_OUT_SILENT, KUI_TOY_CDDA_OUT_WHY_TAKE, 0x10u);\n"
        "            O.key_tick = O.played_tick = O.last_tick;")
YOUNG = "        if(O.played < RUN_FRAMES && O.why_detail) {\n            ++O.lends;"
MARK = "            O.why_detail = UINT32_C(1) << 16;\n"
CALL = "    else if(rewritten(b))O.played_tick = now;"
SIDE = "    const unsigned side = ++O.lend.half[2] & 1u;"
PV = "            if(i == 2u)O.lend.half[1] = (uint16_t)(value | side << 10);"
SILENT_LINE = "if(O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)back(b, busy);"
KEY_ON_STROBE = ("    if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64) {\n        (void)put(b, CHANNELS + 0x80u * 62u, 0u);\n"
                 "        if(!put(b, CHANNELS + 0x80u * 63u, KEY_EXECUTE))return;\n    }\n")
MUTATIONS = [
    # The bus
    ("SR.BL not refused", "    if(*sr & SR_BL) {\n", "    if(0) {\n"),
    ("the mask not raised", "    sr_write(*sr | 0xf0u);\n", "    sr_write(*sr);\n"),
    ("SR not given back", "    ++O.heartbeats;\n    sr_write(sr);\n", "    ++O.heartbeats;\n    (void)sr;\n"),
    ("SR not given back before a G2 transfer", "            ++O.skipped_dma;\n            sr_write(*sr);\n",
     "            ++O.skipped_dma;\n"),
    ("a DMA channel enabled not refused", "if((read32(base + 0x14u) | read32(base + 0x18u)) & 1u) {",
     "if(read32(base + 0x18u) & 1u) {"),
    ("a DMA channel running not refused", "if((read32(base + 0x14u) | read32(base + 0x18u)) & 1u) {",
     "if(read32(base + 0x14u) & 1u) {"),
    ("three DMA channels", "for(uint32_t dma = 0; dma < 4u; ++dma) {", "for(uint32_t dma = 0; dma < 3u; ++dma) {"),
    ("bursts of sixteen", "#define BURST 8u", "#define BURST 16u"),
    ("no FIFO wait before a burst", "    if(!(b->burst & (BURST - 1u)) && !drain(b))return false;",
     "    if(0 && !drain(b))return false;"),
    ("one read believed", "const uint32_t first = read32(address), second = read32(address);",
     "const uint32_t first = read32(address), second = first;"),
    ("ten times the polls", "#define POLL_LIMIT 40000u", "#define POLL_LIMIT 400000u"),
    ("ten times the time", "#define TICK_LIMIT 2344u", "#define TICK_LIMIT 23440u"),
    ("heartbeats a tenth of 2 ms apart", "#define SPACING 1628u", "#define SPACING 163u"),
    ("a silent play looked at ten times as often", "#define CADENCE 13021u", "#define CADENCE 1302u"),
    ("a silent play looked at a tenth as often", "#define CADENCE 13021u", "#define CADENCE 130210u"),
    ("the bus used with no play",
     "    if(!wanted && !tail && O.phase == KUI_TOY_CDDA_OUT_OFF && !O.started && !O.keyed && !O.asked)return;\n", "\n"),
    ("the clock's profile not checked", "    if(!kui_toy_pilot_clock_profile(frqcr, tcor, tcr, tstr)) {",
     "    if(0 && !kui_toy_pilot_clock_profile(frqcr, tcor, tcr, tstr)) {"),
    ("TCR0 read as a word", "tcr = read16(TCR0)", "tcr = read32(TCR0)"),
    # The store guard stops what no other line of the file would make: it is
    # held by a defect it stops, not by its own removal.
    ("the right plane beyond the ring", "    return O.ring + GUARD_BYTES + side * (plane_bytes(O.frames) + PLANE_REPEAT);",
     "    return O.ring + GUARD_BYTES + side * (2u * plane_bytes(O.frames) + PLANE_REPEAT);"),
    # The driver
    ("the reset bit ignored", "    if(reset & 1u) {\n        *why = KUI_TOY_CDDA_OUT_WHY_ARM;", "    if(0) {\n        *why = KUI_TOY_CDDA_OUT_WHY_ARM;"),
    ("a fourth version byte not looked at", "    if(version >> 24)return 0u;\n", ""),
    ("MANATEE 2 without its mark", "    if(major == 2u)return state == EXEC ? KUI_TOY_CDDA_FAMILY_GEN2 : 0u;",
     "    if(major == 2u)return KUI_TOY_CDDA_FAMILY_GEN2;"),
    ("any major version taken for MANATEE 1", "    if(major != 1u || minor > 1u)return 0u;", "    if(minor > 1u)return 0u;"),
    ("any minor version taken for MANATEE 1", "    if(major != 1u || minor > 1u)return 0u;", "    if(major != 1u)return 0u;"),
    ("NAMIHEI without its mark", "    if(!minor)return state == SEGA ? KUI_TOY_CDDA_FAMILY_NAMIHEI : 0u;",
     "    if(!minor)return KUI_TOY_CDDA_FAMILY_NAMIHEI;"),
    ("NAMIHEI taken for MANATEE 1", "    if(!minor)return state == SEGA ? KUI_TOY_CDDA_FAMILY_NAMIHEI : 0u;\n", ""),
    ("MANATEE 1 from 1.01.37 without its mark", "    if(build >= 0x37u)return state == SEGA ? KUI_TOY_CDDA_FAMILY_GEN1 : 0u;",
     "    if(build >= 0x37u)return KUI_TOY_CDDA_FAMILY_GEN1;"),
    ("1.01.36 taken for the later family", "    if(build >= 0x37u)return state == SEGA ? KUI_TOY_CDDA_FAMILY_GEN1 : 0u;",
     "    if(build >= 0x36u)return state == SEGA ? KUI_TOY_CDDA_FAMILY_GEN1 : 0u;"),
    ("1.01.37 taken for the older family", "    if(build >= 0x37u)return state == SEGA ? KUI_TOY_CDDA_FAMILY_GEN1 : 0u;",
     "    if(build >= 0x38u)return state == SEGA ? KUI_TOY_CDDA_FAMILY_GEN1 : 0u;"),
    ("the builds that were not read admitted", "    if(build > 0x28u && build < SLOW_BUILD)return 0u;\n", ""),
    ("1.01.29 admitted", "    if(build > 0x28u && build < SLOW_BUILD)return 0u;", "    if(build > 0x29u && build < SLOW_BUILD)return 0u;"),
    ("1.01.31 admitted", "    if(build > 0x28u && build < SLOW_BUILD)return 0u;", "    if(build > 0x28u && build < SLOW_BUILD - 1u)return 0u;"),
    ("an older MANATEE 1 without its mark", "    return state == SEGA || (build < 0x28u && !state) ? KUI_TOY_CDDA_FAMILY_GEN1_OLD : 0u;",
     "    return KUI_TOY_CDDA_FAMILY_GEN1_OLD;"),
    ("1.01.28 without its mark", "    return state == SEGA || (build < 0x28u && !state) ? KUI_TOY_CDDA_FAMILY_GEN1_OLD : 0u;",
     "    return state == SEGA || (build < 0x29u && !state) ? KUI_TOY_CDDA_FAMILY_GEN1_OLD : 0u;"),
    ("the first build asked for a mark", "    return state == SEGA || (build < 0x28u && !state) ? KUI_TOY_CDDA_FAMILY_GEN1_OLD : 0u;",
     "    return state == SEGA ? KUI_TOY_CDDA_FAMILY_GEN1_OLD : 0u;"),
    ("another build of the version taken for the same driver",
     "    if(O.family)return version == O.version && hash == O.hash && family == O.family;",
     "    if(O.family)return version == O.version && family == O.family;"),
    ("another version of the family taken for the same driver",
     "    if(O.family)return version == O.version && hash == O.hash && family == O.family;",
     "    if(O.family)return hash == O.hash && family == O.family;"),
    ("another driver taken for the same", "    if(O.family)return version == O.version && hash == O.hash && family == O.family;",
     "    if(O.family)return 1;"),
    ("the admitted build's date not kept", "    O.version = version;\n    O.hash = hash;\n", "    O.version = version;\n"),
    ("MANATEE 2 on MANATEE 1's channels", "    const bool top = family != KUI_TOY_CDDA_FAMILY_GEN1;",
     "    const bool top = family > KUI_TOY_CDDA_FAMILY_GEN1;"),
    ("MANATEE 1 from 1.01.37 on channel 63", "    const bool top = family != KUI_TOY_CDDA_FAMILY_GEN1;", "    const bool top = true;"),
    ("the older MANATEE 1 and NAMIHEI on channel 61", "    const bool top = family != KUI_TOY_CDDA_FAMILY_GEN1;",
     "    const bool top = family == KUI_TOY_CDDA_FAMILY_GEN2;"),
    # The count's measure
    ("the first builds' count by the later measure", "< SLOW_BUILD)return counts * 176u;", "< 0x1du)return counts * 176u;"),
    ("1.01.28's count by the later measure", "< SLOW_BUILD)return counts * 176u;", "< 0x28u)return counts * 176u;"),
    ("1.01.32's count by the first measure", "#define SLOW_BUILD 0x32u", "#define SLOW_BUILD 0x33u"),
    ("NAMIHEI's count by the first measure", "    if((O.version & 0xffffu) == 0x0101u && (O.version >> 16 & 255u) < SLOW_BUILD)return counts * 176u;",
     "    if((O.version & 0xffu) == 0x01u && (O.version >> 16 & 255u) < SLOW_BUILD)return counts * 176u;"),
    ("a count of the first measure a frame long", "< SLOW_BUILD)return counts * 176u;", "< SLOW_BUILD)return counts * 177u;"),
    # Its records
    ("a split with one stream port taken", "        if(streams < 2u)return 2;\n", ""),
    ("a split with no stream port taken for unproved", "        if(streams < 2u)return 2;", "        if(streams < 2u)return 0;"),
    ("a split of two stream ports refused", "        if(streams < 2u)return 2;", "        if(streams < 3u)return 2;"),
    ("no pair's reason lost", "    return read == 1 ? 1 : read ? 3 : 2;", "    return read == 1 ? 1 : 2;", {"AUDIO64": 0}),
    ("unproved records taken for no pair", "    return read == 1 ? 1 : read ? 3 : 2;", "    return read == 1 ? 1 : 3;", {"AUDIO64": 0}),
    ("the split's sum not checked", "        if(streams > 16u || (word & 255u) + (word >> 8 & 255u) + streams != 64u)return 0;",
     "        if(streams > 16u)return 0;"),
    ("seventeen stream ports", "        if(streams > 16u || (word & 255u)", "        if(streams > 17u || (word & 255u)"),
    ("the stream ports' base not checked", "        if(other != UINT32_C(0x00800000) + 0x80u * (64u - streams))return 0;\n", ""),
    ("the wrong port records", "0x13800u + 0x40u * (streams - 2u + side)", "0x13800u + 0x40u * (streams - 3u + side)"),
    ("a playing port taken for free", "            busy[side] = word & 1u;", "            busy[side] = false;"),
    ("the pool asked under NAMIHEI", "    const bool ports = O.family == KUI_TOY_CDDA_FAMILY_NAMIHEI;", "    const bool ports = false;"),
    ("NAMIHEI's ports asked under MANATEE 1", "    const bool ports = O.family == KUI_TOY_CDDA_FAMILY_NAMIHEI;",
     "    const bool ports = O.family != KUI_TOY_CDDA_FAMILY_GEN1;"),
    ("NAMIHEI's records a port lower", "0x11200u + 0x40u * (O.channel[side] - 56u)", "0x11200u + 0x40u * (O.channel[side] - 57u)"),
    ("the pool's entries one lower", "0x12080u + 12u * (O.channel[side] - 48u)", "0x12080u + 12u * (O.channel[side] - 49u)"),
    ("a record's register base not checked", "        if(word != UINT32_C(0x00800000) + 0x80u * O.channel[side])return 0;\n", ""),
    ("a playing port of NAMIHEI's taken for free", "        used[side] = ports ? other & 1u : other != 0u;",
     "        used[side] = ports ? false : other != 0u;"),
    ("an owned pool entry taken for free", "        used[side] = ports ? other & 1u : other != 0u;",
     "        used[side] = ports ? other & 1u : false;"),
    ("NAMIHEI's owner word asked for its playing bit", "!sound(b, at + (ports ? 0u : 4u), &other)", "!sound(b, at + 4u, &other)"),
    ("unproved records written to all the same", "    if(state >= 2) {", "    if(state > 2) {"),
    ("a split with no pair written to all the same", "    if(state >= 2) {", "    if(state == 2) {"),
    ("a used channel written to at the start",
     "    if(busy[0] || busy[1]) {\n        ++O.takes;\n        stop(b, busy, KUI_TOY_CDDA_OUT_SILENT, KUI_TOY_CDDA_OUT_WHY_TAKE, busy[0] | busy[1] << 1);",
     "    if(0) {\n        ++O.takes;\n        stop(b, busy, KUI_TOY_CDDA_OUT_SILENT, KUI_TOY_CDDA_OUT_WHY_TAKE, busy[0] | busy[1] << 1);"),
    # The ring's place
    ("the table not asked", "        if(address < at + bytes && address + size > at) {", "        if(0 && address < at + bytes) {",
     {"SPARE": 0}),
    ("a pair that begins below the ring not seen", "        if(address < at + bytes && address + size > at) {",
     "        if(address < at + bytes && address >= at) {", {"SPARE": 0}),
    ("an unexplained pair passed over", "        if(address >= MEMORY) {\n            *below = pair;", "        if(0) {\n            *below = pair;", {"SPARE": 0}),
    ("83 pairs", "#define TABLE_PAIRS 84u", "#define TABLE_PAIRS 63u", {"SPARE": 0}),
    ("CRI's slots first", "(O.place_try & 1u ? MEMORY : CRI)", "(O.place_try & 1u ? CRI : MEMORY)", {"SPARE": 0}),
    ("below the driver's end", "        if(below < LOWEST + bytes) {", "        if(below < bytes) {", {"SPARE": 0}),
    ("the smallest ring first", "plane_frames[] = {16384u, 8192u, 4096u};", "plane_frames[] = {4096u, 8192u, 16384u};", {"ADPCM": 0}),
    ("the smallest ADPCM ring first", "plane_frames[] = {65472u, 32768u, 16384u};", "plane_frames[] = {16384u, 32768u, 65472u};", {"ADPCM": 1, "SPARE": 0}),
    ("no guard lines written", "    if(guards(b, true))return 1;\n    O.placed = 0u;\n    return 0;", "    (void)b;\n    return 1;"),
    ("the guards not looked at", "    if(clear != 1 || !guards(b, false)) {", "    if(clear != 1) {"),
    ("the table not read again before a store", "    const int clear = table(b, O.ring, ring_bytes(), &detail);",
     "    const int clear = 1;", {"SPARE": 0}),
    ("a lost ring kept", "        O.placed = O.spare = 0u;\n#else\n        O.placed = O.place_try = O.place_at = O.spare = 0u;\n#endif\n"
     "        return;\n    }\n    if(O.phase", "#else\n#endif\n        return;\n    }\n    if(O.phase"),
    ("a lost ring ends the play", "        else restart(b, busy);\n#if KUI_TOY_CDDA_LEND && KUI_TOY_CDDA_SPARE\n",
     "        else stop(b, busy, KUI_TOY_CDDA_OUT_SILENT, KUI_TOY_CDDA_OUT_WHY_RING, 0u);\n#if KUI_TOY_CDDA_LEND && KUI_TOY_CDDA_SPARE\n"),
    ("a ring lost again and again never given up", "        if(++O.rearms > REARMS)\n            stop(b, busy, KUI_TOY_CDDA_OUT_SILENT, KUI_TOY_CDDA_OUT_WHY_RING,",
     "        if(0)\n            stop(b, busy, KUI_TOY_CDDA_OUT_SILENT, KUI_TOY_CDDA_OUT_WHY_RING,"),
    ("the ring not cleared", "        if(!wipe(b))return;\n", "        (void)wipe;\n"),
    # Keys, registers, levels
    ("no execute strobe at key-on", "!put(b, channel(1), key_word(1) | KEY_EXECUTE))return;",
     "!put(b, channel(1), key_word(1)))return;"),
    ("no loop", "#define KEY_ON 0x4200u", "#define KEY_ON 0x4000u"),
    ("the loop's end one frame early", "           !put(b, at + 0x0cu, O.frames))return;", "           !put(b, at + 0x0cu, O.frames - 1u))return;"),
    ("the loop's end one frame late", "           !put(b, at + 0x0cu, O.frames))return;", "           !put(b, at + 0x0cu, O.frames + 1u))return;"),
    ("no repeat of a plane's first frames", "               (!at && !put(b, SOUND + plane(side) + 2u * O.frames, word[side])))return done;",
     "               0)return done;", {"ADPCM": 0}),
    ("the planes' addresses exchanged", "        if(!put(b, at + 4u, plane(side) & 0xffffu) ||", "        if(!put(b, at + 4u, plane(!side) & 0xffffu) ||"),
    ("a channel left keyed on keyed on again", "        if(on[0] || on[1]) {", "        if(0) {"),
    ("the level left at a stop", "        if(ours[side])level_write(b, side, 0u);", "        if(0 && ours[side])level_write(b, side, 0u);"),
    ("the key left at a stop", "            (key_word(side) & ~KEY_BIT) | (side || !ours[1] ? KEY_EXECUTE : 0u)))break;",
     "            key_word(side) | (side || !ours[1] ? KEY_EXECUTE : 0u)))break;"),
    ("no execute strobe at a stop", "            (key_word(side) & ~KEY_BIT) | (side || !ours[1] ? KEY_EXECUTE : 0u)))break;",
     "            (key_word(side) & ~KEY_BIT)))break;"),
    ("a taken channel keyed off", "ours[side] = !busy[side] && held(b, side, &on) == 1;",
     "ours[side] = held(b, side, &on) >= -1 || busy[side];"),
    ("a channel with another address keyed off", "ours[side] = !busy[side] && held(b, side, &on) == 1;",
     "ours[side] = !busy[side] && held(b, side, &on) >= 0;"),
    ("another address not seen in play", "        if(!holds) {\n            ++O.takes;", "        if(0) {\n            ++O.takes;"),
    ("a dropped key not seen", "        if(!on) {\n", "        if(0) {\n"),
    ("a dropped key begun again for ever", "            if(++O.rearms > REARMS)", "            if(0)", {"AUDIO64": 0}),
    ("changed registers left", "            if(!put(b, channel(side) + at[i], want[i]))return;", ""),
    ("the level register not watched", "static const uint8_t at[] = {0x04u, 0x0cu, 0x18u, 0x20u, 0x24u};",
     "static const uint8_t at[] = {0x04u, 0x0cu, 0x18u, 0x20u, 0x20u};"),
    ("a moved play goes on where it was", "            if(i < 3u)moved = true;", "            if(0)moved = true;"),
    ("a pitch put back goes on", "            if(i < 3u)moved = true;", "            if(i < 2u)moved = true;"),
    ("the ring begun again for a level put back", "            if(i < 3u)moved = true;", "            if(i < 5u)moved = true;"),
    ("a play moved again and again never given up", "    if(moved) {\n        if(++O.rearms > REARMS)", "    if(moved) {\n        if(0)"),
    ("the mixers' pans copied", "    uint32_t level = value[0] & 0x0f00u;", "    uint32_t level = value[0] & 0x0f1fu;"),
    ("the smaller of the two levels", "    if((value[1] & 0x0f00u) > level)level = value[1] & 0x0f00u;",
     "    if((value[1] & 0x0f00u) < level)level = value[1] & 0x0f00u;"),
    ("the first mixer's level alone", "    if((value[1] & 0x0f00u) > level)level = value[1] & 0x0f00u;", ""),
    ("a pan with no level", "    O.level[1] = level ? level | pan[1] : 0u;", "    O.level[1] = level | pan[1];"),
    ("both planes on the left", "    O.level[1] = level ? level | pan[1] : 0u;", "    O.level[1] = level ? level | pan[0] : 0u;"),
    ("the run's least lead counted from a play's start",
     "    if(!O.finished && O.played >= RUN_FRAMES && ahead < O.lead_run)O.lead_run = ahead;",
     "    if(!O.finished && ahead < O.lead_run)O.lead_run = ahead;"),
    ("the run's least lead not kept", "    if(!O.finished && O.played >= RUN_FRAMES && ahead < O.lead_run)O.lead_run = ahead;",
     "    if(!O.finished && O.played >= RUN_FRAMES)O.lead_run = ahead;", {"SPARE": 1}),
    ("the run's least lead not begun with the first key", "        if(!O.keys)O.lead_least = O.lead_run = UINT32_MAX;",
     "        if(!O.keys)O.lead_least = UINT32_MAX;", NOT_LEND),
    ("the run's greatest lead kept", "ahead < O.lead_run)O.lead_run = ahead;", "ahead > O.lead_run)O.lead_run = ahead;", {"SPARE": 1}),
    ("the run's least lead begun again at every key-on", "        if(!O.keys)O.lead_least = O.lead_run = UINT32_MAX;",
     "        if(!O.keys)O.lead_least = UINT32_MAX;\n        O.lead_run = UINT32_MAX;", {"SPARE": 1, "LEND": 0}),
    ("half a second taken for a ring's run", "#define RUN_FRAMES 44100u", "#define RUN_FRAMES 22050u", {"SPARE": 1}),
    ("the play not held while its ring primes", "        kui_toy_cdda_player_hold(KUI_TOY_CDDA_HOLD);\n", ""),
    ("a held play not let go at the key-on",
     "        /* The music has begun: the play goes on with it. */\n        kui_toy_cdda_player_hold(KUI_TOY_CDDA_SOUNDS);\n", ""),
    ("a play held for a ring that is given up stays held",
     "    kui_toy_cdda_player_hold(KUI_TOY_CDDA_LET_GO);\n    quiet(b, busy);", "    quiet(b, busy);"),
    ("a ring keyed on told to the player as one given up", "        kui_toy_cdda_player_hold(KUI_TOY_CDDA_SOUNDS);",
     "        kui_toy_cdda_player_hold(KUI_TOY_CDDA_LET_GO);"),
    ("a ring given up told to the player as one keyed on", "    kui_toy_cdda_player_hold(KUI_TOY_CDDA_LET_GO);\n    quiet(b, busy);",
     "    kui_toy_cdda_player_hold(KUI_TOY_CDDA_SOUNDS);\n    quiet(b, busy);"),
    ("a play that its hold finds over begun all the same",
     "        if(D.state != KUI_TOY_CDDA_PLAYING || !drive_now()) {\n            stop(b, busy, KUI_TOY_CDDA_OUT_SILENT, 0u, 0u);\n"
     "            return;\n        }\n        O.piece_end = O.sector;", "        (void)drive_now();\n        O.piece_end = O.sector;"),
    ("the drive reckoned from a count older than the player's last visit, as a heartbeat's own is",
     "ticks = D.hold ? D.held : D.base_counter - read32(TCNT0);", "ticks = D.hold ? D.held : D.base_counter - (read32(TCNT0) + 40u);"),
    ("a read of the bus between the count and its clock", "    if(!sound(b, count_at(), &chip))return;\n    const uint32_t tmu = read32(TCNT0);",
     "    if(!sound(b, count_at(), &chip))return;\n    {\n        uint32_t early;\n        if(!once(b, ARM_RESET, &early))return;\n    }\n    const uint32_t tmu = read32(TCNT0);"),
    ("timer C's control bits taken for its count", "(timer[1] & 255u) << 8", "timer[1] << 8", {"AUDIO64": 0}),
    ("timer C's changes not kept", "& UINT32_C(0xff00ff00)) >> 8", "& UINT32_C(0xff000000)) >> 8", {"AUDIO64": 0}),
    ("timer B's later looks not kept", "        } else O.timers |= ((both ^ O.timers) & UINT32_C(0xff00ff00)) >> 8;", "        }", {"AUDIO64": 0}),
    ("timer C read where B is", "once(b, TIMERS + 4u, &timer[1])", "once(b, TIMERS, &timer[1])", {"AUDIO64": 0}),
    ("the timers' first counts not kept", "            O.timed = 1u;\n            O.timers = both;", "            O.timed = 1u;", {"AUDIO64": 0}),
    ("the timers' first counts taken again at every look", "        if(!O.timed) {\n            O.timed = 1u;", "        if(1) {\n            O.timed = 1u;", {"AUDIO64": 0}),
    ("the planes' pans not crossed", "        pan[0] = value[1] & 0x1fu;\n        pan[1] = value[0] & 0x1fu;",
     "        pan[0] = value[0] & 0x1fu;\n        pan[1] = value[1] & 0x1fu;", {"VOLUME": 1}),
    ("the pans of inputs on one side taken", "    if(((value[0] ^ value[1]) & 0x10u) && (value[0] & 0x0fu) && (value[1] & 0x0fu)) {",
     "    if((value[0] & 0x0fu) && (value[1] & 0x0fu)) {", {"VOLUME": 1}),
    ("a first input in the middle taken for a side", "    if(((value[0] ^ value[1]) & 0x10u) && (value[0] & 0x0fu) && (value[1] & 0x0fu)) {",
     "    if(((value[0] ^ value[1]) & 0x10u) && (value[1] & 0x0fu)) {", {"VOLUME": 1}),
    ("a second input in the middle taken for a side", "    if(((value[0] ^ value[1]) & 0x10u) && (value[0] & 0x0fu) && (value[1] & 0x0fu)) {",
     "    if(((value[0] ^ value[1]) & 0x10u) && (value[0] & 0x0fu)) {", {"VOLUME": 1}),
    ("the game's pans never taken", "    if(((value[0] ^ value[1]) & 0x10u) && (value[0] & 0x0fu) && (value[1] & 0x0fu)) {",
     "    if(0) {", {"VOLUME": 1}),
    ("a pan's side bit dropped", "        pan[0] = value[1] & 0x1fu;", "        pan[0] = value[1] & 0x0fu;", {"VOLUME": 1}),
    ("the least lead not kept", "    if(!O.finished && ahead < O.lead_least)O.lead_least = ahead;", "    O.lead_least = ahead;",
     NOT_LEND),
    ("the least lead counted from nothing", "        if(!O.keys)O.lead_least = O.lead_run = UINT32_MAX;",
     "        if(!O.keys)O.lead_run = UINT32_MAX;", NOT_LEND),
    ("the longest wait between looks not kept", "    if(O.played_tick - tmu > O.gap_longest)O.gap_longest = O.played_tick - tmu;",
     "    O.gap_longest = O.played_tick - tmu;", NOT_LEND),
    ("the left mixer for both", "!stable(b, MIXER + 4u, &value[1]))return;", "!stable(b, MIXER, &value[1]))return;"),
    ("MANATEE 2's level bytes at once", "++O.mixer_zero < 8u)return;", "++O.mixer_zero < 1u)return;"),
    ("MANATEE 1 read for level bytes", "    if(O.family != KUI_TOY_CDDA_FAMILY_GEN2 || ++O.mixer_zero < 8u)return;",
     "    if(++O.mixer_zero < 8u)return;"),
    ("the right level byte not read", "    if(!(value[0] & UINT32_C(0x00ff00ff)))return;", "    if(!(value[0] & UINT32_C(0x000000ff)))return;"),
    ("the pan bytes read for a level", "    if(!(value[0] & UINT32_C(0x00ff00ff)))return;", "    if(!(value[0] & UINT32_C(0xffffffff)))return;"),
    ("without VOLUME, both hard left", "    (void)b;\n    O.level[0] = LEVEL_LEFT;\n    O.level[1] = LEVEL_RIGHT;",
     "    (void)b;\n    O.level[0] = LEVEL_LEFT;\n    O.level[1] = LEVEL_LEFT;", {"VOLUME": 0}),
    # The audio
    ("left and right exchanged", "{from[0] | from[1] << 8 | from[4] << 16 | (uint32_t)from[5] << 24,",
     "{from[2] | from[3] << 8 | from[6] << 16 | (uint32_t)from[7] << 24,", {"ADPCM": 0}),
    ("the second frame of a pair lost", "{from[0] | from[1] << 8 | from[4] << 16 | (uint32_t)from[5] << 24,",
     "{from[0] | from[1] << 8 | from[0] << 16 | (uint32_t)from[1] << 24,", {"ADPCM": 0}),
    ("a frame lost behind each run", "            taken += 4u * UNIT * done;", "            taken += 4u * UNIT * done + 4u * (done != 0u);"),
    ("a run at an odd address read as 16-bit words", "            else if(!((uintptr_t)(bytes + taken) & 1u))from = bytes + taken;", "            else if(1)from = bytes + taken;", {"ADPCM": 1}),
    ("silence that walks off its one unit", "            if(!bytes)advance = 0u;\n            else if(", "            if("),
    # (Asked of the spare ring, a fifth of a second: a ring of a second and a half in a place of the table's
    # holds through a gap's two seconds at either measure.)
    ("silence slower than the chip plays", "#define QUIET_FRAMES FILL_FRAMES", "#define QUIET_FRAMES 512u", {"ADPCM": 1, "SPARE": 1}),
    ("a gap a sector a heartbeat and a little", "            room -= done;\n",
     "            room = room - done < 2u * PIECE_FRAMES ? room - done : 2u * PIECE_FRAMES;\n", {"ADPCM": 1, "SPARE": 1}),
    ("the look sooner reckoned without the time since the last", "            const uint32_t played = O.played + frames_of(O.played_tick - now);",
     "            const uint32_t played = O.played;"),
    ("a run at an odd address taken from the wrong place", "O.carry[i] = bytes[taken + i];", "O.carry[i] = bytes[i];"),
    ("a byte gathered twice", "        O.carry[O.carried++] = bytes ? bytes[taken] : 0u;\n        ++taken;",
     "        O.carry[O.carried++] = bytes ? bytes[taken] : 0u;\n        if(O.carried & 3u)++taken;"),
    ("a unit that waits is forgotten", "            if(!pour(b, O.carry, 1u, 0u))return taken;\n            O.carried = 0u;",
     "            O.carried = 0u;"),
    ("the unit gathered not stored at the end", "    if(O.carried == 4u * UNIT && pour(b, O.carry, 1u, 0u))O.carried = 0u;\n    return taken;",
     "    if(O.carried == 4u * UNIT)O.carried = 0u;\n    return taken;"),
    ("the frames gathered dropped at each piece", "    O.got = 0u;\n    O.card = KUI_TOY_CDDA_CARD_IDLE;",
     "    O.got = O.carried = 0u;\n    O.card = KUI_TOY_CDDA_CARD_IDLE;", {"ADPCM": 1}),
    ("the write position not begun again with the ring", "O.broken = O.at = O.carried = 0u;", "O.broken = O.carried = 0u;"),
    ("the ring written past its end", "        if(O.at >= O.frames)O.at = 0u;", "        if(O.at > O.frames)O.at = 0u;", {"ADPCM": 0}),
    ("the ring of ADPCM written past its end", "        if(at >= frames)at = 0u;", "        if(at > frames)at = 0u;", {"ADPCM": 1}),
    # SPARE
    ("the spare ring longer than its place", "    return settle(b, at, end - at - 2u * GUARD_BYTES);",
     "    return settle(b, at, end - at);", {"SPARE": 1}),
    ("MANATEE 2's spare ring a page lower", "#define SPARE_GEN2 UINT32_C(0x16000)", "#define SPARE_GEN2 UINT32_C(0x15000)", {"SPARE": 1}),
    ("MANATEE 1's spare ring a page lower", "#define SPARE_GEN1 UINT32_C(0x15000)", "#define SPARE_GEN1 UINT32_C(0x14000)", {"SPARE": 1}),
    ("MANATEE 1's spare memory under MANATEE 2", "O.family == KUI_TOY_CDDA_FAMILY_GEN2 ? SPARE_GEN2 : SPARE_GEN1",
     "O.family != KUI_TOY_CDDA_FAMILY_GEN2 ? SPARE_GEN2 : SPARE_GEN1", {"SPARE": 1}),
    ("the spare ring not said to be one", "    (void)detail;\n    O.spare = 1u;", "    (void)detail;", {"SPARE": 1}),
    # ADPCM
    ("the codes of a word in the other order", "        word |= (code | sign) << shift;", "        word |= (code | sign) << (28u - shift);", {"ADPCM": 1}),
    ("a step of the coder's table", "{230u, 230u, 230u, 230u, 307u, 409u, 512u, 614u}", "{230u, 230u, 230u, 230u, 307u, 409u, 512u, 615u}", {"ADPCM": 1}),
    ("a move by sixteenths", "        uint32_t move = step * (2u * code + 1u) >> 3;", "        uint32_t move = step * (2u * code + 1u) >> 4;", {"ADPCM": 1}),
    ("a move the chip's accounts differ on", "        while(move > 0x7fffu) {", "        while(0) {", {"ADPCM": 1}),
    ("the least step not kept", "        if(step < 127u)step = 127u;", "        if(step < 126u)step = 126u;", {"ADPCM": 1}),
    ("the largest step not kept", "        if(step > 24576u)step = 24576u;", "        if(step > 24577u)step = 24577u;", {"ADPCM": 1}),
    ("the signal not held to 16 bits", "        if(signal > 32767)signal = 32767;", "", {"ADPCM": 1}),
    ("a fall coded as a rise", "            sign = 8u;\n            delta = -delta;", "            sign = 0u;\n            delta = -delta;", {"ADPCM": 1}),
    ("the half step not tried", "        if(rest >= part) {\n            code |= 2u;\n            rest -= part;\n        }",
     "        if(0) {\n            code |= 2u;\n            rest -= part;\n        }", {"ADPCM": 1}),
    ("the quarter step not tried", "        if(rest >= part)code |= 1u;", "", {"ADPCM": 1}),
    ("the left side's codes for both planes", "write32(to + span, kui_toy_cdda_squeeze(unit + 1, &O.coder[1]));",
     "write32(to + span, kui_toy_cdda_squeeze(unit, &O.coder[1]));", {"ADPCM": 1}),
    ("one coder for both planes", "write32(to + span, kui_toy_cdda_squeeze(unit + 1, &O.coder[1]));",
     "write32(to + span, kui_toy_cdda_squeeze(unit + 1, &O.coder[0]));", {"ADPCM": 1}),
    ("the right plane's word a word on", "        write32(to + span, ", "        write32(to + span + 4u, ", {"ADPCM": 1}),
    ("the FIFO asked before each sixteen stores", "        if(!(done & 3u)) {", "        if(!(done & 7u)) {", {"ADPCM": 1}),
    ("a stretch out of time stores on", "            if(!drain(b))break;", "            (void)drain(b);", {"ADPCM": 1}),
    ("the write position not carried round the ring", "        at += UNIT;\n        if(at >= frames)at = 0u;\n    }\n    /* (Stores",
     "        at += UNIT;\n    }\n    /* (Stores", {"ADPCM": 1}),
    ("the write position not kept", "    O.at = at;\n    O.written += UNIT * done;", "    O.written += UNIT * done;", {"ADPCM": 1}),
    ("the coders not begun again with the ring", "        O.coder[0] = O.coder[1] = (struct kui_toy_cdda_coder){0, 127u};", "", {"ADPCM": 1}),
    ("ADPCM that begins again at the loop", "#define KEY_FORMAT 0x0180u", "#define KEY_FORMAT 0x0100u", {"ADPCM": 1}),
    ("a cleared ring that is not silence", "#define WIPE UINT32_C(0x80808080)", "#define WIPE UINT32_C(0x08080808)", {"ADPCM": 1}),
    ("eight frames a word, a quarter of a plane", "#define UNIT 8u                   /* frames a word of a plane holds */", "#define UNIT 4u", {"ADPCM": 1}),
    ("bytes out of their order taken", "    if(O.broken || offset != O.got) {", "    if(O.broken || (0 && offset != O.got)) {"),
    ("a gap's sectors two at a time", "    O.piece_end = O.track ? (end < D.end ? end : D.end) : O.sector + 1u;",
     "    O.piece_end = O.track ? (end < D.end ? end : D.end) : O.sector + 2u;"),
    ("a track read past the play's end", "    O.piece_end = O.track ? (end < D.end ? end : D.end) : O.sector + 1u;",
     "    O.piece_end = O.track ? end : O.sector + 1u;"),
    ("one pass more", "        if(O.passes && !--O.passes) {", "        if(O.passes && !O.passes--) {"),
    ("a refused track asked for again and again", "        if(!O.track || O.card == KUI_TOY_CDDA_CARD_REFUSED) {", "        if(!O.track) {"),
    ("the card asked twice a heartbeat", "            if(asked)return;\n", "            if(0 && asked)return;\n"),
    ("more taken than there is room", "            O.card = kui_toy_cdda_card_heartbeat(&want, 4u * room - O.carried, take, b);",
     "            O.card = kui_toy_cdda_card_heartbeat(&want, 4u * room + 2048u, take, b);"),
    ("no more asked for than the piece has left", "            O.card = kui_toy_cdda_card_heartbeat(&want, 4u * room - O.carried, take, b);",
     "            O.card = kui_toy_cdda_card_heartbeat(&want, 4u * room - O.carried < bytes - O.got ? 4u * room - O.carried : bytes - O.got, take, b);"),
    ("the card not given back", "            (void)kui_toy_cdda_card_heartbeat(&none, 0u, take, b);\n", "            (void)none;\n"),
    ("the drive's place a sector off", "    O.sector = D.first + (uint32_t)offset;", "    O.sector = D.first + (uint32_t)offset + 1u;"),
    ("a play that is over begun", "    if(D.passes && done >= D.passes)return false;", ""),
    # The clock
    # (TMU0 is the witness now, true to a sixty-fourth: a frame in 882 more is no defect.)
    ("TMU0's frames a tenth long", "    return ticks / 15625u * 882u + ticks % 15625u * 882u / 15625u;",
     "    return ticks / 15625u * 970u + ticks % 15625u * 970u / 15625u;"),
    ("the ring's clock TMU0 again", "    O.played = counted;", "    O.played = timed;"),
    ("no margin for the count's own step", "#define MARGIN (COUNT_FRAMES + EDGE)", "#define MARGIN EDGE"),
    ("a count's frames a tenth short", "    return counts / 5u * 882u + counts % 5u * 882u / 5u;",
     "    return counts / 5u * 794u + counts % 5u * 794u / 5u;"),
    ("the count at key-on not kept", "        O.key_count = count;\n", ""),
    ("no witness since key-on", "    bool borne = apart(counted, timed) <= timed / 64u + SLACK;",
     "    bool borne = apart(counted, timed) <= timed + SLACK;"),
    ("a count that stands still not seen", "    if(counted == O.moved)borne = borne && lately <= SLACK;", "    if(counted == O.moved);"),
    ("a count that jumped not seen", "        borne = borne && apart(counted - O.moved, lately) <= lately / 64u + SLACK;\n", ""),
    ("the count's last move not kept", "        O.moved = counted;\n        O.moved_tick = tmu;", "        O.moved = counted;"),
    ("a ring begun again primed over channels left keyed on", "        if(O.keyed) {\n            quiet(b, busy);\n            if(O.keyed)return;\n        }\n", ""),
    ("a count not borne out plays on", "    if(!borne) {", "    if(0) {"),
    ("a count not borne out never given up", "        if(++O.rearms > REARMS)stop(b, busy, KUI_TOY_CDDA_OUT_SILENT, KUI_TOY_CDDA_OUT_WHY_CLOCK, 2u);\n        else restart(b, busy);",
     "        restart(b, busy);"),
    ("the witness too strict for the console's clocks", "timed / 64u + SLACK;", "timed / 1024u + SLACK;"),
    ("a dry ring not seen", "    } else if(ahead < margin) {", "    } else if(0) {"),
    ("the look that found the ring dry not in the least lead", "    if(!O.finished && ahead < O.lead_least)O.lead_least = ahead;",
     "    if(!O.finished && ahead >= margin && ahead < O.lead_least)O.lead_least = ahead;", NOT_LEND),
    ("written over what is not yet played", "most = RING_ROOM - margin - EDGE;", "most = RING_ROOM + margin + EDGE;"),
    ("silence over what is not yet played", "        const uint32_t quiet = room < QUIET_FRAMES ? room : QUIET_FRAMES;",
     "        const uint32_t quiet = QUIET_FRAMES;"),
    ("no silence behind the last frame", "        if(O.finished) {\n            (void)silence(b, quiet);\n            return;",
     "        if(O.finished) {\n            return;"),
    ("stopped at the last frame by the count alone", "        if(O.played >= O.audio_end + margin) {", "        if(O.played >= O.audio_end) {"),
    ("stopped a ring behind the last frame", "        if(O.played >= O.audio_end + margin) {",
     "        if(O.played >= O.audio_end + O.frames) {"),
    ("keyed on before the ring is primed", "        if(!b->ok || (O.written < prime && !O.finished))return;", "        if(!b->ok)return;"),
    # For the report
    ("the driver's clock not begun again when the driver is", "    if(!O.clocked || (int32_t)(chip - O.chip_first - O.chip_ticks) < 0) {",
     "    if(!O.clocked) {", {"SPARE": 1, "LEND": 0}),
    ("MANATEE 2's count read under MANATEE 1", "? COUNT_GEN2 : COUNT_GEN1;", "? COUNT_GEN2 : COUNT_GEN2;"),
    ("TMU0's ticks counted the other way", "    O.tmu_ticks = O.tmu_first - tmu;", "    O.tmu_ticks = tmu - O.tmu_first;", NOT_LEND),
    ("the two clocks looked at once only", "    O.chip_ticks = chip - O.chip_first;", "    if(!O.chip_ticks)O.chip_ticks = chip - O.chip_first + 1u;",
     NOT_LEND),
    ("no level kept behind the key-off", "    if(value)O.level_last[side] = value;", "    O.level_last[side] = value;", {"RETURN": 0}),
    ("the level at the key-on not kept", "        if(O.level[side])O.level_last[side] = O.level[side];\n", "", {"RETURN": 0}),
    # The play
    ("a paused play sounds on", "    bool wanted = D.state == KUI_TOY_CDDA_PLAYING &&", "    bool wanted = D.state != KUI_TOY_CDDA_IDLE &&"),
    ("a new play not begun", "(O.phase == KUI_TOY_CDDA_OUT_OFF || D.generation == O.generation);", "1;"),
    ("the last frames cut when the drive ends", "    bool tail = D.state == KUI_TOY_CDDA_ENDED && O.phase == KUI_TOY_CDDA_OUT_RUN &&\n        D.generation == O.generation + 1u;",
     "    bool tail = false;"),
    ("an ended play read on from the card", "        O.finished = 1u;\n        O.audio_end = O.written;\n    }\n#if !KUI_TOY_CDDA_AUDIO64\n",
     "    }\n#if !KUI_TOY_CDDA_AUDIO64\n"),
    ("the output on any stack", "    if(kui_vmu_native_passive_stack_room() < KUI_TOY_CDDA_OUTPUT_STACK) {\n        ++O.skipped_stack;",
     "    if(0) {\n        ++O.skipped_stack;"),
    ("the terminal on any stack", "    if(!O.keyed || kui_vmu_native_passive_stack_room() < KUI_TOY_CDDA_OUTPUT_STACK)return;",
     "    if(!O.keyed)return;"),
    ("a short stack not counted", "        ++O.skipped_stack;\n", "\n"),
    ("nothing at the terminal report", "    if(O.family && owned(&b, busy, &why) == 1)quiet(&b, busy);",
     "    if(0 && O.family && owned(&b, busy, &why) == 1)quiet(&b, busy);"),
    ("the terminal with SR.BL set", "    if(!bus_begin(&b, read32(TCNT0), &sr))return;\n    if(O.family && owned",
     "    (void)bus_begin(&b, read32(TCNT0), &sr);\n    if(O.family && owned"),
    ("another driver's channels keyed off", "            O.keyed = O.family = O.placed = O.spare = 0u;\n#else\n"
     "            O.keyed = O.family = O.placed = O.place_try = O.place_at = O.spare = 0u;",
     "            O.family = O.placed = O.spare = 0u;busy[0] = busy[1] = false;\n#else\n"
     "            O.family = O.placed = O.place_try = O.place_at = O.spare = 0u;busy[0] = busy[1] = false;"),
    # Test 93 (AUDIO64): its builds, their records, the ring, the stops, the clock, Rule F1.
    ("AUDIO64 not admitted", "    if(major == 1u && ((minor == 0x50u", "    if(0 && major == 1u && ((minor == 0x50u", AUDIO64),
    ("AUDIO64 1.80h admitted", "(minor == 0x50u && build - 0x61u <= 6u)", "(minor == 0x50u && build - 0x61u <= 7u)", AUDIO64),
    ("AUDIO64 1.90a admitted", "(minor == 0x5au && build - 0x62u <= 6u)", "(minor == 0x5au && build - 0x61u <= 7u)", AUDIO64),
    ("the MIDI/DA hybrid taken for a standalone build", "        if(other == PORTS_HYBRID)return 3;\n        if(other != PORTS_AUDIO64)return 0;",
     "        if(other != PORTS_AUDIO64 && other != PORTS_HYBRID)return 0;", AUDIO64),
    ("the hybrid's own reason not given", "    return read == 1 ? 1 : read ? read + 1 : 2;", "    return read == 1 ? 1 : read ? 3 : 2;", AUDIO64),
    ("the ports' base word not asked", "        if(other != PORTS_AUDIO64)return 0;\n", "\n", AUDIO64),
    ("the playing bytes' table unaligned taken", "        if((word & 3u) || word < 0x104u || word >= 0xb000u)return 0;",
     "        if(word < 0x104u || word >= 0xb000u)return 0;", AUDIO64),
    ("the playing bytes' table in the header taken", "        if((word & 3u) || word < 0x104u || word >= 0xb000u)return 0;",
     "        if((word & 3u) || word < 4u || word >= 0xb000u)return 0;", AUDIO64),
    ("the playing bytes' table in the work areas taken", "        if((word & 3u) || word < 0x104u || word >= 0xb000u)return 0;",
     "        if((word & 3u) || word < 0x104u || word >= 0x10000u)return 0;", AUDIO64),
    ("port 62's playing byte not asked", "        busy[0] = (word >> 16 & 255u) != 0u;", "        busy[0] = false;", AUDIO64),
    ("a playing byte but 0xFF taken for a free port", "        busy[1] = (word >> 24) != 0u;", "        busy[1] = (word >> 24) == 0xffu;", AUDIO64),
    ("AUDIO64's ring over its command history", "#define SPARE_AUDIO64 UINT32_C(0xd040)", "#define SPARE_AUDIO64 UINT32_C(0xc800)", AUDIO64),
    ("AUDIO64's ring where its history's end marker reaches (fix A)", "#define SPARE_AUDIO64 UINT32_C(0xd040)",
     "#define SPARE_AUDIO64 UINT32_C(0xd000)", AUDIO64),
    ("AUDIO64's ring into its DSP ring", "#define END_AUDIO64 UINT32_C(0x10000)", "#define END_AUDIO64 UINT32_C(0x10800)", AUDIO64),
    ("AUDIO64's stop taken for a channel taken", "        if(audio64 && !on)holds = 1;", "        if(0)holds = 1;", AUDIO64),
    ("a channel keyed on with another address under AUDIO64 taken for a stop", "        if(audio64 && !on)holds = 1;",
     "        if(audio64)holds = 1;", AUDIO64),
    ("every AUDIO64 stop spends a start over", "            if((!audio64 || O.played < RUN_FRAMES) && ++O.rearms > REARMS)",
     "            if(++O.rearms > REARMS)", AUDIO64),
    ("no AUDIO64 stop spends a start over", "            if((!audio64 || O.played < RUN_FRAMES) && ++O.rearms > REARMS)",
     "            if(!audio64 && ++O.rearms > REARMS)", AUDIO64),
    ("TMU0 not corrected", "#define TMU_SLOW 2483u", "#define TMU_SLOW 0u", AUDIO64),
    ("TMU0 corrected the other way", "(1000000u - TMU_SLOW)", "(1000000u + TMU_SLOW)", AUDIO64),
    ("TMU0 corrected by a tenth as much", "#define TMU_SLOW 2483u", "#define TMU_SLOW 248u", AUDIO64),
    ("no room for TMU0's drift", "#define DRIFT_FRAMES 2048u", "#define DRIFT_FRAMES 0u", AUDIO64),
    ("the heartbeat's due reckoned without the room for drift", "PIECE_FRAMES - RING_ROOM) <= 0);", "PIECE_FRAMES - O.frames) <= 0);", AUDIO64),
    ("AUDIO64's count taken for its clock", "counted = O.family == KUI_TOY_CDDA_FAMILY_AUDIO64 ?",
     "counted = 0 && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64 ?", AUDIO64),
    ("AUDIO64's count not read", "    if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)return COUNT_AUDIO64;\n", "\n", AUDIO64),
    ("Rule F1: the key-on read behind the fill that primed it", "            if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64 && !O.broken)return;\n",
     "\n", AUDIO64),
    ("Rule F1: a ring that lost bytes begun again behind its fill",
     "        if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)return;\n#endif\n        if(O.broken)restart(b, busy);",
     "\n#endif\n        if(O.broken)restart(b, busy);", AUDIO64),
    ("a ring that lost bytes not begun again", "    if(O.broken && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64) {", "    if(0) {", AUDIO64),
    # Test 94 (RETURN): the music's return to the channels AUDIO64's game took
    ("the music never returns", "TAKE && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)back(busy);", "TAKE && 0)back(busy);",
     dict(RETURN, LEND=0)),
    ("a take returns under any family", "TAKE && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)back(busy);", "TAKE)back(busy);",
     dict(RETURN, LEND=0)),
    ("a silence for any reason returns", "if(O.why == KUI_TOY_CDDA_OUT_WHY_TAKE && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)back(busy);",
     "if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)back(busy);", dict(RETURN, LEND=0)),
    ("the music back at the first look with both bytes 0", "    else if(O.played_tick - now >= KUI_TOY_CDDA_RETURN_HOLD) {", "    else {", RETURN),
    ("the return's second half a second", "#define KUI_TOY_CDDA_RETURN_HOLD 781250u", "#define KUI_TOY_CDDA_RETURN_HOLD 390625u", RETURN),
    ("the return's second two seconds", "#define KUI_TOY_CDDA_RETURN_HOLD 781250u", "#define KUI_TOY_CDDA_RETURN_HOLD 1562500u", RETURN),
    ("the return's second 0.9 s", "#define KUI_TOY_CDDA_RETURN_HOLD 781250u", "#define KUI_TOY_CDDA_RETURN_HOLD 703125u", RETURN),
    ("the return's second 1.1 s", "#define KUI_TOY_CDDA_RETURN_HOLD 781250u", "#define KUI_TOY_CDDA_RETURN_HOLD 859375u", RETURN),
    ("the return's second 0.95 s", "#define KUI_TOY_CDDA_RETURN_HOLD 781250u", "#define KUI_TOY_CDDA_RETURN_HOLD 742188u", RETURN),
    ("the return's second 1.05 s", "#define KUI_TOY_CDDA_RETURN_HOLD 781250u", "#define KUI_TOY_CDDA_RETURN_HOLD 820313u", RETURN),
    ("the reason left at a return", "        O.why = O.why_detail = 0u;\n", "        O.why_detail = 0u;\n", RETURN),
    ("the reason's detail left at a return", "        O.why = O.why_detail = 0u;\n", "        O.why = 0u;\n", RETURN),
    ("only port 62 watched while lent", "    if(busy[0] || busy[1])O.played_tick = now;\n", "    if(busy[0])O.played_tick = now;\n", RETURN),
    ("only port 63 watched while lent", "    if(busy[0] || busy[1])O.played_tick = now;\n", "    if(busy[1])O.played_tick = now;\n", RETURN),
    ("a look that finds a port playing not kept", "    if(busy[0] || busy[1])O.played_tick = now;\n", "    if(busy[0] || busy[1]);\n", RETURN),
    ("a take by a playing byte not timed", "        O.key_tick = O.played_tick = O.last_tick;\n#endif\n        return;",
     "#endif\n        return;", RETURN),
    ("a take by another address not timed", "            O.key_tick = O.played_tick = O.last_tick;\n#endif\n            return;",
     "#endif\n            return;", RETURN),
    ("the hold not reckoned from the take", "        O.key_tick = O.played_tick = O.last_tick;\n#endif\n        return;",
     "        O.played_tick = O.last_tick;\n#endif\n        return;", RETURN),
    ("the second not begun at the take's look", "        O.key_tick = O.played_tick = O.last_tick;\n#endif\n        return;",
     "        O.key_tick = O.last_tick;\n#endif\n        return;", RETURN),
    ("a return spends one of the play's starts", "        O.why = O.why_detail = 0u;\n",
     "        O.why = O.why_detail = 0u;\n        ++O.rearms;\n", RETURN),
    ("the hold reckoned to the return, not to the last look that found a port playing", "O.back += 1u + ((O.key_tick - O.played_tick) & ~UINT32_C(0xffff));",
     "O.back += 1u + ((O.key_tick - now) & ~UINT32_C(0xffff));", RETURN),
    ("RT without the holds", "O.back += 1u + ((O.key_tick - O.played_tick) & ~UINT32_C(0xffff));", "O.back += 1u;", RETURN),
    ("RT without the returns", "O.back += 1u + ((O.key_tick - O.played_tick) & ~UINT32_C(0xffff));",
     "O.back += (O.key_tick - O.played_tick) & ~UINT32_C(0xffff);", RETURN),
    # (The key-on's own strobe, as the driver's 0x93 makes one.)
    ("no strobe ahead of an AUDIO64 key-on", KEY_ON_STROBE, "", RETURN),
    ("the key-on's strobe under every family", KEY_ON_STROBE, KEY_ON_STROBE.replace(
     "if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64) {", "if(1) {"), RETURN),
    ("the key-on's strobe back at the ring's start, ahead of its prime", (KEY_ON_STROBE, "        if(!wipe(b))return;\n"),
     ("", "        if(!wipe(b))return;\n" + "".join("    " + line for line in KEY_ON_STROBE.splitlines(True))), RETURN),
    ("the key-on's strobe behind its registers", (KEY_ON_STROBE, "    O.keyed = 1u;\n    if(!put(b, channel(0), key_word(0))"),
     ("", KEY_ON_STROBE + "    O.keyed = 1u;\n    if(!put(b, channel(0), key_word(0))"), RETURN),
    ("the loop bit written to 62 at the key-on's strobe", "(void)put(b, CHANNELS + 0x80u * 62u, 0u);",
     "(void)put(b, CHANNELS + 0x80u * 62u, 0x0200u);", RETURN),
    ("the ring's word written to 62 at the key-on's strobe", "(void)put(b, CHANNELS + 0x80u * 62u, 0u);",
     "(void)put(b, CHANNELS + 0x80u * 62u, key_word(0) & ~KEY_BIT);", RETURN),
    ("the ring's word written to 63 at the key-on's strobe", "if(!put(b, CHANNELS + 0x80u * 63u, KEY_EXECUTE))return;",
     "if(!put(b, CHANNELS + 0x80u * 63u, (key_word(1) & ~KEY_BIT) | KEY_EXECUTE))return;", RETURN),
    ("levels written at the key-on's strobe", "        (void)put(b, CHANNELS + 0x80u * 62u, 0u);\n",
     "        level_write(b, 0u, 0u);\n        level_write(b, 1u, 0u);\n        (void)put(b, CHANNELS + 0x80u * 62u, 0u);\n", RETURN),
    # (A reason over the timer's.)
    ("a take behind a timer reason left in a play not a take", "    if(why && (!O.why || O.why == KUI_TOY_CDDA_OUT_WHY_CLOCK)) {",
     "    if(why && !O.why) {", RETURN),
    # Test 95 (LEND): a register of the ring the game moves under AUDIO64
    # spends no start over. (The second, by the look before.)
    ("a moved register always lends the play", YOUNG, YOUNG.replace("O.played < RUN_FRAMES && O.why_detail", "1"), LEND),
    ("a moved register never lends the play", YOUNG, YOUNG.replace("O.played < RUN_FRAMES && O.why_detail", "0"), LEND),
    ("a play lent for a register moved within half a second only", YOUNG,
     YOUNG.replace("O.played < RUN_FRAMES", "O.played < RUN_FRAMES / 2u"), LEND),
    ("a play lent for a register moved within two seconds", YOUNG,
     YOUNG.replace("O.played < RUN_FRAMES", "O.played < 2u * RUN_FRAMES"), LEND),
    ("a ring begun again for a register moved spends a start over", "            ++O.lend.half[0];\n",
     "            ++O.lend.half[0];\n            ++O.rearms;\n", LEND),
    # (The mark of a ring begun again for a moved register: only such a ring
    # is lent, and only until the next start over.)
    ("a ring begun again for a moved register not marked", MARK, "", LEND),
    ("a ring's mark never shifted out", "    O.why_detail <<= 8;\n", "", LEND),
    ("a moved register spends no start over under any family", "    if(moved && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64) {",
     "    if(moved) {", LEND),
    ("a lent play's ticks not set at the lend", LENT, LENT.split("\n")[0], LEND),
    ("a lent play's detail 1", "KUI_TOY_CDDA_OUT_WHY_TAKE, 0x10u);", "KUI_TOY_CDDA_OUT_WHY_TAKE, 1u);", LEND),
    ("a lent play's reason FLAP", "KUI_TOY_CDDA_OUT_WHY_TAKE, 0x10u);", "KUI_TOY_CDDA_OUT_WHY_FLAP, 0x10u);", LEND),
    ("the plays lent not counted", "            ++O.lends;\n", "", LEND),
    ("the rings begun again for a register moved not counted", "            ++O.lend.half[0];\n", "", LEND),
    # (The pitch while lent.)
    ("a pitch found while lent not put back", "    (void)put(b, channel(side) + 0x18u, 0u);\n", "", LEND),
    ("a pitch found while lent does not hold the return", CALL, CALL.replace("rewritten(b)", "rewritten(b) && 0"), LEND),
    ("the pitch not read while lent", CALL, CALL.replace("rewritten(b)", "0 && rewritten(b)"), LEND),
    ("only channel 62's pitch read while lent", SIDE, "    const unsigned side = (++O.lend.half[2], 0u);", LEND),
    ("only channel 63's pitch read while lent", SIDE, "    const unsigned side = (++O.lend.half[2], 1u);", LEND),
    ("the pitches found while lent not counted", "    ++O.lend.half[3];\n", "", LEND),
    ("the lent looks not counted", SIDE, "    const unsigned side = (O.lend.half[2] ^= 1u) & 1u;", LEND),
    ("a pitch's low byte alone read while lent", "    if(!(value & 0xffffu))return false;", "    if(!(value & 0xffu))return false;",
     LEND),
    ("a pitch found while lent put back as 1", "    (void)put(b, channel(side) + 0x18u, 0u);",
     "    (void)put(b, channel(side) + 0x18u, 1u);", LEND),
    ("a pitch read the bus refused lets the play return", "    if(!stable(b, channel(side) + 0x18u, &value))return true;",
     "    if(!stable(b, channel(side) + 0x18u, &value))return false;", LEND),
    # (PV, MV's high half.)
    ("the pitch word's side not kept", PV, "            if(i == 2u)O.lend.half[1] = (uint16_t)value;", LEND),
    ("any register's word kept as the pitch's", PV, "            O.lend.half[1] = (uint16_t)(value | side << 10);", LEND),
    ("the pitch word not kept", PV + "\n", "", LEND),
    # (The SILENT branch: LEND's twins of RETURN's three, and of a lead.)
    ("a play lent for a register moved never returns", SILENT_LINE,
     SILENT_LINE.replace("AUDIO64)back", "AUDIO64 && O.why_detail != 0x10u)back"), LEND),
    ("the music never returns (LEND)", "TAKE && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)back(b, busy);", "TAKE && 0)back(b, busy);",
     LEND),
    ("a take returns under any family (LEND)", "TAKE && O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)back(b, busy);",
     "TAKE)back(b, busy);", LEND),
    ("a silence for any reason returns (LEND)", SILENT_LINE, "if(O.family == KUI_TOY_CDDA_FAMILY_AUDIO64)back(b, busy);", LEND),
    ("the run's least lead not begun (LEND)", "        if(!O.keys)O.lead_run = UINT32_MAX;\n", "", LEND),
]


WAY = {"VOLUME": 1, "ADPCM": 0, "SPARE": 0, "AUDIO64": 0, "RETURN": 0, "LEND": 0}


def run(index, work):
    mutation = MUTATIONS[index]
    name, old, new = mutation[:3]
    switches = dict(WAY, **(mutation[3] if len(mutation) > 3 else {}))
    text = OUTPUT.read_text()
    for old, new in zip(*((old, new) if isinstance(old, tuple) else ((old,), (new,)))):
        if text.count(old) != 1:
            return index, "not applied (%d matches)" % text.count(old)
        text = text.replace(old, new)
    directory = Path(work) / ("m%03d" % index)
    directory.mkdir(parents=True, exist_ok=True)
    mutated = directory / "toy_cdda_output.c"
    mutated.write_text(text)
    binary = directory / "test"
    built = subprocess.run([os.environ.get("HOST_CC", "cc")] + FLAGS +
                           ["-DKUI_TOY_CDDA_%s=%d" % item for item in sorted(switches.items())] + [str(TEST), str(mutated), "-o", str(binary)], cwd=ROOT, capture_output=True, text=True)
    if built.returncode:
        (directory / "log.txt").write_text(built.stdout + built.stderr)
        return index, "did not build"
    try:
        result = subprocess.run([str(binary)], cwd=ROOT, capture_output=True, text=True, timeout=600,
                                env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
    except subprocess.TimeoutExpired:
        return index, "did not end"
    log = result.stdout + result.stderr
    (directory / "log.txt").write_text(log)
    if result.returncode == 0:
        return index, "SURVIVED"
    if "test_toy_cdda_output.c:" in log or "AddressSanitizer" in log or "runtime error" in log:
        return index, "caught"
    return index, "failed otherwise"


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--work")
    parser.add_argument("--only", help="run the mutations whose name holds this text")
    parser.add_argument("--needs", help="run the mutations of code only builds with this switch have (AUDIO64 ...)")
    parser.add_argument("--way", default="100", choices=("100", "110", "111", "1111", "11111", "111111"),
                        help="VOLUME, ADPCM, SPARE, AUDIO64, RETURN, LEND")
    args = parser.parse_args()
    WAY.update(VOLUME=int(args.way[0]), ADPCM=int(args.way[1]), SPARE=int(args.way[2]), AUDIO64=int((args.way + "0")[3]),
               RETURN=int((args.way + "00")[4]), LEND=int((args.way + "000")[5]))
    work = args.work or tempfile.mkdtemp(prefix="toy-cdda-output-mutations-")
    print("mutations in", work)
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        chosen = [i for i in range(len(MUTATIONS)) if (not args.only or args.only in MUTATIONS[i][0]) and
                  (not args.needs or (MUTATIONS[i][3] if len(MUTATIONS[i]) > 3 else {}).get(args.needs) == 1) and
                  all(WAY[k] == v for k, v in (MUTATIONS[i][3] if len(MUTATIONS[i]) > 3 else {}).items() if k != "VOLUME")]
        results = sorted(pool.map(lambda i: run(i, work), chosen))
    bad = [(i, r) for i, r in results if r != "caught"]
    for i, r in results:
        print("%-9s %s" % (r, MUTATIONS[i][0]))
    if bad:
        sys.exit("FAIL %d of %d mutations not caught: %s" % (len(bad), len(results),
                 "; ".join("%s (%s)" % (MUTATIONS[i][0], r) for i, r in bad)))
    print("PASS Test 85 output mutations (way %s): all %d caught by the output test" % (args.way, len(results)))


if __name__ == "__main__":
    main()
