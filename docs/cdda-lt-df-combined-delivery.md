# Looney Tunes fix L1 and Deep Fighter fix A in one ZIP, delivery

Delivered 19 December 2026, 23:14 CST, at the owner's request ("I
haven't tested Looney Tunes nor Deep Fighter. Package them together?"):
`KUI-Looney-Tunes-and-Deep-Fighter-Fixes-19DEC2026-2314-CST-8132389774cc-08d46058a9ed-2397bf1951ca.zip`
(6,255,358 bytes, SHA-256
`115963bdf56c4d19b096e873a2e91fcd2ec5cb8f5aeeea8bbbf3510a472d3c13`).
It replaces the two ZIPs for testing; they stay as delivered:
[cdda-looney-tunes-l1-delivery.md](cdda-looney-tunes-l1-delivery.md),
[cdda-deep-fighter-fix-a-delivery.md](cdda-deep-fighter-fix-a-delivery.md).
Evidence: [evidence/cdda-lt-df-combined-2026-12-19/](evidence/cdda-lt-df-combined-2026-12-19/package.py)
(`package.py`, the README template, the package README, inventory and
sums). Nothing was rebuilt. Host checks only; nothing has run on a
console.

## What it is

| Path | Build | Bytes | Payload CRC | From |
|---|---|---:|---|---|
| `KUI/boot.kui`, `KUI/runtime.kui` (identical) | K-UI `8132389774cc` | 4,038,952 | `798849CA` | the Looney Tunes ZIP |
| `KUI/apps/games/retail-native-cdda-s.kui` | reader S `08d46058a9ed` | 380,164 | `8EA2F36E` | the Looney Tunes ZIP |
| `KUI/SURVEY/STREAM.TXT` | — | 154,112 | — | the Looney Tunes ZIP, ID `7A3CB3394F9C096D9893920F937CBE38` |
| `KUI/apps/games/retail-native-standalone.kui` | `2397bf1951ca` | 72,884 | `26862E0F` | the Deep Fighter ZIP |
| `RESTORE/KUI/apps/games/retail-native-standalone.kui` | `5032d31d211d` | 72,848 | `C3E5A00E` | the Deep Fighter ZIP; not for copying now |

- **Checks** [count: package.py]: each source ZIP's SHA-256 matches its
  delivery record; every file matches its source ZIP's INVENTORY.json
  and SHA256SUMS.txt, and the copies kept in the two build evidence
  folders; `boot.kui` = `runtime.kui`; the RESTORE copy equals
  `resources/distribution/apps/games/retail-native-standalone.kui`.
  After packing: every sum checks, and `tools/runtime_package.py verify`
  names the builds and CRCs above.
- **Admission** [count, earlier]: K-UI `8132389774cc` admits the
  standalone `2397bf1951ca` with the installed file's answers (Deep
  Fighter build check H10).
- **The card ran K-UI `cc6766ddcea1`** on 19 December evening (every
  record in the owner's late launch-timing.txt), so this ZIP brings
  K-UI `8132389774cc` to the card for the first time.

## The run

New (X), RAM patches Off, Virtual VMU Off; cold boot before each.
- **T1** Looney Tunes Space Race (EU) T15108D V1.001, `BDDED551`, CD
  music On: `MEMORY FIT: T15108D`, a title with music, one or two races.
- **T2** Deep Fighter disc 1 (E) T17704D 05 V1.002, `A0CB8AAD`, CD music
  Off: no RET page; into the first mission if possible.
- **C1** Speed Devils (US) T17702N V1.004, `5CC79176`, CD music Off: the
  one control, for the standalone reader's moved resident layout.
  Reader S needs none (host checks cover every other program's route).

Bring back `launch-timing.txt` first, then `STREAM.TXT`, a line per
game, refusal text and diagnostics.txt if refused, a photo of any page.

## Not established

- Anything on a console; the yields are those of the two delivery
  records.
