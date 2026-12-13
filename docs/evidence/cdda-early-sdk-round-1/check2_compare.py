#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Early SDK round 1, check 2: pd109_run's outputs over the 426 against the study's driver.json and layout.json.
Reads only harness outputs and the study's records; prints ids, roles and counts.
usage: python3 -I check2_compare.py REPO DIR (DIR holds plain.json and plain-{window,10ec,server,consumer}.json)"""
import json, os, sys
repo, d = sys.argv[1:3]
st = os.path.join(repo, 'docs/evidence/cdda-early-sdk-2026-12-12/outputs')
drv = json.load(open(os.path.join(st, 'driver.json')))
lay = json.load(open(os.path.join(st, 'layout.json')))
plain = json.load(open(os.path.join(d, 'plain.json')))
assert len(plain) == 426
pd109 = sorted(k for k, v in drv.items() if v.get('windows') and v['windows'][0]['after'] == ['904f', 'e500'])
found = sorted(k for k, v in plain.items() if v['gates']['discover'] == 1)
print('pd 1.09 and 1.09a programs in driver.json: %d; discovery resolves in %d; the same set: %s' %
      (len(pd109), len(found), found == pd109))
other = {}
for k, v in plain.items():
    if k not in pd109: other[v['gates']['discover']] = other.get(v['gates']['discover'], 0) + 1
print('the other %d: discovery results %s (0 = not found)' % (426 - len(pd109), other))
ENTRY = ['0fbc', '0fbc', '0fc0', '0fbc', '0f90', '0fb8', '10ec', '008c', '10ec', '0080', '10ec', '0fb0']
CTOR = ['10ac', '6000', '0400', '0fc0', '0fe0', '0fe0', '0fbc', '10a0', '0fbc', '3000', '10a4', '6000', '0fbc', '10a0', '0fc4']
roles_ok = words_ok = 0; lay_ok = lay_n = 0
for k in pd109:
    g = plain[k]['gates']; w = drv[k]['windows'][0]; s = drv[k]['servers']
    roles = (len(drv[k]['windows']) == 1 and len(s) == 1 and g['submit'] == w['submit']
             and g['manager_cell'] == w['cell'] and g['lock_cell'] == w['lock']
             and g['manager_initial'] == drv[k]['static'] and g['completion_slot'] == s[0]['slot']
             and g['completion_call'] == s[0]['call'] and g['consumer'] == s[0]['consumer']
             and g['gate'] == s[0]['gate'] and g['ready'] == s[0]['ready']
             and (not g['layout'] or (
                 # driver.json lists a null candidate beside the entry in one program (455); the non-null ones.
                 [g['initializer']] == [e for e in drv[k]['entries'] if e]
                 and g['initializer_wrapper'] == drv[k]['wrapper']
                 and [g['initializer_call']] == [c['jsr'] for c in drv[k]['api_callers']]
                 and drv[k]['api_callers'][0]['r5'] == 'literal ' + g['input0']
                 and drv[k]['api_callers'][0]['r6'] == 'literal ' + g['index0'])))
    roles_ok += roles
    words = g['entry_words'] == ENTRY and g['constructor_words'] == CTOR
    words_ok += words
    L = lay.get(k, {})
    print('  %-36s roles as driver.json %s; words %s; layout %s%s' % (k[:36], roles, words, g['layout'],
          '' if g['layout'] else ' (driver.json roots %s)' % L.get('roots')))
print('roles equal to driver.json (and, where the layout binds, its initializer, wrapper, call and two buffers): %d of %d; entry and constructor words as expected: %d of %d' %
      (roles_ok, len(pd109), words_ok, len(pd109)))
print('layout binds: %d of %d' % (sum(plain[k]['gates']['layout'] for k in pd109), len(pd109)))
for m in ('window', '10ec', 'server', 'consumer'):
    r = json.load(open(os.path.join(d, 'plain-%s.json' % m)))
    applied = [k for k in pd109 if r[k]['gates'].get('applied')]
    res = {}
    for k in applied: res[r[k]['gates']['result']] = res.get(r[k]['gates']['result'], 0) + 1
    lay_bind = sum(r[k]['gates']['layout'] for k in applied)
    print('mutation %-8s applied in %d of %d; discovery results %s; layout binds in %d; records possible: %d' %
          (m, len(applied), len(pd109), res, lay_bind, sum(r[k]['gates']['result'] == 1 for k in applied) + lay_bind))
