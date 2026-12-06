# The B1 sweep against A2's: K-UI's stage-window answer for the CD music reader on each pair, and the B1
# reader's own placement check. usage: python3 -I tally_b1.py SWEEP_B1_JSON SWEEP_A2_JSON
import sys, json
b1, a2 = (json.load(open(p)) for p in sys.argv[1:3])
assert b1.keys() == a2.keys() and None not in b1.values()
for k in b1:  # the record is the one A2's sweep built
    x, y = b1[k]['cdda'], a2[k]['cdda']
    assert x['ok'] == y['ok'], k
    if x['ok']:
        for f in ('proof', 'heap_family', 'pool', 'pool_bytes', 'overlaps_program', 'small', 'meets_window'):
            assert x[f] == y[f], (k, f)
ok = [k for k, v in b1.items() if v['cdda']['ok'] and not v['cdda']['overlaps_program'] and not v['cdda']['small']]
c = {k: b1[k]['cdda'] for k in ok}
print('CD music reader: %d programs pass K-UI\'s other pool checks' % len(ok))
print('window end K-UI reads: B1 module %s; installed module %s' % (
    sorted({'%08X' % v['b1_window_end'] for v in c.values()}), sorted({'%08X' % v['installed_window_end'] for v in c.values()})))
print('refused for the window: A2 (whole window) %s' % sorted(k for k in ok if c[k]['meets_window']))
print('                        B1 K-UI + installed reader %s' % sorted(k for k in ok if c[k]['meets_installed']))
print('                        B1 K-UI + B1 reader %s' % sorted(k for k in ok if c[k]['meets_b1']))
changed = sorted(k for k in ok if c[k]['meets_b1'] != c[k]['meets_window'])
print('admission changed by the B1 pair: %s' % changed)
print('B1 reader\'s own placement refuses: %s' % sorted(k for k in ok if not c[k]['placed_b1_stage']))
print('admitted by K-UI on the B1 pair but refused by the B1 reader: %s' % sorted(
    k for k in ok if not c[k]['meets_b1'] and not c[k]['placed_b1_stage']))
