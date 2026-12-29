#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The saved reports of a CD-music test's STREAM.TXT (Tests 84 to 105), each
with its CD rows spelled out.

usage: python3 -I tools/toy_cdda_report.py STREAM.TXT

The file is the survey file of tools/toy_survey.py: a header sector and
three sectors a slot (the launch record and two of report text). Every
slot that was launched is printed as it stands, and under it what the rows
CD P, CD ST, CD O and CD C say (docs/cdda-background-test-85.md to
docs/cdda-background-test-90.md, The report), and from Test 104 on what CD T
and CD TF say of the game's two spare timers
(docs/cdda-background-test-104.md). Nothing is written."""
import sys

TICK = 781250.0
PHASE = {0: 'off', 1: 'priming', 2: 'playing', 3: 'silent'}
WHY = {0: 'none', 1: 'no admitted driver', 2: 'the sound CPU held', 3: 'another driver came', 4: 'records prove nothing',
       5: 'the ring', 6: 'a channel taken', 7: 'a key dropped too often', 8: 'the timer'}
RING = {1: 'no place among the table\'s pairs', 2: 'a pair came to lie in it', 3: 'a guard line overwritten'}
FAMILY = {0: 'none', 1: 'MANATEE 2', 2: 'MANATEE 1 from 1.01.37', 3: 'older MANATEE 1', 4: 'NAMIHEI', 5: 'AUDIO64',
          8: 'AICADRV'}
# Reason 4's detail (Test 88): the records are proved and leave no pair;
# (Test 93) the driver is AUDIO64's MIDI/DA hybrid, which is not admitted.
PROOF = {1: 'the split leaves no two stream ports', 2: 'AUDIO64\'s MIDI/DA hybrid, its ports\' base word 00801800: not admitted'}
STATE = {0: 'idle', 1: 'playing', 2: 'paused', 3: 'ended', 4: 'clock lost'}
KIND = {0: '16-bit samples in a place of the table\'s', 1: 'ADPCM in a place of the table\'s',
        2: '16-bit samples in the driver\'s spare memory', 3: 'ADPCM in the driver\'s spare memory'}
# Test 94 (RETURN): RT in RING's place. Every build with it keeps the ring in
# the driver's spare memory, whose place the family names (the output's
# SPARE_GEN2, SPARE_GEN1 and SPARE_AUDIO64): MANATEE 2's, both MANATEE 1's and
# NAMIHEI's, AUDIO64's. A report with no family (the driver lost, or started
# again, after the ring was placed) does not hold it. AUDIO64's is taken from
# the frames, its ring running to the DSP ring at 0x10000 less 64 bytes of
# guards: 12,224 frames at 0xD000 before fix A, 12,160 at 0xD040 after it
# (docs/cdda-fix-a-spec.md), so reports from either read right.
SPARE = {1: 0x16000, 2: 0x15000, 3: 0x15000, 4: 0x15000, 8: 0x1DC400}
AUDIO64, AUDIO64_END = 5, 0x10000


def spare(family, frames):
    """The ring's place in the family's spare memory, or None."""
    return AUDIO64_END - 64 - frames if family == AUDIO64 else SPARE.get(family)
STEP = 65536.0                  # (RT's high half: the holds in whole 2^16 ticks of TMU0)
LEND_ROW = 'CD O MX MV L2 WR LOST'   # (Test 95, LEND)
# Test 104 (WHOSE): why the reader let go of a spare timer of the game's
# (include/kui/toy_wire_report.h, KUI_WIRE_LOST_*).
LET_GO = {1: 'a handler of the game\'s was in the timer\'s entry', 2: 'outside a wait the timer was running',
          3: 'outside a wait it was stopped, but its registers were not as the reader left them',
          4: 'under a wait its control was not the reader\'s',
          5: 'under a wait its control was the reader\'s, but it was stopped, or its reload or count was not the '
             'reader\'s',
          6: 'the game\'s vector base was no longer the admitted one', 7: 'the game\'s table had been set up anew'}
TIMERS_ROW, FIRST_ROW = 'CD T ON OFF ST LS COR CNT', 'CD TF A B'
# Test 105 (SHUT): the windows given up at sectors that fail as stored, and
# whether the rule ended the windows (docs/cdda-edc-rule-study.md). The
# second label is the forced launch's build.
SHUT_ROWS = ('CD E OW ER WT BAD ST SRC', 'CD EC OW ER WT BAD ST SRC')


def pitch(word):
    """A channel's pitch register: OCT (bits 14-11, signed) and FNS (9-0), as Hz."""
    octave = (word >> 11 & 15) - (16 if word & 0x4000 else 0)
    return octave, word & 0x3ff, 44100.0 * 2.0 ** octave * (1.0 + (word & 0x3ff) / 1024.0)


