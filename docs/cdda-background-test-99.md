# Test 99: the reserve kept through the music's silences, the game's own sounds respected

Status: packaged 1 December 2026 09:50 CST and delivered. Not yet run on a console. A
module-only round: the CD music reader at `KUI/apps/games/retail-native-cdda.kui`,
build `a7625b8b30dc`, for the installed K-UI `8e1161da2808` (Test 91's). Test 97's
file (`794746c77700`), the measured baseline, is in CONTROL/. A test module,
manual copy only, not an accepted component.

The owner asked on 1 December 2026, after Test 98's result: "Work on the next
step. Put a little more effort in this time."

## Why Test 98 regressed (from the code, at `3ad66f7f623a`)

Test 98 kept ports 62/63 marked from the first look on. Against Test 97 it
broke two things Test 97 did right:

1. **The game's play over the mark was not seen while the music was silent.**
   AUDIO64's 0x93 writes the port's byte 0xFF, which the mark already was, and
   `records()` counted only the game's ports (`place_at`) as busy. The music
   then primed and keyed on over the game's sound (the PRIME key check keys off
   any channel keyed on: `rekeys` 2 in Test 98).
2. **The end of a game sound was hidden.** `O.place_at &= word` released a game
   port at the look that read its byte 0, and the same look marked it 0xFF
   again, within about 5 ms of the driver's poll writing the 0. A game that
   follows its sound's life by that byte does not see it end, keeps the port
   in its own books and keeps driving it.

The console fits both: put back 103 against Test 97's 7, lends 18 (none in
Test 97's terms), other restarts 32 against 3, takes 12 against 6 in about
half the time, and music for about half the long run. The new host scenarios
below fail Test 98's source at once, on the model's own rule that no store
goes to a channel the game holds.

## The change

One behaviour change, under the existing `TOY_CDDA_RESERVE`
(`src/loader/toy_cdda_output.c`):

- **Marks through the silences, as Test 98:** from an admitted driver's first
  look on, ports 62 and 63 are marked 0xFF, keyed or not, but for a port the
  game holds (`place_at`).
- **The game's play over the mark is seen:** with nothing of the music's keyed
  (`O.keyed` 0), each look reads both channels' first register; one keyed on
  is the game's (the music's own are keyed off then). It is counted (N's third
  byte, `places`).
- **The game's end is left for the game to see:** a port the game holds is not
  marked again until the music primes a ring (`O.place_at = 0` at OFF->PRIME).
  The driver's 0 then stands at least the return's second (lent) or until the
  music starts again.
- A port playing at the first look and a take by the first register (RUN) are
  the game's, as in Test 98.
- In a pause the heartbeat rests (it makes no look): the marks stand as they
  are; a game sound over the mark begun in the pause is seen at the first look
  of the play's going on, and one that ended in the pause left its 0 there for
  the rest of the pause.

**For the report** (no behaviour): at each play over the mark and each take
by the first register, `census()` counts the ports 0 to 61 the driver's bytes
show free; the most of any, plus one, is kept in LOST's second byte (0 none
counted; 1 all 62 playing at each: the game had no lower port). The report
says TEST 99.

**Room:** the worker is 0 bytes free (Test 98: 32). The detection and census
cost about 250 bytes; the movie reader's PIPE, AHEAD and X rows (Tests 76 to
79) are left out of the report under RESERVE, and LOST's second byte (the
refusals, also in the card rows) holds the census.

## Verification

- Host model, all nine ways (`toy-cdda-output-host-test`, `host-tests.txt`):
  pass. The new way 1111111 runs the reserve's six scenarios; Test 98's
  source fails them at once (a store to a channel the game holds).
- Module build at `a7625b8b30dc` (worker 0 bytes free), `toy-wire-linked-check`,
  `check_native_test_vga.py`, `make test-game-vga`,
  `check_gui_lines --installed-has 72ffad13`, and the installed K-UI's admission
  of the module and the control: pass.
