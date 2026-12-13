<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Early SDK CART round: which check stops the GD service (study)

13 December 2026 (CST, America/Chicago). Host reading only. No source
change, no build for delivery, no console run. Evidence:
[evidence/cdda-early-sdk-cart-disc-stop-2026-12-13](evidence/cdda-early-sdk-cart-disc-stop-2026-12-13/README.md).
The diagnostic build it names:
[cdda-early-sdk-cart-stop-page-spec.md](cdda-early-sdk-cart-stop-page-spec.md).

Status: **finished as far as the host can go.** The host narrows the stop
further than the first diagnosis. It still cannot say which check fired.
One small diagnostic build and one console run settle it.

Tags: [program] read from a game's own program or disc record;
[code] read from K-UI's source or the delivered reader's linked bytes;
[record] an earlier K-UI document; [console] the owner's run;
[count] a number computed here; [inference] reasoning, not a reading.

## The finding in short

1. The stop is the reader's own GD service: the one `jsr` at `8C006EA6`
   in `kui_retail_resident_dispatch`. Re-checked from the linked bytes:
   the hook's stack, both prologues and every way into the low failure.
   [code] [console]
2. Check C (an unsupported function) cannot fire for this game. The
   game's status driver turns only drive status 3 into the code that
   leads to function 7, and this reader never returns 3. [program] [code]
3. Check B (a refused request) is narrower than before. The status
   request (command 36) is ruled out: its four pointers are fixed RAM.
   What remains for B is untraced: the TOC (19), version (40) and mode
   requests' buffers, any parameter block's address, and a read outside
   the image. [program] [code]
4. Check A (a failed image read) has four ways in, and the host can rank
   but not choose them. One sub-case is ruled out: a cursor block outside
   every extent cannot happen on a map that passed validation. [code]
5. CART, Super Speed Racing and Wetrix+ name the same on-chip registers
   in the same way. None names the SCI's registers, port A's control
   register or DMA channel 1; each loads the SCI base once with no use
   seen. So the programs' own register use shows no difference that
   would explain why Wetrix+ plays. [program] [count] [inference]
6. The "T03, 36 extents" given for Wetrix+ belongs to Motto Pro Yakyuu
   (HDR-0092). Wetrix+ has only a total: 16 extents over 13 tracks.
   [record] [console]
7. The page that settles it needs only worker code. The worker has 3,940
   bytes free. The low resident (4 bytes free) and the read-ahead aux
   must stay byte for byte; the spec checks that. [count] [code]
8. No cause is established, so no fix is started. Each fix direction
   below is its own later build. [inference]

## Progress so far

1. [code] [console] The stop SP `8C007F7C` is the dispatch's stop. The
   hook sets r15 to `8C007FD0` (`8C007228`); the dispatch takes 44 bytes,
   the low failure 40. `8C007FD0 - 44 - 40 = 8C007F7C`. Done.
2. [code] The low failure has three references; the other two give other
   SPs. Done.
3. [code] [count] The delivered `8f3c7caca525` holds this build's low
   resident, worker, read-ahead aux and SD profile whole. Against round
   1's `2e92c839c1aa` (which Wetrix+ played on), only the labels differ in
   the resident and worker, and the aux and profile are equal. Only the
   stage differs. Done.
4. [program] C ruled out with the status map. Done.
5. [program] B narrowed: the status request ruled out. TOC, version and
   mode buffers not traced. Stopped there.
6. [code] A re-read: the four ways in, and what each leaves behind in the
   region. Done. These become the page's discriminators.
7. [program] [count] Register scan of the three programs. Done.
8. [record] 36 against 16 reconciled. Done.
9. [count] Room measured: worker, low resident, stage, page lines. Done.
10. Spec written. Evidence folder written. Stopped: the host cannot go
    further without the disc images or a console run.

## Inputs and their identity

