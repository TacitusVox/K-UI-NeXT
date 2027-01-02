<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Windows CE CD music: the game's sound restart (25 Dec 2026)

**Status: cause and fix shown on the host only. Console: not run.** One behaviour change to the CD music player, behind
`KUI_CE_CDDA_SOUND_RESTART` (0 by default). The first form of the fix, in build `0119c52c0d89`, was wrong and is
withdrawn ([why](#the-first-form-was-wrong)); the text below describes the corrected one, `130d31f2`.

## What the owner saw

Sega Rally 2 (US, kernel `018e747e54e5`), test build `42158ee6183e`, 24 Dec 2026: with CD music On only the music
plays; with it Off (generic reader, no player) "all the other sound works now".

## The cause

- `sndcore.dll` counts its users: the DirectSound device is one, each open MIDI port is one. When the count reaches zero it
  shuts down, and the next user gets an empty sound memory.
- Sega Rally 2 depends on that. At every change of its sound set it closes its 20 MIDI ports, releases DirectSound, opens
  both again and loads the new set's four tone banks. It never gives the old banks back: it clears each bank's header as
  soon as the bank is sent, so its own `midiOutUnprepareHeader` at the close has nothing to free.
- The music player holds the game's DirectSound device, once itself and once through its buffer. The count stays at one,
  the sound memory is never emptied, and the old banks (up to 1.6 of the 1.8 MB) stay in it.
- The next set's second bank does not fit. `midiOutPrepareHeader` answers "no memory", and the game closes all its MIDI ports
  and its DirectSound object. From then on it is silent, and the music plays on.

The reader, SCI3 and the music by runs have no part in it. Any build with the player does this.

## How it was shown

A host SH-4 interpreter ran the game's real sound routines and the real `dsound.dll`, `sndcore.dll`, `cemm.dll`,
`segamidi.dll` and `mgamesound.dll`. The disc's own ARM driver ran on a model of the sound chip, and the player's calls
were made in the player's order. The interpreter stays outside this repository, since it only runs with private game files.

Free sound memory after each set load, in bytes. The first set is loaded before the player starts.

| Set loaded | No player | Player, before the fix | Player with the fix |
|---|---|---|---|
| 3 | 202,592 | 202,592 | 202,592 |
| 0 | 1,314,720 | **refused** at its second bank (235,392 bytes, 129,504 free) | 1,314,720 |
| 1 | 330,592 | refused, no sound | 330,592 |
| 2 | 243,584 | refused, no sound | 243,584 |
| 4 | 460,992 | refused, no sound | 460,992 |
| 5 | 420,000 | refused, no sound | 420,000 |

## The change

While the player holds the device, the device's method table is a copy with two methods wrapped
(`src/loader/armada_ce_stream_restart.c`): `AddRef`, which is how `DirectSoundCreate` hands out a device that already
exists, and `Release`. The player's own thread looks as well, on each visit.

- **Where the copy lies.** In the page that Windows CE gave the game's process for the player's thread, which the
  game's threads can read and run (`kui_armada_ce_stream_native_table`). Beside it lie two short bridges, the same 72
  bytes as the thread's own entry: they switch to kernel mode through Windows CE's `SetKMode`, call the wrapped method
  in the player's memory, and give the caller its old mode back.

- **When it acts.** Only the player still holds the device, the count is one, and the device's list of buffers holds the
  player's alone. Without the player, this is where the count would have been zero.
- **What it does.** It takes the sound memory's own lock, looks again, and frees every piece that is not one of the
  device's 16 voice buffers, through the library's own method. The music's voices stay, so the music plays on.
- **What it checks first.** The count, the sound memory's object and its method, the device's 16 pieces and both
  original methods must be where this library build has them. If one is not, the device keeps its table and the player
  works as before.
- No instruction of the game or of Windows CE changes, and there is no title condition.

**The switch.** `KUI_CE_CDDA_SOUND_RESTART=1` needs `KUI_CE_CDDA_RUNS=1` and Worms Armageddon's group, whose library
offsets it knows (`include/kui/wince_cdda_worms_dlls.h`, by the kernel's build). For another group the build stops. The build directory gets the suffix `-restart`. The controller grows
by about 1.8 KB of code and data.

**On the report** the row `RESTARTS FREED CURRENT OWNER DEVICE` begins with the restarts served and the pieces freed. A
value of `10000` or more in the second means that the sound memory's list could not be followed.

## The first form was wrong

Build `0119c52c0d89` kept the copied table and both wrapped methods in the player's own memory, above `0x80000000`.
Windows CE runs a game's threads in user mode, where a load or a jump at such an address is an address error. The game
would have stopped at its first DirectSound call after the music started. A review of the code found it on 24 Dec 2026
(CST), after the build was sent and before anybody reported a run.

The host checks had passed it because the interpreter ran every thread in kernel mode. It now runs the game's threads in
user mode, refuses every access at `0x80000000` and above, and follows `SetKMode`. The first form then stops where it was
expected to: `USER MODE ADDRESS ERROR load 8cec8764`, in the game's main thread.

## Host checks

- The compiled module's own object code in the same interpreter, with the game's threads in user mode, 40 set loads each
  with the player above and below the game's priority: all 28 loads of a real set work, the 12 invalid set numbers fail
  as they do without the player, and the free memory after each set is the number without the player. 28 restarts, 112
  pieces, none refused, and 120 changes of the processor mode each way.
- On the first form, with the same logic on the same thread but in kernel mode: in a run that logged every voice start,
  all 180 of the game's had the same sample, format and loop as without the player. In a run whose looping notes were
  still held at each change of the set, only the player's own two voices were on after each of six loads, so nothing
  plays on from the freed memory.
- `make test-wince-sound-restart`: 25 cases of the change on a modelled library, for both kernels; the table and its two
  bridges on a small SH-4 model in user mode (13,772 checks); 15 cases of the player with it, and the player's whole
  fixture with the switch on (66 cases).
- With the switch off, the nine controllers built (Armada, Worms Armageddon, Bust-A-Move 4 and World Party, each as
  shipped and with SCI3 and runs, and Sega Rally 2) are byte for byte those of `c9d6483`, and on `284b213` those of
  `284b213`. The payload check over all accepted recipes was not run for this change alone.
- On `284b213` the change applies as it is, the checker's self-test passes (506,179 checks), and Sega Rally 2's module
  builds with the switch and passes its linked audits.

## Other games

A game is exposed when it has CD music, loads MIDI tone banks (`midiOutPrepareHeader` in its program), and closes its sound
without giving the banks back. DirectSound alone does not lead to it: a buffer frees its own sound memory when it is
released, and a buffer that is still alive keeps the device alive without the player too. Checked on 25 Dec 2026 in the
program files and kernels at hand (36 US and 48 Japanese startup sets, 75 kernels), by their imports and by reading the
routine that closes the ports:

| Games | Result |
|---|---|
| Sega Rally 2 (US) | exposed, shown above |
| Sega Rally 2 (JPN) | exposed: its program clears the headers in the same place. With its own `sndcore.dll` and `dsound.dll`: without the restart the first set load fails, with it all 28 valid loads of 40 work ([record](evidence/wince-cdda-worms-sega-rally-2-jpn-2026-12-25.md#the-sound-restart)) |
| Caesars Palace 2000, Space Griffon VF-9, Net de Para, Marionette Company 2, Hello Kitty Magical Block, Princess Maker Collection, Super Producers, Yukigatari, Wild Metal | not exposed: they keep each bank's header and unprepare it before its port closes |
| Rainbow Six | not exposed: its ports load no bank |
| The other CD music games at hand | not exposed: no MIDI call in the program |

Sega Rally 2 (PAL, both versions) has the US disc's sound libraries, so it needs the restart too ([record](wince-pal-jpn-discs.md)). The programs of Net de Para and Yukigatari can also
use DirectMusic, whose library was not read; of the two kernels only Yukigatari's carries it.

## Limits

- Not on a console yet. The interpreter's kernel, threads and sound chip are models.
- If a game closed its MIDI ports last and opened them again before `DirectSoundCreate`, only the player's visit could see
  the moment between, and a gap shorter than the visit would be missed. Sega Rally 2 does not do this.
- In the model the music's position stood still for just over half a second once in 40 loads, while 1.6 MB of banks were
  being sent, and then went on. This was not examined further.
