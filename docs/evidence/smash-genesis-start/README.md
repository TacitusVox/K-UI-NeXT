# Genesis start of Sega Smash Pack

For [the spec](../../smash-genesis-start-spec.md). The new start has not run on
a console yet.

## Delivered

`KUI-Smash-Pack-02JAN2027-0022-CST-deb300738a2a.zip`, 13,339,503 bytes, SHA-256
`407f9b4bcf98bc0ed304a301e584bd8c5488ea024fffd73cb6e08017de84d088`
([inventory](INVENTORY.json)). K-UI `deb300738a2a`: 4,038,076 bytes, before
(`6c99cbb0ce0a`) 4,153,528.

| File | Source | Bytes | SHA-256 |
|---|---|---:|---|
| `retail-smash-menu.kui` | `f4b07b5e` | 101,112 | `cefb01b137aa0b8acd9b8eafd7a1f421d72fc819c0791dcbbbedf55d219c58e6` |
| `retail-smash-native-menu.kui` | `f4b07b5e` | 75,196 | `941d23f91ebe84561df4e808ec407819cb2a197bf86eaf906b59729790c698b6` |
| `retail-smash-vc2.kui` | helper `687e542b` | 148,784 | `7742280f651af5b9ae3139f84295de3d2dbe6fef3145e21144beedaa675dc632` |
| `retail-smash-swirl.kui` | helper `687e542b` | 139,436 | `e925f927eddf46268daae792e9033370fc1931dbdb7bb4406930d38ff637dafe` |

## Checks on the PC

- `tests/test_smash_genesis_start.py`: the linked modules run on a model of the
  processor with the disc's own files. Three games start; memory and registers
  are as GINXFER leaves them but for the words of the spec. 515 blocks of the
  save card read and one written per start. Saves, 20 power cuts, the game's
  file, and the way back to the menu's module pass.
- `make -f Makefile.smash-genesis-tests host`: 4,104 power cuts, every one
  leaves the old or the new block; 21.4 million checks.
- `tests/test_smash_collection_end_to_end.py` on the six delivered files, and
  `tests/test_smash_packaged_admission.py`.
- `tests/test_stage_distribution.py`: 12 of 13. The one that fails asks for the
  CD music readers r2r and hs in the release files; they wait for their own
  console test.

## The start before: numbers from the console

Source: Mike's `smash-native-phases.txt`, 1 January 2027, Sonic, module set
`cc81e63ca4d2` (the start before the revamp). Milliseconds.

| Part | ms |
|---|---:|
| First engine callback to after GINXFER | 5829 |
| Capsule gate | 25 |
| Capsule from the card (about 270 KB, 632 KB/s) | 427 |
| Proof | 61 |
| Prefix verification | 1701 |
| Card start | 10 |
| Allocation epoch | 3 |
| Recovery, first image | 252 |
| Checkpoint | 13 |
| Image, final identity | 252 |
| Emulator restore | 72 |
| Base relay proof | 253 |
| Library and allocator proof | 1263 |
| Hooks | 5 |
| Emulator start-up, allocator | 903 |
| Worker allocation | 28 |
| Arm | 7 |
| Total | 11418 |

Child to worker: 5073 ms. Not in the file: the time before the emulator's
first byte, and the game's own file.

## Console, 2 January 2027, K-UI deb300738a2a

Owner: everything worked and loaded more quickly, the virtual card worked. Only
Virtua Cop 2's CD music was not heard ([cause](../smash-vc2-music/README.md)).
