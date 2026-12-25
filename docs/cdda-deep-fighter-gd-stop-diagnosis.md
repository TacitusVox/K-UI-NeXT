<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Deep Fighter's GD STOP pages after fix A: diagnosis

20 December 2026, about 01:30 CST. This is the one diagnosis step the
owner approved. It is host reading only: no source change, no build, no
console run. Evidence:
[evidence/cdda-deep-fighter-gd-stop-2026-12-19](evidence/cdda-deep-fighter-gd-stop-2026-12-19/README.md).

Tags:
- [code]: K-UI's source, or the delivered module's bytes.
- [host]: read or computed on the host from the owner's programs and the
  corpus files (addresses, offsets and counts only).
- [console]: the owner's photos.
- [records]: the owner's launch records, or an earlier K-UI document.
- [inference]: reasoning, not a reading.
- [not established]: not known.

## In short

1. **Photos 1, 3 and 4 (Europe, Germany, USA): the image read failed.**
   The game asked for 8 sectors of `TEXTURE.PAK` (sectors 4314 to 4321)
   by PIO. On all three discs this is the same file and the same offset.
   The request passes every check, so the reader accepted it. Then a read
   of the disc image from the card ended with `KUI_GD_ERROR_IO`, and this
   reader stops with GD STOP. Other readers call this page IMAGE READ
   FAILED. [code] [host] [console] Strong.
2. **Photo 2 (France): the request was refused.** The game asked for one
   sector at LBA 44,815 (`AF0F`). On every pressing, that LBA lies in the
   gap between the disc's two areas: after track 2, before track 3 at
   45,000. No track is there. The reader refuses such a read, and this
   reader stops on any refused request. Other readers call this page GD
   REQUEST REJECTED. [code] [host] Strong.
3. **The page does not show why the image read failed.** It has no field
   for the reason.
   - If the read failed inside its own request call (the simpler reading
     of FN 0), then the card or the bus failed while the reader started
     the read's first card block. [code] [inference, moderate]
   - A damaged image is unlikely, because three different image files
     failed at the same file offset. [inference]
   - Something the game does at that moment could explain why the three
     line up. That is not measured.
4. **Photos to pressings:** 1 is Europe (226), 2 is France (228), 3 is
   Germany (230), 4 is the USA (232). The layouts, the buffer addresses
   and the program sizes agree with this, and so does the run order.
   [host] [records] [inference] Strong.
5. **Next step:** a diagnostic build of the same reader. Its stop page
   would name the failing step and show the card stream's totals. This
   is cheaper than guessing a fix. The resident has 12 bytes of room
   left, so the spec must find room. France's refusal needs its own
   change, after that one.

## What the owner ran

- K-UI `8132389774cc`. [records: `outputs/launch-records.txt`]
- Settings as the fix A run asked: Background New (X), CD music Off,
  Virtual VMU Off, RAM patches Off, cold boot, one launch each.
  [records: the fix A delivery]

| Record | Disc (product) | Reader and module | State in the record |
|---|---|---|---|
| 59 | Europe (T17704D 05) | CD music reader, New (X), `0xCBA66E0A` | preparation failed |
| 60 | Europe | Background New (X), no virtual VMU: `0:/KUI/apps/games/retail-native-standalone.kui`, `2397bf1951ca`, `0x26862E0F` | prepared before handoff; game start unconfirmed |
| 61 | France (T17704D 09) | CD music reader, `0xCBA66E0A` | preparation failed |
| 62 | France | the same standalone module | prepared before handoff; game start unconfirmed |
| 63 | Germany (T17704D 18) | CD music reader, `0xCBA66E0A` | preparation failed |
| 64 | Germany | the same standalone module | prepared before handoff; game start unconfirmed |
| 65 | USA (T17705N) | the same standalone module | prepared before handoff; game start unconfirmed |

The CD music refusal text was not saved [records]. That route is not
diagnosed here.

The pages, all `BUILD 2397BF1951CA` [console]:

