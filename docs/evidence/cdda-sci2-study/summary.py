#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The CD music study of SCI2 (docs/cdda-sci2-study.md): totals of the
slots slots.py lists, by the rule the reader had after a lost byte, and
every slot whose ring ran dry. Slots saved twice (a report file carries a
package's earlier slots) are counted once, by title, music, blocks and
heartbeats. usage: python3 -I summary.py slots.tsv"""
import csv
import sys

# Builds with the fixed wait for every audio stream (TOY_CDDA_WAIT_ALL, from
# f44a296bc308 on 11 December 2026; docs/cdda-wait-all-round-1-delivery.md).
WAIT_ALL = {'f44a296bc308', '2e92c839c1aa', '99d6c6eb6b93', '5e4a7842d3c6', '87b0cf7e4123', 'be05b52800ec',
            '372697beaff9', '36dda6dc085a', '005d600b1889', 'ccc4bb8af0f3', '76ed0379abc9', '9d30e9155a1e',
            '40a75f064390', '84b6a23bde6c', '713ffc33dbcf', '75805fbde542'}
WIRE_US = 0.64          # a byte at 12.5 Mbit/s
BLOCK_WIRE = 516        # token, 512 data, 2 CRC, 1 gap (docs/cdda-dry-rings-study.md)


def era(x):
    if x['build'] in WAIT_ALL:
        return 'C: the fixed wait for every audio stream (11 Dec on; the S5 reader\'s rule)'
    if int(x['test']) >= 101:
        return 'B: the fixed wait with a spare timer only (Test 101, 4 Dec, to 11 Dec)'
    return 'A: no fixed wait (Tests 81 to 100)'


def f(x, k):
    try:
        return float(x[k])
    except ValueError:
        return 0.0


def main():
    rows = list(csv.DictReader(open(sys.argv[1]), delimiter='\t'))
    seen, music = set(), []
    for x in rows:
        if f(x, 'music_s') <= 0:
            continue
        key = (x['title'], x['music_s'], x['blocks'], x['hb'])
        if key in seen:
            continue
        seen.add(key)
        music.append(x)
    print('%d slots saved, %d with music, %d once each' % (len(rows), sum(f(x, 'music_s') > 0 for x in rows),
                                                          len(music)))
    for name in sorted({era(x) for x in music}):
        g = [x for x in music if era(x) == name]
        sec = sum(f(x, 'music_s') for x in g)
        dry = sum(f(x, 'dry') for x in g)
        blocks = sum(f(x, 'blocks') for x in g)
        rebuilt = sum(f(x, 'rebuilt') for x in g)
        rereads = sum(f(x, 'rereads') for x in g)
        # The overrun count is in the reports from Test 89 on; earlier slots are left out of its rate.
        counted = [x for x in g if f(x, 'wire_row')]
        csec = sum(f(x, 'music_s') for x in counted)
        over = sum(min(f(x, 'overruns'), 65535) for x in counted)
        capped = sum(f(x, 'overruns') >= 65535 for x in counted)
        rates = sorted(f(x, 'overruns') / f(x, 'music_s') for x in counted)
        pio, pio_ms = sum(f(x, 'pio') for x in g), sum(f(x, 'pio_ms') for x in g)
        vis_ms, vis_hb = sum(f(x, 'visit_ms') for x in g), sum(f(x, 'vis_hb') for x in g)
        ends = sum(f(x, 'game_read_ends') for x in g)
        errors = sum(f(x, 'crc_fail') + f(x, 'token_lost') for x in g)
        longest = max(f(x, 'longest_hb_ms') for x in g)
        dried = [x for x in g if f(x, 'dry') > 0]
        print('\n== %s' % name)
        print('slots with music %d (titles %d); music %.1f min' % (len(g), len({x['title'] for x in g}), sec / 60))
        print('rings run dry %d: %.3f a minute; slots with any %d of %d' % (dry, dry * 60 / sec, len(dried), len(g)))
        print('blocks handed on %d; rebuilt from their CRC %.2f%%; read again %d, %.2f a second' %
              (blocks, 100 * rebuilt / blocks, rereads, rereads / sec))
        print('overruns inside a run %.0f%s, %.2f a second, in the %d slots that count them (%.1f min); by slot, '
              'the least %.2f a second, the median %.2f, the most %.2f' %
              (over, ' (%d slots at the count\'s top)' % capped if capped else '', over / csec, len(counted), csec / 60,
               rates[0], rates[len(rates) // 2] if len(rates) % 2 else (rates[len(rates) // 2 - 1] +
                                                                         rates[len(rates) // 2]) / 2, rates[-1]))
        print('the card\'s own faults (CRC16 failed, start token lost) %d in %d blocks: one in %.0f' %
              (errors, blocks, blocks / errors if errors else float('inf')))
        print('a block by programmed transfers %.3f ms (%d blocks, %.1f s)' % (pio_ms / pio if pio else 0, pio,
                                                                            pio_ms / 1000))
        print('the audio\'s card work a heartbeat %.3f ms on average; the longest heartbeat %.3f ms' %
              (vis_ms / vis_hb if vis_hb else 0, longest))
        print('the wire\'s time for the blocks handed on: %.1f%% of the music\'s time (%d bytes a block at %.2f us)'
              % (100 * blocks * BLOCK_WIRE * WIRE_US / 1e6 / sec, BLOCK_WIRE, WIRE_US))
        print('streams ended for a read of the game\'s %d, %.2f a minute' % (ends, ends * 60 / sec))
        # Re-reads against overruns, slot by slot (30 s of music or more, weighted by music time, reports with the
        # overrun count only): a straight line a + b * overruns. b is the re-reads one overrun brings, a the rate
        # left without overruns.
        fit = [x for x in g if f(x, 'music_s') >= 30 and f(x, 'wire_row') and f(x, 'overruns') < 65535]
        wsum = sum(f(x, 'music_s') for x in fit)
        mx = sum(f(x, 'music_s') * f(x, 'overruns_per_s') for x in fit) / wsum
        my = sum(f(x, 'music_s') * f(x, 'rereads_per_s') for x in fit) / wsum
        sxx = sum(f(x, 'music_s') * (f(x, 'overruns_per_s') - mx) ** 2 for x in fit)
        sxy = sum(f(x, 'music_s') * (f(x, 'overruns_per_s') - mx) * (f(x, 'rereads_per_s') - my) for x in fit)
        syy = sum(f(x, 'music_s') * (f(x, 'rereads_per_s') - my) ** 2 for x in fit)
        b = sxy / sxx
        print('re-reads a second against overruns a second, %d slots of 30 s or more with the overrun count, '
              'weighted by music: '
              '%.3f + %.4f per overrun (r = %.2f)' % (len(fit), my - b * mx, b, sxy / (sxx * syy) ** 0.5))
        quiet = [x for x in fit if f(x, 'overruns_per_s') < 3]
        if quiet:
            qs = sum(f(x, 'music_s') for x in quiet)
            qr, qo = sum(f(x, 'rereads') for x in quiet) / qs, sum(f(x, 'overruns') for x in quiet) / qs
            print('slots with under 3 overruns a second: %d, %.1f min; re-reads %.3f a second, rebuilt %.2f%%, '
                  'overruns %.2f a second; re-reads left after the fit\'s share of their overruns %.3f a second' %
                  (len(quiet), qs / 60, qr, 100 * sum(f(x, 'rebuilt') for x in quiet) /
                   sum(f(x, 'blocks') for x in quiet), qo, qr - b * qo))
        for x in sorted(dried, key=lambda x: -f(x, 'dry')):
            print('  dry %3d in %7.1f s (%5.2f a min) %-40s %s build %s; re-reads %s/s, overruns %s/s, rebuilt %s%%, '
                  'game-read ends %s/min, PIO %s, longest heartbeat %s ms' %
                  (f(x, 'dry'), f(x, 'music_s'), f(x, 'dry_per_min'), x['title'][:40], x['product'], x['build'],
                   x['rereads_per_s'], x['overruns_per_s'], x['rebuilt_pct'], x['game_read_ends_per_min'], x['pio'],
                   x['longest_hb_ms']))


if __name__ == '__main__':
    main()
