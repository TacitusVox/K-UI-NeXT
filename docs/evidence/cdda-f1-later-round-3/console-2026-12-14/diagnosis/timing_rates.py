# SPDX-License-Identifier: GPL-3.0-only
# K-UI's measured rates from console launch-timing files already in this
# repository (earlier K-UI builds; none is from round 3's K-UI): for each file
# the program bytes and the read, SHA-256, CRC-32, SDK discovery and replay
# times, then the median ms per KiB of each. Used to bound Dave Mirra's
# K-UI phase in diagnosis.md; not a Dave Mirra measurement.
# usage: python3 -I timing_rates.py <launch-timing files...>
import sys, re, statistics
rows = []
for path in sys.argv[1:]:
    t = open(path, encoding='latin-1').read()
    def ms(key):
        m = re.search(r'^%s: calls=(\d+) ms=(\d+)' % re.escape(key), t, re.M)
        return int(m.group(2)) if m and int(m.group(1)) else None
    def metric(key):
        m = re.search(r'^metric\.%s: (\S+)' % re.escape(key), t, re.M)
        return m.group(1) if m else None
    b = metric('mde_bytes')
    if not b: continue
    build = re.search(r'^build: (\S+)', t, re.M)
    prod = re.search(r'^product: (.*)$', t, re.M)
    rows.append(dict(path=path, build=build.group(1) if build else '?', product=prod.group(1).strip() if prod else '?',
        bytes=int(b), hit=metric('sdk_cache_hit'), read=ms('detail.executable_read'), sha=ms('detail.executable_sha256'),
        crc=ms('detail.executable_crc32'), disc=ms('detail.sdk_discovery'), replay=ms('detail.sdk_replay'),
        total=ms('total.action_to_ready')))
print('%-12s %-12s %9s %3s %6s %6s %5s %6s %6s %6s  %s' % ('build', 'product', 'bytes', 'hit', 'read', 'sha', 'crc', 'disc', 'replay', 'total', 'file'))
for r in rows:
    f = lambda v: '-' if v is None else str(v)
    print('%-12s %-12s %9d %3s %6s %6s %5s %6s %6s %6s  %s' % (r['build'], r['product'][:12], r['bytes'], r['hit'],
          f(r['read']), f(r['sha']), f(r['crc']), f(r['disc']), f(r['replay']), f(r['total']), r['path']))
for k in ('read', 'sha', 'crc', 'disc'):
    v = [r[k] / (r['bytes'] / 1024) for r in rows if r[k]]
    if v: print('median %s: %.3f ms per KiB over %d files (min %.3f, max %.3f)' % (k, statistics.median(v), len(v), min(v), max(v)))