| Input | SHA-256 (first 16) | Note |
| --- | --- | --- |
| Delivered reader `retail-native-cdda-8f3c7caca525.kui` | `8af846530b7cb249` | in the repo |
| Round 1 reader `retail-native-cdda-2e92c839c1aa.kui` | `2fa4d805807f8831` | in the repo |
| Local build of source `8f3c7cac` (the round's `build.sh new`) | module `8af846530b7cb249` | equals the delivered module: PASS |
| its `resident-sci.bin` | `6813659228b2bea1` | the low resident image |
| its `resident-sci.elf` | `07c07931b8ba816a` | not `68136592…`: that hash is the `.bin` only |
| CART (U, MK-51007) `1ST_READ.BIN` | `7a6ff44f0aec04b1` | the owner's game file, not in the repo |
| Super Speed Racing (J, HDR-0013) `1ST_READ.BIN` | `bd56d6a2eb30fb71` | not in the repo |
| Wetrix+ (U, T8111N) `1ST_READ.BIN` | `231ee77a342d91a5` | not in the repo |

Full hashes are in the evidence README. No disc image is on the host.

[count] `module_parts.txt`: the delivered module holds the build's
`resident-sci.bin` whole four times (`0x46420`, `0x4a21c`, `0x4e018`,
`0x51e14`), `native-worker.bin` at `0x25da0`, `native-ra-aux.bin` at
`0x346c0`, `vmu-sd-profile.bin` at `0x24da0` and `stage.bin` at `0x2040`.
With `2e92c839c1aa` put in place of the label, the resident and the worker
are found whole in round 1's module; the aux and the profile are found
unchanged. The stage is not: it carries the early SDK admission (+252
bytes, `docs/cdda-early-sdk-cart-delivery.md`). [record]

## Who stopped the games, re-checked

[code] From the linked low resident (`quotes.txt`):

- The GD hook pushes SR, PR and r8 to r14 on the game's stack, keeps that
  frame's address in r8 and in `kui_toy_poll_frame` (`8C007E08`), sets
  r15 to `8C007FD0` and calls the dispatch (`8C00722C`).
- The dispatch pushes r8 to r14 and PR, then subtracts 12: 44 bytes.
- The low failure pushes r8 to r14 and PR, then subtracts 8: 40 bytes.
- The terminal stores r15 as the page's SP. So a stop from the dispatch
  shows `8C007FD0 - 84 = 8C007F7C`. Both pages show `8C007F7C`. [console]
- The low failure has three references: the dispatch's literal
  (`8C006EA4`), the return hook's literal (`8C007516`) and a `bsr` in
  `native_background_map` (`8C005CFC`). The return hook runs on
  `AC007FE0` and gives `AC007FB8`. The map's guard runs below the
  service's own frames and gives a lower SP. Neither fits.
- `native_resident_terminal`, which the low failure calls first, only
  checks the boot control record. It changes nothing the page will read.

[code] The page's register row is read through the uncached alias
(`toy_exit_saved()` returns `physical | 0xA0000000`). The stack was
written through the cached one. So the row shows RAM from an earlier
write-back, as the first diagnosis said. A live row would show
`8C006EAA` at SP+8. Neither page does. [console]

[code] The stop runs with BL set and all interrupts masked (the hook ORs
`0x100000F0` into SR). Nothing else runs between the failing call and the
page. The worker's terminal works on its own stack. So the hook stack and
the reader's region still hold the failing call's words when the page is
drawn. A page that reads them through the cached alias sees them live.

## The three checks, read from the build

[code] `src/loader/retail_resident.c` 1797-1809; the linked check A is in
`quotes.txt` (`8C006E8A`-`8C006EA6`). They run after
`kui_retail_async_after()`, in this order, and the first that holds
stops the game:

| | Condition | Words it reads (region offset) |
| --- | --- | --- |
| A | `service.error == 1` and `stream.toy_suite_active == 0` | `0x36C`, `0x4AD` |
| B | function 0, `service.command == 0`, result 0 | r7, `0x350`, result |
| C | result < 0 and function 5, 6, 7 or above 10 | r7, result |

[code] `kui_retail_gd_dispatch` records `diag.last_function` and, for
function 0, `diag.last_command` on entry, and `diag.last_result` at its
end (`src/core/retail_gd.c` 1072-1175). The linked code writes them
(`region_offsets.txt`). So a page can recompute which check held from
the region alone.

[code] Check A can fire on any function, not only on a read. The read
runs on in interrupts and in delivery visits. Its failure reaches
`service.error` through `kui_retail_gd_progress()`. The next GD call of
any kind then stops. [inference] That is often the game's status poll
(function 1).

## C: ruled out for this game

- [program] CART's status driver (slot 4, `8C0BCAF2`) maps the drive's
  status: -1 to 5, 0 to 0, 1 to 4, 2 to 1, **3 to 7**, 4 to 4
  (`quotes.txt`). The library's server calls slot 9 (function 7) only
  for code 7 (`8C08FA16`-`8C08FA1A`, `8C08FB24`).
- [code] This reader's `check()` returns the service status: -1, 0, 1 or
  2. It has no stream commands, so never 3. The busy paths return 4.
- [program] Function 6 is used only by the stream transfer routine
  (`8C0910EC`), which nothing refers to (first diagnosis,
  `cart_refs.txt`). [record]
- [program] Function 5 is called from the handler the library registers
  for event `0xA40`, with the current request's callback or 0. The
  reader answers 0 for a zero callback. A non-zero callback would need a
  request that set one. [inference: the event's meaning was not checked;
  the page reports function 5 if it ever happens]

## B: what is ruled out and what remains

[code] `request()` (`src/core/retail_gd.c` 265-470) refuses with 0 when:
a command is owned (then `service.command` is not 0 and B does not
fire); the command is unknown; the parameter block is not 4-aligned RAM
in `8C008000`-`8D000000`; a read's FAD, count, fourth word, destination
or sectors fail; GETSCD's format or length fail; a TOC request names an
area above 1; a destination buffer fails; a seek lands outside a track.
A buffer inside the reader's own memory does not reach B: the map's
guard stops first, with another SP.

- [program] **Status request (36): ruled out.** Its only call is the
  server's (`8C08FAE8`). It passes `8C312394`, `8C312398`, `8C31239C` and
  `request+4`. Every state-8 site sets `request+4` to `8C3123B0` or
  `8C3123B4`. All four are 4-aligned RAM above `8C008000`.
- [program] Reads (16, 17): the first diagnosis found the fourth word 0,
  unaligned DMA refused by the library, and reads clamped to the file.
  [record] Not re-read here.
- [program] GETSCD (34): formats 1 and 0, lengths 14 and 100. [record]
- [program] Version (40): one call, `8C08FE04`, buffer in r9 from the
  library's set-up. **Not traced.**
- [program] TOC (19): the builder is reached through `8C0904BC`, which is
  named only by a data word (`8C11E10C`). Area and buffer come from that
  table's caller. **Not traced.**
- [program] Play, pause, release, init and stop take no checked words
  beyond the block's address. Seek has no caller. [record]
- [program] `slots.txt`: the indexed calls into the driver table in the
  library are slot 16 (function 2, fourteen sites), slot 18 (one) and
  slot 19 (one). A second slot-19 match (`8C08EBA0`) is false: r3 is reloaded
  before the `jsr`.

## A: the four ways to "I/O"

[code] In this low resident the service error becomes 1 (I/O) only
through `engine.failed`, set in `src/loader/retail_async.c`. The
service's own I/O line in `execute()` is unreachable for these
asynchronous reads (it follows a `return`):

| Way | Where | What the region keeps |
| --- | --- | --- |
| A1, a sector header | `kui_retail_cursor_feed` returns MODE: a raw sector's 12 sync bytes or its mode byte is wrong, or on a Mode 2 track its subheader (`src/core/retail_cursor.c` 34-53). Delivery sets I/O. | `failed` 1, `retries` 0, bus open, port healthy, `cursor.offset` below 16 (24 on a Mode 2 track), failing sector = `cursor.lba + cursor.done` |
| A2, fetches | `failure()`: the ninth failed fetch in a row, or any stream RESET. RESET comes whenever the port is unhealthy (`port.fault` or not acquired). | `retries` 9, or `retries` 1 or more with `port.fault` 1, not acquired, or stream state LOST (3); CRC and token counters |
| A3, start | `start()`: the bus will not open after an accepted read. `open_bus()` also refuses while a card loan is not idle. | `opened` 0, `active` 0, `retries` 0 |
| A4, a card loan fault | `native_loan_fault()`: the loan to the worker found the card or bus in a bad state. | loan state 3 (QUARANTINED) |

- [code] **Ruled out: a cursor block outside every extent.** The stage
  decodes the map only after `kui_retail_manifest_validate` proves that
  each mapped track's extents cover its whole file
  (`src/core/retail_image.c` 176-232, 290-334). `range_check` refuses
  gaps, audio and sectors past the end before a read starts. So
  `locate()` cannot return RANGE for an accepted read.
- [code] **A1 is the header only.** It is checked only when the game
  reads 2048-byte sectors from a raw track. Bytes 12 to 14 (the address)
  are not checked. So a whole map shifted by some sectors would not show
  as A1. [record] [inference] K-UI's exact boot CRC check matched
  (`fab286dd`, round 1 diagnostics) through the same track map, so
  track 24, which holds the boot file, is placed right.
- [program] [inference] Both discs keep their files away from the
  track tails: T03 holds one file at sector 45023, and T24's last file
  ends 150 sectors before the track's end (`layout.txt` of the first
  diagnosis). If the library clamps reads to files, as the first
  diagnosis found, the game itself never reads those tails.
