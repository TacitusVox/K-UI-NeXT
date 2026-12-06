# Option B study: evidence

For [the option B study](../../cdda-sakatsuku-option-b.md), 6 December 2026.
It asks what the CD music reader's stage still needs once the game's heap
initializer has run, and what Sakatsuku Tokudaigo 1 and 2 run before they
call it. Nothing was built and nothing was run on a console.

`run.sh CORPUS READER_BUILD SCRATCH`, from any directory, writes every `.txt`
here except `indirect-review.txt`, which was written by hand.

- `READER_BUILD` is the build directory of reader `b3fd7835b486`'s recipe,
  relative to the repository (`build/tv60-b3fd7835b486`).
- `CORPUS` is the owner's unpacked CD-audio bundle.
- The disassemblies go to `SCRATCH` and are never committed.

No game bytes, game code or disassembly are in this folder. The game
outputs carry only addresses, counts, digests and the kind of each site.
The stage outputs quote the reader's own code, which is this repository's.

## Inputs (`inputs.txt`)

| File | SHA-256 |
|---|---|
| Reader module `retail-toy-test-105.kui` (delivered `b3fd7835b486`) | `35b1e0a3…68a1` |
| Its `stage.elf`, `stage.bin`, `stage.map` | in `inputs.txt` |
| Sakatsuku Tokudaigo (HDR-0126) `1ST_READ.BIN` | `458dfc32…9718` |
| Sakatsuku Tokudaigo 2 (HDR-0183) `1ST_READ.BIN` | `0a144c5e…bcd0` |

## The stage (the reader's own code)

| Output | Script | What it holds |
|---|---|---|
| `late-set.txt` | `late2.py` | Recursive descent from the installer (step 5): `_kui_vmu_observe_stage_install`, `_kui_native_preclear_stage_install`, `_kui_native_preclear_finish`. Functions and instructions reached, the BSS objects they name, the objects they do not name, and the indirect transfers left open |
| `pre-set.txt` | `late2.py` | The same from step 3: the put-back entry, its C part, and the early-clear hook |
| `resolve-late.txt` | `resolve.py` | The 121 open transfers of `late-set.txt`, each followed back to the last write of its register (through copies and stack slots) |
| `indirect-review.txt` | by hand | The 38 transfers `resolve.py` leaves on an argument or a memory load, and step 3's 5, each read against the source |
| `handed.txt` | `handed.py` | Stage functions whose address the stage stores or passes as a value, marked LATE (in the steps 3 and 5 set) or early-only |
| `addrtaken.txt` | `addrtaken.py` | Every address-taken stage function (461), and the 329 the descent did not reach, with where each address is taken |
| `buffers.txt` | `buffers.py` | For each buffer B1 moves: the functions that name it, whether the descent reached them, and who takes their addresses |
| `stack-late.txt`, `stack-pre.txt` | `stackdepth.py` | The deepest call chain from each root, from GCC's stack sizes (`.su`), on the 64 KiB installer stack |
| `relayout.txt` | `relayout.py` | The BSS laid out again from the link map with 3 or 5 buffers moved above the rest: the live end and the room below `8CE80000` |
| `newaddr.txt` | `newaddr.py` | Each BSS input section's address now and with the five moved, and which relay state lands on addresses that held only relay-only data |

`steps35-functions.txt` (in `SCRATCH`) is the union of the two descents'
function lists. `handed.py`, `addrtaken.py` and `buffers.py` read it.

## The games (addresses only)

| Output | Script | What it holds |
|---|---|---|
| `gchain-sak1.txt`, `gchain-sak2.txt` | `gchain.py` | The start-up path to the heap call, with each call's site and target, and crt0's two section tables |
| `gdescent-sak1.txt`, `gdescent-sak2.txt` | `gdescent.py` | Descent from the four calls the path makes before the heap call (`8C01B5A2`, `8C01B328`, `8C025A38`, `8C01F3E4`), stopping at the initializer `8C01E944`: instructions reached, literals naming `8CD00000`..`8D000000`, and the 56 open sites |
| `gscan-sak1.txt`, `gscan-sak2.txt` | `gscan.py` | Every literal in the whole program that names `8CD00000`..`8D000000`, with its load sites |
| `gdiff.txt` | `gdiff.py` | Where the two programs differ, and whether any difference lies in the code reached before the heap call |

## The two host checks

| Output | Script | What it holds |
|---|---|---|
| `sci-family.txt` | `tools/native_sci_family_probe.c` | The SCI family finder on both programs and three round-2 controls |
| `litscan.txt` | `litscan.py` | Over all 426 programs: aligned words naming the newly needed range and, as the control, the range live today. Titles, counts and addresses only. Reads the diagnosis's `sweep.json` for which programs the CD music reader takes |

## Read by hand

- **crt0's entry, `8C010000`.** It sets the cache control register and
  jumps to `8C017120`. It does not set a stack.
- **crt0's body, `8C017120`.** It calls the section set-up at `8C017160`,
  then the stub `8C017150` (which jumps to `8C01B5A2`), then the main loop
  `8C159C94`.
- **The section set-up, `8C017160`.** Its bounds come from crt0's two
  tables (`gchain`):
  - It clears the words from `8C16F800` to `8C299400`.
  - It clears the bytes from `8C193C30` to `8C1FC180`.
  - Its two copies are empty: each begins where it ends.
  - It writes nothing at or above `8C299400`.
- **The main loop, `8C159C94`.** It calls `8C15FFCC`. That calls
  `8C01B328`, `8C025A38` and `8C159DA0`. `8C159DA0` calls `8C01F3E4`,
  loads `8CE80000` at `8C159DC8`, and calls the initializer `8C01E944` at
  `8C159DCC`.
- **The descent roots.** `8C159DC8` is the only load of a stage-window
  address on this path; it is the pool argument. The descent's roots are
  the calls made before the heap call.
- **The allocator's own state.** The sentinel is at `8C196B98` and the
  dispatch table at `8C10E038`
  ([the diagnosis's placement.txt](../cdda-sakatsuku-diagnosis/placement.txt)).
  Both are outside `8CE00000`..`8CF00000`.

## Limits

- **The stage descent is an over-approximation.** Every function whose
  address reached code loads counts as reached.
- **The game descent has 56 open sites:** 29 jumps or calls through a
  register, and 27 places where it ran into data. They were not followed.
- **The game's interrupt handlers were not read.**
- **`stackdepth.py` ignores recursion.**
- **`relayout.py` and `newaddr.py` model GNU ld's placement.** They use
  the map's order and sizes and each object's alignment. A build checks
  them with its own map.
