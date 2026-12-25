# SPDX-License-Identifier: GPL-3.0-only
# The 19 December launch-timing records for the two stopped games and the
# trial that worked: which K-UI and reader ran, and how long K-UI's
# preparation took. Image paths are not printed.
#
#   python3 -I -B console_records.py <launch-timing.txt>
import sys

PRODUCTS = ('6107181', 'T1204M', 'T15108D')
KEYS = ('build', 'product', 'state', 'reader', 'virtual_vmu', 'source_module_path',
        'source_module_build', 'metric.module_crc32', 'metric.mde_bytes')


def records(text):
    rec = None
    for line in text.splitlines():
        if line.startswith('KUI native UI launch timing'):
            if rec:
                yield rec
            rec = {}
            continue
        if rec is None or ': ' not in line:
            continue
        k, v = line.split(': ', 1)
        rec[k] = v
    if rec:
        yield rec


def ms(rec, key):
    for part in rec.get(key, '').split():
        if part.startswith('ms='):
            return part[3:]
    return '-'


def main():
    with open(sys.argv[1], encoding='utf-8', errors='replace') as f:
        text = f.read()
    n = 0
    for rec in records(text):
        if rec.get('build') != 'cc6766ddcea1' or rec.get('product') not in PRODUCTS:
            continue
        n += 1
        print('-- record %d' % n)
        for k in KEYS:
            print('  %s: %s' % (k, rec.get(k, '-')))
        print('  total.action_to_ready ms: %s; mde_read_hash ms: %s; track_map ms: %s' % (
            ms(rec, 'total.action_to_ready'), ms(rec, 'phase.mde_read_hash'), ms(rec, 'phase.track_map')))


if __name__ == '__main__':
    main()