- [code] **A2's RESET has several sources:** a timed-out or erroring
  `wait_flag`, a register restore that does not match at release, and in
  the read-ahead aux a CD music halt whose wire stop fails
  (`toy_cdda_halt`, which sets `port.fault`). The aux visits on every
  delivery and claims the CD music stream when it is busy.
- [code] **Not the movie paths.** `toy_suite_active` is set only for the
  Toy Commander movie variants; CART has no movie ranges. The movie
  recovery paths that also set I/O stay idle. Check A is not masked.
- [inference] With Virtual VMU Off the VMU journal should open no card
  loan. Whether the CD music side uses the worker's card lease in this
  build was not traced. The page prints the loan state.

## What differs between CART and Wetrix+

| | CART (and Super Speed Racing) | Wetrix+ |
| --- | --- | --- |
| Reader code (low resident, aux, worker) | `8f3c7caca525` | `2e92c839c1aa`: same apart from labels [count] |
| Stage | early SDK admission added | round 1's [record] |
| Interrupts | nesting handler (syInt 1.05) [record] | no nesting [record] |
| On-chip registers named | the same set, same code shapes [program] [count] | same |
| Disc library | same wrappers, driver table, read builder [record] | same |
| Files | 130 in T24, 1 in T03 (19 SFD movies) [program] | 588 in T13, 19 in T03 |
| Card extents | 33 over 24 tracks: T01 3, T03 7, T24 2, others 1 [console] | 16 over 13 tracks; per track not recorded [console] |

