# SPDX-License-Identifier: GPL-3.0-only
# K-UI launch-preparation diagnosis: converts the host instruction counts (outputs/count-*.jsonl, kprep_run.sh) into
# console-time estimates with rates measured on the console, and adds the phases that are not executable work.
# Every number printed is an [estimate] unless the line says [console]. usage: python3 -I kprep_estimate.py OUTPUTS
import json, os, sys, statistics
out = sys.argv[1]
rows = {}
for name in ('count-cdda-zero-tail.jsonl', 'count-cdda-other.jsonl'):
    for line in open(os.path.join(out, name)):
        r = json.loads(line); rows[r['id'].split('-')[0]] = r
KIB = 1024.0
# [console] Rates from launch-timing.txt files in this repository (round 3 diagnosis, outputs/timing-rates.txt):
READ = (1.181, 1.232, 1.671)      # ms per KiB of executable read from a raw GDI track on SCI microSD
SHA = (0.405, 0.462, 1.022)       # ms per KiB of SHA-256
CRC = (0.036, 0.037, 0.089)       # ms per KiB of CRC-32
# [console] SDK discovery (detail.sdk_discovery), per program, K-UI 8e1161da2808 (Virtual VMU On) and 2ef39f4e2f3c
# (CD music reader, Virtual VMU Off: Ms. Pac-Man), against the host builder count of the same program.
DISC = {'1354': 1119, '651': 2749, '859': 1966, '155': 1665, '764': 1032, '828': 510, '1112': 1840, '765': 3369}
# [console] K-UI phases that are not the executable's, on the CD music route (2ef39f4e2f3c, Ms. Pac-Man, 19 tracks):
OTHER_2EF = dict(request_setup=132, metadata=531, menu_proof=0, track_map=441, prepare_other=53, module_load=365,
                 module_verify=431, ip_check=57, session_prepare=0, report_cleanup=61, activity=195, audio=26,
                 file_cleanup_no_store=60, crc_known=0)
LOOKUP_MISSES_12 = 757   # [console] 2ef39f4e detail.sdk_replay: 12 GMCACHE names asked, all missed
def ns_per_ir():
    v = {}
    for k, ms in DISC.items():
        if k in rows: v[k] = ms * 1e6 / rows[k]['kui_vmu_native_resolution_cache_build_heap']
    return v
cal = ns_per_ir()
print('== Builder calibration: console discovery ms / host builder Ir (ns per host instruction)')
for k, v in sorted(cal.items(), key=lambda x: x[1]):
    r = rows[k]
    print('  %-48s %9d bytes  host Ir %11d  console %5d ms  %.2f ns/Ir' % (r['id'][:48], r['bytes'],
          r['kui_vmu_native_resolution_cache_build_heap'], DISC[k], v))
lo, med, hi = min(cal.values()), statistics.median(cal.values()), max(cal.values())
print('  range %.2f to %.2f ns/Ir, median %.2f' % (lo, hi, med))
sha_ir = statistics.median(r['kui_sha256_update'] / r['sha_bytes'] for r in rows.values())
print('  SHA-256: %.1f host Ir per byte; console median 0.462 ms/KiB -> %.2f ns/Ir (not used for scans)' %
      (sha_ir, 0.462e6 / KIB / sha_ir))
def scan_ms(ir): return tuple(ir * x / 1e6 for x in (lo, med, hi))
print()
print('== Per program, K-UI\'s executable work on the CD music route, first launch (no stored record)')
print('   ms: (low, median, high); rates as above')
for k in ('1399', '1400', '206', '207', '1232', '1233', '425', '1284', '1285', '765'):
    r = rows.get(k)
    if not r: continue
    kib = r['bytes'] / KIB
    read = tuple(kib * x for x in READ)
    sha = tuple(r['sha_bytes'] / KIB * x for x in SHA)
    sha_whole = tuple(kib * x for x in SHA)
    crc = tuple(kib * x for x in CRC)
    ext = scan_ms(r['kui_vmu_native_program_extent'])
    zt = scan_ms(r['kui_vmu_native_program_zero_tail'])
    build = scan_ms(r['kui_vmu_native_resolution_cache_build_heap'])
    looks = LOOKUP_MISSES_12 * r['asked'] / 12.0
    f = lambda t: '%6.0f %6.0f %6.0f' % t
    print('%s  %d bytes, asked %d, builds %d, stored %s' % (r['id'], r['bytes'], r['asked'], r['builds'], r['stored']))
    print('   read           %s' % f(read))
    print('   SHA whole file %s' % f(sha_whole))
    print('   SHA prefix (S2)%s' % f(tuple(a - b for a, b in zip(sha, sha_whole))))
    print('   CRC-32         %s' % f(crc))
    print('   GMCACHE misses %6.0f  (%d names at 2ef39f4e\'s 63 ms per miss)' % (looks, r['asked']))
    print('   extent proof   %s  (host Ir %d)' % (f(ext), r['kui_vmu_native_program_extent']))
    print('   zero-tail check%s  (host Ir %d)' % (f(zt), r['kui_vmu_native_program_zero_tail']))
    print('   SDK discovery  %s  (host Ir %d)' % (f(build), r['kui_vmu_native_resolution_cache_build_heap']))
    tot = tuple(a + b + c + d + e + g + h + looks for a, b, c, d, e, g, h in zip(read, sha_whole,
                tuple(a - b for a, b in zip(sha, sha_whole)), crc, ext, zt, build))
    print('   executable work total %s' % f(tot))
