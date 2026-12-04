# Handoff: why Toy Commander takes the CD music's channels (for a Fable session)

**Answered 3 December 2026: `docs/cdda-toy-commander-port-study.md`** (the game
picks ports from its own table of 64 slots and never reads the driver's bytes;
the next change is to reserve slots 62 and 63 in that table). What follows is
the question as it was put.

Written 2 December 2026, after Test 99. The owner asks for this study on the
strongest model at max effort (AGENTS.md, "model and effort per step"), with
ultracode off: it is one focused reading. Read AGENTS.md first, then this.

## Where things stand

The CD music reader (`KUI/apps/games/retail-native-cdda.kui`, source
`src/loader/toy_cdda_output.c`, recipe in
`docs/evidence/cdda-background-test-95/package-INVENTORY.json` `changed[0].recipe`
plus `TOY_CDDA_RESERVE=1`) plays CD music from the SD card through two sound
chip channels, 62 and 63, with the game's own sound driver running. On a real
Dreamcast the drive's audio needs no channel; here two must be borrowed. That is
the whole problem for AUDIO64 games.

- **K-UI installed on the owner's card:** `8e1161da2808` (Test 91's). Module-only
  rounds; `python3 tools/check_gui_lines.py --installed-has 72ffad13` must pass.
- **Measured best and new baseline:** Test 99, build `a7625b8b30dc`
  (`docs/cdda-background-test-99.md`, evidence in
  `docs/evidence/cdda-background-test-99/`). PAL Toy Commander long run: 1,126 s
  of music in about 21 minutes of CD play, 7 takes, about 25 s silent each, 85
  short breaks (rings run dry, 4.5 a minute). Owner: "better but still not
  100%"; "some levels played very well while others were mostly silent".
- **The finding that sends this to a study:** the game took the music's keyed
  channel while 60 of ports 0-61 were free (the census, LOST's second byte), and
  it never played a marked channel while the music was silent (0 plays over the
  marks). So its port choice does not honour the AUDIO64 playing bytes for those
  sounds, or it picks 62/63 on purpose. Marking the bytes (Tests 96-99) cannot
  keep it off.
- History of the line, one change each: Test 93 (AUDIO64 on), 94 (take/return),
  95 (lend for pitch writes), 96 (marks after key-on), 97 (marks from the prime:
  `794746c77700`), 98 (sticky marks, regressed: two faults), 99 (sticky marks
  with the faults mended). Records: `docs/cdda-background-test-9x.md`.

## The question

Read Toy Commander's own program and answer, with addresses:

1. How does the game choose an AUDIO64 port for each sound? Lowest free? From a
   per-sound-type range? Fixed ports for some sounds? What does it read to call
   a port free: the driver's playing table (header word 0xE0 points at it; a
   byte per port, 0xFF while playing), its own books, channel registers, the
   driver's cursor words?
2. Which sounds land on 62 or 63 with lower ports free, and for how long: long
   loops (vehicle engines, ambience) by level or by toy? This is the 25 s hold.
3. Does the game send per-frame updates (0x95/0x96/0x97/0x98/0xAC) to ports it
   holds, and does it stop them by 0x94/0x9D or by seeing the byte go 0?
4. Is any channel pair never used by the game, or used only by a sound whose
   loss is acceptable? Or a way to make the game's own choice skip two ports?

Then propose the next behaviour change, one per round. Options known so far:
- move the music to channels the game never picks;
- play on in mono on the free channel while the game holds the other (the ring
  has separate left and right planes);
- set the driver's own templates of 62/63 to the ring (the US adapter's way,
  `src/loader/toy_pilot_worker.c`, which had no breaks on the US copy), if the
  game's choice reads templates or driver state;
- whatever the code shows. "Full parity with the disc drive whenever possible"
  is the owner's goal.

## Inputs