def ms(ticks):
    return '%.2f ms' % (ticks * 1000.0 / TICK)


def which(bits):
    """Bit 1 TMU1, bit 2 TMU2."""
    names = [name for bit, name in ((2, 'TMU1'), (4, 'TMU2')) if bits & bit]
    return ' and '.join(names) if names else 'none'


def shut(e, forced):
    """Test 105 (SHUT): the read-ahead windows, and the rule after three that fail as stored."""
    opened, errors, waiting, bad, word, source = e
    counted, row = word >> 4, word & 15
    print('   read-ahead windows (Test 105%s): %d opened for ordinary reads, %d given up for an error, %d given up '
          'because a waiting read saw no growth for a quarter second; %d sectors failed their check' %
          (', the forced launch\'s build' if forced else '', opened, errors, waiting, bad))
    if source == 1:
        state = 'the disc is a source of windows'
    elif source:
        # 2: the stage found the data track stored as 2,048-byte sectors (toy_movie_iso_stage.inc), which
        # carry no check words; the reader asks for 1 exactly, so there are no windows on such a disc.
        state = ('the disc is no source of windows: its data track is stored without the sectors\' check words '
                 '(source %d, set at the start; not the rule)' % source)
    elif row >= 3:
        state = 'the rule has ended the windows for this session'
    else:
        state = ('the disc is no source of windows: the rule ended them before these statistics began, or the disc '
                 'never was one')
    print('   the rule: %d windows that held nothing given up at a sector that failed twice as stored, the row at %d; '
          '%s' % (counted, row, state))


# The serial route bound again (docs/cdda-sci-route-rebind-spec.md, 2.9):
# bits 18 to 20 of the timers' first word hold a cause, bits 21 to 31 the
# re-binds done in the session.
ROUTE_CAUSE = {1: 'BASE, the live vector base was not the saved one',
               2: 'OTHER, an entry held a handler that is neither the callback nor the default',
               3: 'HALF, one entry held the default and the other did not',
               4: 'RESIDENT, the low reader\'s descriptor did not prove',
               5: 'WORDS, the cookie or a saved word was not as bound',
               6: 'VERIFY, the entries did not read back; the default was written back',
               7: 'FULL, 2047 re-binds were done'}


def timers(t, f):
    """Test 104 (WHOSE): the session's memory of the game's two spare timers."""
    on, off, state = t[0], t[1], t[2]
    let_go, reason, mode = state >> 16 & 255, state >> 8 & 15, state >> 12 & 15
    print('   the reader\'s timer (Test 104): %s streams begun with a spare timer of the game\'s, %s without one; a stream '
          'has had: %s; not taken again in this session: %s' %
          ('%d' % on if on < 0xffff else '65535 or more', '%d' % off if off < 0xffff else '65535 or more',
           which(state >> 4 & 15), which(state & 15)))
    print('   timers let go: %s; waits under a timer that the clock ended: %s; entries of the timer\'s callback outside a '
          'wait: %s' % ('%d' % let_go if let_go < 255 else '255 or more', '%d' % (state >> 24 & 15) if
                        (state >> 24 & 15) < 15 else '15 or more', '%d' % (state >> 28) if state >> 28 < 15 else
                        '15 or more'))
    if reason:
        print('   the first let go: TMU%d, %s: %s; as the reader read it before writing anything: start bits %02X, control '
              '%04X, reload %08X, count %08X' %
              (mode & 7, 'a wait stood armed' if mode & 8 else 'no wait stood armed', LET_GO.get(reason, 'reason %d' % reason),
               t[3] & 0xff, t[3] >> 8 & 0x3ff, t[4], t[5]))
    route = t[3] >> 18
    if route:
        count, cause = route >> 3, route & 7
        print('   the serial route: bound again %d time%s; %s' %
              (count, '' if count == 1 else 's',
               'no refusal' if not cause else
               ('first refusal: %s' if cause < 6 else 'stopped: %s') % ROUTE_CAUSE[cause]))
    if f is None:
        return
    a, b = f
    if not a & 0x80000000:
        print('   no stream start recorded in this session')
    else:
        entries = ('the vector base was not the admitted one, the entries not read' if a & 1 << 26 else
                   'entries not the game\'s default: %s' % which(a >> 23 & 6))
        chosen = [name for bit, name in ((27, 'reload'), (28, 'count')) if a & 1 << bit]
        print('   at the session\'s first stream start: start bits %02X, priorities %04X; %s; TMU1\'s control %04X, TMU2\'s '
              '%04X%s' % (a & 0xff, a >> 8 & 0xffff, entries, b & 0xffff, b >> 16,
                          '; the chosen timer\'s %s read all ones' % ' and '.join(chosen) if chosen else ''))
    marks = [text for bit, text in ((29, 'a control read back at arming was not 0022'),
                                    (30, 'a timer put back did not read back as found')) if a & 1 << bit]
    print('   read-back marks: %s' % ('; '.join(marks) if marks else 'none'))


