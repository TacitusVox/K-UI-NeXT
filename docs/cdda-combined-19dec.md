# CD music: combined round of 19 December 2026

Delivered 19 December 2026, 12:58 CST:
`KUI-CD-Music-Combined-19DEC2026-1258-CST-3b9385f0698b.zip`
(6,391,667 bytes, SHA-256 `9be52d05…a07d`;
[evidence](evidence/cdda-combined-19dec/README.md)). Host checks only;
nothing in it has run on a console.

## What it is

| Part | Reader | Games | Source |
|---|---|---|---|
| Kit L fix L1 (replaces kit L `273f0f6037af`) | `retail-native-cdda-l.kui`, `c40c5bbee67a`, payload CRC 2C77BC47, word FFA00BFF | Redline Racer (J) T15002M V1.001, CRC-32 48F9DCCB | [diagnosis](cdda-kit-l-redline-diagnosis.md); `c40c5bbe`, `fa74c963`, `63c4f716`, merged `9651d4ab` |
| Trial reader V (new) | `retail-native-cdda-v.kui`, `eefb4ae97ab7`, payload CRC 7B390BDC, word FFB407FF | Viva Rock Vegas (PAL) T-45003D50 V1.002, CRC-32 148A42B9 | [spec](cdda-group-e-round-3-spec.md); `eefb4ae9`, `477cbc88`, merged `24ef64e2` |
| No build | the standard reader `78b9fec622e6` | Jet Coaster Dream (J), MagForce Racing (US) and the 17 copies of [the triage](cdda-per-game-triage.md) | already READY |

Shutokou Battle's twin start-up row is merged (`cea240a2`) and switched
off (`f38348df`); the owner pulled it from this round. K-UI refuses
Shutokou Battle (6107134, CRC-32 8001924A) with CD music On as before
[count].

K-UI `3b9385f0698b` (source `3b9385f0`): 4,034,844 bytes, SHA-256
`25f76ade…3475`, payload CRC32 DA9EA2B1. It replaces `0bc8f83d42a4`.
The kit files C, D, F, G, H, I and J stay on the card and are bound
unchanged.

## Host checks [count]

- All twelve readers rebuild at `3b9385f0` byte for byte: standard
  `78b9fec622e6`, Expendable `1ad3ccc4bb61`, CART `be05b52800ec`, kits
  C, D, F, G, H, I, J, and L1 and V equal to their built copies. The
  reader-inputs fingerprint equals `config/distribution.json`
  (`b09e5b5f…`). `check_native_test_vga.py` passes on L1 and V.
- `check_gui_lines.py` at `3b9385f0`, clean checkout: PASS.
- The K-UI: boot = runtime; the SCI2 GUI link check passes; it binds
  L1 and V and no longer names `273f0f6037af`; no twin start-up switch
  in its make log. `--verify-gui` (1,556 checks) and `make
  test-game-vga` pass.
- `trial_route.py`, all 15 trial rows with the packaged files at their
  card paths: production stops at the whole-program pin, the override
  stages each row's own reader, a wrong file is refused. Identical in
  every field to reader V's build-check run.
- `real_route_prod.sh` over the 426 with this K-UI's make log, against
  `0bc8f83d42a4`'s run: the standard reader's 426 rows equal in every
  field; the 13 kit rows C to J equal; Redline READY on L1 with the same
  record; routed READY 215 → 216, the one move Viva. Jet Coaster Dream
  (J), MagForce (US) and the 17 copies READY on the standard reader.
- Not done: any run of a reader's stage (console only); Viva's pool use
  at a race start; Virtual VMU On, saves, repeat launches. Not asked.

## The console round asked for

One launch each. CD music On, Background New (X), RAM patches Off,
Virtual VMU Off. 1 Redline Racer (J), 2 Viva Rock Vegas (PAL): a lap of
a race, and only if it resets, 2b with CD music Off and Background Off;
3 Jet Coaster Dream (J); 4 MagForce Racing (US); 5-21 the 17 copies.
No control: only Redline and Viva take a changed route, each on its
own file, and the host checks cover every other program's route,
record and reader bytes. The README has a card check (file sizes and
the report file's ID) and asks for `launch-timing.txt` first, the
refusal text of any refusal, and `STREAM.TXT` (ID `D61409D9…`).

## Console result, 19 December 2026 [console]

Files: [console-2026-12-19/](evidence/cdda-combined-19dec/console-2026-12-19/).
Every launch names K-UI `3b9385f0698b`. The report file is this
round's (ID `D61409D9…`).

| Run | Reader (launch-timing.txt) | Report | Owner's result |
|---|---|---|---|
| Viva Rock Vegas (PAL), CD music On | `retail-native-cdda-v.kui`, `eefb4ae97ab7` | launch record only | Boots. Dies after choosing a race type from the main menu. |
| Viva Rock Vegas (PAL), CD music Off, Background New | `retail-native-standalone.kui`, `5032d31d211d` | none | Dies later: after choosing a vehicle, which follows the race type. |
| Redline Racer (J) | `retail-native-cdda-l.kui`, `c40c5bbee67a` | saved | Ran with music. "Zero lag." |
| Jet Coaster Dream (J) | `retail-native-cdda.kui`, `78b9fec622e6` | saved | Ran okay. |
| MagForce Racing (US) | `retail-native-cdda.kui`, `78b9fec622e6` | saved | Ran okay. |

- The 17 copies were not run. The owner keeps them for later.
- Viva's second launch used Background New, not the README's
  Background Off. So both Background readers fail, at different
  points, and whether Viva runs with Background Off is not measured.
  How it "dies" (reset, freeze or page) is not recorded.
- The image on the card is named a prototype, "(Proto)
  (2001-09-19)". K-UI's pin (product, version, size, CRC-32 and
  SHA-256) passed, so it is the corpus program.
- The card's standalone reader is `5032d31d211d`, not `116aa23527c4`
  as the B1 map round's record assumed.

## Accepted, 19 December 2026

The owner: "Accept all three". Accepted: kit L fix L1 `c40c5bbee67a`
for Redline Racer (J); Jet Coaster Dream (J) and MagForce Racing (US)
on `78b9fec622e6`, with K-UI `3b9385f0698b`. Viva (reader V) is not
accepted. See [accepted progress](accepted-progress.md).
