<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Evidence: the B1 lease-home study (host only)

For [the study](../../cdda-b1-lease-home-study.md), 19 December 2026.

- **Host only.** Nothing here was built for delivery. Nothing was run on a
  console.
- **No game bytes.** The owner's programs were read in place, with
  `python3 -I` or the two C harnesses below. The outputs hold ids, sizes,
  hashes, addresses, flags and family numbers only.
- **The source** is commit `c70cc7c6`. The branch head later moved to
  `72958d67`. Between them only the Shutokou trial's twin start-up row
  (off), Viva's row V, kit L's fix L1 and a helper changed. None of them
  reaches these programs: `outputs/route-vs-installed.txt` shows the 13
  routes equal, field by field, to the installed K-UI `3b9385f0698b`'s own
  run.

## Inputs

| Input | What | SHA-256 |
|---|---|---|
| K-UI make log (switches only; not stored) | The K-UI build `63c4f716333c` at `c70cc7c6`, for per-object switches | `3021d1bd3991e3f4af74255ee5fa5dbac161f957f31c29b23ff8c0209a4fc281` |
| `../cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui` | The standard CD music reader | `3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4` |
| `../cdda-combined-19dec/outputs/sdk/std-426.jsonl` at commit `5a1f8257` | The installed K-UI `3b9385f0698b`'s own route rows | `fbb6d1ca4aec8796858e7d115f824cd80433b76c07e6a0b9edc192a49118a433` |
| `../cd-audio-corpus-2026-11-20/games.json` | The corpus record | `61b58177ff2ed6c94e4b55c7abf9db795b0399d1b44784d34681c3542dfe3617` |
| `../cd-audio-corpus-2026-11-20/gates.json` | The corpus gates | `c95ab057dc7ae03c42f7bef5e4b5be651a6e960567e405c4c094096e0e0ad45d` |
| The owner's bundle `library.json` (not stored) | Where each program is | `bddfc05aacb709a2926023450556c4e66c386fdbac675d409802260f130e78eb` |
| `../cdda-coverage-plan-2026-12-04/coverage.py` | Groups and families | `735d86abbfad3fdd7793d0be472e3a392901c6a42fa35a943e405116dfcec8f4` |
| `../cdda-b2-study-2026-12-05/corpus.py` | The corpus table | `0efdb4aa8e66e372a47b77fe7f8be7d28d968121400fd614197add3784e0e16d` |
| `../cdda-cl-batch2-failure/real_route_prod.sh` | K-UI's SDK check with per-object switches | `639bdfa3abe0f4d9b0bb10b8c651e4236af90e8043123fb2fae48dd9abcceada` |
| `../cdda-cl-batch2-failure/make_real_route.py` | Its fixture maker | `35da27ae775eba97ca14a72acfae7ab5f25a55bd1231544ea44baca5b55f46a0` |
| `../cdda-group-e-round-3/build_gates.sh` | The gate build this study's `b1_exits` copies | `f1f625913ede327c743c983c48bccb78a9aadadc99383d86930691f4586f38dc` |
| `../cdda-speed-devils-ram-map/admission.py` | The 7 December admission harness (tried; see below) | `78b12427c15de3c86646ccd707327daff34e8fe5130417ea4f947b729e543b75` |
| `../cdda-speed-devils-ram-map/retail-native-standalone-51494846b661.kui` | The RAM-map build | `1023d060f6e7de929b5aa74c97f84329c400a9fc12a66a2e3f611025a4d2b847` |

The programs (read in place; never copied):