| Photo | FN | CMD | LBA | COUNT | DEST |
|---|---|---|---|---|---|
| 1 | 0 | `0x10` PIO read | `5750D` | 8 | `AC4B5DA8` |
| 2 | 0 | `0x11` DMA read | `AF0F` | 1 | `0C493A40` |
| 3 | 0 | `0x10` PIO read | `5AE68` | 8 | `AC4B5DA8` |
| 4 | 0 | `0x10` PIO read | `5750D` | 8 | `AC4B5FC8` |

How far each run got before its page was not recorded.

## 1. Which check stops each run

### The places that show GD STOP

The delivered resident calls its page routine (`8C004450`) from four
places. (The resident's bytes appear once inside the delivered module.)
One place shows RET (`8C0058A4`). The other three show GD STOP. All three
run after a GD call has been served.
[code: `outputs/resident-sites.txt`]

| Place | Address | Fires when | Name in other readers |
|---|---|---|---|
| 1 | `8C00693C` | `service.error` is 1 (`KUI_GD_ERROR_IO`), after any GD function | IMAGE READ FAILED |
| 2 | `8C006AFA` | function 0 (REQUEST), no command owned, and result 0 | GD REQUEST REJECTED |
| 3 | `8C006B24` | result below 0, and function 5, 6 or 7, or above 10 | GD FUNCTION UNSUPPORTED |

- This reader drops the reason text (`retail_resident.c` 958–959), so
  all three places show the same page. [code]
- FN is written on every GD call. CMD is written on every REQUEST
  (`retail_gd.c` 1052–1053). FN 0 on all four pages means each stop came
  right after a REQUEST call. [code] [console]
- Place 1 is tested first. Place 3 cannot fire for function 0. [code]
- LBA, COUNT and DEST are written only after a request passes the
  owned-command check and its four words have been read (`retail_gd.c`
  252–317). So each page's rows show a request that got that far. [code]

### Photos 1, 3 and 4: the image read failed

These are the read checks in order (`retail_gd.c` 314–362), shown for
photo 1. Photos 3 and 4 differ only in the LBA or the buffer.
[code] [console] [host]

- **FAD** 357,795 (the LBA + 150) is inside 150 to 719,999. Passes.
- **Count** 8 is not 0 and is within the bound. Passes.
- **Word 3** must be 0. The game's read routine stores 0 there (226:
  `8C18F588`). [host: `outputs/game-read-routine.txt`] Passes.
- **Destination** `AC4B5DA8` is taken as `8C4B5DA8`. The 16,384 bytes
  end at `8C4B9DA7`. That is inside `8C008000` to `8D000000` and clear of
  the resident. PIO needs alignment 2. Passes. [code: `retail_gd.c`
  93–98, `retail_resident.c` 1402–1403]
- **Image check.** LBA 357,645 to 357,652 lie in track 20, a data track,
  on 226 and 232. Photo 3's LBA 372,328 to 372,335 lie in track 20 on
  230. There is no gap and no audio. Passes. [host:
  `outputs/photo-lba-map.txt`] [code: `retail_image.c` 104–117]

So the reader accepted the request in the rows, and a command is owned
when the page appears. Place 2 needs no owned command, so it cannot
fire. The stop is place 1: a read ended with `KUI_GD_ERROR_IO`. [code]

Which read ended:

- **(a) This one.** An accepted REQUEST runs `start()`, one delivery
  visit and `report()`, all in the same call (`retail_async.c`
  1609–1621; `8C0068F8` in the module). [code]
- **(b) An earlier read.** It failed in an interrupt, and this call's
  before-work reported it. For that, the game must have asked again
  before a CHECK or EXEC saw the failure. The new request is then refused
  as owned. The LBA, COUNT and DEST rows keep the earlier read's values.
  CMD is the new request's. [code]
- The SDK's driver usually polls between requests [inference]. The host
  does not exclude (b).
- In both cases, the LBA, COUNT and DEST rows belong to the read that
  failed. [code]

