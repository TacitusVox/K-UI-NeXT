# SPDX-License-Identifier: GPL-3.0-only
"""One line per program from route.sh's output. usage: python3 -I route_table.py OUT.jsonl"""
import json, sys
for l in open(sys.argv[1]):
    r = json.loads(l); f = r['first']
    lines = f.get('native') or f['lines']
    print(r['id'].split('-')[0], r['bytes'], f['result'], f.get('record', '')[:16] or '-', '| repeat', r['repeat']['result'],
          '| card files', r['card_files'])
    for x in lines: print('    ', x)
