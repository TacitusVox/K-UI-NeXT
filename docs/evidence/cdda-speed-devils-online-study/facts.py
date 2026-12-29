#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Speed Devils Online study (24 December 2026): the facts the page rests on, read again from the owner's private
files in place. Prints sizes, hashes, addresses, literal values and counts only: no program bytes, no listing, no
disc text. Every address is checked to hold what the page says it holds; a wrong one stops the run.
usage: python3 -I facts.py LAUNCHER_FILES BUNDLE_GAMES
  LAUNCHER_FILES: the folder that holds sdo/ (the US disc's files); BUNDLE_GAMES: the start-up bundle's games/."""
import glob, hashlib, os, struct, sys, zlib
BASE = 0x8c010000
LF, G = sys.argv[1], sys.argv[2]
SDO = os.path.join(LF, 'sdo')
def rd(p):
    with open(p, 'rb') as f: return f.read()
def ident(name, b): print('%-28s %9d bytes  CRC-32 %08X  SHA-256 %s' % (name, len(b), zlib.crc32(b), hashlib.sha256(b).hexdigest()))
def disc(i): return glob.glob(os.path.join(G, i + '-*'))[0]
game, launcher, ini = rd(SDO + '/SDO.BIN'), rd(SDO + '/1ST_READ.BIN'), rd(SDO + '/GINSU.INI')
xfer, ip_us = rd(SDO + '/GINXFER.BIN'), rd(SDO + '/IP.BIN')
pal = disc('1221'); ip_pal, pal_launcher = rd(pal + '/IP.BIN'), rd(pal + '/1ST_READ.BIN')

print('1. The files')
for n in ('SDO.BIN', '1ST_READ.BIN', 'GINSU.INI', 'GINXFER.BIN', 'GINRESET.BIN', 'AUDIO64.DRV', 'IP.BIN'):
    ident('US   ' + n, rd(os.path.join(SDO, n)))
man = [p for p in glob.glob(SDO + '/**/MANATEE.DRV', recursive=True)][0]
ident('US   MANATEE.DRV', rd(man))
ident('PAL  1ST_READ.BIN', pal_launcher); ident('PAL  IP.BIN', ip_pal)
print('the two launchers are the same bytes:', launcher == pal_launcher)
for n, b in (('US', ip_us), ('PAL', ip_pal)):
    f = lambda a, e: b[a:e].decode('latin-1').strip()
    print('%-4s header: product "%s" version "%s" area "%s" date %s boot file %s; bytes F0..FF all spaces: %s'
          % (n, f(0x40, 0x4a), f(0x4a, 0x50), f(0x30, 0x38), f(0x50, 0x60), f(0x60, 0x70), b[0xf0:0x100] == b' ' * 16))
for i in ('859', '1220', '1218', '1219'):
    for p in glob.glob(os.path.join(G, i + '-*', '**', 'MANATEE.DRV'), recursive=True):
        print('the same MANATEE.DRV as %s: %s' % (os.path.relpath(p, G), rd(p) == rd(man)))

print('\n2. The launcher script, described (its text is not copied)')
sec, d = '', {}
for l in ini.decode('latin-1').splitlines():
    l = l.strip()
    if l.startswith('['): sec = l.strip('[]').upper()
    elif '=' in l and l[0] not in ';#':
        k, v = l.split('=', 1); d[(sec, k.strip().upper())] = v.strip()
g = lambda s, k: d.get((s, 'GINSU.' + k.upper()), '')
print('first program and default program:', g('GINSU', 'FirstApp'), g('GINSU', 'DefaultApp'))
print('its file is SDO.BIN in the root directory:', g('SDO', 'Command').strip('\\').upper() == 'SDO.BIN' and g('SDO', 'Path') == '\\')
print('its first audio track:', g('SDO', 'FirstGDDA'))
print('the transfer program is GINXFER.BIN in the root directory:', g('GINSU', 'XferExecutable').strip('\\').upper() == 'GINXFER.BIN')
print('programs the script names:', sorted({s for s, _ in d if s != 'GINSU'}))

print('\n3. The hand-over (the launcher\'s own arithmetic: 8C01C40A)')
at_xfer = (0x8cfe0000 - len(xfer)) & 0xffff0000
stage = (at_xfer - len(game)) & 0xffff0000
sectors = (len(game) + 2047) // 2048; end = BASE + sectors * 2048
pool = 0x8c136280; lease = 0x47000 + 64  # syMalloc 2.01: 0x47000 for the reader, 0x40 for its block
print('GINXFER.BIN at %08X, the game program staged at %08X, copied to %08X..%08X (%d sectors)' % (at_xfer, stage, BASE, end, sectors))
print('launcher\'s memory pool begins %08X; the reader\'s block there %08X..%08X; inside the copy: %s'
      % (pool, pool, pool + lease, BASE <= pool and pool + lease <= end))
magic = struct.pack('<I', 0x3ac59e76)
print('Ginsu blocks (magic word) in the launcher: %d, in SDO.BIN: %d' % (launcher.count(magic), game.count(magic)))
for n in ('GINXFER', 'GINRESET', 'GINSU', '1ST_READ', '.SFD', 'PWBrowser'):
    print('the name %-10s in SDO.BIN: %d' % (n, game.upper().count(n.upper().encode())))

b = game
def w(a): return struct.unpack_from('<I', b, a - BASE)[0]
def h(a): return struct.unpack_from('<H', b, a - BASE)[0]
def lit(a):
    op = h(a)
    if op >> 12 != 0xd: sys.exit('no literal load at %08X' % a)
    return (op >> 8) & 15, w((a & ~3) + 4 + (op & 255) * 4)
def need(ok, what):
    if not ok: sys.exit('not as the page says: ' + what)
    print(what)
print('\n4. SDO.BIN: the memory pool')
bss_end = w(0x8c17f4ac); begin = ((bss_end & 0xffffffe0) + 32) | 0x80000000
size = 0x0d000000 + (bss_end & 0xe0000000) - begin
need(lit(0x8c0bbd32) == (0, 0x8c010080) and h(0x8c0bbd34) == 0x400b, 'the memory start-up 8C010080 is called at 8C0BBD34')
need(lit(0x8c0bbd12) == (0, 0x8c122790) and w(0x8c122790) != 0, 'only while the word 8C122790 is not 0 (it is not 0 in the file)')
need(begin == 0x8c30a1a0 and size == 0xcf5e60, 'pool %08X, %d bytes, to %08X' % (begin, size, begin + size))
ch = {0: w(0x8c063edc), 1: w(0x8c063ee0), 2: w(0x8c063ef4)}
need(ch == {0: 0x66800, 1: 0x800000, 2: 0x100000}, 'channel sizes: 0 %d, 1 %d, 2 %d (words 8C063EDC, 8C063EE0, 8C063EF4)' % (ch[0], ch[1], ch[2]))
need([h(a) for a in (0x8c063cb4, 0x8c063cba, 0x8c063cc0)] == [0xe400, 0xe401, 0xe402] and lit(0x8c063cb0)[1] == 0x8c063ddc,
     'made once at boot: 8C063DDC(0), (1), (2) at 8C063CB2..8C063CC0')
work = {'5 and 7': 4 * w(0x8c0bc054)}
def find_work(v):
    return [a for a in range(0x8c0bbfdc, 0x8c0bc2d8, 2) if h(a) >> 12 == 0xd and lit(a) == (4, v)]
for m, v in (('1 and 2', 0xbbd00), ('3', 0x61a80)):
    need(len(find_work(v)) > 0, 'work area for picture mode %s: %d bytes (%d words, loaded at %s)' % (m, 4 * v, v, ' '.join('%08X' % a for a in find_work(v))))
    work[m] = 4 * v
need(work['5 and 7'] == 800000, 'work area for picture modes 5 and 7: 800000 bytes; modes 4 and 6 have none')
print('\n5. The room (each kept block costs 32 bytes more than its size; the reader\'s block 0x47000 + 0x40)')
kept, boot = sum(x + 32 for x in ch.values()), 140640  # boot: the program's own blocks (startup-blocks.txt, census.py)
for m in ('1 and 2', '3', '5 and 7'):
    used = kept + boot + work[m] + 32
    print('modes %-8s channels %d + blocks made at boot %d + work area %d = %d of %d: %d left alone, %d beside the reader'
          % (m, kept, boot, work[m] + 32, used, size, size - used, size - used - lease))
print('largest single request: %d bytes' % max(ch.values()))

print('\n6. SDO.BIN: the controller start-up K-UI does not know (the only refusal)')
c = 0x8c0bbd80
need((h(c) & 0xf0ff) == 0x400b and h(c + 2) == 0xe400, 'call at %08X, port 0 in its delay slot' % c)
need((h(c - 10) & 0xf0ff) == 0x400b and (h(c - 8) & 0xf00f) == 0x2002, 'the call before it (%08X) stores a register in its delay slot (rule D2\'s place)' % (c - 10))
(r1, tx), (r2, rx), (r3, up) = lit(c - 6), lit(c - 4), lit(c - 2)
need((r1, r2) == (6, 5) and r3 == ((h(c) >> 8) & 15), 'the loads are R6 (send buffer %08X), R5 (receive buffer %08X), then the target %08X' % (tx, rx, up))
print('rule D2 wants target, R5, R6: the same place, another order')
need(lit(0x8c0bbd0c) == (0, 0x8c13a9f0), 'the hardware start-up 8C13A9F0 (interrupt table) runs before the memory start-up')

print('\n7. SDO.BIN: exits, disc watch, clock')
bss = [a for a in range(0x8c0120cc, 0x8c012180, 4) if w(a) == BASE + len(game)]
need(len(bss) > 0, 'the start-up and restart routine 8C0120CC fills with zero from the file\'s end %08X (word %08X): Kao the Kangaroo\'s accepted form' % (BASE + len(game), bss[0] if bss else 0))
need(lit(0x8c0bbc86) == (0, 0x8c132b58) and h(0x8c0bbc8c) == 0x8806, 'per-field handler 8C0BBC7C asks the drive state and acts on 6 (open) and 0 (busy)')
need(lit(0x8c0bbca2) == (0, 0x8c0bc2d8), 'its action: 8C0BC2D8 (shut down, leave to the console menu)')
need(w(0x8c12e178) == 1, 'the game\'s clock uses timer 2 (source word 8C12E178 = 1)')