This is strong. It rests on two things: the game's own routine builds
these requests (the pages' destinations match its forms; section 3), and
the launch map is validated. [code] [host]

### Photo 2: the request was refused

- FAD 44,965, count 1, word 3 = 0 (the same routine). The DMA
  destination `0C493A40` is taken as `8C493A40`. It is 32-byte aligned,
  2,048 bytes long, and inside the guest range. These checks pass.
  [code] [host]
- **Image check.** On all four pressings, LBA 44,815 lies after track 2
  and before track 3 (45,000). No track covers it. [host] The range check
  returns GAP, and the request is refused (`retail_image.c` 112,
  `retail_gd.c` 359–360). [code]
- A refused REQUEST owns no command and returns 0. That is place 2. The
  page shows `AF0F` because the LBA is recorded before the image check.
  [code]
- On a console, nothing is recorded in that gap. The drive would end the
  read with an error that the game sees. [inference] K-UI refuses it at
  submission instead, and this reader stops on any refusal. [code]

This is strong. It assumes the owner's image has the same track layout as
the corpus's `disc.gdi`. The pressing fixes the layout, and the program
sizes match the records. [records] [host] [inference]

### Why the image read failed

In this build, a read ends with `KUI_GD_ERROR_IO` only at the steps
below. The Windows CE steps are not compiled. [code:
`outputs/source-refs.txt`]

| Step | Cause | What the host shows |
|---|---|---|
| `start()`: open the bus | Can fail only at the game's first read. After that the bus is kept (`retail_async.c` 397–414, 1073). | The game found TEXTURE.PAK through the disc's directory, so this was not its first read [inference]. Any earlier failure or refusal would have stopped the game there [code]. Unlikely. |
| `locate()`: find the block's extent | No extent covers the block (RANGE). | The stage admits only a map that covers each data track's file exactly (`retail_image.c` 198–214) [code]. The read's 37 card blocks lie in one 128 KiB cluster of the track file [host]. On the owner's card (exFAT, 128 KiB clusters [records]), one extent holds them. Unlikely. |
| `failure()`: RESET | The bus fault was latched by an SCI error or a time-out in a command exchange, or the SCI or its port is not as the reader left it (`sci_sd_bus.c` 245–257, `sci_stream.c` 514–557). | Not on the page. Possible. |
| `failure()`: the ninth failure in a row on one block | A refused or unanswered read command (COMMAND), no data token in time (TOKEN), a CRC error, or an overrun (`retail_async.c` 441–458, `sci_stream.h` 77–85). From the third try on, the block is read by PIO, which cannot overrun (`retail_async.c` 106–110, 567–568). | Not on the page. Possible. Overruns alone should not reach nine [inference]. |
| `feed()`: a header | A sector's sync bytes or mode byte are wrong (MODE; `retail_cursor.c` 34–80). | Track 20 is a data track with 2,352-byte sectors on all four discs [host]. The track data is not on the host, so the bytes were not checked [not established]. |

**What FN 0 narrows**

- A failure found in an interrupt is reported at the game's next GD call
  (`retail_async.c` 1690–1708, 1426–1433). That call would usually be
  CHECK (1) or EXEC (2). [code]
- Inside the request call, the one visit only starts the read's first
  card block. The exception is when the stream still holds that block as
  the last one taken. [code: `retail_async.c` 832–881, `sci_stream.c`
  1183–1189]
  - A PIO block ends the visit before it is taken
    (`retail_async.c` 752–756). [code]
  - A DMA block ends the visit at its first poll if it is still in
    flight (`retail_async.c` 780–784). [code] It will be at that point,
    because a block takes far longer than the visit. [inference]
  - So the block's CRC and header are checked at a later visit. [code]
- Starting a block fails with COMMAND, TOKEN or RESET. The visit retries
  COMMAND and TOKEN at once, so nine failures can happen inside the call.
  RESET ends the read at once. [code: `retail_async.c` 864–881,
  441–458]
- So in case (a), the read most likely ended while its first block was
  being started. That means nine failed starts or a RESET.
  [inference, moderate] A header failure or a later block would surface
  at a later call, unless case (b) applies.

**The same place on three discs**

- The three image files lie in different places on the card. A bad card
  area would not repeat at one file offset in all three.
- What repeats is the game: the same request, at the same point of the
  same load.
- So the trigger is more likely something the game does at that moment.
  Or it is the image bytes at that offset, if the discs carry an unusual
  sector there. [inference]

**What the game does with the card bus's resources** [host:
`outputs/game-hw-refs.txt`]

