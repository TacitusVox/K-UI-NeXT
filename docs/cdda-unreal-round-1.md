<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament, round 1: K-UI accepts the game's two heap starts (design study and spec)

Studied 7 December 2026, after [the first study](cdda-unreal-study.md). The
game's programs were read privately: the US `UTDC.BIN` (T15125N) and the
PAL `1ST_READ.BIN` (T15113D 50). No game bytes are in the repository.
[Evidence](evidence/cdda-unreal-round-1/README.md).
Built and delivered as K-UI `f6210a1bc96f`: [delivery](cdda-unreal-round-1-delivery.md).
Round 2: [cdda-unreal-round-2.md](cdda-unreal-round-2.md), built and
delivered as `859afe7b367c` ([delivery](cdda-unreal-round-2-delivery.md)).
Round 3: [cdda-unreal-round-3.md](cdda-unreal-round-3.md), built and
delivered as `1d6ac3d0ead4` ([delivery](cdda-unreal-round-3-delivery.md)).

## In short

- **The open question of the first study is settled by reading.** UT
  restarts its engine in place at **every level change**: when a match
  starts from the menu, and when a match ends and the game goes back to the
  menu or on to the next map. Each restart runs the engine's shutdown, and
  the shutdown starts the heap a second time.
- **So K-UI alone cannot give a playable UT with CD music.** With today's
  CD music reader, the second heap start stops the game with a RETURN page.
  That will happen at the first level change, normally the first time a
  match is started.
- **Round 1 is still the right first build.** It changes K-UI only. It
  admits the PAL game with CD music On. The console test checks what every
  later step needs: the lease, the reader's start, and the music beside
  UT's own sound, up to the first level change. It also checks that the stop
  comes exactly there.
- **Round 2 (reader) re-takes the lease at the second heap start.** It is
  designed below in outline only. It needs its own spec, and it waits for
  round 1's console result (one behaviour change at a time).
- **Reach:** of the 426 programs, only PAL UT's K-UI record changes. Every
  other record is the same byte for byte. Only a reader that publishes exit
  rules (the CD music reader) can use the new record. The New reader
  `f8807cb16561` publishes none and still refuses UT, so Background New is
  unchanged.

## 1. What restarts the engine

Addresses are US (`UTDC.BIN`). PAL has the same code; its addresses are
given where they differ.

**The main loop** (`8C058920`) sets the running flag `[8C2584DC]` to 1. It
ticks the engine while that flag is set and the exit request `[8C2584E4]`
is 0. After the loop: if an exit was requested, it calls the exit
dispatcher `8C05B240` itself. Then it clears the running flag and returns.

**Main's end** (`8C05AD68`). After the loop returns:

1. it calls the engine shutdown `8C058B00`, which zeroes the engine's
   globals and calls `8C05B1E0`, the heap's second start;
2. if no exit was requested, `braf` goes back to engine start-up at
   `8C059080` (PAL `8C0590E8`), after the system start-up. The new command
   line is now in place.

**Who clears the running flag with no exit request.** Only the engine's
tick (`8C0C7DB2`; PAL the same code, about `0x900` lower). Both of its travel branches
do it:

- **Server travel** (`8C0C7E84`): the level's next URL is set and its
  countdown has run out (the end of a match). It stops the sounds
  (`STOPSOUNDS`) and sets the running flag to 0. It then writes the new
  command line (`8C218B8C`):
  - `?RESTART` gives the last URL;
  - `?FAILED` gives `Menu?Net`;
  - anything else gives the next URL itself.
- **Client travel** (`8C0C807E`): the viewport's travel URL is set (the
  menu starting a match, `Menu?Win=True?Match=…` after a ladder match, and
  so on). The same steps follow, with `Menu`, `?Net`, `?FAILEDEOL` and
  `Menu?EOL?Slot=%s` cases.
- A third write (`8C0C8592`) is a connection failure: `Menu?Net`, reason 3.

PAL: the running flag is `[8C258F5C]`. Its two writes follow `STOPSOUNDS`
(PAL string `8C202D50`), at `8C0C73FE` and `8C0C75E0`.

