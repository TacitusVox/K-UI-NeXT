# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: one of the owner's files, read in place, onto standard output, so that the
start-up model reads it from a pipe and never opens the corpus itself. Run with python3 -I from outside that folder.
usage: python3 -I catfile.py PATH"""
import sys
sys.stdout.buffer.write(open(sys.argv[1], 'rb').read())