- **Registers.** It names no SCI or SCIF register, no STBCR, no port A
  control register and no channel 1 DMA register as a literal address.
  It reads port A data once, masked to bits 8 and 9 (the video cable
  bits [inference]). Its one `FFE00000` literal is a mask. Code that
  reaches a register through a base and an offset would not be found this
  way. [host]
- **Channel 2 DMA.** It sets up channel 2 DMA in burst mode (CHCR2
  `12C1`) and writes DMAOR `8201`. [host] That is the usual Dreamcast
  setting. [inference] K-UI's channel 1 test still passes with that value
  (`DMAOR & 7 == 1`, `sci_stream.c` 283). [code] With it, channel 2
  outranks channel 1 [inference], so a long upload could delay the card's
  receive DMA. The stream retries such blocks by PIO from the third try.
  [code]
- **Interrupt levels.** One routine writes 0 to ICR and to IPRA through
  IPRC (226: `8C186D2C`, called by a `bsr` at `8C186C8E`). [host] The
  card stream's interrupt level lives in IPRB (`retail_async.c` 96–100,
  314–328). While a read is active, the reader sets it again at every GD
  call (1402–1403). [code] So this routine could slow the stream, but not
  fail it by itself. [inference]
- Whether either runs during the TEXTURE.PAK read is not measured.

## 2. Which photo is which pressing

[host: `outputs/photo-lba-map.txt`]

| Photo | Request | 226 Europe | 228 France | 230 Germany | 232 USA |
|---|---|---|---|---|---|
| 1 | PIO, 8 at `5750D`, `AC4B5DA8` | TEXTURE.PAK +4314 | audio (track 19) | gap before track 20 | TEXTURE.PAK +4314 |
| 2 | DMA, 1 at `AF0F`, `0C493A40` | gap | gap | gap | gap |
| 3 | PIO, 8 at `5AE68`, `AC4B5DA8` | ANIMS/BRIEF1.SFD +4927 | TEXTURE.PAK +3261 | TEXTURE.PAK +4314 | ANIMS/BRIEF1.SFD +4927 |
| 4 | PIO, 8 at `5750D`, `AC4B5FC8` | TEXTURE.PAK +4314 | audio (track 19) | gap before track 20 | TEXTURE.PAK +4314 |

- **Layouts.** All four discs put TEXTURE.PAK 10,354 sectors into track
  20. Track 20 starts at 342,977 (226, 232), 358,713 (228) and 357,660
  (230). 226 and 232 have the same `disc.gdi`. [host]
- **Photos 1 and 4.** Only 226 and 232 hold data at `5750D`. On 228 that
  LBA is audio, and on 230 it is nothing. A game does not read either as
  data. [inference] So photos 1 and 4 are 226 and 232. [host]
- **Photo 3.** By layout it is 228 or 230. [host] Its buffer equals
  photo 1's.
  - 226 and 230 are the same size and differ in only 89 bytes, so their
    heaps should match. [host] [inference]
  - 228 is 832 bytes larger, and its code is shifted throughout. [host]
  - 232 is 512 bytes larger, and photo 4's buffer is `0x220` higher.
    [host]
  - So photo 1 is 226 and photo 3 is 230. That leaves photo 4 as 232.
    [inference]
- **Photo 2** is then 228. [inference]
- **Result.** With this mapping, the three PIO pages ask for the same
  sectors of the same file. [host] It agrees with the run order E, F, G,
  U. [records 60, 62, 64, 65]
- **Confidence.** [inference], strong. The layouts alone settle only that
  1 and 4 are 226 and 232, and that 3 is 228 or 230.

## 3. Where in the game the requests come from

- **The routine.** All four requests have the form of one routine in the
  game: `8C18F566` in 226 and 230, `8C18F8A6` in 228, `8C18DF46` in 232.
  [host: `outputs/game-read-routine.txt`]
  - It builds the request on its stack: FAD, count, destination, then 0.
  - Mode 1 gives command 17 (DMA), with the destination's physical
    address (`& 1FFFFFFF`).
  - Mode 0 gives command 16 (PIO), with that address in P2
    (`| A0000000`).
  - Other modes return -18 without a call.
  - Then it calls the GD stub with function 0 (vector `8C0000BC`).
