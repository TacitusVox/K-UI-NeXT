# Kit D on the console: Yamazaki and Rogue Spear (diagnosis)

19 December 2026. A study only. No reader was built, nothing was fixed,
and no console run was asked for. Kit D's reader is `1926a68fb9b8`
([port record](cdda-cl-batch1-port.md)). Read this with
[When a reader's lease starves the game's pool](lease-starves-pool.md).

Tags: [code] read in this repository's source or in a game program's
machine code; [count] counted by a script here, the host model included;
[console] the owner's run or report file; [record] an earlier record;
[inference] reasoned, not shown.

Evidence: [docs/evidence/cdda-kit-d-diagnosis/](evidence/cdda-kit-d-diagnosis/README.md).

## In short

- **Yamazaki: the lease starves the game's pool.**
  - At start-up the game asks its pool for four blocks. They leave
    40,832 bytes of the pool spare [count].
  - The CD music reader's lease takes 290,848 bytes of the pool, with its
    header [count].
  - So the third request, 4 MiB, gets 0 [count]. The game does not
    check [code].
  - It keeps 0 as the base of its 3D work area. Its draw code then reads
    vertices from address 0 up [code]. That is the boot ROM, not RAM
    [inference].
  - The reader itself shows no fault in the report file [console].
  - Confidence: high that the 4 MiB request fails. That this makes the
    tile picture is an inference, but nothing in the report points
    anywhere else.
- **Rogue Spear: the launcher's hand-over overwrites the lease.**
  - The launcher copies `RELEASE.BIN` (3,215,524 bytes) to
    `8C010000..8C3210A4` [count] [record].
  - The lease and its headers are at `8C096160..8C0DD1A0`, inside the
    copy [count].
  - The low reader still calls into the lease, which then holds the
    game's bytes. This is Unreal Tournament (US)'s failure
    ([diagnosis](cdda-unreal-diagnosis.md)) [record] [inference].
  - Confidence: high for the overwrite. What `RELEASE.BIN` does next
    cannot be known without it.
- **Two failures, one root: where the lease sits.** Neither comes from
  kit D's long map. The standard reader takes the same lease in the same
  place, so both games would fail the same way on it [code].
