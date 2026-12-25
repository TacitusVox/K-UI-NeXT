#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CART diagnosis: nesting_roles on every one of the 426 startup programs' files (no model run). Counts the
programs early_family() finds (switch on, as the CD music reader's stage), by the initializer's shape and the
install routine's window at 0x15A before it: the reviewed window, CART's window (SHA-256 98e0abcc...), or another.
Prints ids, counts and hashes only.
usage: static_all.py GAMES NESTING_ROLES"""
import sys, os, json, subprocess
from collections import Counter
G, NR = sys.argv[1:3]
CART = '98e0abcc8479b7de6ab82b014916f25116418568c9ccdb8b2b131be0b84fcfe1'
c = Counter(); lists = {}
for gid in sorted(os.listdir(G)):
    ip = os.path.join(G, gid, 'IP.BIN')
    if not os.path.exists(ip):
        continue
    name = open(ip, 'rb').read(0x70)[0x60:0x70].decode().strip()
    r = json.loads(subprocess.run([NR, os.path.join(G, gid, name)], capture_output=True, text=True).stdout)
    c['programs'] += 1
    if r['early_family_file'] != 1:
        c['early_family %d' % r['early_family_file']] += 1; continue
    w = r.get('install_window_sha256')
    kind = 'reviewed' if r['install_fingerprint_at_init_minus_15a'] else 'cart' if w == CART else 'other'
    key = 'early_family 1, initializer %s, install window %s, cart-shape literals %s, nesting fp %s' % (
        r['initializer'], kind, r.get('cart_shape_literals'), r['nesting_handler_fingerprint'])
    c[key] += 1; lists.setdefault(key, []).append(gid.split('-')[0])
for k in sorted(c):
    print('%-100s %d' % (k, c[k]))
for k in sorted(lists):
    if 'window cart' in k or 'window other' in k:
        print(k + ':', ' '.join(sorted(lists[k], key=int)))