[record] [console] **36 against 16.** The round 1 diagnostics list
"Retail map T03: 2352-byte sectors, 36 extents" twice. Both blocks belong
to Motto Pro Yakyuu Team o Tsukurou! (HDR-0092, five tracks). Wetrix+'s
launch is not in that log. Its only number is STREAM's `EXTENTS 16`, a
total over 13 tracks: three more than one per track, placement unknown.
So the 36 says nothing about Wetrix+. CART's card file has one extent
change inside T24, the track the game reads. Whether Wetrix+'s data
track has one is not known.

[inference] Extent changes run through the same cursor code in every
reader, so they are unlikely to fail only here. They are listed because
they change the card's block pattern.

[program] [count] `hw_refs.txt`: all three programs name ICR, IPRA and
IPRB in the same start-up code (CART `8C069AA2`, Wetrix+ `8C02F852`), read
port A's data once, write DMAOR once (CART `8C0FEEFA`) and load the SCI
base once without using it. None names the SCI's registers, port A's
control, the standby register or DMA channel 1. Super Speed Racing shows
one extra IPRB match at `8C069850`, a word decoded as a load into r15 and
never used: data, not code.

## Remaining causes, ranked

None is established. The ranking is reasoning. [inference]

1. **A2, the card port goes unhealthy or fetches fail** (including a CD
   music halt whose wire stop fails). It needs no CART-specific data,
   only CART's timing: nesting interrupts and loading while CD music
   plays. It fits both regions of the program stopping. It fits the
   stale CART row, which last caught a read request and an aux visit
   [record].
2. **B, a refused parameter** in a call not traced here: the TOC, version
   or mode buffer, a parameter block's address, or a read outside the
   image. Same program in both regions, so it fits too. It needs the
   game to pass a buffer or block below `8C008000` or misaligned, a TOC
   area above 1, or a read outside the image.
3. **A3 or A4, the bus does not reopen or a card loan faults.** It needs
   a card loan with Virtual VMU Off, which was not traced.
4. **A1, a sector that is not plain Mode 1** inside data the game reads.
   It would have to sit in both discs at the same program step. GD-ROM
   data tracks are Mode 1 [inference, not checked: no image].
5. C: ruled out.

## Fix directions

None is started. Each is its own build after the page run names the
cause. The page build is diagnostic only and is not a fix.