- **Today:** CD music Off for both. Neither has been run that way yet.
- **The fixes** are a smaller request in Yamazaki's program (the Speed
  Devils 5b form) and the F-2 direct start for Rogue Spear, which needs
  `RELEASE.BIN` from the owner ([fix options](#fix-options)).

## What ran

[console]
- K-UI `91be66b004e8`. Background loading New (X), CD music On, RAM
  patches Off, Virtual VMU Off. Cold boot, one launch each.
- K-UI routes both to kit D: `KUI/apps/games/retail-native-cdda-d.kui`,
  build `1926a68fb9b8`, payload CRC `6729E20C`
  (`src/apps/games_cdda_trials.inc:15`, `:27`, `:31`) [code].
- The report file's launch records name build `1926a68fb9b8` for both
  [console]. `launch-timing.txt` holds only the session's last six
  launches, not these two [count]. So the report file is what names
  their reader.

| Game | Program | Result (the owner) |
|---|---|---|
| Yamazaki (J, `HDR-0050` V1.005) | `1ST_READ.BIN`, 911,140 bytes, CRC32 `D6A1CBD6` | Music plays and the game runs. The whole picture is a repeated tile pattern: small white shapes on dark blue, magenta diagonal streaks at the upper right. Report saved. |
| Rogue Spear (EU, `T45002D-05` V1.001) | `1ST_READ.BIN`, a 169,120-byte launcher, CRC32 `6FD4BAEC` | After the bootstrap, a few seconds of black, then a reboot. No page, no report. |

## Yamazaki

### The pool

[code] read in the program; [count] `yamazaki-pool.txt`.
- The program image is `8C010000..8C0EE724`. With its BSS it ends at
  `8C2F9740` (the word at `8C0D7174`).
- The set-up routine `8C013724` calls the pool's initializer `8C06DA50`.
  The call returns to `8C013760`. The stage takes the lease there.
- The pool is `8C93D9A0..8D000000`: 7,087,712 bytes (literal `8C013830`
  = `006C2660`), 221,491 units of 32 bytes.
- The allocator is `TAIL32`. A request of n bytes takes ceil(n/32)+1
  units from the end of the free block. It returns 0 when nothing fits.
- `8C2F9740..8C93D9A0` (6,570,592 bytes) lies below the pool. The
  program sizes an area there that ends 4 KiB below the pool
  (`8C010684..8C01069E`). So the game uses it [code], probably for files
  it loads [inference].

### The four requests

[code] [count]
- The allocate stub `8C06DB1E` is named only at `8C012178` (loaded at
  `8C012126`) and `8C071404` (loaded at `8C07137A`). The table pointer
  `8C28A1F8` is loaded only inside the allocator. Each of the two
  callers is named once in the program, and each ran once in the model.
- The model's allocator log agrees: in 98 million steps these four are
  the only requests [count: `model-yamazaki.txt`].

| # | Call returns to | Bytes | Units | Kept at | Passed to |
|---|---|---:|---:|---|---|
| 1 | `8C071382` | 2,819,680 (`2B0660`) | 88,116 | `@(36, 8C2B5638)`, with `20000000` set | The vertex buffer: literals `00086040`, `00026040` and three of 64 |
| 2 | `8C01212C` | 8,192 (`2000`) | 257 | `8C116C6C` | `8C084F08`, with 128 and 1 |
| 3 | `8C012134` | 4,194,304 (`400000`) | 131,073 | `8C116C70` | `8C074774`, with `10000`: the 3D work area |
| 4 | `8C012156` | 24,576 (`6000`) | 769 | `8C116C74` | `8C073B5E` |

- Together they take 220,215 of the 221,491 units. 1,276 units are
  spare: 40,832 bytes.
- The lease is `0x47000` bytes. With its 32-byte header it takes 9,089
  units. That is 7,813 units more than are spare: 250,016 bytes short.
- The largest lease that leaves room for all four is 40,800 bytes.

### The model

[count: `model-yamazaki.txt`] The repository's evidence emulator,
patched as kit D's own host checks patch it, runs the program from its
start. `EMU_LEASE` does what the stage does at `8C013760`: a placeholder
for the rest of the pool, the lease, then the placeholder released.

| Request | No lease | With the `0x47000` lease |
|---|---|---|
| 1, `2B0660` | `8CD4F9A0` | `8CD4F9A0` |
| 2, `2000` | `8CD4D980` | `8CD4D980` |
| 3, `400000` | `8C94D960` | **0** |
| 4, `6000` | `8C947940` | `8CD47960` |

- With the lease, `8C074774` is called with r4 = 0 and r5 = `10000`.
- The lease is at `8C93D9C0..8C9849C0`, its header at `8C93D9A0`: the
  pool's lowest block.
- The plain `TAIL32` count in `yamazaki-pool.txt` gives the same
  addresses.

### Where the 4 MiB block is used

[code]
- `8C012118` makes requests 2 to 4. It stores the 4 MiB result at
  `8C116C70` and passes it to `8C074774` (`8C01212C..8C01214E`). Nothing
  tests it for 0.
- `8C074774` keeps the base at `8C2B4E8C` and the count at `8C2B4E90`,
  then sets up the 3D state. The count times 64 is the block's size.
- 78 literal words in `8C0747F0..8C08999C` name `8C2B4E8C`. 150
  instructions in `8C074776..8C0898F2` load them [count]. The draw
  routines load the base into r13 this way.
- For example, `8C076F08..8C076F58` takes vertex indices from a strip,
  multiplies each by 32, adds r13, and reads floats there. `8C076F90`
  writes a value back into the entry.
- With the base at 0, those reads and writes go to the addresses from 0
  up. On the Dreamcast that is the boot ROM. Writes there do not reach
  RAM [inference].
- So the models are drawn from bytes that are not their vertices. A
  screen of the same small shapes repeated fits that [inference]. This
  study did not show the picture's mechanism.
- No page appeared. The game never reads the disc into the 0, and kit D
  is built without the pool watch (`TOY_POOL_WATCH`), so nothing reports
  the failed request [count: `kit-d-build-config.txt`].

### Does kit D's worker, map or lease overlap the game's memory?

- **Not by address.** The lease is a block the game's own allocator
  handed out, before the game's first request [count: model]. No word in
  the program points into the lease or its headers
  (`8C93D9A0..8C9849E0`) [count]. The worker, the map and the rest lie
  inside the lease (table below).
- **By demand, yes.** Without the lease, the game's own blocks start at
  `8C947920`. The lease runs to `8C9849C0`. The two overlap by 250,016
  bytes: all of request 4 and the bottom of request 3 [count]. The
  allocator finds request 4 another place. Request 3 has none.
- So the reader takes no memory the game was given. The allocator
  withholds memory instead [inference from the above].

Inside the lease, at Yamazaki's addresses [count: `yamazaki-pool.txt`;
code: `include/kui/vmu_native_background.h:29-36, 64-67` and
`include/kui/native_readahead_layout.h:107-130, 204` at `1926a68fb9b8`]:

| Part | Standard `78b9fec622e6` | Kit D `1926a68fb9b8` |
|---|---|---|
| Worker | `8C93D9C0..8C94E9C0` (`0x11000`) | `8C93D9C0..8C94E6C0` (`0x10D00`) |
| Worker stack | `8C94E200..8C94E9C0` | `8C94DF00..8C94E6C0` |
| Map | `8C94E9C0..8C94F23C` (2,172 bytes, 160 slots) | `8C94E6C0..8C94F23C` (2,940 bytes, 224 slots) |
| Shared state | `8C94F240..8C94F9A0` | the same |
| Auxiliary: front page, code, stack | `8C94F9C0..8C9579C0` | the same |
| Data | `8C9579C0..8C9849C0` | the same |

Kit D moves the worker's end down by `0x300` bytes and gives them to the
map. The lease's size and place do not change [code].

### The report file, slot 000

[console] Decoded in `console-report.txt`.
- Launch record: build `1926a68fb9b8`; BOOTCRC = EXECCRC `D6A1CBD6`,
  911,140 bytes; 99 tracks, 96 audio, 107 pieces. That is 206 map slots
  of 224 [count: `slots.txt`].
- The game ran. It sent 7 PLAY and 13 PAUSE; one play ended. At the save
  the drive had ended a play of track 52, and 17 positions had come from
  the play.
- The reader shows no fault: 0 plays refused or lost; first error
  `0000`; 0 windows given up; 0 heartbeats missed for want of stack; 0
  rings lost to a guard; 0 timers let go.
- The read-ahead row: OW 2, ER 0, WT 0, BAD 6, ST 0, SRC 1. A good image
  gives ER 0, ST 0, SRC 1, and BAD may be above 0
  (`docs/cdda-edc-rule-study.md:855-860`) [record].
- The disc's listed files are all on track 99 (5 files, 517,677,552
  bytes). Track 99's pieces are in slots 197 to 205 [count: `slots.txt`].
  So the game's reads went through slots above 160 without an error
  [inference].