def read(rows, v):
    # (Test 96, RESERVE: CD O HB KB SKIP and CD O MX LOST, without LONG, TICK,
    # MV, L2 and WR. They are read as Test 95's rows with those fields 0, and
    # said not kept.)
    reserve = 'CD O MX LOST' in v
    # (Test 99, RESERVE: N's third byte counts the game's plays over the
    # marks found while the music was silent, and LOST's second byte is the
    # most of ports 0 to 61 free at a take or at such a play: PIPE, AHEAD
    # and X are not written.)
    test = next((int(r.split()[1]) for r in rows if r.startswith('TEST ') and r.split()[1:2] and
                 r.split()[1].isdigit()), 0)
    marks = reserve and test >= 99
    if reserve:
        m = v['CD O MX LOST']
        v[LEND_ROW] = [m[0], 0, 0xffff, 0, m[1]]
        print('   Test 96 (RESERVE): MV, L2, WR, LONG and TICK not kept; the numbers below from them are 0, not counts')
    if 'CD O HB KB SKIP' in v:
        h = v['CD O HB KB SKIP']
        v['CD O HB LONG TICK KB SKIP'] = [h[0], 0, 0, h[1], h[2]]
    if 'CD P P2 PA RE END LAP' in v:
        p = v['CD P P2 PA RE END LAP']
        print('   the game: %d PLAY, %d PLAY2, %d PAUSE, %d RELEASE; %d plays ended, %d laps' % tuple(p))
    if 'CD ST RD KEEP REF LOST PJ' in v:
        s = v['CD ST RD KEEP REF LOST PJ']
        # (Test 102, PICKUP: a data read seen while the drive plays ends the
        # play, so RD counts the plays a read ended, and nothing is kept at 3.)
        reads = ('%d plays ended by a data read of the game\'s, %d read steps kept at 3' if test >= 102 else
                 '%d data reads during a play, %d read steps kept at 3') % (s[1], s[2])
        print('   the drive at the save: %s, first track %d, repeat byte %02X, generation byte %02X; %s; '
              '%d plays refused, %d lost; %d positions from the play' %
              (STATE.get(s[0] & 255, '?'), s[0] >> 24, s[0] >> 16 & 255, s[0] >> 8 & 255, reads, s[3], s[4], s[5]))
    returned = 'CD O ST V ID RT N' in v
    lend = LEND_ROW in v
    if 'CD O ST V ID RING N' in v or returned:
        o = v.get('CD O ST V ID RING N') or v['CD O ST V ID RT N']
        why, detail, family = o[0] >> 4 & 15, o[0] >> 16, o[0] >> 8 & 15
        # (Test 94: a return clears the reason, which is then the present
        # silence's, not the play's first.)
        print('   the output: %s; reason%s: %s%s; family %s; keys dropped in the play %d' %
              (PHASE.get(o[0] & 15, '?'), ' (the present silence\'s)' if returned else '', WHY.get(why, '?'),
               (' (%s)' % RING.get(detail, 'detail 0x%X' % detail)) if why == 5 else
               (' (%s)' % PROOF[detail]) if why == 4 and detail in PROOF else
               ' (detail 0x10: lent for a register the game moved within a second of the key-on of a ring begun again for '
               'a moved register)'
               if lend and why == 6 and detail == 0x10 else (' (detail 0x%X)' % detail if detail else ''),
               FAMILY.get(family, '?'), o[0] >> 12 & 15))
        # (AUDIO64's version bytes, 01 50 or 01 5A and a letter: 1.80 or 1.90 and the build's letter.)
        minor, build = o[1] >> 8 & 255, o[1] >> 16 & 255
        named = ('%d.%d%c' % (o[1] & 255, minor, build) if (o[1] & 255) == 1 and minor in (0x50, 0x5a) and 0x61 <= build <= 0x7a
                 else '%d.%02X.%02X' % (o[1] & 255, minor, build))
        print('   the driver seen: version word %08X (%s), date hash %04X; channels %d and %d' %
              (o[1], named, o[2] & 0xffff, o[2] >> 16 & 255, o[2] >> 24))
        frames = o[4] & 0xffff
        if frames:
            print('   the ring: at %s, %d frames a plane (%.0f ms); %s; %s' %
                  ('0x%06X' % o[3] if not returned else
                   '0x%06X (the family\'s spare memory: RT has RING\'s place)' % spare(family, frames)
                   if spare(family, frames) is not None else
                   'a place not in the report (RT has RING\'s place, and with no family the driver was lost or started '
                   'again after the ring was placed)', frames, frames / 44.1,
                   ('the game\'s plays over the marks, seen while the music was silent: %d' % (o[4] >> 16 & 255))
                   if marks else 'places not counted (Test 95)' if lend else 'places taken %d' % (o[4] >> 16 & 255),
                   KIND.get(o[4] >> 24, 'kind %d' % (o[4] >> 24))))
        else:
            print('   the ring: none placed; %s' % ('places not counted (Test 95)' if lend else
                                                   'places taken %d' % (o[4] >> 16 & 255)))
        if returned:
            # (Test 94: RT's low half counts the returns: each a second of
            # both ports' playing bytes 0 passed in a play lent to AUDIO64's
            # game, and the ring begun again; not that the music was heard
            # again. Its high half the game's holds before them: each from
            # the take's look to the last look that found a port playing, in
            # whole steps of 83.9 ms. A take that a pause, a new play or the
            # save came after, or that was still lent, is not in it; nor is
            # one under MANATEE or NAMIHEI, where a take is the play's end,
            # nor one whose driver was lost or started again.)
            back, steps = o[3] & 0xffff, o[3] >> 16
            held = steps * STEP / TICK
            rest = ''
            for row in ('CD O KEY RST UND CLK DRP TK', 'CD O KEY RST UND ANC DRP TK'):
                if row in v:
                    # (Test 95: a play lent for a register the game moved
                    # returns as a take's does; RT counts both. MANATEE and
                    # NAMIHEI lend nothing.)
                    lends = v[LEND_ROW][4] & 255 if lend else 0
                    takes = (v[row][5] & 0xffff) + lends
                    lent = lend and family in (0, 5)
                    # (LOST's lends byte stops at 255: no count of the plays
                    # not followed by a return is made from it.)
                    if lends == 255:
                        rest = '; of %d takes and 255 or more lent plays, how many were not followed by a return is not ' \
                               'known' % (takes - lends)
                    else:
                        rest = '; %d of %d %s not followed by a return (%s)' % (
                            max(takes - back, 0), takes, ('lent play' if takes == 1 else 'lent plays') if lent else
                            ('take' if takes == 1 else 'takes'),
                            'a pause, a new play or the save came first, or the play was still lent' if family == 5 else
                            'the driver was lost or started again, which ends a lent play; the takes\' family is not in '
                            'the report' if not family else 'under this family a take is the play\'s end')
            print('   %d return%s (RT: each a second of both ports\' playing bytes 0 passed in a lent play, the ring begun '
                  'again; not that the music was heard again); the game held the channels %.1f s in all before them%s, in '
                  'whole steps of 83.9 ms%s' %
                  (back, '' if back == 1 else 's', held, ' (%.2f s a time)' % (held / back) if back else '', rest))
    for row, fourth in (('CD O KEY RST UND ANC DRP TK', 'for the clocks\' margin'),             # Tests 85 and 86
                        ('CD O KEY RST UND CLK DRP TK', 'for a count TMU0 did not bear out')):    # Tests 87 and 88
        if row in v:
            k = v[row]
            print('   %d key-ons; %d rings begun again (%d for a ring run dry, %d %s); %d keys dropped by the '
                  'driver, %d channels found keyed on; %d channels taken, %d registers put back' %
                  (k[0], k[1], k[2], k[3], fourth, k[4] & 0xffff, k[4] >> 16, k[5] & 0xffff, k[5] >> 16))
            if lend:
                # (Test 95: MV's low half is the rings begun again under
                # AUDIO64 for a register moved; what is left of RST is the
                # drops', the lost guards' and the lost bytes', and under
                # MANATEE and NAMIHEI a register moved, which no count splits.)
                moved = v[LEND_ROW][1] & 0xffff
                family = v['CD O ST V ID RT N'][0] >> 8 & 15 if 'CD O ST V ID RT N' in v else 0
                print('   of the %d rings begun again: %d run dry, %d for the clock, %d for a register the game moved a '
                      'second and more into the ring (no start over spent); the other %d for a key dropped, a guard lost '
                      'or bytes lost in a fill%s' % (k[1], k[2], k[3], moved, max(k[1] - k[2] - k[3] - moved, 0),
                                                     '' if family == 5 else ', or a register moved (a start over spent)'))
    if 'CD O HB LONG TICK KB SKIP LV' in v or 'CD O HB LONG TICK KB SKIP' in v:
        h = v.get('CD O HB LONG TICK KB SKIP LV') or v['CD O HB LONG TICK KB SKIP']
        music = h[3] * 1024 / 176400.0
        print('   %d heartbeats used the bus: %s in all, %s each on average, the longest %s; %d KiB of audio taken '
              '(%.1f s of music)' % (h[0], ms(h[2]), ms(h[2] / h[0]) if h[0] else '-', ms(h[1]), h[3], music))
        if h[0] and h[3]:
            print('   so %.0f bytes of audio a heartbeat, and %.1f heartbeats a second of music' %
                  (h[3] * 1024.0 / h[0], h[0] / music))
        # (Test 94: the row without LV; the levels follow from the CD mixers
        # in MX by the output's rule, the larger of the two levels.)
        print('   heartbeats not made for SR.BL %d, for a G2 transfer %d; bus waits run out %d; stores refused %d; %s' %
              (h[4] >> 24, h[4] >> 16 & 255, h[4] >> 8 & 255, h[4] & 255,
               'levels %04X and %04X' % (h[5] & 0xffff, h[5] >> 16) if len(h) > 5 else
               'levels not kept (they follow from MX, the CD mixers)'))
        # (Test 94: UND a minute of music, beside Test 93's 15 in 483 s.)
        for row in ('CD O KEY RST UND CLK DRP TK', 'CD O KEY RST UND ANC DRP TK'):
            if row in v and music and returned:
                print('   rings run dry %d in %.1f s of music: %.2f a minute' % (v[row][2], music, v[row][2] * 60.0 / music))
    lost = None
    if 'CD O MX FB PRIME SIL LOST' in v:      # Test 85
        m = v['CD O MX FB PRIME SIL LOST']
        print('   the CD mixers as last read: %04X and %04X; MANATEE 2\'s level bytes %02X %02X, stood in %d times; priming '
              '%s; %d frames of silence' % (m[0] & 0xffff, m[0] >> 16, m[1] & 255, m[1] >> 8 & 255, m[1] >> 16, ms(m[2]), m[3]))
        lost = m[4]
    m = v.get('CD O MX M1 FB AT TM LOST') or v.get('CD O MX LD FB AT TM LOST') or v.get('CD O MX LD L2 AT TM LOST')
    if 'CD O MX M1 FB AT TM LOST' in v:       # Test 86
        print('   the CD mixers as last read: %04X and %04X; as first read with something in them: %04X and %04X; MANATEE '
              '2\'s level bytes %02X %02X, stood in %d times' %
              (m[0] & 0xffff, m[0] >> 16, m[1] & 0xffff, m[1] >> 16, m[2] & 255, m[2] >> 8 & 255, m[2] >> 16))
    if 'CD O MX LD FB AT TM LOST' in v:       # Tests 87 and 88
        lead, gap = m[1] & 0xffff, m[1] >> 16
        print('   the CD mixers as last read: %04X and %04X; MANATEE 2\'s level bytes %02X %02X, stood in %d times' %
              (m[0] & 0xffff, m[0] >> 16, m[2] & 255, m[2] >> 8 & 255, m[2] >> 16))
        print('   the least a look found the ring ahead of the chip: %s frames (%.0f ms; under 241 the ring has run dry); '
              'the longest wait between two looks at a running ring: %.1f ms' %
              ('65535 or more' if lead == 0xffff else str(lead), lead / 44.1, gap * 64 * 1000.0 / TICK))
    # (Test 89's L2 and TB say something only of a ring that was keyed on.)
    keys = None
    for row in ('CD O KEY RST UND CLK DRP TK', 'CD O KEY RST UND ANC DRP TK'):
        if row in v:
            keys = v[row][0]
    if lend:                                  # Test 95
        m5 = v[LEND_ROW]
        run, fb = m5[2] & 0xffff, m5[2] >> 16
        print('   the CD mixers as last read: %04X and %04X; MANATEE 2\'s level bytes stood in %d times' %
              (m5[0] & 0xffff, m5[0] >> 16, fb))
        print('   the least a look a second and more into its ring found the ring ahead of the chip: %s (the least of '
              'every look, and the longest wait between two looks, not kept)' %
              ('no such look' if run == 0xffff or not keys else '%d frames (%.0f ms)' % (run, run / 44.1)))
        word = m5[1] >> 16
        if word:
            # (Bit 10, which the chip does not use: the right plane's channel.)
            octave, fns, hz = pitch(word & 0xfbff)
            last = 'the last pitch word the running look found the game had written: %04X on channel %d (OCT %+d, FNS %d: ' \
                   '%.0f Hz)' % (word & 0xfbff, 63 if word & 0x400 else 62, octave, fns, hz)
        else:
            last = 'no pitch the game wrote found by a running look'
        print('   rings begun again for a register the game moved a second and more into the ring: %d; %s' %
              (m5[1] & 0xffff, last))
        idle, found = m5[3] & 0xffff, m5[3] >> 16
        print('   looks of a lent play with both ports idle: %d (about %.1f s at 60 a second); %d of them found a pitch '
              'the game had written, put back (each look reads one of the two channels, in turn)' %
              (idle, idle / 60.0, found))
        lends = m5[4] & 255
        print('   plays lent for a register the game moved within a second of the key-on of a ring begun again for a '
              'moved register: %s; AT and TM (the driver\'s count beside TMU0) not kept (Test 95)' %
              ('255 or more' if lends == 255 else lends))
        print('   (lends and RT rising together, about 40 a minute, with MV near 0 would be a play lent and returned over '
              'and over: a game writing a pitch every second or two)')
        if 'CD C VIS TICK HB LONG RND SEEK' in v and ('CD O HB LONG TICK KB SKIP' in v):
            hb, visiting = v['CD O HB LONG TICK KB SKIP'][0], v['CD C VIS TICK HB LONG RND SEEK'][2]
            print('   heartbeats without a visit of the card\'s: %d of %d (mostly looks of a silent play while the drive '
                  'played: about %.0f s at 60 a second)' % (hb - visiting, hb, (hb - visiting) / 60.0))
        lost = m5[4] & ~255
    if 'CD O MX LD L2 AT TM LOST' in v and not keys:
        print('   the CD mixers as last read: %04X and %04X; no ring was keyed on: no lead to give' % (m[0] & 0xffff, m[0] >> 16))
    elif 'CD O MX LD L2 AT TM LOST' in v:     # Test 89
        lead, gap, run = m[1] & 0xffff, m[1] >> 16, m[2] & 0xffff
        print('   the CD mixers as last read: %04X and %04X; MANATEE 2\'s level bytes stood in %d times' %
              (m[0] & 0xffff, m[0] >> 16, m[2] >> 16))
        print('   the least a look found the ring ahead of the chip: %s frames (%.0f ms; under 241 the ring has run dry); '
              'a second and more into its ring: %s; the longest wait between two looks at a running ring: %.1f ms' %
              ('65535 or more' if lead == 0xffff else str(lead), lead / 44.1,
               'no such look' if run == 0xffff else '%d frames (%.0f ms)' % (run, run / 44.1), gap * 64 * 1000.0 / TICK))
    if 'CD W BL AH CU' in v or 'CD W BL AH CU TB' in v:   # Test 89
        w = v.get('CD W BL AH CU') or v.get('CD W BL AH CU TB')
        print('   why the audio\'s stream ended at a block: a CRC16 that fails %d, a lost start token %d, two readings %d, '
              'lost bytes the CRC16 does not mend %d; overruns inside a run %d, runs not started again for want of room %d' %
              (w[0] & 0xffff, w[0] >> 16, w[1] & 0xffff, w[1] >> 16, w[2] & 0xffff, w[2] >> 16))
        if len(w) > 3 and not keys:
            print('   the sound chip\'s timers B and C: not read (no ring was keyed on)')
        elif len(w) > 3:
            first, vary = (w[3] >> 24, w[3] >> 8 & 255), (w[3] >> 16 & 255, w[3] & 255)
            print('   the sound chip\'s timers B and C, read only: B first read %02X, bits seen to change %02X; C first read '
                  '%02X, bits seen to change %02X (%s)' % (first[0], vary[0], first[1], vary[1],
                  'neither was seen to change, over the looks of the ring\'s heartbeats' if not (vary[0] | vary[1])
                  else 'a count reads back'))
    if 'CD T F0 F1 RA RB RC' in v:            # Test 90
        t = v['CD T F0 F1 RA RB RC']
        if not keys:
            print('   the sound chip\'s timers A, B and C: not read (no ring was keyed on)')
        else:
            words = (t[0] & 0xffff, t[0] >> 16, t[1] & 0xffff)
            # (Pairs are summed only where a look read all six words: with no
            # tick summed for any timer, the first look's late bytes may be
            # no reading at all.)
            late = ('behind its fill, C %02X and B %02X' % (t[1] >> 16 & 255, t[1] >> 24) if any(r >> 16 for r in t[2:5])
                    else 'no tick of a pair summed: the late bytes %02X and %02X may be no reading' % (t[1] >> 16 & 255, t[1] >> 24))
            print('   the sound chip\'s timers, read only, as the first look read them: A %04X, B %04X, C %04X '
                  '(prescale %d, %d, %d; count %02X, %02X, %02X); %s' %
                  (words + tuple(w >> 8 & 7 for w in words) + tuple(w & 255 for w in words) + (late,)))
            for name, r in zip('ABC', t[2:5]):
                steps, ticks = r & 0xffff, (r >> 16) * 16
                if not ticks:
                    print('   timer %s: no pair of reads summed (or under 16 ticks of them)' % name)
                elif steps == 0xffff:
                    print('   timer %s: 65535 steps or more in %s of pairs: more than 44.1 kHz could make; it is reloaded or '
                          'written as it runs' % (name, ms(ticks)))
                elif not steps and ticks < 156250:
                    print('   timer %s: no step in %s of pairs: too little to say (at 344.5 a second, the slowest, it '
                          'steps once in 2.9 ms)' % (name, ms(ticks)))
                elif not steps:
                    print('   timer %s: no step in %s of pairs: it does not count, at any prescale' % (name, ms(ticks)))
                else:
                    # (TMU0 runs 2,500 parts in a million slow against the
                    # chip: Tests 87 to 89.)
                    hz = steps * TICK / ticks
                    chip = hz * 0.9975
                    n = max(0, min(7, round(__import__('math').log2(44100.0 / chip))))
                    print('   timer %s: %d steps in %s of pairs, %.1f a second by TMU0, %.1f by the chip\'s clock; '
                          '44,100 / %d is %.1f (%+.1f%%)' % (name, steps, ms(ticks), hz, chip, 1 << n, 44100.0 / (1 << n),
                                                               (chip * (1 << n) / 44100.0 - 1.0) * 100.0))
    if m is not None:
        o = v.get('CD O ST V ID RING N') or v.get('CD O ST V ID RT N')
        audio64 = o is not None and (o[0] >> 8 & 15) == 5
        if m[3] and audio64:
            # (Test 93: AUDIO64's 0x18C counts its interrupts, one for 44
            # frames where it asks for timer A's alone: 779.5 TMU0 ticks of
            # the chip's time. The ring's clock is TMU0, corrected.)
            ratio = m[4] / (m[3] * 781250.0 * 44.0 / 44100.0)
            print('   AUDIO64\'s count of its interrupts (0x18C, read only): %d in %d of TMU0\'s ticks (%.1f s): %.2f a '
                  'second by TMU0; as timer A\'s at one for 44 frames, TMU0 runs %+.0f parts in a million against the '
                  'sound chip\'s clock, give or take %.0f (the output corrects TMU0 by -2,483)' %
                  (m[3], m[4], m[4] / TICK, m[3] * TICK / m[4], (ratio - 1.0) * 1e6, 2e6 / m[3]))
        elif audio64:
            print('   AUDIO64\'s count of its interrupts (0x18C, read only): still over %d of TMU0\'s ticks (%.1f s): '
                  'the driver asks for no interrupt; the ring\'s clock is TMU0, corrected' % (m[4], m[4] / TICK))
        elif m[3]:
            # (A count is 176.4 frames; in MANATEE 1.01 before build 0x32, 176.)
            slow = o is not None and (o[1] & 0xffff) == 0x0101 and (o[1] >> 16 & 255) < 0x32
            ratio = m[4] / (m[3] * 3125.0 * (176.0 / 176.4 if slow else 1.0))
            print('   the two clocks: %d counts of the driver\'s (%.1f s) in %d of TMU0\'s ticks: TMU0 runs %+.0f parts in '
                  'a million against the sound chip\'s clock, give or take %.0f' %
                  (m[3], m[3] / 250.0, m[4], (ratio - 1.0) * 1e6, 2e6 / m[3]))
        else:
            print('   the two clocks: no count of the driver\'s seen (AT 0, TM %d)' % m[4])
        lost = m[5]
    if lost is not None and marks and test >= 100:
        # (Test 100: the two slots reserved in Toy Commander's own table.)
        state = lost >> 8 & 255
        print('   rings lost to a guard %d; heartbeats without the stack %d' % (lost >> 16 & 255, lost >> 24))
        print('   the game\'s own table of slots at the last heartbeat: %s' %
              ('not Toy Commander\'s program: nothing read or stored' if not state & 0x80 else
               'Toy Commander\'s; slot 62 %s, slot 63 %s' % tuple(
                   'reserved' if state & bit else 'the game\'s' for bit in (1, 2))))
    elif lost is not None and marks:
        print('   rings lost to a guard %d; heartbeats without the stack %d' % (lost >> 16 & 255, lost >> 24))
        free = lost >> 8 & 255
        print('   the most of ports 0 to 61 free at a take or at a play of the game\'s over the marks: %s' %
              ('none counted' if not free else '%d%s' % (free - 1, ' (all 62 playing at each: the game had no lower port)'
                                                         if free == 1 else '')))
    elif lost is not None and lend:
        print('   rings lost to a guard %d; segments the card refused %d; heartbeats without the stack %d' %
              (lost >> 16 & 255, lost >> 8 & 255, lost >> 24))
    elif lost is not None:
        print('   rings lost to a pair of the table %d, to a guard %d; segments the card refused %d; heartbeats without the '
              'stack %d' % (lost & 255, lost >> 16 & 255, lost >> 8 & 255, lost >> 24))
    if 'CD C BLK RB RR PIO WAIT YLD' in v:
        c = v['CD C BLK RB RR PIO WAIT YLD']
        print('   the card: %d blocks handed on (%d rebuilt from their CRC, %.1f%%), %d read again, %d by programmed '
              'transfers, %d visits left one waiting, %d windows given up' %
              (c[0], c[1], 100.0 * c[1] / c[0] if c[0] else 0, c[2], c[3], c[4], c[5]))
    if 'CD C HD HO HX REF DCL ERR' in v:
        c = v['CD C HD HO HX REF DCL ERR']
        print('   streams ended for a read of the game\'s %d, by the audio %d, found ended %d; segments refused %d (reason '
              '%d); streams not begun %d; first error %04X detail %04X' %
              (c[0], c[1], c[2], c[3] & 0xffff, c[3] >> 16, c[4], c[5] & 0xffff, c[5] >> 16))
    if 'CD C VIS TICK HB LONG RND SEEK' in v:
        c = v['CD C VIS TICK HB LONG RND SEEK']
        print('   %d visits for the audio in %d heartbeats (%.2f each): %s in all, %s a visit with the bytes\' way into the '
              'ring, the longest heartbeat %s, the longest reading visit %s; programmed reads %s' %
              (c[0], c[2], c[0] / c[2] if c[2] else 0, ms(c[1]), ms(c[1] / c[0]) if c[0] else '-', ms(c[3]), ms(c[4]),
               ms(c[5])))
    if TIMERS_ROW in v and len(v[TIMERS_ROW]) == 6:
        first = v.get(FIRST_ROW)
        timers(v[TIMERS_ROW], first if first and len(first) == 2 else None)
    for label in SHUT_ROWS:
        if label in v and len(v[label]) == 6:
            shut(v[label], label != SHUT_ROWS[0])