- **The forms on the pages.** `0C493A40` is the DMA form. `AC4B5DA8` and
  `AC4B5FC8` are the PIO form. [console] [host]
- **Callers.** No code calls the routine directly. One aligned data word
  in each program holds its address (226: `8C1C92C4`), so it is called
  through a pointer. [host] [inference] Those calls were not followed, so
  the game code that asks for these reads is not traced. [not
  established]
- **What photos 1, 3 and 4 load.** TEXTURE.PAK sectors 4314 to 4321
  (bytes 8,835,072 to 8,851,455 of 10,834,304). That is 16 KiB, read into
  `8C4B5DA8` (226, 230) or `8C4B5FC8` (232). [host]
- **What photo 2 loads.** France loads one sector at LBA 44,815 by DMA
  into `8C493A40`. Where that LBA comes from is not established. None of
  the pages' LBAs or buffers appear as aligned 32-bit words in the four
  programs. [host]
- **Limits.** The RET study's host model cannot reach these reads. It has
  no GD drive, and the corpus has only start-up files, no track data.
  [records] [host] No new machinery was built for this step.

## 4. Would other routes stop the same way?

- **CD music reader** (`0xCBA66E0A`). It refused the three PAL discs in
  preparation on 19 December. The text was not saved. [records 59, 61,
  63] Deep Fighter is listed as refused for CD music (no heap initializer
  slot). [records: `library-compat-us.md`] It is not diagnosed here.
- **Standard route** (`retail-physical.kui` `5032d31d211d`).
  - For Star Gladiator 2 it selected the standard native reader
    `F8807CB16561`. [records: `cdda-all-tests-19dec.md`] Which reader it
    would select for Deep Fighter is not recorded.
  - The same request check and gap rule are in Main `5032d31d211d`. They
    are also in `e79da8cee44d`, the public commit recorded as equivalent
    to the source of `f8807cb`. [code] So photo 2's request would be
    refused there too.
  - That reader's page names the reason, because the standard native
    reader compiles the rejection details (`retail_gd.h` 135–142).
    [code] Its Star Gladiator 2 page has a REJECT field. [records]
  - Photo 1's request would be accepted. Whether its read fails depends
    on the cause, which is not known.
  - That reader reads from the card during EXEC, not from an interrupt
    (`retail_gd.c` 547–568). [code] So a fault tied to the background
    stream need not repeat there. [inference]
- **No other route reaches these reads today.** Every installed reader
  except fix A's still answers function 2 without writing the disc
  header. So Deep Fighter should stop at RET there first. [records: the
  RET diagnosis, section 10] [inference]

## 5. Fix directions

### A. A diagnostic build that names the step (recommended next)

- **What.** The fix A reader, with its reads unchanged. Its stop page
  adds two things:
  - which step set the error, and the stream's last result;
  - the card stream's totals.
- **Existing machinery.** [code]
  - The totals rows exist behind the switch `KUI_NATIVE_STREAM_REPORT`
    (`Makefile.native-standalone-stream-report`: "SD DMA PIO CMD KEEP",
    "SD OVR CRC TOK FOR", "SD FIX AHEAD DEFER").
  - `KUI_RETAIL_SCI_DIAGNOSTIC` already records a bus fault's phase and
    reason in other recipes (`Makefile.mdk2_cdda`, `Makefile.toy_pilot`).
- **Room.** Fix A left 12 bytes before the guarded stack. [records:
  `cdda-deep-fighter-fix-a-build/h4/record.json`, `room_on`] The rows and
  a reason word need more. [inference] The spec must find the room and
  show its cost. Not measured.
- **What it answers.**
  - Which step ended the read: bus open, locate, RESET (and which check),
    the ninth failure (and its last result), or a header.
  - Whether the stream saw overruns, CRC errors or token time-outs before
    the stop, and whether it fell back to PIO.
- **Cost.** Spec at high effort, because it extends existing diagnostic
  switches. Build at high effort, with the usual host checks (room,
  callers, VGA, admission). One console run. Ultracode off.

### B. Answer a read outside every track as the drive does (France)

- **What.** Accept such a read and end it as failed, with an error status
  the game reads, instead of refusing it. Put it behind a switch, in the
  standalone recipe first.
