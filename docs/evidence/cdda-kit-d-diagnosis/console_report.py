#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Kit D's slots of the owner's report file, decoded, with a few counters
of the other slots beside them for comparison.

Usage: python3 -I console_report.py <STREAM.TXT>

Runs this tree's tools/toy_cdda_report.py on the file and prints slots 000
and 001 (kit D's) whole. For every slot it then prints one line: the title,
the reader's build, and the decoder's own counts of dry rings, read-ahead
windows for ordinary reads, sectors that failed their check, plays refused
and lost, and the first error. The other slots are other kits' and are not
diagnosed here.
"""
import hashlib
import os
import re
import subprocess
import sys

KIT_D = ('000', '001')


def main():
    path = sys.argv[1]
    data = open(path, 'rb').read()
    tool = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', 'tools', 'toy_cdda_report.py')
    text = subprocess.run([sys.executable, '-I', os.path.normpath(tool), path],
                          check=True, capture_output=True, text=True).stdout
    rule = '=' * 78
    slots = []
    for block in text.split(rule + '\n'):
        m = re.match(r'==== SLOT (\d+) PART \d+ ==== ID (\w+) ', block)
        if m:
            slots.append((m.group(1), m.group(2), block))
    ident = slots[0][1]
    print("The owner's report file from the C-L batch 1 console run (19 December 2026): KUI/SURVEY/STREAM.TXT")
    print('File read: %s' % path)
    print('ID %s, sha256 %s, %d of 100 slots used.' % (ident, hashlib.sha256(data).hexdigest(), len(slots)))
    print("Read with: python3 -I tools/toy_cdda_report.py STREAM.TXT (this tree). Slots 000 and 001 are kit D's; they are shown whole.")
    print()
    sys.stdout.write((rule + '\n').join(block for number, _, block in slots if number in KIT_D))
    print()
    print("For comparison only (other kits' slots in the same file; not diagnosed here):")
    for number, _, block in slots:
        title = re.search(r'^TITLE (.*)$', block, re.M).group(1)
        build = re.search(r'^SURVEY \d+ BUILD (\w+)$', block, re.M).group(1)
        if '(no report saved)' in block:
            print('slot %s %s, build %s: no report saved' % (number, title, build))
            continue
        dry = re.search(r'rings run dry (\d+) in ([\d.]+) s of music: ([\d.]+) a minute', block)
        win = re.search(r'read-ahead windows \(Test 105\): (\d+) opened for ordinary reads.*?; (\d+) sectors failed their check', block)
        ref = re.search(r'(\d+) plays refused, (\d+) lost', block)
        err = re.search(r'first error (\w+)', block)
        print('slot %s %s, build %s: rings run dry %s in %s s (%s a minute); windows for ordinary reads %s; '
              'sectors failed their check %s; plays refused %s, lost %s; first error %s'
              % (number, title, build, dry.group(1), dry.group(2), dry.group(3), win.group(1), win.group(2),
                 ref.group(1), ref.group(2), err.group(1)))


if __name__ == '__main__':
    main()