- An independent review was started; it had not reported when the owner asked
  to deliver (their usage was nearly spent). Its findings are owed.
- Not run: the mutation check.

**Package:** `KUI-CD-Music-Reader-Test-99-01DEC2026-0950-CST-a7625b8.zip`, 420,006 bytes, SHA-256 `4d2a4d2ed3c08105bad2329904532b8ca5790b59c58cf0c145071af07f6641b6`. The module has payload CRC32
`3BF52493`; CONTROL is Test 97's file.

## Console test

The decision it answers: with the marks kept through the silences and the
game's own sounds respected, do the long silences in missions go away? If the
game still takes the channels, is it because it has no other free port (the
census reads 1), or does it pass the marks by (more than 1 free)?

- PAL Toy Commander, 20 to 30 minutes with the missions where the music cut
  out before, a pause or two and a VMU save; a 2 to 3 minute repeat launch.
  Virtual VMU Off, Background loading New (X), CD music On, a real VMU in A.
- No Mr. Driller run and no Check executable this round (owner's request:
  the change is AUDIO64's only; the timing files name the reader's build and
  CRC).

What the report answers:
1. Takes (TK) and returns (RT), holds, against Test 97 (6 takes, 42 s a time).
2. The game's plays over the marks (N's third byte): 0 if the game honours the
   bytes.
3. The census (LOST's second byte): 1 means every take came with no free port
   below 62.
4. Put back (TK's high half) and other restarts, against Test 97's 7 and 3.
5. Music time and rings run dry a minute, against Test 97.

## Known limits

- Host and linked results, not a console result.
- A game sound over the mark shorter than one look (about 5 ms) is not seen;
  its end is then marked again at the next look.
- The key-on race (since Test 94): a game play behind the key-on's last read
  is overwritten by the ring; under the marks the music then plays on over the
  game's port.
- A driver whose family is lost without its start-up clearing the bytes would
  leave the music's marks read as the game's at the next first look (as in
  Test 98).
- The census is a look of 17 words at those moments only, and a bus that runs
  out skips it.
- The dry rings are unchanged.

## Console result

The owner's files of 1 December 2026 (`console-2026-12-01/`; the timing files
name build `a7625b8b30dc`, CRC32 `3BF52493`). The owner: "It's better but still
not 100%".

| | Test 97, long run | Test 99, long run | Test 99, repeat |
|---|---|---|---|
| Music | 777.8 s | 1,126.0 s (best yet) | 191.6 s |
| Takes / returns | 6 / 7 | 7 / 5 | 3 / 3 |
| Held before returns | 42 s a time | 24.8 s a time | 3.8 s a time |
| Put back | 7 | 6 | 0 |
| Plays over the marks while silent | — | 0 | 0 |
| Most of ports 0-61 free at a take | — | 60 | 60 |
| Rings run dry | 4.3 a minute | 4.5 a minute (85) | 6.3 a minute |

- Test 98's faults are gone: put back 6, other restarts 4.
- The game never played a marked channel while the music was silent, but it
  took the keyed, marked channels 7 times with 60 of ports 0 to 61 free. Its
  choice of port does not honour the playing bytes for those sounds (or it
  chooses 62/63 on purpose): marks cannot keep it off. Holds of about 25 s
  remain.
- The dry rings (85, a short break every 13 s) are now the most frequent
  break.
- **Answered by the study of 3 December** (`cdda-toy-commander-port-study.md`):
  the game picks ports from its own table and never reads the driver's bytes;
  Test 100 is to reserve slots 62 and 63 in that table.
- As it stood: (1) what the game plays on 62/63 and why (the driver's command
  history at 0xC800 at a take, or the game's program: the owner's startup
  bundle of Toy Commander would answer it offline); options then are moving
  the music to channels the game never picks, or playing on in mono on the
  free channel during a hold. (2) The dry rings.