# A Windows CE CD music module's rows (src/loader/armada_ce_stream_report.c):
# one line each, its name and its values.
WINCE = {
    'G': 'music commands|bind status|source bytes|gaps|worker status',
    'W': 'why|node|value|expected|detail',
    'X': 'SR (or restarts)|FPSCR (or buffers freed)|current process|owner|device',
    'P': 'stream status|attempts|plays|refused|last HRESULT',
    'O': 'buffer|capability flags|buffer bytes|free voices|PCM CRC',
    'OM': 'sound driver|phase|gap|events|more',
    'C': 'command|first|last|play cursor|write cursor',
    'D': 'read steps|sectors the game read|last sector asked for|last error|last result|a read under way',
    'R': 'card blocks|polled|streams started|kept|lost bytes|CRC errors|token errors|foreign|repaired|ahead|deferred',
    'RR': 'ended with 0 bytes left|1-128 left|129-384 left|385 or more left|slow receptions|lost bytes when slow|'
          'token bytes|longest token wait|stops|token searches paused',
    'N': 'events|samples|longest worker visit ms|longest music job ms|music jobs',
    'E': 'event (1 start, 2 gap, 3 fault, 5 found, 6 bound, 7 worker)|ms|source bytes|bytes ready|detail',
    'S': 'event (4 one-second sample)|ms|source bytes|bytes ready|flags',
}
WINCE_GAP = ('ms|bytes ready|played since|staged|music read ms',
             'worker away ms|its sleep|since it looked|since source data|since ring data',
             'read status|owner|bytes read|of|retries',
             'game blocks|music blocks|game cut in|worker yields|copy retries')


