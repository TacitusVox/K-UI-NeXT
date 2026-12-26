# Speed Devils (Europe): the stop with code 46

26 December 2026. A diagnosis only: nothing is built or changed. Game: T17702D 50, `1ST_READ.BIN` CRC-32 `18EB83DA`, reader
`4f931ddd3515`, from [round 2](cdda-fixes-delivery.md). The program was read in place; none of it is in the repository.

## In short

- **The likely cause, reproduced on the PC:** at a mode change the game switches its controller driver off and then on again. Its once-a-frame controller
  routine stays registered in between. If a frame lands there, the game asks for the controllers with the bus off. The reader
  has a rule for that, but only for another version of Sega's controller driver, so it stops.
- **It is a matter of timing, not of the PAL disc.** The US and Japanese discs have the same driver code
  ([compared in December](cdda-d1-s-delivery.md)), so they can stop the same way. They did not in round 2.
- **A fix is proposed below.** A throwaway trial of it got past the stop in the model.
- **The slow loading** is not explained by this. It still has only a lead.

## The page

FAULT CODE `00000046`, RESULT 0, FRAME PR `8C0F81C6`.

- The FRAME row is the last request that *completed*. `8C0F81C6` is the return from the driver's ordinary completion call at
  `8C0F81C2`, the place of `8C0F7D62` in the US program [program]. So that request was fine and the next one stopped.
- Code 46 with RESULT 0 is a refusal in `controller_suspended` (`src/loader/vmu_native_controller_shutdown.inc`), which runs
  when a request arrives with the controller DMA switched off (`A05F6C14` = 0) [code]. AT, VALUE and EXPECT are left from
  earlier checks and say nothing about this one.

## What happens [program, model]

1. The shutdown (`8C0F8324`) masks interrupts, removes four handlers, calls the driver's exit (`8C109D40`), which switches the
   DMA off, and gives the interrupts back.
2. The per-frame handler (`8C0F7B58`) is not among the four.
3. The restart (`8C0F7E38`) comes later, from the game's system start.
4. A frame between 1 and 3 runs the handler, and the driver starts a request with the DMA off. On the console such a start does
   nothing [code: the reader's own note on the other driver; not measured for this one].

`controller_shutdown_source` accepts only driver family 1. Speed Devils' is family 2, so the reader refuses.

[December's fix S](cdda-d1-spec-s-h1.md) covers a transfer still open when the driver starts *again*. Its spec named this other
case, a frame in between, and left it out as not seen. This is it.

## The model

[`model.py`](evidence/cdda-speed-devils-pal-stop/model.py) runs the disc's own driver, shutdown and restart against the reader's
C code on the PC. The outputs are beside it.

| Sequence | Reader as it is | Trial: this driver's shutdown accepted |
|---|---|---|
| 8 ordinary frames | plays | the same |
| Shutdown, restart, no frame between | plays | the same |
| Nothing open, shutdown, 2 frames, restart | **stops, code 46, RESULT 0: the console's page** | plays on |
| Transfer open, shutdown, 2 frames, restart | stops, code 47, RESULT `20020` | plays on |
| Five mode changes with frames between | stops, code 46 | plays on |

Fix S on or off makes no difference to any row.

**What this does not show:** that the console's frame landed there (the page is the same, but three other places in the reader
can give code 46 with RESULT 0, and none was reproduced);
how often it does; and the delivered reader's exact build, since the model uses the test's build of the same code.

## Proposed fix

Teach `controller_shutdown_source` this driver's exit routine, so the rule that already exists applies to it.

- The exit starts at the same distance from the consumer (`0xA2`) and uses the same constants. Only its instructions differ.
  The reader must check them all, as it does for family 1. The trial skipped that check.
- It changes only requests and completions that stop with a page today.
- It goes behind a switch, in the reader file for Speed Devils (`4f931ddd3515`'s recipe). The other readers keep their bytes.
- **Open: room.** The check needs a table of about 165 bytes and a little code. This reader's free room was not measured.
- One console run of the European disc. No control: a rebuilt file for these rows can be compared on the PC.

## The slow loading (US and Japan)

- In round 2 none of the 134 (US) and 181 (Japan) streams had the reader's helper timer. The game's program uses both spare
  timers itself, and the reader leaves a timer the game uses alone.
- That this makes the loading slow is an [inference]: nothing times a load, and it is not known whether loading is as slow with
  CD music Off. That one answer decides whether the music is the cause.
