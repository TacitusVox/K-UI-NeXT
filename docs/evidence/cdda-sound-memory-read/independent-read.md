<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Sound-memory read: the independent read (15 December 2026)

One independent read at high effort, as the spec requires, of source
commit 75d195c7, reader-inputs record 0c299fc3 and the delivered ZIP
(SHA-256 `49161293c1b5b12d7beb2ed5f300fcceb52ec6f5d7665a78e97dcde174a363e5`).
It read the linked bytes: the builder's linked reader has the same
SHA-256 (`b8578e68…`) as the ZIP's.

**Verdict: clean. Nothing blocks delivery.**

## What it confirmed

- Code against spec: `guest()` sends a non-RAM VALIDATE to the map with
  access `0x40+align` (src/core/retail_gd.c:106-117); the rebase
  (src/loader/retail_async.c:1192); the sound map
  (src/loader/native_gd_sound.c:345-393, linked 8C10BBC0-8C10BDEE).
  Non-sound calls jump to the resident's map with arguments unchanged.
  Sound writes raise IMASK to 15 (BL left as found), wait for the four
  G2 DMA channels (at most 40,000 polls), wait for the FIFO before every
  8 words and at the end, store 32-bit through P2, and restore SR before
  `rts`. Refusals: GETSCD, length 0, length not a multiple of 4, DMA not
  32-aligned, PIO not 4-aligned, past `00A00000`, and any overlap with
  `[D040,10000)` or `[15000,18000)` (half-open). No wrap: the length is
  bounded before the end is computed.
- KSM1 at trace table +84 with its relocations.
- Room: only `exec_calls` (T1) and `requests` (T2) dropped; only the GD
  stop page reads them. `diag.calls` kept.
- The stop stub puts the marker in R8 and the address in R9; the page
  shows them as the README says.
- Switch off: unchanged (check 1). Switch on, main RAM: unchanged; no
  path found where a RAM read takes the new branch or a refused read is
  accepted. Self-copy into cached source lines cannot leave a stale
  write-back (SD areas purged before each DMA; the ahead arena is written
  only by the CPU).
- Layout: `.rodata` ends at exactly 8C007E00; nothing writes past the
  image end. Low stack 324 of 352, measured on the deepest new path.
- Packaging: 8 files, all SHA256SUMS lines OK; reader 75d195c74fd5 CRC
  1ED8FEB3, CONTROL 9d30e9155a1e, boot.kui = runtime.kui, K-UI
  fdec3387be2a. No model names, KUPs, banks, user or game data. One cold
  launch per game, no videos, one control with its reason, no photo of
  the Diagnostics line.

## Notes (none needs a change before this run)

- N1 [inference] The map waits for G2 DMA with IMASK 15. If Roadsters'
  library clears a channel's enable bit in its own completion interrupt,
  the wait cannot finish and the map stops with reason 2. First suspect
  if a reason 2 page appears. Hardware behaviour unmeasured.
- N2 [estimate] Masked time per visit: about 1 to 5 ms for the low
  reader's blocks; a 16-sector slice (32 KB) about 4 to 16 ms; one
  ahead request could be tens of ms. Roadsters' reads take the slice
  path. Not measured.
- N3 A sound read whose pieces are not 4-byte multiples stops with
  reason 1 (possible with some CDI images). GDI and ISO are aligned.
  Record for the sound-read census.
- N4 `native_gd_sound_bind` assumes the SCI resident. K-UI fdec3387
  sends the CD music reader only by the ASYNC route, so it cannot happen
  today. A later combined build should gate the bind on the resident.
- N5 A sound read before the bind stops by another path, so its PR/SP
  rows differ from 14 December's (8C006EAA / 8C007F7C). The README does
  not list expected rows.
- N6 The spec says +80; the code correctly uses +84 (already a recorded
  deviation).
- N7 Step 0's `ops.map` caller list did not name the aux unit; its only
  caller is not compiled in this recipe.

## What the read ran and did not check

Ran: objdump/readelf on the linked resident, worker and aux; one fresh
ZIP extract with `sha256sum -c`; `runtime_package verify` on the three
modules; a grep for model names. No host tests, builds or commits.

Not checked: host tests and mutations (logs read only); checks 2, 5, 6,
7 and 8 (summaries read only); the K-UI files against round 2b's archive
itself (against its recorded hash only); `check_reads.py` on the
Roadsters programs; AICA FIFO and G2 DMA on hardware; copy time; any
console behaviour.
