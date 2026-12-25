# F-1 later kinds round 2 spec: each named program's size and SHA-256 as a C initializer, for the rows.
# Prints sizes and digests only, never program bytes. usage: python3 -I rowbytes.py PROGRAM...
import hashlib, sys
for p in sys.argv[1:]:
    b = open(p, 'rb').read(); d = hashlib.sha256(b).digest()
    arr = ','.join('0x%02x' % x for x in d)
    print('%s %u %s' % (p.split('/')[-2], len(b), d.hex()))
    print('    {%uu,{%s,\n               %s},' % (len(b), arr[:16 * 5 - 1], arr[16 * 5:]))