- That is not proof that every sector was right [code, at
  `1926a68fb9b8`]. A read-ahead window checks each sector's address and
  the data of one sector in sixteen
  (`src/loader/toy_wire_ahead.inc:460-463, 474-491, 515`), and only 2
  windows opened. An ordinary read checks only sync and mode
  (`src/core/data.c:88-96`).
- Music: 42.1 s played. Rings ran dry 16 times, 22.8 a minute. The other
  games in the same file show 0 to 0.7 a minute, except Disney (kit I)
  at 102 and 122 [console]. A result to accept has no dry ring
  (`docs/cdda-edc-rule-study.md:855-856`) [record]. The cause is not
  studied here ([not measured](#not-measured)).

### Why not the long map

- The failed request depends only on the lease's size, `0x47000`. Kit
  D's map changes only the inside of the lease [code].
- The standard reader and kit D take the same lease at the pool's bottom
  by the same three calls (`include/kui/vmu_native_heap.h:314-317` at
  `1926a68fb9b8`, `:319-322` at `78b9fec622e6`) [code]. The track map
  spec's option A keeps that lease too
  ([spec](cdda-track-map-spec.md) 3.5) [record].
- So Yamazaki would show the same picture on the standard reader, if its
  map could hold the disc [inference from code and count].
- K-UI's quarter rule (`native_cache_pool_small`,
  `src/apps/games_native_cache.inc:151`) passes the pool: the lease is 4%
  of it. As the lease note says, only a read of the start-up requests
  finds such a case [record].

## Rogue Spear

### The launcher

[code] [count: `rogue-spear-handover.txt`, `model-rogue-spear.txt`]
- `1ST_READ.BIN` holds `8CFE0000` (the staging top, at `8C0106B4`) and
  `8C00F400` (the restart stack, at `8C016CAC`). Unreal Tournament's
  launcher holds the same two [record: `cdda-unreal-diagnosis.md`].
- Its image is `8C010000..8C0394A0`. With BSS it ends at `8C096140`.
- Its pool initializer `8C010FF4` is called at `8C010280` and returns to
  `8C010284`. The pool is `8C096160..8D000000` (16,162,464 bytes). The
  allocator's table is at `8C0147F4`.
- The model takes the lease there: `8C096180..8C0DD180`, header at
  `8C096160`.
- Kit D's parts inside it: the worker to `8C0A6E80`, the map
  `8C0A6E80..8C0A79FC`, the shared state at `8C0A7A00`, the auxiliary at
  `8C0A9180`, the data `8C0B0180..8C0DD180`.

### The hand-over

| Step | Memory written |
|---|---|
| The launcher runs; the stage takes the lease | `8C096160..8C0DD1A0` |
| It reads `GINSU.INI` (358 bytes), `GINXFER.BIN` (8,436) and `RELEASE.BIN` (3,215,524), all on track 98 | `RELEASE.BIN` staged at `8CCC0000..8CFD1800`<br>*Corrected 25 December 2026:* it is read to `8CCB0000..8CFC1800` ([study](cdda-rogue-spear-study.md)). |
| The transfer copies `RELEASE.BIN` to `8C010000` and starts it, with the stack at `8C00F400` | `8C010000..8C3210A4` |

The staging and copy rule is the one read for Unreal Tournament and
Quake III [record]. Rogue Spear's `GINXFER.BIN` has the same size as
UT's [count].
- The copy covers the whole lease [count]. It does not reach the low
  residents at `8C004000..8C007E80` [count].
- The low reader calls the auxiliary's visit entry on every disc call.
  That entry is in the lease, which now holds `RELEASE.BIN`'s bytes. The
  worker's hooks in the launcher's code are overwritten too [record: the
  UT diagnosis, "The low reader keeps calling into it"].
- So the first disc call after the copy runs the game's bytes as reader
  code, and the console resets [inference]. UT (US) did the same:
  "restarts after the bootstrap screen; no report"
  (`docs/cdda-data-word-round-2.md:160`) [record].
- The few seconds of black fit the launcher reading 3.2 MB of
  `RELEASE.BIN` before the copy [inference].

### The report file, slot 001

[console]
- Launch record: build `1926a68fb9b8`; BOOTCRC = EXECCRC `6FD4BAEC`,
  169,120 bytes. K-UI checked and started the launcher itself. There is
  no direct start for this disc yet.
- 98 tracks, 95 audio, 114 pieces: 212 map slots of 224 [count:
  `slots.txt`].
- No report: nothing was left running to save one.

### What cannot be known without `RELEASE.BIN`

- Which call faults first, and when.
- Its own pool: where, how large, which allocator, and its start-up
  demand. Under a direct start the lease would sit in that pool. It could
  starve as Yamazaki's does.
- Whether K-UI's launch check admits it for the CD music reader.
- Its sound driver. The bundle holds the disc's `AUDIO64.DRV` (18,608
  bytes) [count]. Whether the game uses it, and whether it matches the
  reader's AUDIO64 family, was not checked.