The DC menu is a map of its own. At start-up, when the command line is
empty, main writes `menu` into it (`8C059128`), so the game boots straight
into the menu map. Main has one more restart path before its loop
(`8C05A96C`): it runs only if `[8C218A94]` is 0 or more. That word starts
at −1 in the image, and no direct writer was found. (The other early path,
`8C05A8FE`, belongs to the network and browser flow.) So, by reading, the
first restart comes when a match is started, and another at each match
boundary.

**Exits do not reach the second heap start.** An exit request (soft reset
A+B+X+Y+Start, the browser and so on) makes the main loop call the exit
dispatcher first. The dispatcher calls:

- `8C016456`, an empty function (`rts`);
- `8C016A2A`, interrupt and cache work.

It never calls the initializer. It ends in the browser hand-over, or in
`8C014E28`, which is the record's first exit entry and is hooked.

## 2. What the second heap start does to the lease

`8C05B1E0` calls `8C016456` (empty), then the initializer `8C0163FC`. It
uses the same begin and end as at start-up: `[8C0513AC]` and the constant
`0CFDD000`. The initializer writes:

- its cells `8C2ECB00..8C2ECB0C`;
- the sentinel `8C2ECAE0`;
- the one free block's header at the pool begin, then frees it.

It does not clear the pool. The reader's lease payload (above the header)
is therefore not overwritten by the reset itself. Whatever the game
allocates next would overwrite it. Today the reader prevents that: the stage
patches the initializer's entry with the return hook, and the heap hook
refuses any call after the first (status 2, fault 11).

## 3. The pool against the lease

- Nothing in UT asks how much memory is free. The query function
  `8C01645A` (it totals the free list) has no caller.
- The allocator is reached only through its dispatch table (`8C051C44`)
  and two wrappers (`8C0164CA`, 8 uses; `8C0164D4`, 12 uses).
- Fixed requests are small (two of `0x10000`). Everything else is per
  object.
- Each level change resets the heap, so a map's peak is that map plus what
  start-up keeps.
- **Not measured:** whether the heaviest map's peak comes within 284 KiB of
  the pool's end. Only a console run shows it, after round 2.

## 4. The reader's first-call checks, by reading

- **Return address:** `8C05B080 jsr` gives PR `8C05B084`, as the record says
  (PAL `8C05B104`).
- **Stack: wrong (corrected 7 December 2026).** This said the start-up call
  runs on the IP stack, inside the reader's owner-stack range
  `8C008100..8C00F400`. It does not: `main` (`8C058E80`) first calls
  `8C058800`, which moves the whole stack to just below `8D000000`, so the
  call runs at `8CFFFE6C` and the reader refuses it (fault 11). The console
  showed this in round 1. Diagnosis and fix:
  [cdda-unreal-stack.md](cdda-unreal-stack.md).
- **Pool arguments:** the same begin and size that K-UI records.
- **Still to be measured on the console:** the stage's lease transaction,
  its budget step, and the publication of the hooks on UT.

## 5. Round 1: the change (K-UI only)

As prototyped in the working tree, under `KUI_NATIVE_EXIT_RULES`:

- **`src/core/vmu_native_heap.c`:** a reviewed table of two images, keyed by
  size and SHA-256:

  | Image | Size | Startup slot / data word | Second slot / data word |
  |---|---|---|---|
  | US `UTDC.BIN` | 2,609,020 | `8C05B17C` / `8C05B178` | `8C05B224` / `8C05B220` |
  | PAL `1ST_READ.BIN` | 2,611,836 | `8C05B1FC` / `8C05B1F8` | `8C05B2A4` / `8C05B2A0` |

  The data word is `0x0CFDD000` in all four places.
  `kui_vmu_native_heap_reviewed_reinit` accepts an image only when all of
  these hold:
  - the size and digest match;
  - ordinary discovery is ambiguous;
  - exactly one TAIL32 allocator is found;
  - exactly two pointer copies are found, and they are the table's slots;
  - each slot's data word holds the value and decodes as the false load;
  - the startup and second slots each give exactly one call (the false
    load skipped), with the same pool.

  It returns the startup slot and call. `call_discover` takes a skip
  address; every other caller passes 0, so its behaviour is unchanged.
- **`src/core/vmu_native_resolution_cache.c`:** only in the pass that
  carries the data-word proof bit together with the exit rules, an
  ambiguous heap goes through the reviewed check. If accepted, it is
  treated as found, and the result is marked as a proof (never cached). The
  code tokens are the same when the switch is off.
