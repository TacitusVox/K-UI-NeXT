<!-- SPDX-License-Identifier: GPL-3.0-only -->
# S3 cache lookup coverage

Run from the repository root with a host C compiler and Python 3.

```sh
python3 -I docs/evidence/cdda-s3-zero-tail-store/check_names.py .
```

The original 426 executable files live outside this repository. This test uses their lengths and SHA-256 values from [games.json](../cd-audio-corpus-2026-11-20/games.json). It substitutes that digest at the initial image read, then runs the production cache name selection and K2 directory filter against the host test's fake card. It deliberately stops at the extent check. It cannot establish a title's launch, SDK discovery, successful record replay, or elapsed time.

The test compiles the host lookup with S3 off and on. It compares the following inputs.

- **fixture** uses the synthetic reader identity and the accepted reader's published flags, as in the [launch preparation study](../kui-launch-prep-speed/README.md). With S3 off, lookup counts, skipped counts and ordered name digests must equal the archived CD music run. Each of its 187 stored names must still be requested. With S3 on, the six extra sets of requests are checked against the earlier prototype's stored key prefixes and lookup digests. The older fixture's first digest covered only the first 16 of 17 requests. The off/on comparison here checks all 17 names directly.
- **vmu** uses the same fixture with persistent cache enabled and the archived VMU run as the reference. Only requests before extent detection are measured. Later checks of the VMU folder are outside the test.
- **reader** and **cart** use the actual packaged reader payloads and their header identities. These modes compare S3 on and off for the same 426 lengths and digests. Feeding a digest into the CART lookup does not imply that a game selects that reader.

For each of the six affected programs the test also probes a different digest at the same length, a truncated file at the expected name, and a different name that shares the K2 filter's first 15 bits. The older lookup must ignore the S3 file. The collision may add a filesystem query but must leave the search order intact.
