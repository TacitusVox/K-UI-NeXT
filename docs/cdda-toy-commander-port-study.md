# Study: how Toy Commander chooses its sound ports, and why 62 and 63 are taken

Written 3 December 2026, for `docs/handoff-cdda-toy-commander-study.md`.
Nothing here is a console result. Everything marked [code] was read in the
owner's two boot programs, disassembled as SH-4 code at `0x8c010000`. The
programs stay outside the repository; this record holds addresses and
constants only.

## Answer

Toy Commander keeps its own table of 64 sound slots, one for each AUDIO64 port,
in its own memory. It never reads the driver's playing bytes, so marking them
(Tests 96 to 99) could not keep it off ports 62 and 63.

- A new sound takes the lowest slot whose flag in that table is clear. If all
  64 are flagged, it takes the slot of the oldest one-shot.
- A one-shot's slot is not released when its sound ends. It stays with the
  game object that made the sound until that object dies, falls out of
  earshot, or the slot is taken as the oldest. Meanwhile the game goes on
  setting that port's pitch, volume and pan every frame.
- So in a busy level the table fills with slots whose sounds ended long ago,
  and every new sound takes the oldest one, 62 and 63 in their turn.

The fix is to reserve slots 62 and 63 in the game's own table: two flag bytes.
The game's allocator then neither hands them out nor takes them back
(The proposal).

## Inputs

| Copy | Program | SHA-256 | Driver |
|---|---|---|---|
| PAL `MK-5102050` V1.021 | `1GUTH.BIN`, 748,444 bytes | `cb9bdedd499c43d288a35fbd5d272e4ac05ff7d535172595d4eff47799d8f59b` | AUDIO64 1.80d.2 |
| US `MK-57020` V1.022 | `1GUTH.BIN`, 748,444 bytes | `ee68a326da964fec5892b7226311f2293fd3a0bbf5bac496ec82991964d49bbd` | AUDIO64 1.80d.2 |

The two programs are different links (316,531 bytes differ). The sound code
below is the same in both, 8 bytes later in the US program, and **every data
address is the same in both**. Code addresses are PAL's.

## What the code does [code]

### The library the game does not use

The program links the SDK's voice manager (`amVoiceAllocate` at `0x8c083a12`,
found by its error texts) but nothing calls it. The game calls the `acDigi`
functions itself, each from one place.

The driver's end-of-sound notices do nothing: the game's sound start-up
(`0x8c04a138`) installs its own notice handler (`0x8c04a264`) before `amInit`,
and that handler is an empty function (`rts`, `nop`).

### The tables (the same addresses in PAL and US)

