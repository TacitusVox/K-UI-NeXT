<!-- SPDX-License-Identifier: GPL-3.0-only -->
# S3 replay and rollback on the original programs

15 December 2026. Both checks in sections 7.5 and 7.6 of the S3 spec passed.
Each run used all 426 original startup executables. Their byte counts and SHA-256
hashes matched the corpus manifest. The host ran launcher preparation against a
simulated card with Virtual VMU off, K2 and scan indexing on. This establishes
cache behavior and launch decisions. It cannot confirm playback or boot time.

| Reader used by the host | Ready on either GUI | Repeat hits on 72ae7bfa | Repeat hits on ed3f706939ec |
| --- | ---: | ---: | ---: |
| Complete 713ffc33dbcf package payload | 196 | 188 | 194 |
| K2 fixture with that reader's published word and lease | 195 | 187 | 193 |

The fixture baseline matched all 426 archived K2 rows. The two ways to
supply the reader differed on admission of one program, The Nomad Soul
(833), on **both** commits. The fixture lacks the heap tail capability
at payload offset 0x170. Copying just that 16-byte capability into the
host fixture and recalculating its CRC restored the packaged result and
the same record digest. This difference predates S3.

## Repeat and rollback results

- All fields of both launches matched across commits for 420 programs.
  Their previously saved files also matched byte for byte.
- Each of the six reviewed programs added five lookup names, skipped by
  K2 on an empty card. Each first launch saved one record under its own
  key. Each repeat read one record, rebuilt none, kept the same seeded
  digest, named length and reader lines, and queued no further write.
- After saving the S3 simulated cards and reopening them under the old
  GUI in a new process, all 426 results matched that GUI's own repeats.
  Neither rollback launch requested any of the six new names. Reopening
  the same cards with S3 matched S3's repeat results in all 426 cases.
  The comparison excludes only the harness flag marking preloaded files,
  which is checked separately. Each program had its own simulated card.

## Why Vigilante 8 still builds an index

The PAL and US editions of Vigilante 8 Second Offense retained 132,111 and
132,644 index entries on hits. Both editions of Dave Mirra and Star Wars
Demolition dropped to zero. A separate instrumented host build with the
packaged reader produced identical results for all six programs. The
trace locates the first scan in the EARLY_P2_V1 call validation inside
replay_sdk_roles (vmu_native_resolution_cache.c, line 603). It invokes
startup_p2 (vmu_native_discovery.c, line 354) to verify a unique matching
startup and confirm the heap and Maple call sites. This opens a P2 scan
that builds the index even on a valid cache hit.

## Reproduce

Use a repository containing both Git objects, the K2 reference and reader
package, plus the owner's unpacked corpus. Use Bash, GCC, Python 3, GNU
binutils and coreutils on a Linux host. The scripts write temporary files
outside the checkout and delete them on exit.

```sh
B2_CORPUS=/path/to/unpacked bash verify.sh /path/to/K-UI-NeXT
```

The harness extends kspeed_route.c, the K2 version of s23_route.c. It
includes all 17 names in the lookup digest where the earlier fixture
stopped at 16. The reference K2 run used at most 12. The second run
restores the original reader payload before each launch and reads the
seed at its actual location. The simulated card and original game files
stay local. checked.txt contains the results, trace.txt the diagnostic
stack and rows.sha256 the output digests.

## Historical route comparison

For section 7.4, the [A1 route comparison](route-a1.txt) used the archived
A1 reader's capability word and lease with the older host fixture, S2 and
S3 enabled. Its entire 426-line file matched the archived A1 result byte
for byte. This fixture answers the historical route question. Its row
mock does not exercise the six new cache writes. The two-launch harness
above uses the production row lookup for that purpose.

```sh
mkdir -p /tmp/kui-route-result
B2_CORPUS=/path/to/unpacked bash route-a1.sh /path/to/K-UI-NeXT /tmp/kui-route-result
```
