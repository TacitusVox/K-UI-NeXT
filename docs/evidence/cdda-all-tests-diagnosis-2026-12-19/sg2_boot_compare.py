# SPDX-License-Identifier: GPL-3.0-only
# Star Gladiator 2: what the full game (J, T1204M) does at boot that the
# trial (J, 6107181) does not, and the waits that set the health screen's
# length. Reads both programs and the bundler's startup-info.json in place;
# prints addresses, values, counts and short mnemonics only.
#
#   python3 -I -B sg2_boot_compare.py <corpus folder (B2_CORPUS)>
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sh4lite  # noqa: E402

ROWS = {
    'trial': ('1230-6107181-STAR-GLADIATOR-2', 9513816, 0x780DCABA,
              '21d80772199f159d2ffe5d7589091fb91ead3cd5b392e6b47dad1e088c18bb5f'),
    'J': ('1231-T1204M-STAR-GLADIATOR-2', 9514072, 0x3235BBF6,
          '7b33bdd5a66a919d8b92594dca8a28a3d5b5c48484342c587c0d4d5a634d6037'),
}
# The same roles at each program's own address [program: read in this step].
ROLES = {
    'boot state machine': (0x8C866C20, 0x8C866C00),
    'per-frame pads and drive status': (0x8C8662A0, 0x8C866280),
    'end of frame (render wait)': (0x8C8C8C42, 0x8C8C8D42),
}
J_ONLY = {
    'soft-reset check': 0x8C89F720,
    'memory-card check': 0x8C8AD5C6,
    'Maple function 0x100 sender': 0x8C8B52B2,
    'health screen': 0x8C8A2280,
}
FPS = 60


def load(root, key):
    folder, size, crc, sha = ROWS[key]
    img = sh4lite.Image(os.path.join(root, 'games', folder, '1ST_READ.BIN'))
    print('%-5s 1ST_READ.BIN bytes %d CRC-32 %08X SHA-256 %s' % (key, img.size, img.crc32, img.sha256))
    if (img.size, img.crc32, img.sha256) != (size, crc, sha):
        sys.exit('not the program this diagnosis read')
    with open(os.path.join(root, 'games', folder, 'startup-info.json')) as f:
        info = json.load(f)
    return img, info


def show_calls(img, begin, end):
    for pc, kind, t in sh4lite.calls(img, begin, end):
        print('    %08x %s %s' % (pc, kind, '%08x' % t if t is not None else '?'))


