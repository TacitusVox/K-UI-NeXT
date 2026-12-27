# Guilty Gear X (Japan): music in the fights

27 December 2026 (UTC). The owner: "Build Guilty Gear X fix". The first build and its console run: [cdda-ggx-build](../cdda-ggx-build/README.md#the-console-round-27-december-2026).
Tags: [program], [code], [count] a run on a PC, [console].

## The cause and the change

- The game's main loop calls `8C08AD90` in every frame. It stops timer 0 and sets its count back to the start. The reader's music keeps its time by that count [program, console].
- **Two more values** in the game's row, 51 to 53: `8C08ADAA` `2520` to `0009` (no stop) and `8C08ADBE` `2262` to `0009` (no setting back). The rest of the routine stays: rate, reload
  value, start, a constant, and the interrupts turned on.
- **Why the game does not miss it** [program]: every place that reads the count was read. The game's own three routines, the graphics library's four places and the SDK's timer call
  (at four places) each keep one reading and take the difference from a later one. The library sets the timer up once, in its own start (`8C0CB9F8`); that stays. A second routine that sets
  the count back (`8C08ADE0`) has no caller. The SDK's timer code for timers 1 and 2 leaves timer 0 running.

| Commit | What |
|---|---|
| `86282006` | The two values, their tests, and the study's trial of all 53 |
| `264290f1` | The reader's recipe, unchanged, for the new build |
| `96e4451d` | K-UI's row: the new build, size and CRC-32 |
| `c720c823` | The reader-inputs record |

## Checks on a PC

- **The game's own routine**, run as two frames before and after: it stops the timer and sets the count back twice before, never after; rate, reload value, running and interrupts are the same
  ([values](results/values.txt)). The other 51 values gave the same answers as before.
- **The console's silence, repeated in the model:** the reader's sound output on the driver as the game starts it, for two minutes. With the count set back in every frame it stores **no** sample;
  with the count running on it plays throughout ([clock](results/clock.txt), `clock_trial.py`). The game's frame and the reader's visits are model times there, not measured ones.
- All 53 old values are in the owner's program at their places. The linked reader holds the row. Its low part and its music worker are byte for byte those of the last build under
  the same label; only the start-up part differs, by 16 bytes ([parts](results/same-parts.txt)).
- **K-UI's launch check** on the real program: refused without the route; with it ready, and replayed at the next launch ([route](results/route.txt)).
- **K-UI against the last one** ([record](results/kui.txt)): 4,117,896 bytes, the same size. The two, built on one machine, differ only in the build number, this reader's build, size and
  CRC-32, and the file's checksums. The last K-UI built again here is the delivered file but for the date text of the console library and those checksums.
- **All 53 discs with a reader of their own, and three without**: each takes the file it took before, but for this one. Wrong files are refused, the last Guilty Gear X reader too, and so is another
  program ([routes](results/trial-routes.txt), `trial_routes.py`, `trial_table.py`).
- **Every other CD music and stand-alone reader builds to its kept bytes** (`other_readers.sh`, [49 lines](results/other-readers.txt)), and so do the
  [24 Windows CE readers](results/windows-ce.txt). The one line that says DIFFERENT is the last Guilty Gear X recipe, which now carries the two values.
- `make test-game-vga`, the memory-fit, native-witness, refusal-text and stage tests pass, and `check_gui_lines.py --commit c720c8237f47`.

A first K-UI build here was thrown away: it left out `NATIVE_STANDARD_MANIFEST=docs/evidence/sci4-test-kui/vga-standard-sci4-test.h`, which every K-UI since `55e8593d95a2` has.
Building the last K-UI again showed it.

## The console round, 27 December 2026

The owner: "Guilty Gear X worked" [console, owner's word]. K-UI `c720c8237f47`, this reader (payload CRC-32 `2D7B5C46` in `launch-timing.txt`). `STREAM.TXT`, slot 76: five starts of the
sound output, none started again, none run dry, nothing dropped, 39,736 sectors of music buffered, no read errors [console, report]. **Accepted.** The same log shows the sample disc refused, as
expected. [Its own build](../cdda-ggs-build/README.md) followed.

## Not done

- No second reader of the change: two values in a table whose way of working is accepted.
- `tests/test_game_memory_fit.py --ggx` with the real program wants every earlier row's program too, and those are not here. The row was checked on the real program by `ggx_edits.py`.
- The sample disc (Taikenban) had no values in this round.

`package.py OUT KUI_RUNTIME` makes the ZIP: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).
