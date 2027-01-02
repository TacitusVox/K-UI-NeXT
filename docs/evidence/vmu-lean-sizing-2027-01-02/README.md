<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: sizing build of the lean virtual VMU module (2 January 2027)

Step 0 of [the study](../../vmu-reservation-study.md), section 8. **A sizing
prototype, not a reader.** It is linked alone, into a scratch folder. It is
in no K-UI module, no recipe uses it, and it has never run on a console. It
sits under `docs/` so that the accepted readers' inputs do not change.

Written from K-UI's own code (`vmu_emulation.c` used unchanged; `vmu_store.c`,
`vmu_durable.c`, `vmu_backing.c`, `sd_reader.c` and `sci_sd_storage.c` as the
rules to follow). DreamShell's source was not opened.

| Path | What |
| --- | --- |
| `src/lean_list.c` | reads the game's request list in place: re-addresses the card's requests before the chip starts, restores them and writes the answers after it has finished |
| `src/lean_card.c` | the save journal's resident half: same on-card format and write order as `vmu_store.c` |
| `src/lean_sd.c` | one SD command path for identity, sector read and sector write |
| `src/lean_trap.c`, `src/lean_trap_entry.S` | a draft of the debug-unit trigger, **for its size only** |
| `tests/test_lean.c` | host test: authored request lists, a byte-level SD card model, power cuts. After each cut the accepted `vmu_store.c` opens the card |
| `outputs/sizes.txt` | all variants |
| `outputs/safe-objects-and-stack.txt` | where the safe variant's bytes go, and stack frames |
| `outputs/host-test.txt` | the test's results, and that it fails with the journal or the identity check removed |

Build and test (pinned `sh-elf` GCC 15.2.0 on the path; repository at
`3d171419`, whose sources are Main `ca2ea46b1c4a`):

```
make BUILD=<scratch> all
make BUILD=<scratch> test
```

Limits:

- Host tests are not console results. The SD model is authored.
- The loan of the SD bus and the stop page are the reader's own code and are
  not counted here.
- The module moves every byte one at a time. Today's worker reads sectors by
  block transfer. Card reads would be slower; by how much is not measured.
- The trigger draft was compiled, not tested. It takes any store for the write
  of the list's address. The console-test spec, section 3, says why that is
  not good enough; the real one will be larger than its 284 bytes.