| Corpus id | Disc | Bytes | CRC-32 | SHA-256 |
|---|---|---:|---|---|
| 226 | Deep Fighter (E) T17704D 05 | 1,855,868 | `A0CB8AAD` | `6df88948f8a95e79c1d62be816bd68e7289588afd74309943f1d61731b5e6193` |
| 228 | Deep Fighter (E) T17704D 09 | 1,856,700 | `6244609A` | `36e8b89de0a01bbb27e24b333a4e2e23ff5cc3fdea43183d0e22d2f440529953` |
| 230 | Deep Fighter (E) T17704D 18 | 1,855,868 | `2C76F727` | `2081464dda70a3a1c28170bf82fdae9a0895e74bc528e7812dccce6ba6222641` |
| 232 | Deep Fighter (U) T17705N | 1,856,380 | `B30FAF5A` | `c97ac5a5b6d1c2eaff761cde9e7353b6e9f6d2853ec8660b6ea0f31c4dc647c3` |
| 239 | Virtual-On Oratorio Tangram (J) HDR-0040 | 2,346,028 | `BB79F8CE` | `a56c601e5316e87f7a0a5cbeb175e87e446d80646629a6ef6919828c6b80cf2e` |
| 449 | Fire Pro Wrestling D (J) T18805M | 1,653,248 | `BA71A856` | `d55fa6574cef56cea4c311ab234c3abb53a055766e349292effd12727e704bbf` |
| 1147 | Shutokou Battle (J) T30801M | 1,071,264 | `7B126775` | `a186d82fad793514080a330cbda410b121f1340fc339bece76248421d1bc6989` |
| 1314 | Test Drive V-Rally (U) T15110N | 2,401,060 | `4F65A454` | `7b65eb9067046e2e6c32011c7564af430de2990b1a00dada0c252597a1fb2bad` |
| 1322 | Tokyo Highway Challenge (E) T40201D 50 | 1,066,976 | `B74B25AB` | `266941a427f5e26adf707fba34df9a770d878dfcfeffdb2a0a73cc03b4e49866` |
| 1324 | Tokyo Xtreme Racer (U) T40202N | 1,066,880 | `F129E73B` | `f549b4abce1d7144a882fe241db4effb705e6602d237d92c0dee9a2d7a22a117` |
| 1358 | TrickStyle (E) T-8101D-50 | 1,100,316 | `D5AAE6AC` | `eac8a94180d84261b9220772de7e4190440eb368f0c3ff9a1138ed75f37a3934` |
| 1359 | TrickStyle (U) T-8102N | 1,096,412 | `F62E4CAC` | `15f1577f476cef602d1572ad5e6578372b576290cd52ec0a605b9f737336cf36` |
| 1393 | V-Rally 2 Expert Edition (E) T15105D 50 | 2,399,460 | `9AD00B70` | `493d1e7521ab33e5faf00c9e001a1f08159103e85088770ff4efb8747e72a06c` |
| RS | Rogue Spear (EU) T45002D-05, `RELEASE.BIN` | 3,215,524 | `CDA7D79C` | `d9211e593ed376aa9f655b22069fffdeb884e29223afba2e0180bd07e881121d` |
| RS | Rogue Spear (EU), launcher `1ST_READ.BIN` | 169,120 | `6FD4BAEC` | `0854775733e5b0e5824c382291d8e34c1abf95c6cda482fc2594d1897ee322cc` |

## Files

