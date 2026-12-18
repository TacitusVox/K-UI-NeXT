<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Re-Volt: group E round 1b ported onto Main 187cea66 (18 December 2026)

**Status: accepted on the console, 18 December 2026 [console, owner].**

## Why this round

Round 1 ([delivery](cdda-group-e-round-1-delivery.md)) paired K-UI
`2dd9a4d6d048` with the reader S5 `713ffc33dbcf`. It failed on the console
[console, owner, 18 December]:

- Re-Volt PAL and J stopped before the bootstrap.
- Re-Volt US showed a blue screen right after the bootstrap.

ChatGPT had already met and fixed the same failure on its own branch. Its
round 1 also stopped with fault 05 on all three retail discs. Its round 1b
(source `d485bb93f67b`, K-UI CRC32 `19F784EE`, reader CRC32 `74721B53`)
played all three with music and no underruns, with some input lag
[console, owner, as reported on 18 December].

Its cause, in its record: Re-Volt's start-up stores the uncached address
`AC012128` into the lock cell `8C012124` before the first submission. Round
1's family 2 record expected the cached `8C012128`. Re-Volt also sets up its
heap and its controller in two separate calls.

The owner supplied that branch as a Git bundle (tip `4002e394`, base Main
`7df019a8`) and the tested ZIP, and asked for it to be compared and ported,
preserving newer Main, without another console round to rediscover the fix.

| Upload | SHA-256 |
|---|---|
| `KUI-ReVolt-1b-Source-Checks-15DEC2026-2237-CST-d485bb93f67b.zip` | `eb635b1b…e7599` |
| `KUI-CD-Music-groupE1b-15DEC2026-2237-CST-d485bb93f67b.zip` | `51705e51…c5515` |

## Comparison [host-checked]

- **Layout rule D9 and the three rows.** ChatGPT's round 1 (`ae269522`,
  `37e0b29f`) and ours (`c3acaac7`, `4316cf64`) do the same thing.
  - The three start rows are byte-identical.
  - Our D9 factors the pass into a helper; the behaviour is the same.
  - The K-UI decisions over the 426 programs match.
- **The fix.** Round 1b is one source commit, `a4813ce3`. It touches
  discovery, the resolution cache, the SDK-proof gate, the reader's entry
  word and the recipe Makefile. Main has not changed any of those files
  since `7df019a8`. It applied to our branch unchanged as `60c364b3`, and
  the reader-inputs record followed as `fc488c22`.
  - K-UI classifies the three exact Re-Volt prefixes as a third family 3
    start-up form (`kui_native_split_start`, switch
    `KUI_NATIVE_EARLY_P2_FORM3`).
  - It refuses stale family 2 records for those three identities, even on
    a repeat launch.
  - It requires reader bit 21.
  - The reader publishes bit 21: its word is `0xFFA003FF` (S5's is
    `0xFF8003FF`).
- **What our round 1 lacked.** Exactly this commit. It is not a difference
  in D9 or in the rows.

## Builds and checks [host-checked]

- **Reader.** Built from `fc488c22` with ChatGPT's recipe (S5's switches
  plus `TOY_EARLY_P2_FORM3=1`, label `d485bb93f67b`). The result is
  byte-identical to the reader the owner ran: 377,960 bytes, SHA-256
  `a721a646…51a2`, CRC32 `74721B53`. Its VGA, catalog and stage check
  passes.
- **K-UI `fc488c22a2ff`.**
  - `runtime.kui` = `boot.kui`: 4,011,768 bytes, SHA-256 `f50a7a64…d887`.
  - Payload CRC32 `5DAA3618`.
  - `check_gui_lines.py` passes.
- **The 426 programs** (round 1's step 0 harness, both switches on):

  | Pairing | Result |
  |---|---|
  | New reader | READY 198, the same decisions as round 1 |
  | Change against the base | 962–964 UNSUPPORTED → READY |
  | Shared READY records | all equal to the base |
  | Re-Volt records | equal to ChatGPT's tested route records (`69d3ecfe…`, `e07b40dc…`, `7df91691…`); log line "separate heap and controller startup calls" |
  | S5 with this K-UI | Re-Volt READER_TOO_OLD; no other change |

- **Production admission.** `stage_distribution.py --verify-gui` passes
  (1,556 checks) with the new reader in a staged tree.
- **Tests.** `tests/test_games_native_witness.py` passes, and
  `make test-shared-game-launch` passes (exit 0).

## Not measured

Per the owner's standing rule, nothing else was rerun here:

- ChatGPT's own round 1b evidence (Q6, Flycast hook replay, mutations,
  Windows CE recipe comparison). It ran on its `7df019a8` tree. It is in
  the uploaded source ZIP and is not repeated.
- The room and stage checks for the new reader. The reader is the same
  file ChatGPT measured.
- Any console run of K-UI `fc488c22a2ff`.

## Delivery

- **ZIP:** `KUI-CD-Music-groupE1b-port-18DEC2026-1431-CST-fc488c22a2ff-d485bb93f67b.zip`,
  SHA-256 `0c163fb5…6aab`, 6,354,246 bytes. Packager and evidence:
  [evidence/cdda-group-e-round-1b-port/](evidence/cdda-group-e-round-1b-port/).
- **Changes:** the K-UI pair, the reader and a blank report file.
- **CONTROL:** S5, to put the reader back. The owner keeps the K-UI
  backup.
- **Runs:** Re-Volt PAL, US and J, plus one control, Dave Mirra Freestyle
  BMX PAL. That is the accepted game of the same kind, now on the new
  reader.

## Console result, 18 December 2026 [console, owner]

The owner: "All games worked. There was some input lag on all the Revolt
games and for some reason slightly more on the japanese version. But we
can note that one and continue."

The returned report file (ID `306B0977…9A65`) has four saved reports.
Every slot names the reader `d485bb93f67b`:

| Slot | Program | BOOTCRC |
|---|---|---|
| 000 | Re-Volt PAL, T8107D-50 | `73EB47AF` |
| 001 | Re-Volt J, T-8101M | `778C5BF7` |
| 002 | Re-Volt US, T-8109N | `070F7850` |
| 003 | Dave Mirra Freestyle BMX US, T-8120N (the control) | `77D187B2` |

- The control ran on the US pressing, not the PAL one the README named.
  It is the same kind of program on the same rules.
- **Noted, not fixed:** input lag on all three Re-Volt discs, slightly
  more on the J disc. ChatGPT's round 1b run showed lag too. The owner
  chose to continue. The lag has not been measured.

K-UI `fc488c22a2ff` and the reader `d485bb93f67b` are the accepted pair
for Re-Volt.
