# Evidence for the no-timer stream study, 11 December 2026

For [cdda-no-timer-stream-study.md](../../cdda-no-timer-stream-study.md).
Nothing here ran on a Dreamcast. Nothing here is a build. No game program
was read.

| File | What |
|---|---|
| `counts.py`, `counts.txt` | Rates from the decoded 11 December report of reader `e6a7c70c3103` (slots 000 to 002). Reads `../cdda-sci-route-rebind-round-1/console-2026-12-11/report-decoded.txt` |
| `rules.py`, `results.txt` | The 4 December dry-ring model (`../cdda-dry-rings-study-2026-12-04/sim.py`, imported unchanged) with two rules added for a stream without a timer: `nowpoll` (the present rule) and `poll` (candidate A). Tables N1 to N4. About 3 minutes |

Run again with `python3 counts.py` and `python3 rules.py > results.txt` in
this folder. The seeds are fixed (5 seeds of 1,200 s each).

What the added rules model, from the source at `e6a7c70c3103`:
- `nowpoll`: `wire_stopped` with the ladder (Test 100's rule), and a wait
  that ends only at a call (`kui_wire_service`, `wire_waited`). In the model
  the only such call is a heartbeat's card visit. On the console a game's
  GD call (a delivery visit) is one too; the model leaves those out.
- `poll`: every cut waits 2,048 ticks, ended in the same way. This is the
  existing code with `w->backoff = KUI_WIRE_FIXED_WAIT` for a stream
  without a timer.
- The model's `wait` rule (a 2.62 ms wait ended by an interrupt) stands for
  Test 101 with a timer and for candidate B.

Columns are those of the 4 December tables (see that folder's README).
