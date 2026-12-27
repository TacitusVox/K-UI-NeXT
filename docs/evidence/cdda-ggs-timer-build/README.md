<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Guilty Gear X, sample disc (Japan, Taikenban): the reader with its spare timer

27 December 2026 (UTC). Asked for by the owner ("Build Guilty Gear X Tasikenban fix") after [the study of the gaps](../cdda-ggs-gap-study/README.md).
**Checked on a PC, not run on a console.** Product `6107937` V1.001, `1ST_READ.BIN` CRC-32 `3D6E0E02`.
Tags: [program] read in the disc's own program, [code] the reader's source, [count] a run on a PC, [console].

## What changes

- The last reader, `ed9fb52cc180`, plays the disc with music, with nine short gaps in 205 s [console]. It ran without a spare timer, although timers 1 and 2 were free: this game's library writes **zero**
  into their entries of the interrupt table, and the reader took only the SDK's default for "nobody's" [program, code].
- **Now an entry of zero counts as nobody's too,** and the zero is put back when the timer goes back. Everything else in the rule stays: a running timer, one with its interrupt or a priority set,
  or one with another handler is still the game's, and the timer is let go as soon as the game touches it.
- On this disc that gives **timer 1**. Timer 2 stays the game's: its interrupt bit is set there [console, the last report].
- A lost byte then stops the card for 2.62 ms instead of up to 16.7 ms [code].
- **That this ends the gaps is likely, not proven** [inference, model]. The study says what its model does not match.

The change is one condition in `timer_choose` (`src/loader/toy_wire_stream.c`), behind `TOY_WIRE_TIMER_ZERO=1`, which only this recipe sets. The full game's accepted reader stays as it is.

| Commit | What |
|---|---|
| `6976b92e` | The rule and its host scenarios |
| `419e4b76` | The recipe; the reader's build ID |
| `7878731a` | K-UI takes the new file |
| `280b03a9` | The reader-inputs record; K-UI's build ID |

Reader `419e4b7611b9`: 377,744 bytes, payload 377,680, CRC-32 `92F8DE6F`, `KUI/apps/games/retail-native-cdda-ggs.kui`. It is as large as the last one, and its place in memory is the same. Only the part that holds the card stream
has new code (`native-ra-aux.bin`); the other parts differ in the build ID alone [count]. **K-UI `280b03a9201e`: 4,119,836 bytes,** as large as `9c5b7a5da889`.

## Checks on a PC

- **The rule** ([run](results/tests.txt)): with both entries zero and timer 2's interrupt bit set, as this disc leaves them, timer 1 is taken and at the end the table, the priorities and all timer registers are as before.
  If the library sets its table up again, the timer is let go and may be taken again; if a real handler comes in, it is let go for good and the handler stays. Without the switch no timer is taken and nothing is written.
- **The tests notice defects** ([list](results/mutations.txt)): 116 deliberate ones in the rule, three of them in the new condition. 115 are caught. The other changes a line this recipe does not compile, and was missed before this change too.
- The last recipe still builds `ed9fb52cc180` to its delivered bytes with the new source.
- **Every other reader keeps its bytes:** the CD music and stand-alone readers, 51 besides this one ([list](results/other-readers.txt)) and the [24 Windows CE readers](results/windows-ce.txt). The two lines that say DIFFERENT are the first recipe of each
  Guilty Gear X disc, which its fix replaced.
- **Every other disc takes the file it took before** ([lines](results/trial-routes.txt)); only this disc's line changed.
- The launch record on the real program ([record](results/record.txt)), [K-UI's and the reader's own replay](results/arena-route.txt), [K-UI's launch check](results/route.txt).
- VGA, memory-fit, TV, native-witness, refusal-text, arena, game-stack and switch tests ([lines](results/tests.txt)); `check_gui_lines.py --commit 280b03a9201e` ([K-UI](results/kui.txt)).

## The console round

One launch, no control: no other disc's reader or route changes. Three fights or more, then the report while music plays.

| The report shows | It means |
|---|---|
| Streams begun with timer 1, buffer never dry | Fixed. Accept the disc |
| Streams begun with timer 1, buffer still dry | The timer was not the cause, or not the only one. A new study |
| No stream with a timer | The entry holds something else in a fight. The report's timer row says what was found |

## Result, 27 December 2026

The owner: "Taikenban fix worked" [console, owner's word]. K-UI `280b03a9201e`, this reader (payload CRC-32 `92F8DE6F` in `launch-timing.txt`). The report
([slot 80](console-2026-12-27/STREAM-slot-080-taikenban.txt)) says the same, beside the run with the gaps ([slot 78](../cdda-ggs-guard-build/console-2026-12-27/STREAM-slot-078-taikenban.txt)):

| | This reader | Before (`ed9fb52cc180`) |
|---|---:|---:|
| Music taken from the card | 229.9 s | 204.7 s |
| **Times the music buffer ran dry** | **0** | **9** |
| Streams begun with timer 1; without a timer | 680; 0 | 0; 1,053 |
| Blocks read again | 630 (2.7 a second) | 1,025 (5.0 a second) |
| Channels taken, keys dropped | 0 | 0 |

It is the first row of the table above: **fixed, the disc is accepted.** Timer 1 works in this game, in every stream of the run.

## Not done

- No second reader of this change; the study asked for none.
- No fight was run in the model: its files are not here.

`package.py OUT KUI_RUNTIME` makes the ZIP: [its README](package-README.txt), [inventory](package-INVENTORY.json), [sums](package-SHA256SUMS.txt).