- **Shared code.** `request()` and the range check serve every native
  reader. [code] A switch keeps the other readers' bytes. [inference] The
  drive's error and sense values for such a read must come from a
  reference. They were not checked here.
- **Unknown.** Why the French program reads there, and what it does after
  the error: retry, skip, or show its own disc error page. Whether the
  read is a deliberate check is not known either. [not established]
- **Cost.** Spec at high effort, build at high effort, and one console
  run on France. Do it after A: the other three discs stop on the image
  read either way. [inference]

### C. Not recommended now

Do not try a fix for the image read before the failing step is named.
Examples are a different retry policy, or PIO while channel 2 is busy.
Each guess would cost a console round. [inference]

## Console run (for A, once built)

- Confirm K-UI `8132389774cc` on the Diagnostics line.
- Settings: Background New (X), CD music Off, Virtual VMU Off, RAM
  patches Off. Cold boot, one launch.
- Game: Deep Fighter disc 1, Europe (226, T17704D 05 V1.002, executable
  CRC-32 `A0CB8AAD`). Expect the stop at the same read (LBA `5750D`).
  [inference]
- The question: which step ended the read, and what the card stream saw
  before it.
- Control: none, if host checks show that the change reaches only the
  stop page. Otherwise, Speed Devils (US, T17702N V1.004, `5CC79176`).
  It was the fix A round's control and worked on this reader on
  7 December. Its result in the fix A round was not reported. [records:
  the fix A delivery]
- Bring back: a photo of the whole stop page, and `launch-timing.txt`.
- France is not needed for A: its cause can be read from the code.
  [inference]

## Star Gladiator 2: a shared cause?

- **What happened.** Star Gladiator 2 (J) and its trial stopped with
  IMAGE READ FAILED on the Standard route (`5032d31d211d`, which selected
  `F8807CB16561`). It happened at EXEC (function 2), and nothing was
  refused. [records: `cdda-all-tests-19dec.md`]
- **Shared with Deep Fighter.** The owner's card, the raw GDI images, and
  the error class: a card read of the image ended with
  `KUI_GD_ERROR_IO`. [records] [code]
- **Different.** The reader (the Standard route reads during EXEC; fix
  A's reader streams from an interrupt), the GD function at the stop,
  and the code that reads. [code]
- Nothing found ties them. [inference] If A names a card-level cause,
  the same question would be worth asking for Star Gladiator 2. It was
  not studied here.

## Not established, and not measured

Each of these needs a further measurement or study. None was done in
this step.

- **Which step ended the TEXTURE.PAK read.** Build A and its console run
  would answer it.
- **Case (a) or (b).** Did the read fail inside its own call, or did an
  earlier read fail and the game ask again without polling? A's step
  name, or a trace of the game's polling around this load, would answer
  it.
- **The image bytes at that offset.** Do TEXTURE.PAK sectors 4314 to
  4321 carry normal headers in the owner's images? The track 20 files are
  not on the host. Reading them would answer it.
- **The game's DMA and interrupt routine.** Do channel 2 uploads or the
  interrupt-level routine run during that read? A console trace would
  answer it.
- **How far each run got** before its page (intro, menus). Not recorded.
- **The game code above the read routine.** Calls through the pointer
  were not followed.
- **France.** Why its program reads LBA 44,815, what it does after a
  drive error, and whether it would also meet the TEXTURE.PAK failure
  later.
- **The Standard route for Deep Fighter.** Which reader it would select.
- **The CD music refusal.** Its text was not saved.
- **A's room.** Where the bytes would come from. This needs a trial
  build.
- **B's error values.** What the drive returns for a read in the gap.

## Files

- [Evidence README](evidence/cdda-deep-fighter-gd-stop-2026-12-19/README.md):
  inputs with hashes, the scripts, the outputs, and the rerun command
  (`sh rerun.sh <games folder>`, then `sha256sum -c SHA256SUMS`).
- Earlier steps: [the RET diagnosis](cdda-deep-fighter-ret-diagnosis.md),
  [fix A's delivery](cdda-deep-fighter-fix-a-delivery.md), and the pages
  in [pages.txt](evidence/cdda-deep-fighter-fix-a-build/console-2026-12-19/pages.txt).
