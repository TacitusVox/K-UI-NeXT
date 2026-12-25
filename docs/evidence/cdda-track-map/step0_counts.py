# SPDX-License-Identifier: GPL-3.0-only
# The track map over 80 tracks (docs/cdda-track-map-spec.md), step 0 part 1: over the 426 discs of the
# corpus record (games.json, track counts only; no game file is read), the fewest map slots each disc's
# CD music launch needs (one slot per track, and at least one extent per track file: every track is
# mapped when CD music is On), against the standard reader's 160 slots and the wide reader's slots.
# A card copy in pieces needs more; this is the floor. Writes a TSV to stdout and a summary to stderr.
# usage: python3 -I step0_counts.py REPO [WIDE_SLOTS]
import json, sys
from pathlib import Path
repo = Path(sys.argv[1]).resolve()
wide = int(sys.argv[2]) if len(sys.argv) > 2 else 255
games = json.loads((repo / 'docs/evidence/cd-audio-corpus-2026-11-20/games.json').read_text())
assert len(games) == 426
STANDARD = 160
print('id\ttracks\tfloor_slots\tstandard_160\troute_after\twide_%d' % wide)
over, changed = [], []
for g in games:
    t = g['tracks']; floor = 2 * t
    before = 'fits' if floor <= STANDARD else 'REFUSED'
    route = 'wide' if t > STANDARD // 2 else 'unchanged'
    after = ('fits' if floor <= wide else 'REFUSED') if route == 'wide' else before
    print('%s\t%d\t%d\t%s\t%s\t%s' % (g['id'], t, floor, before, route, after))
    if route == 'wide': over.append(g)
    if before != after: changed.append(g)
largest = sorted({g['tracks'] for g in games if g['tracks'] <= STANDARD // 2})[-1]
sys.stderr.write('discs: %d; over 80 tracks (routed to the wide reader): %d: %s\n' % (
    len(games), len(over), ', '.join('%s (%d tracks, %s)' % (g['title'], g['tracks'], g['region']) for g in over)))
sys.stderr.write('answers changed (refused -> fits at the floor): %d: %s\n' % (
    len(changed), ', '.join(g['id'] for g in changed)))
sys.stderr.write('largest disc left on the standard reader: %d tracks, floor %d of 160 slots\n' % (largest, 2 * largest))
for g in over:
    sys.stderr.write('%s: floor %d slots; %d left in %d for pieces beyond one per file\n' % (
        g['id'], 2 * g['tracks'], wide - 2 * g['tracks'], wide))
