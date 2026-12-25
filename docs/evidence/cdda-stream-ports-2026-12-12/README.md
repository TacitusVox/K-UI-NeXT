<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the stream-ports study, 12 December 2026

For [the study](../../cdda-stream-ports-study.md) and
[its spec](../../cdda-stream-ports-spec.md).

- **Nothing here is a console result.** Nothing was built for delivery and
  no reader source was changed.
- **No game bytes are here.** The scripts read the owner's boot programs
  and sound drivers where they lie, with `python3 -I -B`. The outputs hold
  addresses, constants, instruction words of the few instructions named,
  counts and SHA-256 hashes.
- **A row** is one program's entry in the catalog the spec asks for: its
  identity and its edits (file offset, halfword expected, halfword
  written).

## The inputs

The `games` folder of the CD-audio bundle of 20 November 2026
([corpus record](../cd-audio-corpus-2026-11-20/games.json)). For each of
the eight discs: `1ST_READ.BIN`, `IP.BIN` and `MANATEE.DRV`. Their sizes,
versions and full SHA-256 hashes are in `inputs.txt`. `inventory.py`
checks each program against `games.json` and against `programs.py`.

## Running it again

From the repository root:

    sh docs/evidence/cdda-stream-ports-2026-12-12/run.sh GAMES_DIR [OUT_DIR]

It needs the Python packages `unicorn` and `capstone` (for
`driver_split.py`) and a C compiler (for `sites.c`). It takes about four
minutes. Each line it prints is an output's last line. The run of
12 December printed:

    inputs.txt: all eight programs are the recorded ones: yes
    site-words.txt: 7 of 7 as expected
    library-run.txt: 7 of 7 programs as expected
    driver-split.txt: ... after (0, 62, 2) ...: split 0/62/2 ...; the output's rule: a pair is proved, records 13800 13840
    driver-places.txt: as expected: yes
    packing.txt, zero-data.txt: (their last program's line)
    port-sweep.txt: 8 of 8 scanned as expected
    port-bounds.txt: 8 of 8 programs as expected
    start-order.txt: 8 of 8 programs as expected
    field-stores.txt: 16 loads of the constant, 4 indexed stores, 14 indexed loads
    port-kinds.txt: 8 of 8 programs as expected
    error-report.txt: 7 of 7 programs as expected
    pool-order.txt: as expected: yes
    sites.txt: 7 of 7 programs as expected

`reader-host-test.txt` is not made by `run.sh`. It is the reader's own
host test, run once at this HEAD into a scratch build folder (about six
minutes, nine ways):

    make -f Makefile.vmu-native-toy-suite toy-cdda-output-host-test BUILD=<scratch>

## What each file shows

| Script | Output | What it shows |
|---|---|---|
| `inventory.py` | `inputs.txt` | The eight programs and their drivers: bytes, SHA-256, version, the file names and the sound library text each program holds |
| `programs.py` | — | The addresses read in each program, keyed by SHA-256. The other scripts import it |
| `site_words.py` | `site-words.txt` | The seven call sites, word by word; every reference to the split routine, the port open and the handle table; each row in the catalog's form with its identity (product, version, area, bytes, CRC-32) |
| `library_run.py`, `model.py` | `library-run.txt` | Each game's own sound library and sound routines run on a host SH-4 model, as shipped and with the row's edits: the split asked for, the ports opened, the handles passed, the answers for an empty handle, and every store the library makes for one (its error report's two cells: no command). For Bangai-O also the call site's three edits alone |
| `driver_split.py` | `driver-split.txt` | The MANATEE 2.00.09 driver on a host ARM7 model, given the split command: the split it then holds, and whether the reader's rule for MANATEE 2 finds its pair |
| `driver_places.py` | `driver-places.txt` | The sound memory the MANATEE 2.00.09 driver's code names: one-shot records from 0x12800, stream records from 0x13800, three areas above them that no port indexes (the highest ends at 0x15FFF), and nothing from 0x16000 to 0x17FFF, where the reader's ring lies. Also the driver's own port check in its eleven one-shot commands: one too wide, a port equal to the count passes |
| `packing.py` | `packing.txt` | Where the library puts the three counts in the command it sends the driver |
| `zero_data.py` | `zero-data.txt` | The handle table lies in the data each program clears at its start |
| `port_sweep.py`, `sweep.py`, `sh4dis.py` | `port-sweep.txt` | Every call of the games' sound routines with the port each one passes, where that is a constant |
| `port_bounds.py`, `paths.py` | `port-bounds.txt` | The bound of every port that is not a constant, by the instructions that bound it; the ports each game asks for |
| `field_stores.py` | `field-stores.txt` | Boku no Tennis: every use of the record byte that picks a player's port |
| `port_kinds.py` | `port-kinds.txt` | Each game opens one-shot ports only, in its sound initializer only: no stream port, no MIDI port |
| `error_report.py` | `error-report.txt` | What the library does with an error answer: two stores, and in the sd 2.02 libraries a jump through a word the library clears at its start and the game never sets |
| `start_order.py` | `start-order.txt` | The sound initializer has one call and the split call lies in it. Also the order of the heap initializer and the sound initializer, read for a design the study rejects |
| `pool_order.py` | `pool-order.txt` | MANATEE 1.01.38 and Jet Coaster Dream: a one-shot port that plays owns one entry of the driver's pool of 16, the lowest free one, and gives it back when its sound stops or ends; the game's play routine sends the one-shot command |
| `sites.c`, `sites_run.py` | `sites.txt` | The windows the CD music reader patches in each program and the words it records, by the stage's own discovery code, against the row's edits: no edit lies in one |
| `run.sh` | — | Runs all of the above |
| — | `reader-host-test.txt` | The CD music output's own host test (`tests/test_toy_cdda_output.c`) passes in its nine ways. It holds the two cases the study leans on, on the reader's real code: split 0/64/0 is silent with reason 4, detail 1; split 0/62/2 with base 00801F00 sounds on channels 62 and 63 |

## Limits of these readings

- **The SH-4 model is not the console.** `library_run.py` runs the
  library with zeroed tables in place of the kernel's, and with no sound
  driver on the other side. It judges what the game asks and what the
  library answers, not sound.
- **The ARM7 model ran the driver with no sound data.** It shows the
  split the driver holds after the command and what it writes while the
  command runs. No port played. The reader's rule in `driver_split.py`
  is written again from `records()`; `reader-host-test.txt` is the real
  code on the same split.
- **`paths.py` walks backward over every path** to bound a register. It
  does not follow a jump through a register other than the compiler's
  switch table, and it takes a word a PC-relative load reads as a
  literal. `port_bounds.py` names each bound it relies on by its
  instruction words.
- **`sites.c` lists the driver, layout, allocator and exit sites.** It is
  the tool of the Speed Devils round
  ([sites.c](../cdda-speed-devils-5b/sites.c)) with K-UI's later passes
  for the exits. It is compiled in a temporary folder and not kept.
- **`driver_places.py` is a static reading.** It lists the addresses the
  code names by a literal or a `mov`. It does not see an address computed
  from a lower base and an index.
- **`pool_order.py` reads the driver's and the game's code; it does not
  run them.** Of the release's six callers it names one, the timer
  service's routine for a sound that has played out.
- **`start_order.py`:** for Boku no Tennis, Coaster Works (US) and Jet
  Coaster Dream 2 one path reaches the sound initializer without a call
  of the system start (the cable type is neither VGA nor composite). What
  the games do there was not followed. The chosen design does not depend
  on it.