| If the page shows | Direction | Parts | Room |
| --- | --- | --- | --- |
| A1 | Decide what the game gets for that sector: its bytes, or a drive read error the library handles. Today it is a stop. | `src/core/retail_cursor.c` or the delivery in `src/loader/retail_async.c`, both low resident | 4 bytes free: room must be traded [count] |
| A2 with `port.fault` | Find which setter fired (wire stop, flag wait, restore). The CD music halt's failure should not poison the data stream for good. | the read-ahead aux (`toy_cdda_halt`), `src/loader/sci_stream.c` | aux room not measured |
| A2 with nine retries | Find why fetches fail under the nesting handler. | the SCI stream or the stage's route | unknown |
| A3 or A4 | Find who holds the card at the read's start. | `src/loader/retail_async.c`, the worker's card lease | unknown |
| B | Accept or answer that one request as the drive would. | `request()` in `src/core/retail_gd.c`, low resident | 4 bytes free |
| C | Read the caller from the page's game frame first. | unknown | unknown |

## Lines of attack not done

- **B, listing every GD request CART makes up to the stop.** Not done.
  It needs CART's start-up run on the host with a drive and interrupts;
  the host model (`docs/evidence/cdda-f1-study-2026-12-11/emu.c`) stops
  at the memory set-up call. Extending it was judged costlier than the
  page build.
- The TOC (19) and version (40) arguments: not traced (above).
- The read builder's checks: taken from the first diagnosis, not re-read.
- A2 and A3 against Wetrix+: the differences are listed (nesting, files,
  extents, the CD music halt path). No timing model was made, so
  "likelier on CART" stays reasoning.
- Read-ahead past a file's end: whether Background New prefetches into
  a track's tail, and what a bad header there does, was not traced.
- The meaning of event `0xA40`: not checked.
- A1 against sectors: no disc image on the host.
- Wetrix+'s per-track extents: not in any record.
- Whether the CD music side opens card loans with Virtual VMU Off: not
  traced.
- The pd 1.07 nesting programs: no sweep (not asked).

## What remains unmeasured

- Which check fired, and which way into A or B.
- What the screen showed just before the stop.
- Wetrix+ on `8f3c7caca525` (the stage change alone).
- Whether CART runs on any other reader: none can start it today
  (`docs/cdda-early-sdk-cart-delivery.md`). [record]
- The page build's real size: estimated only (spec).

## Checks run

| Check | Result |
| --- | --- |
| Local build's module equals the delivered module | PASS, `8af84653…c49d` |
| Delivered module holds the build's resident, worker, aux, profile, stage whole | PASS (`module_parts.txt`) |
| Resident and worker of `8f3c7caca525` against `2e92c839c1aa`, label swapped | equal (`module_parts.txt`) |
| Aux and SD profile against `2e92c839c1aa` | equal |
| Hook stack top, dispatch frame, low failure frame | `8C007FD0`, 44, 40: SP `8C007F7C` (`quotes.txt`) |
| References to the low failure | 3 (`quotes.txt`) |
| Check A's words in the linked code | `+0x36C`, `+0x4AD` (`quotes.txt`, `region_offsets.txt`) |
| CART status map gives 7 only for status 3 | PASS (`quotes.txt`) |
| CART's status request pointers | four fixed RAM words (`quotes.txt`) |
| Indexed driver calls in CART's library | slots 16, 18, 19; one false match (`slots.txt`) |
| On-chip register use, three programs | same counts and shapes; one false match in Super Speed Racing (`hw_refs.txt`) |
| 36 extents attributed | HDR-0092, not Wetrix+ |
| Worker room | 3,940 bytes from the last object, 3,936 aligned (`room.txt`) |
| Low resident room | 4 bytes (`room.txt`) |
| Stage live limit defined in this recipe | no; limits `8CF00000` (binary), `8CFE0000` (live) |
| Page lines on one page | 16 (`room.txt`) |

## Next step: model and effort

- Building the page from the spec: high effort. The spec leaves no design
  open.
- Packaging the module ZIP: medium effort.
- Reading the page the console gives: the strongest model at max effort,
  because a wrong reading costs a console round. That would run on Fable
  and use the owner's Fable usage, so it needs the owner's go-ahead
  first. A high-effort read against the spec's table is the cheaper
  choice if the page shows one clear row.
- Ultracode: off for all of these.