- **`src/apps/games_native_cache.inc`:** the log line reads "Native reader:
  reviewed second heap start" for these two images.
- **`Makefile.dc`:** `vmu_native_heap.o` joins `GUI_EXIT_RULE_OBJECTS`.

No reader changes. The reader replays heap discovery only for family 3 or a
tail initializer. UT is driver family 1, and its end constant is not
`0x0D000000`. So the reader takes the record as K-UI made it. Every reader
must build to the same bytes.

**Host checks for the build:**
- `make test-native-exit-rules`, `test-games-native-cache`,
  `test-games-native-hint`, and `test-games-native-cdda-route`, both
  synthetic and with `b3fd7835b486`'s packaged bytes;
- this round's corpus comparison, and the two records with replay;
- every reader recipe gives the same bytes;
- the K-UI recipe checks of round 2 (`check_gui_lines`, reader inputs,
  `--verify-gui`, the object comparison against A2 `0d54cb6e4771`).

## 6. Round 2 (reader), outline only

Specified on 7 December 2026 in [cdda-unreal-round-2.md](cdda-unreal-round-2.md).
Its open points below are answered there:
- the release hook during the shutdown: its section 1;
- the second slot: 5.2;
- the room: 5.8;
- the sound restart: a console question, section 8.

The handler replays the initializer's first six instructions instead of
needing an unpatched path.

Re-take the lease at the second heap start, for the reviewed images only.
Every other game keeps today's stop.

1. **Where the call is caught:** patch the second slot (`8C05B224`, PAL
   `8C05B2A4`) with a handler in resident memory. The low readers have no
   free bytes, so the handler lives in the lease. Catching the call at the
   slot means the initializer's entry need not be put back. The reviewed
   check proves that these two slots are the only pointer copies.
2. **What the handler checks:** PR `8C05B208` (PAL `8C05B288`) and the
   recorded pool.
3. **What the handler does:**
   - it calls the original initializer. Its entry may still carry the
     return hook, so the handler needs the unpatched path; this is to be
     designed;
   - it repeats the stage's lease transaction (temporary upper block, the
     lease, release of the temporary block) through the original allocator
     entries;
   - it checks that the lease comes back at the same address, with the same
     header and the same free remainder;
   - it repeats the budget step, if UT has one.
4. **Open points for its spec:**
   - the release hook during the engine's shutdown;
   - how the record or the reader learns of the second slot (the record's
     format, or the same reviewed table in the reader);
   - the room for the handler in the lease;
   - whether UT's sound restart (`STOPSOUNDS`, then the engine's start-up)
     leaves the CD music's channels working.

## 7. Console questions for round 1 (PAL UT, CD music On)

| Question | What answers it |
|---|---|
| Does K-UI admit it? | The game starts with the CD music reader instead of K-UI showing the reason it cannot |
| Do the stage's lease, budget and hook steps pass on UT? | The game reaches its menu, with no reader page |
| Does the CD music play beside UT's own sound in the menu? | Listening; the reader's report rows |
| Does the stop come exactly at the first level change? | Starting a match shows the RETURN page (expected); a stop anywhere earlier is a new finding |
| Nothing else changes | Two games already accepted with CD music, and one with Background New, start as before |

## Not measured

- Whether anything sets `[8C218A94]` indirectly (the start-up restart
  path), so the time of the first restart is proven by reading only.
- The heaviest map's memory peak against the lease.
- Everything after the first level change, until round 2.
- The US route (K-UI starting `UTDC.BIN`). The record for `UTDC.BIN` is
  ready, but the route is a separate change after round 1.

## Review

The planned independent review was started and then stopped before it
reported, so this study has **not** had an independent read. Its claims
were rechecked by the author only:
- the table's two digests match the files;
- the start-up map and the early restart path;
- the exit dispatcher. It returns only if the browser hand-over or the
  hooked exit returns. In that case main's end would run the shutdown, and
  the reader's stop would follow.

The code change is kept as `evidence/cdda-unreal-round-1/prototype.diff`,
not yet committed as source. Applying it is the first step of the build.

## Model and effort

- **Round 1 build:** high effort, on the session model. The spec is written.
- **Round 2 spec:** the strongest model at max effort. It is a design that
  costs console rounds if wrong.
- **Ultracode:** off.
