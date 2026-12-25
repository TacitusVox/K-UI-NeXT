#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Hydro Thunder (PAL, T-9702D-50): where the DMA read destination 00830040
comes from. Host study only; nothing here runs on a console.

usage: python3 -I trace.py BUNDLE

BUNDLE is the CD-audio bundle folder that holds library.json and games/.
The script reads the two Hydro Thunder folders in place, runs the binutils
SH disassembler (sh4-linux-gnu-objdump) into a temporary folder that is
deleted afterwards, and prints: the inputs' sizes and SHA-256, the disc
file the console's request names, short instruction excerpts, the SDK
strings that name the functions, and checks that fail loudly if a fact the
study relies on does not hold. It writes nothing else and copies no game
bytes anywhere.
"""
import hashlib, json, os, re, struct, subprocess, sys, tempfile

BASE = 0x8C010000
PAL = '571-T-9702D-50-HYDRO-THUNDER'
US = '573-T-9702N-HYDRO-THUNDER'
# The console's pages (docs/evidence/cdda-f1-f2-round-1/console-2026-12-11/).
CONSOLE_LBA, CONSOLE_COUNT, CONSOLE_DEST, CONSOLE_PR = 0x85C77, 0x75, 0x00830040, 0x8C1C97B2

failures = []
def check(ok, what):
    print(('CHECK ok    ' if ok else 'CHECK FAIL  ') + what)
    if not ok: failures.append(what)

def sha(path):
    return hashlib.sha256(open(path, 'rb').read()).hexdigest()

def disassemble(path, out):
    with open(out, 'w') as f:
        subprocess.run(['sh4-linux-gnu-objdump', '-D', '-b', 'binary', '-m', 'sh4', '-EL',
                        '--adjust-vma=0x%x' % BASE, path], stdout=f, check=True)
    lines = open(out).read().splitlines()
    index = {}
    for i, l in enumerate(lines):
        m = re.match(r'([0-9a-f]{8}):', l)
        if m: index[int(m.group(1), 16)] = i
    return lines, index

def excerpt(title, dis, start, end):
    lines, index = dis
    print('\n--- %s: %08X..%08X' % (title, start, end))
    for i in range(index[start], index[end] + 1):
        # Address, then the mnemonic; the raw opcode bytes are left out.
        parts = lines[i].split('\t')
        print('  ' + parts[0] + ' ' + '\t'.join(parts[2:]).replace('\t', ' '))

def word(img, address):
    return struct.unpack_from('<I', img, address - BASE)[0]

def cstring(img, address):
    o = address - BASE
    return img[o:img.index(b'\0', o)].decode('ascii', 'replace').strip()

def word_hits(img, value):
    hits, i = [], 0
    pattern = struct.pack('<I', value)
    while True:
        i = img.find(pattern, i)
        if i < 0: return hits
        if i % 4 == 0: hits.append(BASE + i)
        i += 1

def main():
    bundle = sys.argv[1]
    pal_dir = os.path.join(bundle, 'games', PAL)
    us_dir = os.path.join(bundle, 'games', US)
    inputs = [os.path.join(pal_dir, '1ST_READ.BIN'), os.path.join(pal_dir, 'startup-info.json'),
              os.path.join(us_dir, '1ST_READ.BIN'), os.path.join(us_dir, 'startup-info.json')]
    print('== Inputs')
    for p in inputs:
        print('  %s/%s  %d bytes  sha256 %s' % (os.path.basename(os.path.dirname(p)),
              os.path.basename(p), os.path.getsize(p), sha(p)))
    img = open(inputs[0], 'rb').read()
    us_img = open(inputs[2], 'rb').read()
    check(len(img) == 1888290, 'PAL program is 1,888,290 bytes')

    print('\n== The disc file the request names')
    info = json.load(open(inputs[1]))
    inv = {e['path']: e for e in info['inventory']}
    wrap, boot = inv['WRAP.KAT'], inv['1ST_READ.BIN']
    print('  console request: LBA %05X (= FAD-150) = %d, count %d sectors, dest %08X'
          % (CONSOLE_LBA, CONSOLE_LBA, CONSOLE_COUNT, CONSOLE_DEST))
    print('  inventory: WRAP.KAT LBA %d (%05X), %d bytes = %d full sectors + %d bytes'
          % (wrap['lba'], wrap['lba'], wrap['bytes'], wrap['bytes'] // 2048, wrap['bytes'] % 2048))
    print('  inventory: 1ST_READ.BIN LBA %d (%05X); the console log says BOOTLBA 00085CED'
          % (boot['lba'], boot['lba']))
    check(boot['lba'] == 0x85CED, 'the bundle layout matches the console run (1ST_READ.BIN at BOOTLBA 85CED)')
    check(wrap['lba'] == CONSOLE_LBA, 'the request starts at WRAP.KAT\'s first sector')
    check(wrap['bytes'] // 2048 == CONSOLE_COUNT, 'the request is WRAP.KAT\'s whole sectors (117)')
    others = [p for p, e in inv.items() if e['lba'] <= CONSOLE_LBA < e['lba'] + (e['bytes'] + 2047) // 2048]
    check(others == ['WRAP.KAT'], 'no other file holds that sector: %s' % others)

    with tempfile.TemporaryDirectory() as tmp:
        dis = disassemble(inputs[0], os.path.join(tmp, 'pal.dis'))
        us = disassemble(inputs[2], os.path.join(tmp, 'us.dis'))

        print('\n== The disc read routine that holds the caller PR %08X' % CONSOLE_PR)
        excerpt('GD driver read: (r4 FAD, r5 count, r6 buffer, r7 1=DMA/0=PIO)', dis, 0x8C1C976E, 0x8C1C97E2)
        check(word(img, 0x8C1C9954) == 0x1FFFFFFF, 'literal at 8C1C9954 is the mask 1FFFFFFF')
        check(word(img, 0x8C1C9958) == 0xA0000000, 'literal at 8C1C9958 is A0000000 (PIO only)')
        check(word(img, 0x8C1C995C) == 0x8C09EE44, 'the request goes to 8C09EE44')
        excerpt('8C09EE44: the console GD service, function 0 (request a command)', dis, 0x8C09EE44, 0x8C09EE4E)
        check(word(img, 0x8C09EE54) == 0x8C0000BC, 'the service vector is 8C0000BC')
        print('\n  driver table at 8C1D4564 (returned by 8C1C9AA0):',
              ' '.join('%08X' % word(img, a) for a in range(0x8C1D4564, 0x8C1D4574, 4)))
        check(word(img, 0x8C1D4568) == 0x8C1C976E, 'table slot +4 is the read routine')
        excerpt('GDFS: buffer alignment check, then table slot +4 with the caller\'s buffer in r6',
                dis, 0x8C1BDC20, 0x8C1BDC2E)

        print('\n== The file layer between the sound library and GDFS')
        excerpt('file handler 8C098EDE, operation 4 (load): size, open, read, close', dis, 0x8C098F2E, 0x8C098F5A)
        excerpt('MyFileRead 8C0990D0: whole sectors straight into the buffer', dis, 0x8C099126, 0x8C09915C)
        excerpt('MyFileRead: the last part sector through a stack buffer, copied by the CPU to buffer+n*2048',
                dis, 0x8C099166, 0x8C09917C)
        excerpt('MyFileRead: memcpy(buffer + (n-1)*2048, stack buffer, remainder)', dis, 0x8C0991F8, 0x8C099208)
        excerpt('amFileLoad 8C09DB2C: calls the installed handler with operation 4', dis, 0x8C09DB2C, 0x8C09DB42)
        excerpt('sound start-up 8C076290 installs the handler (8C09DC70)', dis, 0x8C0762A4, 0x8C0762AA)

        print('\n== The game\'s bank loader')
        excerpt('8C075D86: size, amHeapAlloc(&buf,size,32,2), amFileLoad(name,buf)', dis, 0x8C075D96, 0x8C075DE8)
        print('\n  name table entry 8C0D854C ->', '%08X' % word(img, 0x8C0D854C), cstring(img, word(img, 0x8C0D854C)))

        print('\n== Sound memory addresses in the sound library')
        excerpt('8C09C268: "in sound memory" = A0800000 <= p <= A0800000 + [8C1B4504]', dis, 0x8C09C268, 0x8C09C27E)
        print('  [8C1B4504] initial value: %08X' % word(img, 0x8C1B4504))
        excerpt('amHeapGetInfo: free = 001F4000 - (base + 5F800000), i.e. base - A0800000', dis, 0x8C09C9EE, 0x8C09CA06)
        excerpt('amBankLoad refuses a sound-memory buffer', dis, 0x8C0A05DE, 0x8C0A05EC)
        excerpt('acSystem start-up: A0800000 and AICA registers A0702C00, A07028BC', dis, 0x8C09C6A0, 0x8C09C6B2)

        print('\n== SDK strings at the addresses above')
        for a in (0x8C0D6FBC, 0x8C0D6EF0, 0x8C0D5700, 0x8C0D578C, 0x8C0D42EC, 0x8C0D4324, 0x8C0D410C,
                  0x8C0D40C8, 0x8C0AFC14, 0x8C0A46E0, 0x8C0A4740):
            print('  %08X  %s' % (a, cstring(img, a)))

        print('\n== Literal words for the destination')
        for v in (0x00830040, 0xA0830040, 0x80830040, 0x8C830040, 0x0C830040, 0xA0800000, 0x80800000):
            print('  %08X at %s' % (v, ' '.join('%08X' % h for h in word_hits(img, v)) or 'none'))

        print('\n== US program (T-9702N): the same read routine?')
        lines, index = us
        found = [a for a, i in index.items()
                 if 'mov.l' in lines[i] and lines[i].endswith('! 1fffffff')
                 and any('mov\t#17,r4' in lines[j] for j in range(i, i + 16))]
        print('  mask-then-command-17 sites:', ' '.join('%08X' % a for a in found))
        for a in found:
            excerpt('US driver read (same instruction sequence, other addresses)', us, a - 0x12, a + 0x30)
        check(len(found) == 1, 'the US program has one such routine')
        print('  US: "%s" present: %s' % ("amBankLoad - can't read an asset into aica memory using gdfs",
              us_img.find(b"can't read an asset into aica memory") >= 0))

    print('\n== %d check(s) failed' % len(failures))
    return 1 if failures else 0

if __name__ == '__main__':
    sys.exit(main())
