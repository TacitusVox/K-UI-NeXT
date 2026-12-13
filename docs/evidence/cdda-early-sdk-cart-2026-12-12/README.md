<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CART's stop at the table check: host diagnosis, 13 December 2026 (evidence)

For [`docs/cdda-early-sdk-cart-spec.md`](../../cdda-early-sdk-cart-spec.md).
Host only. Nothing here was built for a console, nothing here is a
console result, and no source file of K-UI or a reader was changed. The
prototype is a patched copy of one source file, written to a scratch
folder by `proto.py` and compiled for the host.

The console result it explains: early-SDK round 1, K-UI `daa1ec0316e1`,
CD music reader `2e92c839c1aa`; CART Flag to Flag (U) stopped twice at
page 10, detail 7 ([round 1 record](../../cdda-early-sdk-round-1-delivery.md),
"Console result, 12 December 2026").

The programs are the owner's CD-audio bundle of 20 November, read in
place in the session's scratch folder, by programs that take their paths
as arguments, with `python3 -I`. No program bytes are in this folder. The
outputs hold ids, addresses, counts, hashes, and a few words: the five
changed words of CART and of Super Speed Racing, the three changed words
inside the route's parts for each program that has them, and literal
values. The model's RAM dumps stay in scratch and are deleted after use.

Source: `c15eff66`. Reused unchanged: the F-1 study's start-up model
`../cdda-f1-study-2026-12-11/emu.c`, its lease harness `lease_at_return.c`
and its `model-base.jsonl` (each program's start-up call); the early-SDK
study's list `../cdda-early-sdk-2026-12-12/outputs/inputs.txt`.

## Programs

| File | What it does |
|---|---|
| `route_steps.c` | Includes `src/core/native_sdk_sci_route.c` whole (or the prototype's copy, with `ROUTE_C`) and runs the stage's early route step by step on a RAM dump: the words that differ from the file, `early_family()` on the file and on the live image, each live comparison with the values read, the differing words inside the route's parts, and the route's answer |
| `nesting_roles.c` | On a file (or a dump): the initializer's shape and place, the nesting handler's fingerprint, the install routine's window SHA-256 0x15A before the initializer, and how many of its nine literal loads name their roles in the reviewed shape and in syInt 1.05's |
| `run_set.py` | The model to each program's start-up call, then `route_steps` and `nesting_roles`; with "all", every program; with more builds, their answers under "alt" |
| `tally.py` | The table and counts of the 41 early-SDK programs |
| `writers.py` | The first writer (pc) of each changed word, by a watch in the model |
| `static_all.py` | `nesting_roles` on all 426 files, counted |
| `proto.py` | The spec's rule (3.1) as patched copies of `native_sdk_sci_family.inc` and `native_sdk_sci_route.c`, in scratch |
| `compare.py` | The prototype against production at every start-up call the model reaches, switch on and off |
| `rerun.sh` | Builds everything and reruns every output; says whether each equals the stored one |

Builds: "on" is the CD music reader stage's switches
(`KUI_NATIVE_SDK_SCI_STRUCTURAL`, `KUI_NATIVE_EARLY_SDK`,
`KUI_NATIVE_SCI_EARLY_LOOP`); "off" drops `KUI_NATIVE_SCI_EARLY_LOOP`.

## Outputs (`outputs/`)

| File | What it shows |
|---|---|
| `moment.txt` | CART, Super Speed Racing and Wetrix+ (U) at the start-up call; CART again after the stage's three allocator calls (lease `8C366440`, the page's payload). CART and SSR: `early_family()` −1 on the live image, 1 on the file; every live comparison passes. Wetrix+: 1 |
| `set.jsonl`, `tally.txt` | The 41: 29 reached; 10 in the nesting mode (455, 1280, 1289-1296), all refused; 19 plain, 18 admitted (Redline Racer refused: its table comes after the call) |
| `writers.txt` | Who writes each changed word: the mode routine and the install routine |
| `nesting-roles.txt` | CART, SSR, Wetrix+ (U), Monaco Grand Prix (US): CART's routine matches syInt 1.05's shape 9 of 9, Monaco's the reviewed shape 9 of 9 |
| `static-all.txt` | 426 files: 129 reviewed initializer with reviewed routine; 31 loop initializer with syInt 1.05's routine (one SHA-256); no mix |
| `all.jsonl`, `compare.txt` | 354 calls reached: the prototype changes 10 answers (−1 to 1), the same 10; switch off, none |

## Rerun

    sh docs/evidence/cdda-early-sdk-cart-2026-12-12/rerun.sh BUNDLE OUT

BUNDLE is the unpacked bundle (the folder with `library.json` and
`games/`); OUT an empty scratch folder outside the repository. About five
minutes with four jobs.