- Whether it hands over again, what the launcher passes to it, and its
  PAL screen modes. These are the F-2 review items
  ([F-2 spec](cdda-f2-handover-spec.md) 6).

## One cause or two

- Two mechanisms, one root: the lease sits in memory the game needs.
  - Yamazaki: by demand. The pool cannot hold both the lease and the
    game's four blocks [count].
  - Rogue Spear: by address. The launcher's next program is copied over
    the lease [count].
- Both forms are on record. The first is in the lease note
  ([lease-starves-pool.md](lease-starves-pool.md)): like CART's start-up
  failure, but the game draws from the 0 instead of reading the disc
  into it, so no page appears. The second is UT (US)'s.
- Neither comes from kit D's long map or its shorter worker [code].
- On the standard reader (`78b9fec622e6`, MAP160), both would fail the
  same way if its map could hold them. The lease is the same size, in the
  same place [code]. Both are refused there today for too many tracks
  [record].

## Fix options

| | Option | What changes | Cost | Risk |
|---|---|---|---|---|
| Y0 | CD music Off (today) | Nothing. K-UI starts a reader with no lease [record] | None | None, but no CD music. Not yet run for Yamazaki |
| Y1 | K-UI refuses CD music On for Yamazaki and names CD music Off | One K-UI row, in place of kit D's (`games_cdda_trials.inc:27`) | A K-UI build | Low |
| Y2 | The game asks for less: a memory-fit row, the Speed Devils 5b form | Kit D's memory-fit catalog (`include/kui/game_memory_fit.h`; kit D is built with `TOY_MEMORY_FIT=1` [count]). Request 3 from `400000` to `3C0000` (literal `8C012180`) and its count from `10000` to `F000` (`8C01218C`), every halfword checked first. Each literal is loaded once, at `8C01212C` and `8C01214A` [count]. This frees 262,144 bytes: 12,128 more than needed | A spec, a reader build, a K-UI build (it pins kit D's build and CRC), one launch | The game may use more than `3C0000` of its work area. It would then write into the 8 KiB block above it. The peak is not known. 5b's own run garbled menu textures, cause not established [record] |
| Y2b | The pool grows down into the load area | The pool's size (`8C013830`) and the three literals of minus that size (`8C013840`, `8C010B00`, `8C0106DC`), all by the lease's size. These are the only such words [count]. `8C010A8A` keeps the pool's start at `8C116C68`; no other literal names that word [count] | As Y2 | The load area's peak is not known. Code that reaches the pool's start another way was not looked for |
| Y3 | The lease outside the pool, in RAM the game never writes | A new placement in the stage | A RAM-map run, then a design and a build | No accepted precedent: Sakatsuku's small-lease design is not built [record]. The only RAM outside the pool is the load area, which the game uses [code] |
| Y4 | A smaller lease | — | — | Not viable. At most 40,800 bytes fit. CART's `0x37000` lease is 184,480 bytes too many [count] |
| R0 | CD music Off (today) | Nothing | None | None, but no CD music. UT (US) plays this way [record]. Not yet run for Rogue Spear |
| R1 | K-UI refuses CD music On for the launcher until R2, and names CD music Off | One K-UI row (`games_cdda_trials.inc:31`) | A K-UI build | Low |
| R2 | The F-2 direct start: K-UI starts `RELEASE.BIN` itself | A K-UI row ([F-2 spec](cdda-f2-handover-spec.md) 6; [track map spec](cdda-track-map-spec.md) 7) | The owner sends `RELEASE.BIN` and `GINSU.INI` with the bundle helper; the F-2 review, items 1 to 9; a pool read like this one; a K-UI build | `RELEASE.BIN`'s own pool may starve like Yamazaki's |
| K1 | Hold kit D's acceptance | Nothing built | None | Its long map has one console result: Yamazaki's reads, without an error. Neither title plays with music yet |

