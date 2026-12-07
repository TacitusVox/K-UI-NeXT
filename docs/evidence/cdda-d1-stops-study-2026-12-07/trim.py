#!/usr/bin/env python3
"""Stops study (docs/cdda-d1-stops-study.md). usage: python3 -I trim.py STOPS_JSON OUT_JSON
stops.py's full output (about 10 MB, every route) cut down to what starts.py, restart2.py and tally.py read: the
proof addresses, the finish routine, how many calls reach it, and the other routes into the heap initializer."""
import sys, json
full = json.load(open(sys.argv[1]))
out = {}
for k, r in full.items():
    calls = r.get('finish_calls', [])
    out[k] = dict(title=r['title'], region=r['region'], product=r['product'], addr=r['addr'], finish=r.get('finish', []),
                  finish_calls=len(calls) if isinstance(calls, list) else calls,
                  heap_other=r.get('heap_other', []), heap_other_kinds=r.get('heap_other_kinds', {}))
json.dump(out, open(sys.argv[2], 'w'), indent=0, sort_keys=True)