def main():
    root = sys.argv[1]
    print('== identity')
    trial, tinfo = load(root, 'trial')
    full, finfo = load(root, 'J')

    print('\n== IP peripheral field (startup-info.json)')
    for key, info in (('trial', tinfo), ('J', finfo)):
        v = info['peripheral_flags']
        print('  %-5s %07X  bit 9 (vibration pack) %d, bit 11 (memory card) %d' % (
            key, v, (v >> 9) & 1, (v >> 11) & 1))
    print('  (bit meanings: the IP.BIN peripheral format; K-UI decodes only bit 0)')

    print('\n== disc files: names and sizes')
    ia = {e['path']: e for e in tinfo['inventory']}
    ib = {e['path']: e for e in finfo['inventory']}
    print('  trial %d files, J %d files' % (len(ia), len(ib)))
    for p in sorted(set(ib) - set(ia)):
        print('  only J: %s, %d bytes, LBA %d' % (p, ib[p]['bytes'], ib[p]['lba']))
    for p in sorted(set(ia) - set(ib)):
        print('  only trial: %s, %d bytes, LBA %d' % (p, ia[p]['bytes'], ia[p]['lba']))
    for p in sorted(set(ia) & set(ib)):
        if ia[p]['bytes'] != ib[p]['bytes']:
            print('  size differs: %s (%d, %d)' % (p, ia[p]['bytes'], ib[p]['bytes']))
    for key, img in (('trial', trial), ('J', full)):
        hits = [img.base + m.start() for m in re.finditer(rb'(?i)bt_warn', img.d)]
        print('  %-5s names the file (any case) at: %s' % (key, ' '.join('%08x' % a for a in hits) or 'nowhere'))

    print('\n== the boot state machine: calls in order')
    print('  trial 8C866C20 (state FF: set-up; state 1: one pass, no loop)')
    show_calls(trial, 0x8C866C20, 0x8C866CE8)
    print('  J 8C866C00 (state FF: set-up; state 1: loop A to 8C866D32, loop B to 8C866D5C)')
    show_calls(full, 0x8C866C00, 0x8C866D6C)
    print('  J state FF sends Maple function 0x100 to slots 2 and 8 (port A and B, socket 2):')
    for line in sh4lite.listing(full, 0x8C866C7C, 0x8C866C98):
        print(line)
    for line in sh4lite.listing(full, 0x8C8B5336, 0x8C8B5338):
        print(line)

    print('\n== shared roles: words naming each (call sites and tables)')
    for role, (ta, ja) in ROLES.items():
        print('  %-32s trial %08x: %d   J %08x: %d' % (
            role, ta, len(trial.words_equal(ta)), ja, len(full.words_equal(ja))))
    print('  J-only boot calls (the trial\'s state machine makes none of them); words naming each in J:')
    for role, ja in J_ONLY.items():
        print('  %-32s J %08x: %d (%s)' % (role, ja, len(full.words_equal(ja)),
                                         ' '.join('%08x' % a for a in full.words_equal(ja))))

    print('\n== the health screen 8C8A2280: one count a call, one call a frame of loop B')
    for line in sh4lite.listing(full, 0x8C8A22B0, 0x8C8A22C2):
        print(line)
    for line in sh4lite.listing(full, 0x8C8A2300, 0x8C8A232C):
        print(line)
    first = full.h16(0x8C8A22E0)
    longest = full.h16(0x8C8A23A0)
    start = full.h16(0x8C8A23A2)
    print('  state 1 ends after %d frames; state 2 ends after %d frames, or at Start (mask %04x)'
          ' read in either pad word' % (first + 1, longest + 1, start))
    least = (first + 1) + 1
    most = (first + 1) + (longest + 1)
    print('  frames on the screen: at least %d (Start at once), at most %d (no Start)' % (least, most))
    print('  at %d frames a second: %.0f s to %.0f s' % (FPS, least / FPS, most / FPS))
    for secs in (300,):
        print('  %d s on the screen means %.0f ms a frame with no Start, or up to %.0f ms a frame'
              ' with Start at the earliest' % (secs, secs * 1000.0 / most, secs * 1000.0 / least))

    print('\n== the end of frame 8C8C8D42: waits for the last render, at most 0x28870 us')
    for line in sh4lite.listing(full, 0x8C8C8D7C, 0x8C8C8D94):
        print(line)
    limit = full.h32(0x8C8C8E68)
    print('  limit %#x = %d us; every frame that meets it takes at least %.0f ms;'
          ' %d frames at the limit take %.0f s' % (limit, limit, limit / 1000.0, most, most * limit / 1e6))

    print('\n== timer and interrupt-priority registers: words naming them, trial and J')
    regs = [(0xFFD80004, 'TSTR'), (0xFFD80008, 'TCOR0'), (0xFFD8000C, 'TCNT0'), (0xFFD80010, 'TCR0'),
            (0xFFD80014, 'TCOR1'), (0xFFD80018, 'TCNT1'), (0xFFD8001C, 'TCR1'),
            (0xFFD80020, 'TCOR2'), (0xFFD80024, 'TCNT2'), (0xFFD80028, 'TCR2'),
            (0xFFD00000, 'ICR'), (0xFFD00004, 'IPRA'), (0xFFD00008, 'IPRB')]
    same = True
    for value, name in regs:
        a, b = len(trial.words_equal(value)), len(full.words_equal(value))
        same = same and a == b
        print('  %-6s trial %d  J %d' % (name, a, b))
    print('  same counts in both: %s' % same)


if __name__ == '__main__':
    main()
