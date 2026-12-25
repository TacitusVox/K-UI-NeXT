#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter fix A spec: the two lines of Flycast's BIOS model that the
spec cites, from the pinned file the Windows CE record names
(docs/evidence/windows-ce-polling-review-2026-10-02.md: commit 04669ebe,
core/reios/reios.cpp, blob 0ecde799...). Checks the file's git blob id,
then prints the boot load of the IP and BIOS system function 2 (case 2 of
reios_sys_misc), with line numbers. Flycast is GPL-2.0; a short excerpt
is quoted for reference, nothing is copied into K-UI.

usage: python3 -I flycast_case2.py <reios.cpp>
"""
import hashlib
import sys

BLOB = '0ecde7993bc546bd49f473c5ef40eabfe9b423ab'


def main():
    data = open(sys.argv[1], 'rb').read()
    blob = hashlib.sha1(b'blob %d\0' % len(data) + data).hexdigest()
    print('git blob %s: %s' % (blob, 'matches the record' if blob == BLOB else 'DIFFERS from ' + BLOB))
    lines = data.decode('utf-8', 'replace').splitlines()
    for lo, hi in ((72, 74), (374, 386)):
        for n in range(lo, hi + 1):
            print('%4d  %s' % (n, lines[n - 1]))
        print()


if __name__ == '__main__':
    main()
