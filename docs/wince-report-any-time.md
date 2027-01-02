# A report from a Windows CE game that stopped (`KUI_CE_REPORT_TICK`)

A test switch, 0 by default, on top of `KUI_CE_REPORT_SAVE`. Console result: PASS in Resident Evil 2 (1 January 2027,
reader `5b054bec2fa4`): the report was saved from a stuttering film
(`docs/evidence/wince-movie-freezes/console-2027-01-01/`). Saved again by reader `6cbe941db366` the same
day. Not yet tried in a game that stopped altogether.

## Why Resident Evil 2 saved nothing

Both triggers with A, B, X and Y were looked for only by the music's worker thread. That thread starts with the game's
first CD music command, and Resident Evil 2 gives none before or during its intro. A+B+X+Y+Start is the game's own
reset and is acted on only after the film. In KISS Psycho Circus (US) everything had stopped: no thread ran, and the
controller's last answer in memory no longer changed.

## The change (`src/loader/armada_ce_report_tick.inc`, controller only)

- **The timer.** Windows CE calls each interrupt's handler from its table (KData+0x404). At the reader's first bus
  visit with that table in use, the entry of the timer (INTEVT 0x400, every millisecond) leads to the look first and
  then to the handler it held. It runs on a stack of its own, with exceptions blocked, on P1 and P2 addresses only.
  While Windows CE takes its timer interrupt, the report can be saved.
- **The controller.** A live game's own answers are read, as before. Signs of a live game: the Maple list or its start
  flag changes, the answer changes, or the last byte of the answer (the second stick's place, always 80), which the
  look changes by one after a quiet second, is put back by the next answer. With none of them for two and a half
  seconds the console asks port A itself, every 50 ms, and puts the bus's registers back.
- **The rows**, added to the saved text only:
  - `K`: PC and SR when the game ended, the current process and thread, free pages then, the fewest seen, all pages,
    the milliseconds.
  - `I`: the PC every quarter of a second, the last eight, newest first.
  - `T`: each thread, the game's first: process, state word, PC (0: waiting inside Windows CE), then up to three
    places in the program it returns to, innermost first. They come from its stack, so an old one can be among them.
  - `L`: each library loaded from the disc: base, and its name's first eight letters.

In the emulator (Flycast, Tomb Raider Chronicles and Championship Surfer, the report code alone linked in) the
report was composed from a running game 3.0 s after the hold began, and 4.6 s after it with the game's own controller
polling cut off. The card write was not part of that check.

It cannot help when Windows CE no longer takes interrupts, or before the reader's first visit under Windows CE.

`make test-wince-report-save`; `tools/check_retail_stack.py` bounds the stack.

In Resident Evil 2's own program in the emulator the look alone changes nothing in a film: the same pictures at the same
times, and it never asked the controller itself (`docs/evidence/wince-movie-freezes/emulator/`).
