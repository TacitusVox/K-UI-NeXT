# Round 1b console result, 14 December 2026

K-UI `8eec1e9b3db7`, CD music reader `ccc4bb8af0f3` (every slot names it).
ZIP `KUI-CD-Music-f1form1b-14DEC2026-1245-CST-8eec1e9b3db7-ccc4bb8af0f3.zip`.
`STREAM.TXT` is the owner's report; `decoded.txt` is
`python3 -I tools/toy_cdda_report.py STREAM.TXT`.

| Slot | Game | Music taken | Rings run dry | Reader time |
|---|---|---|---|---|
| 0 | Vigilante 8: Second Offense PAL (T13002D) | 38.5 s | 0 | 2,615.9 ms, longest heartbeat 2.94 ms |
| 1 | Vigilante 8: Second Offense US (T13002N) | 36.9 s | 0 | 2,487.2 ms, longest 2.88 ms |
| 2 | MDK2 PAL (control) | 27.0 s | 0 | 1,416.5 ms, longest 2.97 ms |
| 3 | Star Wars Demolition PAL | 46.8 s | 7 (8.97 a minute) | 3,536.9 ms, longest 3.00 ms |

## What the owner saw

- Vigilante 8 now plays with music, both versions [console]. The fault
  code 5 stop of round 1 is gone.
- Both zero-tail games feel laggy. Vigilante 8 took almost a second from
  stick to movement; Star Wars was similar but less [console, owner].
- Both took much longer to reach the bootstrap and longer in it [console,
  owner; no timing file].
- Some light audio clipping in Star Wars [console, owner].

## Reading

- The reader's time is 6.8 % of the music time for Vigilante 8 and 7.6 %
  for Star Wars. Round 1's Star Wars slots stood at 7.3 % and 7.5 %; the
  accepted Rippin' Riders 5.4 %, POD 5.5 %, Godzilla 5.7 % [count]. No
  heartbeat was longer than 3.0 ms. The reader's own time does not show a
  lag of most of a second [inference].
- Star Wars' run-dry rate (8.97 a minute) matches round 1 (9.98 and 5.77)
  [count]. A run-dry ring is a short gap, so the clipping is likely that
  [inference].
- Star Wars' route did not change in this round: the census changed only
  1398, 1399 and 1400 [record: round 1b step 0].
- The slow start is expected from round 1's design: a zero-tail record is
  not stored (round 1 spec 3.5 item 4), so each launch is a first launch:
  K-UI hashes the 3.4 to 3.7 MB prefix and builds the record again, and
  the stage hashes the prefix again in its replay [code; not timed].
- The cause of the input lag is not established. Not measured: the same
  discs with CD music Off.

## The owner's CD music Off check, 14 December 2026

- Owner: "I ran with CD music off and it's just as bad" [console, owner].
- With CD music Off the CD music reader does not run, so the lag is not
  the CD music reader's [inference]. The slow start with CD music On is
  still round 1's unstored record (above).
- Not measured: whether the lag also appears with Background loading and
  Virtual VMU Off, or on another loader.
