"""usage: python3 -I who.py IMAGE EXTENT ADDR... : every route to each address (kind, site, literal)."""
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sh
img = sh.Image(sys.argv[1], int(sys.argv[2]))
for a in sys.argv[3:]:
    t = int(a, 16)
    print('%08X' % t, [(r['kind'], '%08X' % r['at'] if r.get('at') else '-', '%08X' % r['literal'] if r.get('literal') else '-') for r in sh.refs(img, t)])