| File | What it does |
|---|---|
| `run.sh` | Everything below, as run |
| `memory_facts.py` | Per program: image extent, crt0, the stack guard fill, the largest section bound (the BSS end), the hardware-init routine found by its shape, the borrowed call with K-UI's rules (one consumer, no word holding the literal's address), RAM-end computations, a block-heap initializer by shape, and MOV.L loads of 4 KiB-aligned RAM addresses above the BSS end |
| `heapinit_cmp.py` | The block-heap initializers `memory_facts.py` found (Deep Fighter, TrickStyle), each read to its RTS and compared instruction by instruction with Deep Fighter 226's, PC-relative fields masked |
| `rs_heap.py` | Rogue Spear's `RELEASE.BIN`: its heap cells, heap init, `sbrk` and low-memory handler, with the places that load them |
| `sci_family.c` | K-UI's `kui_native_sdk_sci_family_find`, the standalone fallback's condition, on each program |
| `b1_exits.c` | K-UI's resolution steps for an arena record: the extent, the driver, the layout (with the rules), and the exit passes with the submit window alone, first without and then with the rule bits |
| `start_paths.py` | How each program reaches the routine that holds its borrowed call, three levels up, and the loads of the soft-reset mask `0x0606`. Level 1 is an exact count. A routine's start is a heuristic (see its docstring) |
| `compare_route.py` | This study's route rows against another run's, every field |
| `outputs/prod-std-b1.jsonl`, `outputs/route-b1.tsv` | K-UI's production answer with the standard reader, first and repeat launch |
| `outputs/route-vs-installed.txt` | The same rows against the installed K-UI's own run |
| `outputs/memory-facts.txt` | `memory_facts.py` on the 13 and Rogue Spear's two programs |
| `outputs/heapinit-cmp.txt` | `heapinit_cmp.py` |
| `outputs/rs-heap.txt` | `rs_heap.py` |
| `outputs/sci-family.tsv` | `sci_family` |
| `outputs/arena-exits.jsonl` | `b1_exits`, rule bits `0x37ff` |
| `outputs/start-paths.txt` | `start_paths.py` (Virtual-On's second site is `239-site2`) |
| `outputs/admission-attempt.txt` | The admission harness's failure against today's K-UI, and why |

## Results [count]

- **The list is right.** With the standard reader, first and repeat launch
  agree for all 13. Three are "SDK pool 448 KiB cannot spare the 284 KiB
  lease" (1147, 1322, 1324). Virtual-On is "exit rule family 18 | layout
  rule D1 | SDK pool 63 KiB cannot spare the 284 KiB lease". The other
  nine are "SDK not recognized; the stage would stop". All 13 equal the
  installed K-UI's run in every field.
- **Every program has a borrowed hardware-init call** that passes K-UI's
  borrowed-call rules: MOV.L/JSR/NOP, one consumer of its literal, no word
  holding the literal's address. No BRA or BSR reaches the target either
  (a count of this study's; K-UI does not check it).
  Virtual-On has two such sites. Rogue Spear's `RELEASE.BIN` has one.
- **The arena's exits, with the submit window alone:** the first pass
  holds for 11 (family 7 for the Tokyo Xtreme Racer family, TrickStyle
  and Deep Fighter; family 4 for the two V-Rallys). Virtual-On (family 18)
  and Fire Pro Wrestling D (family 13) hold only with the rule bits, each
  with layout rule D1. So does Rogue Spear's `RELEASE.BIN` (family 20).
- **The block-heap initializers** of the four Deep Fighters and both
  TrickStyles are the same 28 instructions, with no call and no loop. Read
  in 226, it stores the heap's aligned start and first block in two cells
  and writes one 16-byte header at the start, nothing at the end.
- **The standalone fallback's condition** (the SDK SCI family) holds for
  all 13 and both Rogue Spear programs.
- **Start-up paths.** In the Tokyo Xtreme Racer family, `main` reaches the
  start-up routine twice: at its start and on a restart path (with a BRA
  onto that call). Virtual-On's library site lies on the crt0 path. Its
  other site's routine is reached only from a disc and file library.
  TrickStyle (U) and Rogue Spear reach the routine from two places each.

## Limits

- One static reading of each program. No program was run.
- `start_paths.py`'s routine starts are a heuristic. Its trees past level
  1 are reliable for the Tokyo Xtreme Racer family (checked by reading
  1147) and for Virtual-On's crt0 path. Its Deep Fighter and TrickStyle
  (E) "self-calls" are artifacts of that heuristic.
- `memory_facts.py` missed Virtual-On's stack guard fill: its crt0 has
  another shape. A direct reading shows the same fill, `8C00C000`–`8C00F400`
  with the boot stack at `8C00F400`.
- **Admission of the RAM-map build by today's K-UI is not established.**
  The 7 December harness no longer links against K-UI `0bc8f83d42a4` or
  later (`outputs/admission-attempt.txt`). Fixing it is the RAM-map
  round's step 0.
- **The CD music Off route** of these programs comes from reading
  `games_native_cache.inc`, not from a harness run. The harnesses here
  model only the SDK check, not the track map or the module choice.

## How it was run

```
B2_CORPUS=<the owner's unpacked bundle> RS=<the folder with Rogue Spear's RELEASE.BIN and 1ST_READ.BIN> \
TREE=<a clean worktree at c70cc7c6> ML=<that K-UI build's make log> \
STD=../cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui OUT=outputs \
INSTALLED=<std-426.jsonl from commit 5a1f8257> bash run.sh
```

The stored outputs come from one full run of `run.sh`. The outputs of the
earlier steps matched it byte for byte; only `start-paths.txt` had come
in another order from an earlier manual run. `outputs/heapinit-cmp.txt`
was added afterwards, by step 2b run alone on the same inputs.
`SHA256SUMS` covers every file here except itself.