- Y2 and Y2b need the same measurement first: a RAM-map run on Yamazaki
  with CD music Off, as was done for Speed Devils
  ([spec](cdda-speed-devils-ram-map.md)). It would show how much of the
  4 MiB block the game writes, and which pages of the load area it never
  writes.
- A host read of all 150 loads of the base could bound the work area's
  index range. This study read one routine: it reaches the first 2 MiB
  (a halfword index times 32) [code]. The others were not read. Whether
  the game takes the count as a bound was not read either.

## Smallest console evidence

Listed, not asked for.
1. **Yamazaki with CD music Off.** Same K-UI `91be66b004e8`, Background
   loading New (X), RAM patches Off, Virtual VMU Off. One launch. Look at
   the first 3D scene. Expected: a normal picture. It shows the picture
   belongs to the CD music route. It cannot tell the lease from the long
   map, since that route uses neither. The pool count above does that.
2. **Rogue Spear with CD music Off.** Same settings, one launch.
   Expected: the game starts, as UT (US) did. It shows the reboot
   belongs to the CD music route.
- No control: these two runs change no code. Neither needs a new build.
  Whether K-UI admits these two with CD music Off was not host-checked
  here.
3. Only if Y2, Y2b or Y3 is chosen: the RAM-map run above.
4. Optional: a pool-watch build of kit D would stop at the failed
   request with its code-50 page, as the lease note asks before anything
   else ([lease-starves-pool.md](lease-starves-pool.md)). It needs a
   reader build and a K-UI build, because K-UI pins kit D's build and
   CRC. The count and the model already show the failure. At that
   request 3,968,928 bytes are free right after the lease, so the
   note's rule would name the lease: 4,194,304 asked is no more than
   that plus 290,880 plus 32 [count].
