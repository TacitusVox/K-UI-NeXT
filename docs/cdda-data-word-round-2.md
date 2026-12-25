# CD music round 2: the data-word proof, a new K-UI

Status: **built and delivered 6 December 2026 (00:59 CST); run on the console
the same day** ([result](#on-the-console-6-december) below).
K-UI build `f7ed1419c4bc`, one manual-copy archive, K-UI only. The CD music
reader stays `b3fd7835b486` ([record](pal-60hz-tv-catalog.md)); no reader
file is in the archive. `CONTROL/`: K-UI `f178e0bc09d5`
([round 1](cdda-b2-round-1.md)). The spec is
[cdda-data-word-proof.md](cdda-data-word-proof.md), "Round 2's spec"; this
page says what was built and measured and where it departs from the spec.
Evidence: `docs/evidence/cdda-data-word-round-2/`.

The owner, 6 December 2026: "If the study is complete for option 1, build
the package for testing. Otherwise stop here".

## The two decisions

The owner did not answer the study's two decisions; the round takes the
study's recommendations, and the README says so:

1. A `mova` read counts as a word's read. It adds Rayblade Trial.
2. Rule c stays as it is for Giga Wing J and U.

## What changed

With CD music On and Background loading New (X), K-UI checks a game's
program before launch. Its interior scan refuses a program in which a
halfword that decodes as a branch or a load points into one of the hook
windows. In thirteen of the owner's programs that halfword is part of a
constant the compiler stored after a return or jump (a literal island).
K-UI now proves such a halfword is data and never runs.

- **The scanner** (`src/core/vmu_native_patch.c`): the literal island
  proof behind today's pool proof, in two new entry points. Compiled only
  under `KUI_NATIVE_EXIT_RULES` (K-UI and the host tests); a reader's
  recipe never sets it.
- **The exit check** (`src/core/vmu_native_exit.c` and its firmware
  include): a proof bit beside round 1's rule bits; with it, every
  interior scan of the pass uses the new entry points.
- **The record builder** (`src/core/vmu_native_resolution_cache.c`):
  after today's check and round 1's rules have refused, the proof pass,
  first with no rule and then with the rules; an output says the result
  came through it.
- **K-UI** (`games_native_cache.inc`, `games_native_repeat.inc`): the
  proof runs where round 1's rules may run (the reader publishes
  `KUIXRL01`), with K-UI's own switch `KUI_NATIVE_DATA_WORD_PROOF` (1 in
  its recipe) and never for a program with the deferred controller
  start-up. A result through it is stored under its own repeat-launch
  key (the domain with "data-word proof 1"), never in the saved-proof
  file, and logs "Native reader: data-word proof". Everything after is
  today's.

| Commit | What |
|---|---|
| `afb9ba8c` | The literal island proof in the scanner, its two entry points, fixtures and mutations. No caller |
| `2f309e8f` | The proof pass: the exit check's bit, the builder's pass and output, K-UI's switch, gate, store key, saved-proof exclusion and log line. The round's one behaviour change |
| `f7ed1419` | The distribution's record of reader sources, after the comparisons below. No source change |

## Measured on the computer

| Check | Result |
|---|---|
| The owner's 426 programs, read in place, with the production build (`r2_full.c`, `compare.py`, `corpus-426.txt`) | The same 136 records with the same digests, none through the proof; 18 only through the proof, each with the study's family, entries, kind and digest, each replayed as the reader replays it, none with the deferred start-up; no other program resolved |
| Of the 18, K-UI's pool rules for the 284 KiB lease | 13 offered (the table below); Expendable, the two Spider-Man discs, Tony Hawk's Pro Skater and Tony Hawk's Skateboarding meet "the pool overlaps the program", as before |
| Host tests (`host-tests.txt`) | Island proof 3,291 checks; exit rules 82,026; rule builder 12,070; launch check 151,148, with the data-word proof's case (its record, switch, Virtual VMU Off only, its own repeat key fresh and stored, the line before the pool rule, nothing under `KUI/VMU/native-cache`); the scanner's earlier tests unchanged; the CD music route tests, synthetic (96 cases) and with `b3fd7835b486`'s packaged bytes (94) |
| `tools/check_gui_lines.py` | Main `31279870`, this line and the Windows CE line `3f757bc2` contained |
| Every reader byte for byte (`readers.txt`) | The CD music reader's recipe gives `b3fd7835b486`'s delivered file before and after the round; the installed New reader's recipe, Test 84's and the Standard physical reader give the same bytes before (`d136490b`) and after (`2f309e8f`); all 24 Windows CE recipes the same bytes at `f178e0bc` and after |
| K-UI's bound inputs | `--verify-gui`: Standard build manifest, 1,556 checks; the reader-input record equals the sources |
| The installed reader through K-UI's own functions (`xrl.c`) | `b3fd7835b486` publishes `KUIXRL01` with bits `0x3f`; allowed `0x3f` as the combined reader, none as another module |
| K-UI's objects against `f178e0bc09d5`'s (rebuilt: its delivered bytes) | 264 identical; `main-runtime.o` and `games_library.o` differ by the build label only; the other four are this round's sources (`kui-checks.txt`) |
| K-UI `f7ed1419c4bc` | 3,856,104 bytes, payload 3,856,040, memory 8,223,812, CRC32 `CD3D4E56`; 8,244 payload bytes more than `f178e0bc09d5` |

Offered to the CD music reader through the proof:

