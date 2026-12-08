# Round H1's console result: the study's evidence

The study behind [docs/cdda-h1-result.md](../../../../cdda-h1-result.md),
8 December 2026. Read-only: no reader was built and nothing new ran on a
console.

No game bytes, disassembly or saves are here. The scripts read the games'
own files, which stay private, and print only addresses, counts, values
the driver stores, sizes and digests. Paths inside the scripts are those
of the session's machine: `/home/user/K-UI-NeXT` is this repository, and
the scratch `games/` folder held the private game files.

## Inputs (private, not included)

| File | Bytes | SHA-256 |
|---|---|---|
| Spec Ops US `AUDIO64.DRV` (AUDIO64 1.90b.1) | 20,824 | `af8f90440edceacf33a90d094c9b570d8d40c2774a5f6067953277859a6ba413` |
| Spec Ops US `1ST_READ.BIN` | 847,492 | `171b3fc09ffed0045d20f9a9f69c294f904c991bdc3c13abcd828f321bfae537` |
| Spec Ops US `MANATEE2.DRV` (2.00.09) | 36,160 | `11c89eaa2b207c178495a2789363bcbbc15cf0d67c00557b9a2bdf4c2cf8de06` |
| Heisei Mahjong J `1ST_READ.BIN` | 1,806,532 | `138dcde30b203880126073f7d5525e1b455c143c0268ee5c634a5a9d776d7149` |

The report file is one folder up: `STREAM.TXT` and `reports.txt`.

## What each folder holds

### `findings/`

The agents' structured results, as returned.
- `specops-ring.json`: who writes the reader's ring under Spec Ops, with
  its verifier's verdicts.
- `specops-silence.json`: why the music was absent and came back, with its
  verifier's verdicts. Its writer claim, its route C and its fixes 1 to 3
  are superseded: see section 5 of the result.
- `heisei-dry.json`: why Heisei's ring ran dry, with its verifier's
  verdicts.
- `critic.json`: the cross-check of all three, with the gaps it closed.

Each JSON keeps the agent's own wording. Where a verifier corrected a
claim, the correction is in the same file. The result document is the
record; read these only to trace a claim.

### `audio64-history/`

The AUDIO64 driver started on `tools/manatee_read.py`'s ARM7 model (unicorn).
- `drv_hist.py IMAGE FILL N fiqs`: fills sound memory with the word FILL,
  copies the driver in as the game does (0..0x5160 and 0x30040 written),
  starts it, then sends N no-op commands with interrupts between them. It
  prints the history index at 0xB40C and every store into 0xD000..0xFFFF.
- `drv_hist-00000000-1000.txt`: cleared memory. Index 0, no store in
  0xD000..0xFFFF.
- `drv_hist-44504d44-1000.txt`: the sd library's fill. Index 0x744 after
  the start, and 16 stores at 0xD000 (commands 11, 12, 139, 140, ...).
- `drv_hist-44504d40-1000.txt`: an on-grid control fill. Index 0x740, no
  store in 0xD000..0xFFFF.
- `fillcmds3.py IMAGE FILL` (the critic's): over the fill, every command
  code 0x01-0x3F and 0x80-0xAF, three parameter sets each, interrupts
  between. `fillcmds3-44504d44.txt`: 8 stores in 0xD000..0xFFFF, all at
  0xD000 and all by the history writer. No store at 0xD010..0xFFFF by any
  pc. Codes 9B/1 and 9B/2 stopped early on a wild access (synthetic
  parameters).

Re-run on 8 December 2026 for this record, each in under a minute:

```
python3 -I -B drv_hist.py AUDIO64.DRV 44504d44 1000 fiqs
python3 -I -B fillcmds3.py AUDIO64.DRV 44504d44
```

### `heisei-model/`

The dry-rings study's model of the card stream and output ring, extended.
- `model/sim2.py`: `docs/evidence/cdda-dry-rings-study-2026-12-04/sim.py`
  plus:
  - a `frame2` load: a train of reads behind each heartbeat, with a
    run-on in a share of frames;
  - a quiet window;
  - a `keep` option that keeps the blocks behind a bad one.
- To run it, copy `sim.py`, `fit.py` and `tables.py` from that folder into
  `model/` beside it. They are byte-identical to the copies used.
- `hm.py`, `hfit.py` → `fit1.txt`: the earlier study's random loads,
  refitted to Heisei's counts. Singles alone give 7-24 dry rings a minute
  depending on the ring, at nearly 3 times Heisei's cut rate.
- `hm2.py`, `hm2run.py` → `fit2.txt`: trains of 256 reads. A train that
  ends inside the 2.62 ms wait, or comes 5 ms or more after the
  heartbeat, gives no dry ring.
- `hm3.py` → `fit3.txt`: the fit. 256 reads 6 us apart, 0.5 ms plus up to
  1 ms after the heartbeat, run on by 256 more in 45% of frames: 52.7 cuts,
  9.21 re-reads a second, 8.81% rebuilt, 35.3 dry rings a minute. Below
  that is the same load on each ring, and the fix options.
- `verify-vrun*.py`: the verifier's runs. Their outputs are quoted in
  `findings/heisei-dry.json` and not saved separately. They include the
  alternative fit, 256 reads at 10 us with 32 more in 45% of frames, which
  gives 34.8 dry rings a minute.
- `rates.py TABLE PRODUCTS`: rates per wall second from `history/`.

### `history/`

- `table.py STREAM-REPORTS` → `history-table.txt`: one row per earlier
  console report in `docs/evidence`.
- **Two labels are wrong in it:**
  - the family column shows MANATEE 2 as `MANATEE` and MANATEE 1 as `-`;
  - the `drop` column is the decoder's "keys dropped in the play", which
    is the play's rearms count (`O.rearms`), not dropped keys.
- Read the numbers, not those labels.

### `specops-level/`

- `a64_mixer.py IMAGE`: AUDIO64's start-up writes to the CD mixers
  0x2040/0x2044, and command 0x35's level, on the model.
  - Start-up writes 0 to both.
  - Command 0x35 writes level = volume >> 3, capped at 15.
  - So volume 50 is level 6, and level 14 is 112-119.
- `mx_hist.py`: the MX readings of every earlier AUDIO64 report. None read
  0.

### `status-routine/`

- `sig.py PROGRAMS...` (the critic's): looks for Heisei's sound-library
  routines in other programs. Their byte runs are taken from Heisei's own
  file at run time.
  - It prints only the digest of each run and the addresses where it is
    found.
  - Result (in `findings/critic.json`): JAH-MONG and Mr. Driller carry
    the same status routine. Each calls it from one site only, with no
    32-slot sweep every tick.
