# SPDX-License-Identifier: GPL-3.0-only
"""S2 and S3 specs: the savings [estimate], by the round 3 diagnosis's method
(docs/evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis/bounds.py) and its K-UI rates
(outputs/timing-rates.txt there: medians of 46 console launch-timing.txt files, SHA-256 0.462 ms per KiB, min 0.405,
max 1.022; SDK discovery 1.189 ms per KiB over 29 files, 2.509 for the one file of 9 December). The six zero-tail rows'
sizes are K-UI's table's (src/core/vmu_native_heap.c). The SHA-256 bytes are step 0's host counts (compare-s2.txt,
compare-s3.txt). Assumed, not measured: the zero-tail check in K-UI about 0.7 s (the diagnosis's figure with caches
on); the whole-file extent proof 0.03 ms per KiB (the 8e1161da2808 files' program_extent, 71 ms for 2.3 MB); a
stored-record replay 0.06 to 0.16 s (those files' sdk_replay on hits)."""
rows = [('Star Wars Demolition PAL', 3812260, 3681216), ('Star Wars Demolition US', 3813220, 3682176),
        ('Vigilante 8 PAL', 3531172, 3400128), ('Vigilante 8 US', 3530372, 3399328),
        ('Dave Mirra PAL', 3843492, 3712448), ('Dave Mirra US', 3886244, 3755200)]
SHA = (0.405, 0.462, 1.022); DISC = (1.189, 2.509); ZT = 0.7; EXT = 0.03; REPLAY = (0.06, 0.16)
K = lambda b: b / 1024.0
print('== S2: the prefix SHA-256 from the whole-file pass (every zero-tail launch; first and repeat alike before S3)')
for name, whole, prefix in rows:
    saved = prefix - prefix % 65536
    print('%-26s prefix %9d: %9d bytes fewer hashed; %.2f s at the median rate (%.2f to %.2f s over the observed rates)'
          % (name, prefix, saved, K(saved) * SHA[1] / 1000, K(saved) * SHA[0] / 1000, K(saved) * SHA[2] / 1000))
print('== S3: a repeat launch replays the stored record (what it no longer runs, less the replay)')
for name, whole, prefix in rows:
    disc = [K(prefix) * d / 1000 for d in DISC]; ext = K(whole) * EXT / 1000
    sha = K(prefix - prefix % 65536) * SHA[1] / 1000
    on_base = (ZT + ext + sha + disc[0] - REPLAY[1], ZT + ext + sha + disc[1] - REPLAY[0])
    on_s2 = (ZT + ext + disc[0] - REPLAY[1], ZT + ext + disc[1] - REPLAY[0])
    print('%-26s discovery %.1f to %.1f s, zero-tail check %.1f s, extent %.2f s, prefix SHA-256 %.2f s; saved on a repeat '
          'launch: %.1f to %.1f s over K-UI 24e67e824a4c, %.1f to %.1f s over S2' % ((name,) + tuple(disc) + (ZT, ext, sha) + on_base + on_s2))
print('A first launch with S3 is the K-UI before it, plus five card lookups that miss and one record written (not measured).')