| Group | Disc | Record |
|---|---|---|
| B | Donald Duck Goin' Quackers (U, T17714D50) | family 1 |
| B | Giga Wing (J, 6107358) | family 14, rule c |
| B | L.O.L. (J, T2106M) | family 4 |
| B | POD 2 (E, T-17710D50) | family 3 |
| B | Rayblade Trial (J, 6107747), decision 1 | family 4 |
| B | Record of Lodoss War (J, T27903M) | family 5 |
| B | Shin Honkaku Hanafuda (J, T16601M) | family 7 |
| B | Tantei Shinshi Dash (J, T44401M) | family 2 |
| B | Unreal Tournament (U, T15125N) | family 9 |
| B | Yamazaki (J, HDR-0050) | family 4 |
| B | Yume no Tsubasa (J, T19706M) | family 13, rule b |
| C | Sakatsuku Tokudaigo (J, HDR-0126) | family 2 |
| C | Sakatsuku Tokudaigo 2 (J, HDR-0183) | family 2 |

The archive: `KUI-CD-Music-Round-2-06DEC2026-0059-CST-f7ed141.zip`,
11,360,716 bytes, SHA-256
`b6eec4bbf2b71826efe7107451ee1cf3bd42ce2a7bdf3846a5351eab35182cf8`
(`package.py`, `package-INVENTORY.json`, `package-README.txt`,
`package-SHA256SUMS.txt`). `KUI/boot.kui` and `KUI/runtime.kui` are one
file; `CONTROL/` holds `f178e0bc09d5`'s delivered bytes; the report file's
ID is `ECEC49C881335D20866DFE28F9D35A78`. A copy of the K-UI is kept here
for a later `CONTROL/` (`kui-runtime-f7ed1419c4bc.kui`).

## Departures from the spec

- **The distribution's reader-source record.** It had not been updated
  since round 1 (`f178e0bc`): the start-up-fix, hook put-back and TV
  catalog rounds changed shared reader sources behind their own switches
  and built no K-UI. The K-UI build refuses a stale record, so the
  comparisons below run from `f178e0bc09d5` (the installed K-UI's source)
  to this round, and one record commit follows, as round 1's did.
- **A blank report file** is in the archive (100 slots), as in round 1,
  so the round's reports are apart from the earlier ones. It is a report
  file, not software.

## Console tests

Virtual VMU Off, Background loading New (X), CD music On, cold boot,
Diagnostics first line confirmed first. The README's steps follow the
spec's table: two discs of no change, each offered disc the owner has
(13), a repeat launch, the soft reset on three or four, and one of the
five that stay refused (Expendable, the two Spider-Man discs, Tony Hawk's
Pro Skater, Tony Hawk's Skateboarding) for the log lines.

For a game that starts, the line "Native reader: data-word proof" cannot
be seen on the console: the log of that boot ends at the launch. Its
start is the sign, since K-UI `f178e0bc09d5` refuses it. The line is
seen only for a game then refused, before the pool line.

## Not established

- Anything on the console.
- That the owner's discs are the corpus copies.
- Control flow through computed addresses (as the study says).
- How long the proof pass takes on the console.
- What Unreal Tournament's own second program does on the reader.
- No independent read of this round's source was made (the owner's rule
  of 5 December: one only when asked).

## Effort

| Step | Model and effort |
|---|---|
| Reading this round's console result | Medium if every disc starts and plays; the strongest model at max for a crash, a restart or a refusal |

## On the console, 6 December

[Reading](evidence/cdda-data-word-round-2/console-2026-12-06/reading.txt),
[reports](evidence/cdda-data-word-round-2/console-2026-12-06/reports.txt).

- **Play with CD music:** Giga Wing (6107358), Shin Honkaku Hanafuda and
  POD 2, each with no ring run dry. POD 2's picture is offset on the
  owner's NTSC set (a PAL disc, as Giga Wing PAL and Monaco were before
  their TV 60 Hz entries).
- **Start and run, no CD music asked for in the session:** Donald Duck,
  Record of Lodoss War, Rayblade Trial, Tantei Shinshi Dash, Yume no
  Tsubasa.
- **Sakatsuku Tokudaigo 1 and 2:** the reader's stop page (phase 2, the
  initializer slot `8C159EA0`). Nothing written but the report file.
  Diagnosed the same day ([diagnosis](cdda-sakatsuku-diagnosis.md)): the
  game's memory pool begins at `8CE80000`, inside the reader's own stage
  memory (to `8CED3728`), and the reader's placement check refuses before
  it arms its hook. K-UI has no such check, so it offered both discs.
- **Unreal Tournament:** restarts after the bootstrap screen; no report.
  With CD music Off it works (the owner, later the same day).
- **Refused before launch by checks the study did not run:** Yamazaki
  (the reader's track map) and L.O.L. (a 5.5 MB program K-UI cannot check
  whole). The study's "13 offered" should have read 11.
  *Corrected 25 December 2026:* K-UI can check it in pieces, and since 18
  December perhaps already whole ([study](cdda-large-programs-study.md)).

The proof held where the games reached play: none crashed in play. It
stays. Sakatsuku stopped at the reader's placement check, which has
nothing to do with the proof. Unreal Tournament's restart with CD music
On is not diagnosed. (Corrected after the diagnosis: this paragraph first
said every program the proof cleared started.)

Unreal Tournament's restart is diagnosed ([diagnosis](cdda-unreal-diagnosis.md),
7 December): its launcher copies the game over the reader's lease, as
Quake III's did in Test 89. A [study](cdda-unreal-study.md) of the game itself followed the same day.

Open: Sakatsuku's next step (the diagnosis's options:
a K-UI refusal before launch, recommended, after a sweep); POD 2's picture
(a TV 60 Hz entry); and why Yamazaki and L.O.L. are refused (two short
readings).
