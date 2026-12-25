#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CD music study of cause 2 (4 Wheel Thunder): the short start (trial_short.py) in K-UI's real Games launcher, on made-up
discs. Uses the repository's own route test (tests/test_games_native_cdda_route.py) for the cards, discs and launches.
SCRATCH: trial_short.py's OUT, a symlink copy of TREE's src, include and tests with links to TREE's other entries.
usage: short_route.py TREE SCRATCH"""
import hashlib, importlib.util, sys, tempfile, zlib
from pathlib import Path
TREE, SCRATCH = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
spec = importlib.util.spec_from_file_location('route', TREE / 'tests/test_games_native_cdda_route.py')
R = importlib.util.module_from_spec(spec); spec.loader.exec_module(R)
R.ROOT = SCRATCH
from test_games_library_images import private_formatter
from test_loader_probe_images import partition_image
RAW, DATA = 2352, 2048
real_run = R.run
def with_short(command, env=None):
    if '-DKUI_NATIVE_DIRECT_START=1' in command:
        command = [*command, '-DKUI_NATIVE_SHORT_START=1', 'src/core/native_short_start.c', '-Wl,--wrap=kui_native_short_start_candidate']
    return real_run(command, env)
FILE, CUT = 30000, 9000                     # a boot file of 15 sectors whose last 9,000 bytes are never used
program = bytes((n * 73 + (n >> 8) * 11 + 5) & 255 for n in range(FILE - CUT))
tail = b'SEGA SEGAKATANA ' + bytes((n * 31 + 7) & 255 for n in range(CUT - 16))
def disc(folder, change=None, row=True):
    R.make_disc(folder, executable=program + tail)
    t = folder / 'track03.bin'; raw = bytearray(t.read_bytes()); at = lambda s, o=0: s * RAW + 16 + o
    ip = zlib.crc32(b''.join(bytes(raw[at(n):at(n) + DATA]) for n in range(16)))
    if change == 'program': raw[at(21, 500)] ^= 1
    if change == 'tail': raw[at(21 + (FILE - 1) // DATA, 100)] ^= 1
    if change == 'boot sectors': raw[at(3, 77)] ^= 1
    t.write_bytes(bytes(raw))
    if row: (folder / 'short.row').write_text('KUI-TEST V1.000 JUE 1ST_READ.BIN %08x %d %d %s\n' % (ip, FILE, FILE - CUT, hashlib.sha256(program).hexdigest()))
    return folder
with tempfile.TemporaryDirectory(prefix='kui-short-') as d:
    work = Path(d)
    today = R.build(work, direct=True); (work / 'cdda-route-direct').rename(work / 'today'); today = work / 'today'
    R.run = with_short; new = R.build(work, direct=True); R.run = real_run
    module = R.synthetic_cdda_module(); (work / 'cdda.kui').write_bytes(module)
    both = [(R.CDDA_PATH, work / 'cdda.kui'), (R.DUAL_PATH, work / 'cdda.kui')]
    volume, clean = work / 'v', work / 'c'
    real_run([private_formatter(work), 'fat32', volume]); partition_image(volume, clean, 'fat32')
    A, B = R.Cards(new, work, 'new', clean), R.Cards(today, work, 'today', clean)
    on, off = R.CDDA | R.NEW_X, R.NEW_X
    whole = lambda x: zlib.crc32(x)
    def one(cards, folder, reader): return cards.launches(folder, 'cdda-reader', 'off', both, [('ready', 'whole', reader)])[0]
    plain = disc(work / 'plain'); used = (FILE - CUT + DATA - 1) // DATA; every = (FILE + DATA - 1) // DATA
    def reads(l): return [l.reads.get(21 + n, 0) for n in range(every)]
    x = one(A, plain, on)
    assert x.prepared and x.map['boot_bytes'] == FILE - CUT and x.map['boot_lba'] == 45021 and x.map['boot_crc'] == whole(program), x.stdout[-3000:]
    R.payload_accounting(module, x)
    assert reads(x) == [1] * used + [0] * (every - used), reads(x)
    print('CD music On, the row fits: prepared; the reader gets %d of %d bytes from the same sector, with their CRC-32;' % (FILE - CUT, FILE),
          'sectors read once: the first %d of %d, the rest never' % (used, every))
    print('  log:', [l for l in x.log if 'unused last' in l], 'report:', x.report['source executable bytes'])
    EXTENT = 'executable extent not proved'
    y = one(B, plain, on); assert not y.prepared and y.refusal == R.R7 and any(EXTENT in l for l in y.log) and not y.changed, y.stdout[-1500:]
    print('CD music On, without the change: refused, "%s", as the two real discs are today; the player reads "%s"' % (EXTENT, y.refusal))
    same = lambda x, y: (x.prepared, x.refusal, x.log, x.reads, x.payload, x.map, x.changed) == (y.prepared, y.refusal, y.log, y.reads, y.payload, y.map, y.changed)
    x, y = one(A, plain, off), one(B, plain, off); assert same(x, y), (x.stdout[-1500:], y.stdout[-1500:])
    print('CD music Off: the same answer, log, reads and staged bytes as without the change (prepared: %s)' % x.prepared)
    x = one(A, disc(work / 'tail', 'tail'), on); assert x.prepared and x.map['boot_crc'] == whole(program); print('one byte of the unused end changed: prepared, the same')
    x = one(A, disc(work / 'program', 'program'), on); assert not x.prepared and not x.payload and not x.changed; print('one byte of the program changed: refused: "%s"' % x.refusal)
    a = disc(work / 'ip', 'boot sectors'); x, y = one(A, a, on), one(B, a, on); assert same(x, y) and not x.prepared
    print('other boot sectors: no row; the same answer, log, reads and staged bytes as without the change')
    a = disc(work / 'none', row=False); x, y = one(A, a, on), one(B, a, on); assert same(x, y) and not x.prepared
    print('a disc without a row: the same answer, log, reads and staged bytes as without the change')
    R.make_disc(work / 'usual'); x, y = one(A, work / 'usual', on), one(B, work / 'usual', on); assert same(x, y) and x.prepared
    print("the test's usual disc, no row: prepared; the same log, reads and staged bytes as without the change")