def read_wince(rows):
    """Each row's values in decimal beside what they are."""
    gap = 0
    for line in rows:
        name, *values = line.split()
        names = WINCE.get(name)
        if name == 'U' and gap < len(WINCE_GAP):
            names, gap = WINCE_GAP[gap], gap + 1
        if not names:
            continue
        try:
            numbers = [int(value, 16) for value in values]
        except ValueError:
            continue
        said = ['%s %s' % (what, 'none' if n == 0xffffffff else n) for what, n in zip(names.split('|'), numbers)]
        print('   %s%s: %s' % ('last gap, ' if name == 'U' else '', name, '; '.join(said)))


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    d = open(sys.argv[1], 'rb').read()

    def sector(i):
        return d[512 * i:512 * (i + 1)].decode('ascii', 'replace')

    for slot in range((len(d) // 512 - 1) // 3):
        launch, a, b = sector(1 + 3 * slot), sector(2 + 3 * slot), sector(3 + 3 * slot)
        if 'LAUNCH' not in launch.split('\n')[0]:
            continue
        print('=' * 78)
        for line in launch.split('\n'):
            if line.strip():
                print(line.rstrip())
        if 'EMPTY' in a.split('\n')[0]:
            print('(no report saved)')
            continue
        rows = [line.strip() for line in (a + b).split('\n') if line.strip()]
        for line in rows:
            print(line)
        v = {}
        for i in range(len(rows) - 1):
            if rows[i].startswith('CD '):
                try:
                    v[rows[i]] = [int(x, 16) for x in rows[i + 1].split()]
                except ValueError:
                    pass
        print('-- read:')
        if rows[0] == 'K-UI WINCE CD MUSIC REPORT':
            read_wince(rows[2:])
            continue
        read(rows, v)


if __name__ == '__main__':
    main()
