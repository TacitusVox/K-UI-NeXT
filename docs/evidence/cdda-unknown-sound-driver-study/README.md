<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the sound driver AICADRV (Guilty Gear X and three other discs)

For [the study](../../cdda-unknown-sound-driver-study.md). Everything here is a host check. None of it is a console
result. The programs, the sound drivers and the discs' files are the owner's: the scripts read them in place and print
addresses, sizes, hashes, file names and counts, never their bytes.

**Second read, 25 December 2026 (UTC).** Every script ran again and gave the same answers. Four things are changed all
the same:

1. The music's place in sound memory could lie inside the driver's echo memory. `music_place.py` is new, and
   `sound_trial.py` and `sound_trial.c` use the new place.
2. The start-up model had never counted reads, so "range reads: none" in `startup_model.txt` said nothing. It counts them
   now, and with the edits there are none (`emu_additions.patch`).
3. The start-up model never emptied the list of what to draw, because it has no picture interrupt. In the winner scene
   the list ran past the end of memory after some seconds, with the edits and without. The list is emptied at each
   frame's end now, and its largest size is printed (`startup_model.sh`).
4. `ggx_record.sh` did not link on the newer source (`691b5806`). It does now, and it runs three more checks: the
   reader's own one for the serial card's interrupts, at the moment it moves in and in the running game; its gate on
   the controller library's lock (`lock_gate.c`, new); and the repository's test of B1's homes on this game.

On `691b5806` the answers of `ggx_record.sh`, `worker_room.sh`, `sound_trial.py` and `serial_family.sh` are the same.
Only the line of `record.txt` about Cleopatra Fortune's switch needs that source: `d6d839b8` does not have the switch.

`CORPUS` below is the unpacked bundle of 20 November 2026 (`games/<folder>/1ST_READ.BIN` and so on). `SCRATCH` is an
empty folder outside the repository. `TREE` is this repository with its `.deps`.

## The design, checked

| File | What it does | Rerun |
|---|---|---|
| `ggx_edits.py` | Guilty Gear X's three edits, 51 halfwords. `list` prints place and new value. With no word it checks them on the owner's program: who else reaches the edited places, both new functions run in the repository's SH-4 model, the CD tracks and memory left alone | `B2_CORPUS=CORPUS REPO_TREE=TREE python3 -B ggx_edits.py [list]` |
| `six_inputs.py` | Writes trial copies of four core files with the six-input controller layout and the memory row. Nothing in `src/` or `include/` changes | used by the next two and by `worker_room.sh` |
| `ggx_record.sh`, `ggx_record.c`, `lock_gate.c` | K-UI's own launch record for Guilty Gear X with those copies: made, replayed, and the reader's own checks on the game's memory, the serial card's interrupts among them. Then the reader's gate on the controller library's lock, and the repository's test of B1's homes (`tests/test_vmu_native_b1_arena_route.c`) on this record | `ggx_record.sh TREE CORPUS/games/524-T-2402M-GUILTY-GEAR-X/1ST_READ.BIN SCRATCH [RAM16M [INSTALL16M]]` |
| `startup_model.sh`, `emu_additions.patch` | The game's own start-up in the repository's start-up model, as it is and with the edits, and seven scenes with the edits: every read and write of the CPU's in the reader's new home, from the borrowed call on, and how full the list of what to draw gets. It also saves the memory for `ggx_record.sh`: `ram.bin` (`RAM16M`) and `ram_install.bin` (`INSTALL16M`) | `startup_model.sh CORPUS SCRATCH` |
| `pool_model.py` | Runs a game's own AICADRV on an ARM model (needs the Python package `unicorn`), takes channels 62 and 63 out of its list in two ways, and tries to get them back: 60,000 random sounds, 12,800 random commands | `python3 -B pool_model.py AICADRV.BIN store` or `lock` |
| `music_place.py` | Where the music may lie in Guilty Gear X's sound memory: the sound packs that are loaded together, scene by scene, the echo memory for each size a pack can ask for, and every access of the game's own driver up there (needs `unicorn`; about ten seconds) | `B2_CORPUS=CORPUS python3 -B music_place.py` |
| `sound_trial.py`, `sound_trial.c` | The reader's own sound output with the new driver form (trial copy), over the memory that the game's own driver left in that model. Any store outside the music's place or to another channel stops it | `python3 -B sound_trial.py run TREE AICADRV.BIN SCRATCH` |
| `worker_room.sh` | The reader's resident worker alone, compiled and linked with and without this study's changes: the bytes left | `worker_room.sh TREE 1ST_READ.BIN SCRATCH` |
| `play2_toc.sh`, `play2_toc.c` | The reader's own player with Guilty Gear X's track table and its own play requests, with and without the upper byte | `play2_toc.sh CORPUS SCRATCH` |

## Reading the programs

| File | What it does | Rerun |
|---|---|---|
| `prog.py` | Shared: opens one of the four programs (`ggx`, `ggs` the sample, `wsh` What's Shenmue, `idj` Idol Janshi) | — |
| `calls.py` | Every call of a function, with the constants passed to it | `B2_CORPUS=CORPUS python3 -B calls.py ggx 8c0c541c` |
| `reach.py` | Which functions can be reached by direct calls from a place | `... reach.py ggx 8c025ec2 8c064cf8-8c064eb2` |
| `top_words.py` | Every constant that names an address in a range | `... top_words.py ggx 0CE39000 0D000000` |
| `loadends.py` | Every file load of Guilty Gear X with a fixed place, and where it ends | `... loadends.py` |
| `serial_family.sh` | Whether K-UI's stand-alone reader would take a program (it asks for the SDK's serial-card interrupts only) | `serial_family.sh TREE SCRATCH PROGRAM...` |

## Outputs

`outputs/` holds what the scripts printed on 24 and 25 December 2026:

- `model_ggx_store.txt`, `model_ggx_lock.txt`, `model_wsh_store.txt`, `model_wsh_lock.txt`: `pool_model.py` on Guilty
  Gear X's driver (the sample carries the same file) and on What's Shenmue's.
- `record.txt`: `ggx_record.sh` on `563846e0` (the files it uses are those of `691b5806`), with the memory that
  `startup_model.sh` saved.
- `startup_model.txt`: `startup_model.sh`.
- `edits.txt` (`ggx_edits.py`), `loadends.txt`, `music_place.txt`, `serial_family.txt` (the discs' names added by hand),
  `sound_trial.txt`, `worker_room.txt`, `play2_toc.txt`: the scripts of the same names.

The first line of `worker_room.txt`, 1,856 bytes free, is the figure the
[readers' record](../cdda-run-build/results/room15.txt) gives for the everyday reader's recipe.
