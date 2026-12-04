# Evidence for the dry-ring study, 4 December 2026

For `docs/cdda-dry-rings-study.md`. Nothing here ran on a Dreamcast, and
nothing here is a build of Test 101.

| File | What |
|---|---|
| `sim.py` | The model: the card stream (runs, lost bytes, the rule after a cut), the audio's card visits, the output ring, and the game's sound commands as an assumed load |
| `tables.py`, `results.txt` | The model's tables T1 to T6: against Test 100, the rules compared, fixed times, bursts, heavier loads. About 10 minutes |
| `fit.py`, `fit.txt` | Shapes of the game's command trains, each fitted to Test 100's re-reads, then the candidate waits. About 25 minutes |
| `chains.py`, `chains.txt` | How re-reads follow one another, and what stands before a ring run dry. Half a minute |
| `size-probe.txt` | The helper's size with each form of the change, from a scratch worktree at `07c48686` |
| `proposed-change.diff` | The form that fits (form f), against `07c48686`: the reference for the spec, not a tested change |

Run again with `python3 tables.py`, `python3 fit.py`, `python3 chains.py`
in this folder; the seeds are fixed.

What the model takes from measurements: 0.64 microseconds a wire byte, 516
wire bytes a block, 1.22 ms for a block by programmed transfers, about
0.35 ms a visit of two blocks, 60 heartbeats a second, and the reader's own
constants from the source. What it assumes: the game's commands (15
microseconds masked each, 30 apart, 50 for an interrupt of the stream's to
be answered), and when they come.

Columns of the tables, each per second of music unless said: `cut/s`
overruns inside a run; `full/s` runs not started again for want of room;
`rr/s` blocks read again; `reb%` blocks rebuilt; `dry/min` rings run dry a
minute (and the least and most of the seeds); `ms/dry` silence a dry ring;
`vis` card visits a heartbeat; `dead%` heartbeats that got no block;
`cut/rr` overruns inside a run for each block read again.
