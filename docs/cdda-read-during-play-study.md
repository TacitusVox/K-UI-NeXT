# Study: the music breaks beside the game's own disc reads, and the change for Test 102

Written 4 December 2026, at the owner's word "Fix POD speedzone's cut-outs
please." Nothing here is a console result of the change.

Built afterwards as [Test 102](cdda-background-test-102.md), delivered
4 December 2026. One thing the build added to what is said here: a PLAY that
arrives while a read-ahead window stands drops the window, so with the rule a
window and a play never stand together (the record, Found on the way).

Console, 4 December 2026 (the record, Console result): the model held. POD
had no ring run dry in two sessions and its race music was there; its reads
lie behind the first and the second of its three PLAYs, as inferred below.
ChuChu Rocket had none either.

How each statement is known: **[measured]** the owner's console reports;
**[code]** read in K-UI's source at `82834e1c`, whose reader sources are those
of Test 101's module `25e890cc3fde`; **[records]** this project's earlier
documents; **[emulator]** how two emulators' source models the drive, read
for this study by an assistant and not run; **[inf]** inferred.

## Answer

POD SpeedZone's cut-outs are not a fault of the music's supply. The game
reads its disc while a piece of music is still playing, and the reader keeps
that music going through the reads, which no real drive does.

- **POD never stops its music before it loads.** It sends PLAY three times a
  session and never PAUSE or STOP. Between two of them lies the load before
  the race: 596 reads (594 once) in every session since Test 84, whatever
  the session's length. [measured]
- **The reader plays on through those reads.** Test 84's drive answers
  "playing" through a data read and the music runs on by the clock (KEEP).
  The record names it a known limit: "the audio runs on while the game
  reads data, as no real drive does". [code, records]
- **The game's reads have the card first.** The audio takes the card only
  while no read of the game's stands in any state. Its ring holds 0.22 s of
  music at most. A burst of reads longer than that empties it. [code]
- **So the ring runs dry during the load**: 8 times in Test 101's session,
  6 to 9 in earlier ones, each a short break and a stale fragment before
  it. ChuChu Rocket does the same on a small scale: 2 reads in a play, one
  dry ring a session. Games that read nothing while they play (Toy
  Commander, KOF, Mr. Driller) have none. [measured]
- **A real drive has one pickup. A data read ends the music.** The music
  comes back when the game sends PLAY again. [records, emulator, inf]

The change proposed, Test 102: **a data read during a play ends the play**,
as STOP does. The music stops at the game's first read and starts with the
game's next PLAY. Nothing is left to run dry, and the load no longer shares
the card.

## What the console counted [measured]

POD SpeedZone (T-17713N, driver MANATEE 1.01.37, channels 61 and 62, a ring
of 12,224 frames, 277 ms). The owner's routine: menus, then a race with the
load before it.

| Round | Music | PLAY | The game's reads in a play | Audio streams ended for them | Windows given up | Rings run dry |
|---|---|---|---|---|---|---|
| Test 84, control of 26 November (no sound) | | 3 | 596 | | | |
| Test 85 | 63 s | 3 | 596 | 53 | | 9 |
| Test 87 | 102 s | 3 | 594 | 73 | 41 | 6 |
| Test 89 | 97 s | 3 | 596 | | | 6 |
| Test 101 | 134 s | 3 | 596 | 67 | 41 | 8 |

- In Test 101's session no PAUSE and no RELEASE, and the play's generation
  byte is 3 after 3 plays: no stop either.
- The reads do not grow with the session: 63 s and 134 s of music have the
  same 596. They are a fixed load, not reading through the race. (Test 87
  and Test 89 said "reads through its race". That was an inference and it
  does not hold.)
- Every ring begun again was one run dry: no key dropped, no channel taken,
  no clock fault.

The other games under Test 101, same file:

| Game | PLAY / PAUSE | The game's reads in a play | Rings run dry |
|---|---|---|---|
| Toy Commander (PAL) | 8 / 18 and 4 / 11 | 0 | 0 in 18.6 min |
| KOF Dream Match 1999 | 8 / 11 | 0 | 0 |
| Mr. Driller | 3 / 3 | 0 | 0 |
| ChuChu Rocket | 14 / 20 | 2 | 1 |
| POD SpeedZone | 3 / 0 | 596 | 8 |

ChuChu Rocket has had one dry ring a session since Test 86, and Test 87
already put it down to the game's own reading: 4 rings run dry in 28
minutes with 6 streams ended for a read of the game's (finding 11).

## Why the ring runs dry [code]

1. **Data first.** `toy_cdda_fill` (`src/loader/toy_cdda_aux_card.inc`)
   reads for the audio only "with no read of the game's in any state".
   `toy_cdda_claim` ends the audio's stream in the visit that finds a read
   of the game's ("Data first: the read is then served as it always was").
2. **The lead is 0.22 s.** The output keeps at most 9,871 frames ahead of
   the sound chip (`src/loader/toy_cdda_output.c`, as measured for the
   [dry rings study](cdda-dry-rings-study.md)). Sound memory has no room
   for a ring that would bridge a load of seconds.
3. **The play goes on regardless.** `command()` in
   `src/loader/toy_cdda_player.c` only counts a read during a play
   (`reads_in_play`), and `keep()` publishes the read's progress with status
   3. The output therefore goes on asking for audio through the whole load.