- A fix's own run settles the rest. With Y2, a correct picture with
  music shows that the lease was the whole cause and that the long map
  serves the game's data.

What each returned file can tell:
- **`STREAM.TXT`** (back). It names kit D's build in both launch
  records. For Yamazaki it shows a healthy reader and a running game. So
  the fault is in the game's memory, not in the reader or its data path
  [inference]. For Rogue Spear it shows only the launch: K-UI started the
  launcher, and nothing ran long enough to save a report.
- **`launch-timing.txt`** (back, but it covers only the last six
  launches, not these two) [count]. For these two it would only name the
  K-UI build and the module path, build and payload CRC, and time K-UI's
  side up to the bootstrap. Both failures come after the bootstrap. So
  it cannot tell the causes apart [inference].

## Not measured

- The picture's mechanism. The prediction is that the tiles appear from
  the first scene drawn through the work area.
- Whether every sector read through slots above 160 was right.
  Ordinary reads check only sync and mode.
- Audio above slot 160. Tracks from 61 up have pieces at slot 160 or
  above [count]. The report shows only track 52 playing [console].
- The 16 dry rings. Two possible causes: the game reading the boot ROM
  each frame, over a slow bus, or kit D's cache placement (the track map
  spec's 3.4) [inference]. A run after a fix would tell them apart.
- The auxiliary stack's peak with kit D's 224 owners
  (`src/core/native_readahead_cache.c:106` at `1926a68fb9b8`). Its
  canaries are checked on each visit
  (`src/loader/native_readahead_aux_entry.S:91-135`). This study did not
  read whether a fault would show in the report.
- The peak use of the work area and of the load area (needed for Y2,
  Y2b and Y3).
- Rogue Spear past the launcher.
- K-UI's route for these two with CD music Off.

Records this study did not change: the lease note could gain a Yamazaki
row. The port record counts 198 and 196 slots, one piece a track. The
console run used 206 and 212, still within 224 [count].

## Effort for the next steps

On the owner's scale of 14 December 2026:
- Y0 and R0: no work.
- Y1 or R1: medium for the spec amendment, high for the K-UI build.
- The RAM-map run for Y2 or Y2b: high. It reuses the Speed Devils RAM
  map.
- Y2 or Y2b: high for the spec and the build. They extend the
  memory-fit table to a new title.
- Y3: max. It has no accepted precedent.
- R2: high for the review once the owner sends the files, and high for
  the build.
- Ultracode off throughout. No step needs the strongest model.