- **The owner's files (private: never commit, copy into outputs or log their
  bytes).** `Library-startup-01.zip` (per game: `1GUTH.BIN`, `IP.BIN`,
  `AUDIO64.DRV`, `disc.gdi`, `startup-info.json`) and
  `Library-startup-sound-drivers.zip`. A new session has its own scratchpad:
  ask the owner to upload both again, and unpack each into its own empty
  directory, reading with `python3 -I`.
  - PAL MK-5102050 V1.021: `1GUTH.BIN` 748,444 bytes, SHA-256 `cb9bdedd499c43d2...`
  - US MK-57020 V1.022: `1GUTH.BIN` 748,444 bytes, SHA-256 `ee68a326da964fec...`
  - Both: AUDIO64 1.80d.2, `AUDIO64.DRV` SHA-256 `477ede3766c27fa5...`
    (full hashes in `docs/evidence/cd-audio-corpus-2026-11-20/games.json`).
- **Load address:** boot programs at `0x8c010000` (SH-4, little endian);
  disassemble with `.deps/sh-elf/bin/sh-elf-objdump -D -b binary -m sh4
  --adjust-vma=0x8c010000 -EL`. The driver is ARM7 code at sound address 0.
- **Anchors in the US program** (exact-executable adapter,
  `include/kui/cdda_retail_binding.h`): the game's driver command queue
  `0x8c112b08` (producer `0x8c112b0c`, notify `0x8c112b10`), commands
  `0x8c0a8924`, AM ready `0x8c0a7318`, AC ready `0x8c0a8940`, heap manager
  `0x8c10e55c`; driver offsets for 1.80d.2: playing word `0x14a4`
  (ports 60-63; base 0x1468), templates `0x2ca8` (port 62), current `0x14f0`,
  consumer `0x399c`. The PAL program is the same size: check whether the
  addresses match before relying on them.
- **Driver facts:** `docs/evidence/cdda-background-test-95/study/driver.md`
  (every command's channel writes; no command reads the playing byte; the
  poll's end rule; the 128-record command history at sound `0xC800`, index at
  `0xB40C`), `docs/evidence/cdda-background-test-94/study/driver.md`,
  `docs/cd-audio-corpus.md` (AUDIO64 section). The model of the driver:
  `tools/manatee_read.py` with Test 94's `a64.py`/`aica.py` (scratchpad copies
  may be gone; the logic is described in those study files).

## Constraints that bit before

- One behaviour change per round, compared on the console against the measured
  baseline (now Test 99). Report-only fields are not behaviour.
- **Room:** the worker is at 0 bytes free (stack limit `0xac111400`, measured
  as stack limit minus `__vmu_native_worker_bss_end` in `native-worker.elf`).
  Test 99 found room by dropping the PIPE/AHEAD/X report rows under RESERVE.
  Code added inside the inlined `records()`/`owned()` costs far more than its
  size suggests; a separate `noinline` function cost more still.
- Host model: `make -f Makefile.vmu-native-toy-suite toy-cdda-output-host-test`
  runs nine ways (about 40 minutes); way 1111111 is the reserve's. Write the
  scenario that would fail the previous round's flaw before shipping a change.
- Delivery: manual-copy ZIP, module only, America/Chicago stamp, CONTROL =
  the baseline's module. The Test 99 packager and README template are kept in
  `docs/evidence/cdda-background-test-99/package99.py` and
  `README99.template.txt`; the reader-inputs fingerprint commit comes before
  the build (`python3 tools/stage_distribution.py --print-reader-inputs` into
  `config/distribution.json`), and BUILD_ID is its 12-character hash.
- Owner's console routine for this line: PAL Toy Commander long run with the
  missions that cut out, a pause, a VMU save, then a 2-3 minute repeat; no
  Mr. Driller or Check executable while only AUDIO64 changes.

## Open items after this study

- Rings run dry: 4.5 a minute (the 0x18C clock with a smaller DRIFT_FRAMES for
  1.80a-e; a full prime after a dry ring). Next most audible problem.
- The independent review of Test 99 was stopped before it reported.
- Route the US copy to the CD music reader (a K-UI change; it now takes the
  `cdda-toy-raw.kui` adapter, whose movies were slideshows).
- Bangai-O and Jet Coaster Dream 2: their MANATEE 2 split leaves no stream
  port, so the reader stays silent (reason 4). Same family of problem: two
  channels must be borrowed from the game's pool.
- The regression set before an everyday-use module: Mr. Driller, ChuChu
  Rocket, KOF Dream Match 1999, Tetsuman, POD SpeedZone, Sega GT.
