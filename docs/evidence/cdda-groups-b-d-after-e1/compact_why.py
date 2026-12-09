#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: bd_exit_why's answers for the study's programs, without the near-miss lists: the pairs, the
loaders and prologues that match, every census load with its owner question, the restart routines with the first
witness condition that fails, the firmware check bodies and the hook windows with what refers into them.
usage: python3 -I compact_why.py OUT.json WHY.json..."""
import json, sys
out = {}
for path in sys.argv[2:]:
    for k, v in json.load(open(path)).items():
        out[k] = dict(bytes=v.get('bytes'), pairs=v.get('pairs'), census=v.get('census'), crt=v.get('crt'),
                      firmware=v.get('firmware'), windows=v.get('windows'),
                      loaders=[{x: l[x] for x in l if x != 'near'} for l in v.get('loaders', [])
                               if l.get('compact') or l.get('prologue') or l.get('pvr') or l.get('ordinary')])
json.dump(out, open(sys.argv[1], 'w'), indent=1, sort_keys=True)
print(len(out), 'programs')
