# SPDX-License-Identifier: GPL-3.0-only
"""all_trial_routes.py's output as one line per row of the table. usage: trial_table.py trial-route.jsonl..."""
import json
import sys
from collections import Counter
rows = [json.loads(l) for f in sys.argv[1:] for l in open(f)]
WRONG = "This game's own CD music reader does not match this K-UI."
NONE = "This game's own CD music reader is missing or unreadable on this card."
SHA = "This copy's program is not the one its CD music reader was made for."
bad = 0; texts = Counter(); files = Counter()
for r in rows:
    if r['kit'] == 'none':
        ok = r['prepared'] and r['build'] == '1897440c59f4' and not r['trial_line']
        print('ok ' if ok else 'BAD', 'no row:', r['product'], r['version'], r['region'], 'takes', r['build'], 'with', r['files_beside'], 'other files beside it')
        bad += not ok; continue
    b = r['B_staged'] or {}
    ok = (r['reader_file_pins'] in ('own build', 'runs build') and r['A_production_refusal'].startswith(SHA) and r['B_override_prepared']
          and not r['B_refusal'] and b and not r['B_staged_changes'] and r['trial_line'] and r['D_no_file_refusal'].startswith(NONE) and not r['D_staged']
          and all(w['refusal'] and w['refusal'].startswith(WRONG) and not w['staged'] for w in r['C_wrong'])
          and r['reader_path'].endswith(f"-{r['kit']}.kui"))
    bad += not ok
    files[r['kit'], b.get('build'), r['reader_file_pins']] += 1
    for t in (r['A_production_refusal'], r['D_no_file_refusal'], *(w['refusal'] for w in r['C_wrong'])): texts[t] += 1
    print('ok ' if ok else 'BAD', r['product'], r['version'], r['region'], r['bytes'], '|', r['reader_path'].split('/')[-1], b.get('build'), r['reader_file_pins'],
          '| other program: refused | wrong files refused:', ', '.join(w['file'] for w in r['C_wrong']), '| no file: refused')
print('\nfiles:'); [print(' ', *k, v, 'rows') for k, v in sorted(files.items())]
print('\ntexts:'); [print(' ', v, 'times:', k) for k, v in texts.most_common()]
print('\n', len(rows), 'lines,', bad, 'bad')