4. **Each gap between two reads is a new start.** The audio seeks its block
   again, the next read of the game's ends that stream again (67 times),
   and the game's read first has to end the card command the audio left
   open. The ring empties, plays what lay in it until the next heartbeat
   notices, and is begun again: 8 times.

Test 101's wait behind a lost byte does nothing here. It mends the supply
while the audio has the card. Here the audio does not have it.

## What a real drive does

- **This project's own plan assumed it.** `docs/universal-loader-roadmap.md`:
  "a real drive cannot read data while it plays, so a game that plays a
  track leaves the card to it". Test 84's known limit 3 says the same of
  its own drive model. POD and ChuChu Rocket do not leave the card: they
  let the drive drop the music for them. [records]
- **Two emulators model it the same way.** MAME's GD-ROM drive
  (`src/devices/bus/ata/gdrom.cpp`, command 0x30 CD_READ) stops the audio
  and sets the drive's status to standby. Flycast's (`gdromv3.cpp`,
  SPI_CD_READ) clears its CD-audio state at the start of every read. In
  both, a resume after such a read does not take the paused music up
  again. [emulator]
- **It follows from the hardware.** One pickup reads one place on the disc.
  Audio is played as it is read, at the disc's own speed, with no store
  behind it. [inf]

Not verified here: POD on a real console, by ear. The emulators are models,
read from their source, not the drive.

## The two ways out

**A. A data read during a play ends the play.** (Chosen.) What a real drive
does. One small change in the worker's drive model. The music is silent
while the game loads and starts with the game's next PLAY. The load gets the
whole card.

**B. Keep the music through the load.** The audio would have to share the
card with the game's reads inside 0.22 s, every time, for a load of
seconds. That reverses "data first", slows every load beside music, and
needs code in a worker with no room left (0 bytes free; the auxiliary 15).
Several console rounds, for something no real console does.

A follows the owner's goal of parity with the drive. B stays possible later
if music through loading screens is wanted more than parity.

## The proposal: Test 102

One switch on Test 101's recipe (working name `TOY_CDDA_PICKUP`), one
behaviour:

| | Test 101 | Test 102 |
|---|---|---|
| A data read (PIOREAD or DMAREAD) seen while the drive plays | counted; the play goes on; status 3 through the read (KEEP) | the play ends, as at STOP: the reader's own answers from that call on |
| The same while the drive is paused, ended or idle | nothing | nothing (unchanged) |
| The output | goes on asking for audio | finds no play at its next heartbeat, keys both channels off and gives the card back: the path every PAUSE and STOP takes today |
| The game's next PLAY | starts a new play | the same (unchanged) |
| RELEASE after a read ended the play | resumed a paused play only | does nothing, as after STOP |

- The drive answers 1 from the call that carries the read, the position is
  the data position: what this reader answers with CD music Off, and with
  CD music On before any PLAY.
- `keep()` cannot act once a read ends a play: it is compiled out, which
  also gives the worker room. Nothing else of the worker, and nothing of
  the auxiliary, the low residents or the stage's logic, changes.
- The report's RD then counts plays a read of the game's ended, and KEEP
  reads 0.
- With the switch off the recipe must still build Test 101's module, byte
  for byte.

### What the owner should hear, if this is right [inf]

- **POD SpeedZone:** the menu music stops when the load begins. Silence
  while it loads. The race music starts as before. No break inside either.
  Rings run dry 0; RD 1 or 2; the drive playing at the save.
- **ChuChu Rocket:** at two reads a session the music now stops instead of
  playing on with one short break. It returns with the game's next PLAY.
  Where those two reads lie is not known.
- **Toy Commander, KOF, Mr. Driller:** nothing changes. They read nothing
  while they play.

### What the round decides

| Outcome | What it says |
|---|---|
| POD: silence through the load, race music clean, 0 dry rings | The model holds. The reader behaves as the drive |
| POD: the race has no music; the drive not playing at the save | POD sends PLAY before its load, not after. Then either the real game is silent there too, or the drive is not as modelled. The owner's knowledge of the game on a console decides; the control file restores Test 101 |
| ChuChu Rocket: music missing where the game should have it | The same question for its two reads |
| A game sends PLAY again and again while it loads (P large) | The game restarts its music whenever the drive is not playing, as MDK2's program does by the static reading. Short starts of music between reads. Recorded, then decided |

## Limits

1. Where POD's 596 reads lie between its three PLAYs is inferred from the
   routine (menus, load, race), not measured. No report records the order
   of commands.
2. What a real drive answers after a read ended its music (1 or 2) is not
   known. MAME says 2. This reader answers 1, as it always has outside a
   play.
3. A read while the drive is paused stays as it is: the play stays paused
   and a RELEASE resumes it. In both emulators' models that read ends the
   paused music too. No tested game is known to depend on either, and
   nothing is heard of it. Not changed here: one behaviour a round.
4. The corpus study's rule that the status must stay 3 "through the game's
   data reads" (`docs/cd-audio-corpus.md`) described a drive that plays on
   through them. It is superseded for this reader by the play's end.
5. No listening test is possible here. Host tests show what the code does,
   not what a console sounds like.
