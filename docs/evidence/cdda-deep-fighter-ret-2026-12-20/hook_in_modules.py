#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter RET study: does a standalone reader module answer BIOS
system function 2 (the disc check) as the RAM-map build does?

For each module it prints the size, SHA-256, CRC-32, the BUILD strings,
the offsets of NUL-delimited "RET" strings, and the offsets of the menu
hook's opening instructions as `src/loader/retail_resident.S` assembles
them with KUI_RETAIL_NATIVE_DISC_CHECK=1 and no session controls:

    mov r4,r0 ; cmp/eq #1,r0 ; bt <stop> ; cmp/eq #2,r0 ; bf <forward> ;
    rts ; mov #0,r0          (function 2: r0 = 0, nothing written)

With two commits it also compares that hook's source text, and the
stage's IP load, between them.

usage: python3 -I hook_in_modules.py <repo> <commit A> <commit B> <module.kui>...
"""
import hashlib
import re
import subprocess
import sys
import zlib

HOOK = bytes.fromhex('4360' '0188' '0789' '0288' '018b' '0b00' '00e0')


def src(repo, commit, path):
    return subprocess.run(['git', '-C', repo, 'show', '%s:%s' % (commit, path)],
                          capture_output=True, text=True, check=True).stdout


def hook_text(text):
    a = text.index('C_SYMBOL(kui_retail_menu_hook):')
    b = text.index('.Lmenu_report:', a)
    return text[a:b]


def ip_load(text):
    a = text.index('retail_display_line("LOADING OWNER IP AND EXECUTABLE");')
    b = text.index('#endif', a)
    return text[a:b]


def main():
    repo, ca, cb = sys.argv[1:4]
    for name, part in (('menu hook (src/loader/retail_resident.S)', lambda c: hook_text(src(repo, c, 'src/loader/retail_resident.S'))),
                       ('stage IP load (src/loader/retail_stage.c)', lambda c: ip_load(src(repo, c, 'src/loader/retail_stage.c')))):
        ta, tb = part(ca), part(cb)
        print('%s: %s at %s and %s (%d lines)' % (name, 'identical' if ta == tb else 'DIFFERENT', ca, cb, ta.count('\n')))
    print('stage IP load text:')
    for line in ip_load(src(repo, cb, 'src/loader/retail_stage.c')).splitlines():
        print('    ' + line.strip())
    for path in sys.argv[4:]:
        b = open(path, 'rb').read()
        print('%s: %d bytes, SHA-256 %s, CRC-32 %08X' % (path, len(b), hashlib.sha256(b).hexdigest(), zlib.crc32(b)))
        print('    BUILD strings: %s' % sorted({m.decode() for m in re.findall(rb'BUILD [0-9a-f]{12}', b)}))
        print('    NUL-delimited "RET" at: %s' % [hex(i + 1) for i in range(len(b) - 4) if b[i:i + 5] == b'\0RET\0'])
        print('    menu hook opening (function 2 -> r0 = 0) at: %s' % [hex(m.start()) for m in re.finditer(re.escape(HOOK), b)])


if __name__ == '__main__':
    main()
