#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter fix A spec: the room in the standalone reader's low resident.

Reads a linked standalone resident (resident-sci.elf and its .bin, from
Makefile.native-standalone-general) and an installed standalone module.
Checks that the module embeds that resident byte for byte apart from its
12-character build label, then prints the resident's layout and how many
bytes of code the resident can gain before its .bss would cross the guarded
stack's bottom (retail_resident_async_low.ld: .bss is 32-byte aligned and
must end at or below __retail_hook_stack_bottom).

usage: python3 -I room.py <readelf> <resident-sci.elf> <resident-sci.bin> <module.kui>
"""
import subprocess
import sys


def main():
    readelf, elf, binary, module = sys.argv[1:5]
    res = open(binary, 'rb').read()
    blob = open(module, 'rb').read()
    at = blob.find(res[:64])
    seg = blob[at:at + len(res)] if at >= 0 else b''
    diff = [k for k in range(len(res)) if at >= 0 and seg[k] != res[k]]
    label = seg[diff[0] - 6:diff[-1] + 1] if diff else b''
    print('resident image: %d bytes; embedded in the module file at offset %d' % (len(res), at))
    print('bytes that differ from the module\'s copy: %d, all inside %r (the build label)' % (len(diff), label)
          if diff and diff[-1] - diff[0] < 12 else 'differences outside the label: %s' % diff[:16])
    syms = {}
    for line in subprocess.check_output([readelf, '-sW', elf]).decode().splitlines():
        f = line.split()
        if len(f) >= 8 and f[7] in ('__retail_resident_binary_end', '__retail_resident_bss_begin',
                                    '__retail_resident_bss_end', '__retail_hook_stack_bottom',
                                    '__retail_hook_stack', '_kui_retail_menu_hook'):
            syms[f[7]] = int(f[1], 16)
    for k in ('_kui_retail_menu_hook', '__retail_resident_binary_end', '__retail_resident_bss_begin',
              '__retail_resident_bss_end', '__retail_hook_stack_bottom', '__retail_hook_stack'):
        print('%-32s %08X' % (k, syms[k]))
    bss = syms['__retail_resident_bss_end'] - syms['__retail_resident_bss_begin']
    room = 0
    while True:
        begin = (syms['__retail_resident_binary_end'] + room + 1 + 31) & ~31
        if begin + bss > syms['__retail_hook_stack_bottom']:
            break
        room += 1
    print('.bss size %#x; free bytes between .bss end and the stack bottom: %d' % (
        bss, syms['__retail_hook_stack_bottom'] - syms['__retail_resident_bss_end']))
    print('largest growth of the loaded image (.text+.rodata+.data) that still links: %d bytes' % room)


if __name__ == '__main__':
    main()