| Address | What |
|---|---|
| `0x8c0d9068` | 64 flag bytes, one a slot: 0xFF in use, 0 free |
| `0x8c0d90a8` | 64 entries of 36 bytes: what each port does now |
| `0x8c0d99a8` | 64 entries of 36 bytes: what each port should do |
| `0x8c0da2b4` | 64 words: the handle that owns each slot, or -1 |
| `0x8c0a731c` | the next entry's number (starts at 1, never 0) |
| `0x8c0da3b4` | 128 sound emitters of 0x9c bytes (the game objects' sounds) |

An entry: `+0` its number (0: none), `+4` the sample's address, `+8` its
bytes, `+12` its type, `+16` its rate, `+24` its pitch, `+28` its stereo
partner, `+30` volume, `+31` pan, `+33` one-shot, `+34` open, `+35` playing.

### The functions

| Address | What it does |
|---|---|
| `0x8c04a860` | **The allocator.** Slots 0 to 63 in turn: the first whose flag is 0 is returned. With none free, the oldest slot whose wanted entry is a one-shot (`+33` not 0). With none of those, -1 |
| `0x8c04a700` | Sets a slot up for a sample: the flag becomes 0xFF, the wanted entry is filled and numbered |
| `0x8c04a268` | **The commit**, once a frame: for each slot, makes the port match the wanted entry (`acDigiStop`, `acDigiClose`, `acDigiOpen`, `acDigiSetSampleRate`, `acDigiPlay`, `acDigiSetVolume`, `acDigiSetPan`). It clears a slot's flag only after closing a port whose wanted entry was cleared. A slot whose two entries are both empty gets no command |
| `0x8c04ac6a` | Plays a sound: allocator, set-up, pitch, volume, pan, play. Returns a handle (a generation and the slot) |
| `0x8c04ad22` | Stops a handle: clears the wanted entry, sets the owner to -1 |
| `0x8c04ab72` | Once a frame: the commit, then releases owners whose flag the commit cleared |
| `0x8c04b758`... | The 3D update of an emitter's voices, once a frame: audible and no handle, play; audible with a handle, **set its pitch, volume and pan**; inaudible with a handle, stop |
| `0x8c04bb78` | Frees an emitter of one-shots once none of its handles is "playing", which only asks whether the slot's flag is set and the slot is still the handle's |
| `0x8c06d81e`, `0x8c06d8ba` | The movie's sound: two slots from the same allocator, played as a pair |

Nothing else chooses a port: the allocator has three callers (the play above,
and the movie's two). The function that asks whether all 64 slots are free
(`0x8c04a634`) has no caller.

## The handoff's four questions

1. **How is a port chosen, and what is "free"?** By the allocator above, from
   the game's own flag bytes. Nothing of the driver is read: not its playing
   bytes, its positions or its templates.
2. **Which sounds land on 62 and 63 with lower ports free?** "Free" was the
   driver's count (Test 99's census: 60 of 62 not playing). In the game's table
   those slots were all in use, by one-shots that had ended. Any new sound
   then takes the oldest, whichever slot that is. A looping sound that lands
   on 62 or 63 stays until its object stops it.
3. **Per-frame updates?** Yes: pitch, volume and pan for every voice with a
   handle, whether or not its sound still plays. Test 95 saw exactly this: a
   pitch written in 9,802 of 12,240 looks at ports whose playing bytes were 0.
   The game stops a port with `acDigiStop` and `acDigiClose`, when the emitter
   dies or falls silent by distance. It never looks at the byte.
4. **A pair the game never uses?** None by itself: every slot is used in
   rotation. But two can be reserved in its table.

## What this says about the earlier tests [inf]

| Seen | Why |
|---|---|
| Marks on the driver's bytes did not hold the game off (Tests 96 to 99) | The game reads its own table only |
| Takes with 60 of ports 0 to 61 free (Test 99) | Free by the driver, in use in the game's table |
| Holds of 25 to 42 s | After the game's sound ended, its object went on writing the port's pitch each frame; the reader's lend waits for a second without such writes. Or the sound was a loop |
| Good levels and bad levels | The table fills only where many objects make sounds and stay near |
| Short repeat launches almost clean | The table had not filled yet |
| "The game constantly tries to reconfigure all the channels" (SWAT) | The per-frame update of every voice |

## The proposal: Test 100, reserve slots 62 and 63 in the game's table

Built and delivered 3 December 2026 as build `07c486869f56`:
`cdda-background-test-100.md`, with its two differences from this text.

One behaviour change against Test 99 (`a7625b8b30dc`), for Toy Commander's two
programs only.

**The rule.** At every heartbeat of the CD music's consumer
(`kui_toy_cdda_consumer_heartbeat`, which runs at each controller poll from
the game's start, music or not), for slot 62 and for slot 63:

    if the wanted entry's number is 0 (0x8c0da260 for 62, 0x8c0da284 for 63):
        owner word := -1          (0x8c0da3ac, 0x8c0da3b0)
        flag byte  := 0xFF        (0x8c0d90a6, 0x8c0d90a7)

- A wanted entry numbered 0 means no sound of the game's is on the slot, or
  the game has just let it go. Setting the owner to -1 and the flag is what
  the game's own release does, followed by what its own set-up does.
- A slot the game still holds (number not 0) is left alone until the game
  lets it go. From the game's start it holds neither.
- A reserved slot has both entries empty, so the commit sends its port no
  command, the allocator passes it by (flag set) and never takes it as the
  oldest (not a one-shot). The game's stop-all clears wanted entries only,
  and the reservation survives it.
- The stores go to the game's memory by its ordinary cached addresses, as the
  US adapter's stores do (`src/loader/toy_pilot_bus.c`).

**Identity, before any store.** Both of:
- the executable's verified SHA-256 is one of the two above (the worker holds
  it: `config.driver.image_sha256`, `image_bytes` 748,444);
- at the allocator, `0x8c04a860` for PAL or `0x8c04a868` for US, the words
  read `0xe7ffd535`, and 0xd8 and 0xdc further on `0x8c0d99a8` and
  `0x8c0d9068`.

For every other program nothing is read past the check and nothing is stored.

**What stays.** Everything of Test 99: the marks, the takes, the lend and the
return. They should have nothing to do in Toy Commander. Taking the marks out
is a later change, once this is measured.

**Room.** The worker is at 0 bytes free. Test 99's `census()` (about 160
bytes with its calls) has answered its question and comes out; LOST's second
byte then reports the reservation: bit 7 the program is Toy Commander's, bits
0 and 1 slots 62 and 63 reserved at the save. Put the rule in its own small
function called from the consumer heartbeat, not inside `records()` (Test 99:
code added there cost twice its size). If it still does not fit, the next
row to drop is `SD BLK`.

**Host model.** The model needs the game's three tables as memory the output
may read, and may store to only under the rule. Scenarios, each written to
fail without the rule or with a wrong one:
1. both slots free at the first heartbeat: reserved, owners -1;
2. slot 62 held by the game: untouched until its wanted entry is cleared,
   then reserved;
3. another program (the words at the allocator differ): no store at all;
4. the game's stop-all: the reservation stands;
5. a reserved slot is never stored to again while it stands (no store a
   heartbeat).

**The console test** answers: with the two slots reserved from the game's
start, does the game leave ports 62 and 63 alone? Expected in the report:
takes 0, returns 0, put back 0, plays over the marks 0, the two slots reserved
at the save. The owner should hear music through every level, with only the
short breaks of the rings run dry (4.5 a minute in Test 99), which are next.
Same routine as Test 99: the PAL copy's long run with the missions that cut
out, a pause, a VMU save, and a short repeat.

## Limits

- Read in the programs, not run: no emulator ran the game.
- The game keeps 62 slots, not 64. With all 62 held by loops a new sound waits
  (the play is tried again each frame). Not expected in play.
- If a slot is the game's when the reader first looks, it is reserved only
  once the game lets it go. From the game's start that does not arise.
- The US copy takes its adapter on the Standard reader today; the rule
  reaches it only once K-UI routes it to the CD music reader.
- Other AUDIO64 games have their own programs: each needs its own reading
  before anything of its memory is touched.
- The rings run dry are untouched.
