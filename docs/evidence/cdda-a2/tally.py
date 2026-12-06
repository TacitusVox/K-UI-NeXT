# Option A2 over the corpus: K-UI's kui_vmu_native_pool_meets_stage (sweep_a2.c's "meets_window") against the
# readers' own placement checks. usage: python3 -I tally.py SWEEP_A2_JSON OLD_SWEEP_JSON
import sys, json
new, old = (json.load(open(p)) for p in sys.argv[1:3])
assert new.keys() == old.keys() and None not in new.values()
for k in new:  # every field the earlier sweep had is unchanged
    for r in ('new', 'cdda'):
        a = {x: y for x, y in new[k][r].items() if x != 'meets_window'}
        assert a == old[k][r], (k, r)
for r in ('new', 'cdda'):
    ok = [k for k, v in new.items() if v[r]['ok'] and not v[r]['overlaps_program'] and not v[r]['small']]
    meets = sorted(k for k in ok if new[k][r]['meets_window'])
    unplaced = sorted(k for k in ok if not new[k][r]['placed'])
    print('%-4s pass K-UI pool checks %3d; meet the window %s; refused by the reader placement %s; '
          'placed and meeting %d' % (r, len(ok), meets, unplaced, sum(new[k][r]['placed'] and new[k][r]['meets_window'] for k in ok)))
