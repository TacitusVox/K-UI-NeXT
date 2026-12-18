#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The CD music study of SCI2 (docs/cdda-sci2-study.md): every saved slot
of every console STREAM.TXT in docs/evidence, one tab-separated row each,
with the counts the study reads. The rows are read as
tools/toy_cdda_report.py reads them (its sector layout and row labels);
nothing is written but standard output.

usage: python3 -I slots.py REPO > slots.tsv"""
import glob
import os
import sys

TICK = 781250.0


def slots(path):
    d = open(path, 'rb').read()

    def sector(i):
        return d[512 * i:512 * (i + 1)].decode('ascii', 'replace')

    for slot in range((len(d) // 512 - 1) // 3):
        launch, a, b = sector(1 + 3 * slot), sector(2 + 3 * slot), sector(3 + 3 * slot)
        if 'LAUNCH' not in launch.split('\n')[0] or 'EMPTY' in a.split('\n')[0]:
            continue
        head = {}
        for line in launch.split('\n'):
            p = line.strip().split(None, 1)
            if len(p) == 2 and p[0] in ('BUILD', 'PRODUCT', 'TITLE', 'SURVEY'):
                head.setdefault(p[0], p[1].strip())
        rows = [line.strip() for line in (a + b).split('\n') if line.strip()]
        v = {}
        for i in range(len(rows) - 1):
            if rows[i].startswith('CD '):
                try:
                    v[rows[i]] = [int(x, 16) for x in rows[i + 1].split()]
                except ValueError:
                    pass
        test = next((int(r.split()[1]) for r in rows if r.startswith('TEST ') and r.split()[1:2] and
                     r.split()[1].isdigit()), 0)
        build = next((r.split()[1] for r in rows if r.startswith('BUILD ') and len(r.split()) > 1), '')
        yield slot, head, test, build, v


def row(v, *labels):
    for label in labels:
        if label in v:
            return v[label]
    return None


def main():
    repo = sys.argv[1]
    cols = ['file', 'slot', 'test', 'build', 'product', 'title', 'music_s', 'hb', 'dry', 'restarts', 'blocks',
            'rebuilt', 'rereads', 'pio', 'waits', 'yields', 'crc_fail', 'token_lost', 'overruns', 'no_room',
            'game_read_ends', 'audio_ends', 'found_ended', 'visits', 'visit_ms', 'vis_hb', 'longest_hb_ms',
            'longest_visit_ms', 'pio_ms', 'win_opened', 'dry_per_min', 'rereads_per_s', 'overruns_per_s',
            'rebuilt_pct', 'card_ms_per_hb', 'pio_ms_per_block', 'game_read_ends_per_min', 'wire_row']
    print('\t'.join(cols))
    for path in sorted(glob.glob(os.path.join(repo, 'docs/evidence/**/STREAM*.TXT'), recursive=True)):
        rel = os.path.relpath(path, os.path.join(repo, 'docs/evidence'))
        for slot, head, test, build, v in slots(path):
            h = row(v, 'CD O HB LONG TICK KB SKIP LV', 'CD O HB LONG TICK KB SKIP')
            if h is not None:
                hb, kb = h[0], h[3]
            else:
                h = row(v, 'CD O HB KB SKIP')
                hb, kb = (h[0], h[1]) if h else (0, 0)
            music = kb * 1024 / 176400.0
            k = row(v, 'CD O KEY RST UND CLK DRP TK', 'CD O KEY RST UND ANC DRP TK') or [0] * 6
            c = row(v, 'CD C BLK RB RR PIO WAIT YLD') or [0] * 6
            e = row(v, 'CD C HD HO HX REF DCL ERR') or [0] * 6
            w = row(v, 'CD W BL AH CU', 'CD W BL AH CU TB')
            wire_row = int(w is not None)  # from Test 89; before it, no overrun count
            w = w or [0] * 3
            vis = row(v, 'CD C VIS TICK HB LONG RND SEEK') or [0] * 6
            win = row(v, 'CD E OW ER WT BAD ST SRC') or [0] * 6
            if len(w) < 3:
                w = list(w) + [0] * (3 - len(w))
            overruns = w[2] & 0xffff
            vals = [rel, slot, test, build or head.get('BUILD', ''), head.get('PRODUCT', ''), head.get('TITLE', ''),
                    '%.1f' % music, hb, k[2], k[1], c[0], c[1], c[2], c[3], c[4], c[5], w[0] & 0xffff, w[0] >> 16,
                    overruns, w[2] >> 16, e[0], e[1], e[2], vis[0], '%.2f' % (vis[1] * 1000 / TICK), vis[2],
                    '%.3f' % (vis[3] * 1000 / TICK), '%.3f' % (vis[4] * 1000 / TICK), '%.2f' % (vis[5] * 1000 / TICK),
                    win[0]]
            per_min = (lambda n: '%.2f' % (n * 60.0 / music) if music else '')
            per_s = (lambda n: '%.2f' % (n / music) if music else '')
            vals += [per_min(k[2]), per_s(c[2]), per_s(overruns) if overruns < 0xffff else '>=%s' % per_s(overruns),
                     '%.2f' % (100.0 * c[1] / c[0]) if c[0] else '',
                     '%.3f' % (vis[1] * 1000 / TICK / vis[2]) if vis[2] else '',
                     '%.3f' % (vis[5] * 1000 / TICK / c[3]) if c[3] else '',
                     per_min(e[0]), wire_row]
            print('\t'.join(str(x) for x in vals))


if __name__ == '__main__':
    main()
