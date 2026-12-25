<!-- SPDX-License-Identifier: GPL-3.0-only -->
# CD music: Looney Tunes Space Race (EU), layout and exit study

Studied 19 December 2026 (CST), on the host, at high effort, with the
owner's go-ahead. **Nothing was built for delivery. No source file was
changed. Nothing ran on a console.** Disc `T15108D` V1.001 E.
Evidence: [`evidence/cdda-looney-tunes-study-2026-12-19/`](evidence/cdda-looney-tunes-study-2026-12-19/README.md).
Earlier records: [A1 spec](cdda-a1-direct-start-spec.md) and its
19 December corrections; [F-2 spec](cdda-f2-handover-spec.md);
[UT diagnosis](cdda-unreal-diagnosis.md).

Tags: [program] read from the owner's files; [code] read in K-UI's source
or the program's code; [count] a host run in the evidence; [record] an
earlier page; [inference]; [design] a proposal; [estimate].

## In short

- **The disc runs three programs.** `1ST_READ.BIN` (a Ginsu launcher)
  starts `FMV.BIN`. `FMV.BIN` plays the Infogrames movie and then starts
  `SPACERACE.BIN`, the game. Both hops use the same transfer program,
  `GINXFER.BIN`, which copies the next program over `8C010000` [code].
- **Each hop overwrites the reader's lease** in the program before it.
  So with CD music On the launcher route should reboot at the first hop,
  before the movie [count: addresses; inference: the reboot]. Starting
  `FMV.BIN` directly does not help: its hop overwrites its own lease
  [count].
- **The fix is a direct start of `SPACERACE.BIN`**, as Unreal Tournament
  (US) has [record: F-2]. K-UI then needs to admit `SPACERACE.BIN`. It
  refuses today on two checks:
  - **Layout**: its controller set-up is called from a function entry
    with the PR push between the literal loads. No accepted root form has
    that order, and the function is named three times (a Shinobi hook
    table), so rule D9's "called once" fails [count, code].
  - **Exit**: its CRT restart routine clears BSS from `8C1C0AC8`, which
    is inside the file, not at its end. Rule h (family 19) requires the
    clear to begin at the image end [count, code].
- **Both fit accepted rule kinds with small extensions** [count]:
  - with the BSS begin moved to the image end (a cut file, or a relaxed
    begin check), rule h finds family 19 exactly as on Kao [count];
  - the layout root is D9's proof with the three loads in another order
    and a different "one way in" proof [design].
- **One new mechanism**: the game reads Ginsu's hand-over bytes at
  `8C0080F0..8C0080FD`. Under the launcher they shift every CD music track
  up by one. A direct start leaves them as spaces, so each track would
  likely play one lower [code; inference].
- **Recommended next step**: one spec at high effort for a K-UI-only
  round A (the row, the layout rule, the exit widening). Its step 0 reads
  two stage questions on the host. The Ginsu bytes come in a round B,
  only if the owner hears the wrong music.

## 0. Inputs and limits

| File | Bytes | CRC-32 | SHA-256 |
|---|---:|---|---|
| `1ST_READ.BIN` | 108,344 | `645925A3` | `b1948018…8090fbc7` |
| `FMV.BIN` | 497,980 | `02F1DBC5` | `9ce29059…1efd9775` |
| `SPACERACE.BIN` | 2,217,196 | `BDDED551` | `9183b340…cdb8b95c10` |
| `GINXFER.BIN` | 8,436 | `688C64ED` | `fa121969…51ed5b3` |
| `GINSU.INI` | 241 | `41833115` | `0b3c1a8c…2c6644` |

The full hashes are in the evidence README. The files were read in place
with `python3 -I` and not copied. Disassemblies stayed in the scratchpad.
The only code excerpt on this page is the six-instruction root in 3.1.

K-UI source: this worktree's `src`, `include`, `config`, `resources` and
Makefile equal the accepted combined K-UI `3b9385f0698b` [code: `git
diff`]. The production switches come from that build's make log. The
reader is the standard `78b9fec622e6` [record: A1 spec].

## 1. The chain

### 1.1 How each program starts the next

| Step | What happens |
|---|---|
| `GINSU.INI` | First and default entry `SPACERACE`. Its command is `\FMV.BIN`, path `\`, transfer program `\GINXFER.BIN` [program] |
| Launcher → `FMV.BIN` | Masks interrupts. Writes `0x20` at `8C0080FC`. Re-initialises the drive with work areas at `8CFE0000` and `8CFF0000` (up to 8 tries). Opens both files. Places `GINXFER.BIN` at `(8CFE0000 − size) & FFFF0000` = `8CFD0000` and `FMV.BIN` below it at `8CF50000..8CFCA000` (244 sectors). Fills the transfer header and jumps to `8CFD2000` [code: launcher `8C0139CA` on; count: `chain-facts.txt`] |
| `FMV.BIN` → `SPACERACE.BIN` | The same routine (`8C014E0A`, called `xfer("\SpaceRace.bin", "\", 5)`). `GINXFER.BIN` again at `8CFD0000`; the game staged at `8CDB0000..8CFCD800` (1,083 sectors). Before the jump it writes `"\"` and 11 spaces at `8C0080F0`, `1` at `8C0080FC` and `5` at `8C0080FD` [code] |
| `GINXFER.BIN` | Copies sectors × 2,048 bytes to `8C010000`. Copies its 0x2000-byte header into the new image's own `GINS` block, if it has one (`FMV.BIN` at `8C040E08`; `SPACERACE.BIN` has none). Then sets VBR `8C00F400`, R15 `8C00F400`, GBR `8C000000`, SSR `700000F0`, SPC `AC010000`, R0 `8C0100A0`, R1 = R2 = `0x800`, R3–R14 zero, MACL `0x28`, and runs `rte` [code; count: `GINS` blocks] |

- **The staging rule differs from UT's.** UT's launcher stages its game
  from `8CFE0000` down [record: F-2 4.4]. This disc places
  `GINXFER.BIN` first and the next program below it [code].
- **The register state matches the stage's hand-over** for VBR, SP, SR
  and GBR (`8C00F400`, `700000F0`, `8C000000`) [code: `retail_stage.S`;
  record: F-2 4.4]. R0–R2 and MACL differ. `SPACERACE.BIN`'s entry
  writes the cache control register and jumps to `8C1995D0`; it reads
  none of those registers [code].
- **Memory each program clears.** `GINXFER.BIN` clears nothing; it only
  copies [code]. `SPACERACE.BIN`'s start fills `8C00C000..8C00F400` with a
  stack pattern, clears `8C1C0AC8..8C22D4EC` by words and
  `8C22D4EC..8C23F164` by bytes, through its section table at
  `8C1581C0..8C1581DC` [code; count: the table words]. `FMV.BIN`'s start
  was not read.
- **`FMV.BIN` uses the SDK as the launcher does.** Same Shinobi,
  syMalloc 2.01 and Audio64 libraries, the same drive re-initialisation
  call and file reads through gdFs, the same exit pair (family 9) [program;
  code; count]. It adds CRI Sofdec and ADX for the movie [program].
  K-UI admits it today: READY, record `3c9f1ba7…` [count: `sdk-std.jsonl`].

### 1.2 Where each program lands

| Program | Image | Pool (bottom) | Lease (0x47000) | Its hop writes |
|---|---|---|---|---|
| Launcher | `8C010000..8C02A738` | `8C054180` | `8C054180..8C09B180` | `8C010000..8C08A000` (`FMV.BIN`) |
| `FMV.BIN` | `8C010000..8C08993C` | `8C133300` | `8C133300..8C17A300` | `8C010000..8C22D800` (`SPACERACE.BIN`) |
| `SPACERACE.BIN` | `8C010000..8C22D4EC`, BSS to `8C23F164` | `8C23F180` | `8C23F180..8C286180` | no further hop |

[count: `gates.jsonl`, `chain-facts.txt`]

- The launcher's hop writes over `8C054180..8C08A000`, the first 0x35E80
  bytes of its lease [count]. This is UT's failure [record: UT
  diagnosis]: the reader's helper sits in the lease, and the next disc
  read jumps into game bytes [inference].
- `FMV.BIN`'s hop writes over all of its lease [count]. It also stages
  the game at `8CDB0000..8CFCD800`, across the stage window
  `8CE00000..8CF00000` [count]. A direct start of `FMV.BIN` would fail at
  its hop [inference].
- `GINXFER.BIN` resets VBR, so any vector hook the reader set would be
  lost even where the lease survived [code; inference].
- Both copies start at `8C010000`. The low reader at
  `8C004000..8C007E80` is not written [count].
- `SPACERACE.BIN` names neither `8CFE0000` nor `8CFF0000` and has no
  `GINS` block [count]. So it does not start another program through
  Ginsu [inference]. This answers the F-2 review's "further hand-overs"
  item for this disc.

## 2. `SPACERACE.BIN`'s memory

- **Libraries** [program: strings]: Shinobi 1.68, syMalloc 2.01, gdFs
  1.09, pd 1.50, Kamui2 16.3.4.0, Audio64 11.0.g.1, bu 1.47. Revision
  string "SpaceRace $Revision: 862 $ … REL".
- **Driver** [count]: family 1. Initializer `8C1B2724`, submit
  `8C1B2C60`, manager cell `8C23301C`, lock cell `8C1B4374`.
- **Allocator** [count]: syMalloc 2.01, heap family 5. Initializer
  `8C09F100`, release `8C09F2B0`, start-up call at `8C078CD0`.
- **Pool**: `8C23F180`, 0xDC0E80 bytes, to `8D000000` [count]. The lease
  is 2.02 % of it [count]. Whether the game fills its pool is not
  measured. The pool-demand model (`EMU_LEASE`) was not run.
- **Image and BSS**: the file ends at `8C22D4EC`. Its last nonzero byte is
  at `8C1C0AC5`. The 444,964 bytes from `8C1C0AC8` to the end are all
  zero: they are BSS stored in the file [count]. More BSS follows to
  `8C23F164` [code].
- **Stack**: the start keeps the stack it is given (`8C00F400` from the
  stage or from `GINXFER.BIN`) [code]. The CRT restart routine at
  `8C011D98` moves it to `8C241168` [count]. That lies inside the lease.
  The reader pre-arms that routine's entry for family 19 before any game
  code runs, so the move should never happen under the reader [code:
  `vmu_native_crt_bootstrap_stage.inc`; record: Kao; inference].
- **Sound**: Audio64 with `AUDIO64.DRV` and `MIDIDA.DRV` on the disc
  [program]. The reader plays beside the Audio64 family [record]. This
  version was not checked against it.

## 3. Why K-UI refuses `SPACERACE.BIN`

The production check (`route_paths.sh`, K-UI `3b9385f0698b` switches,
standard reader): **UNSUPPORTED, "Native reader: SDK not recognized; the
stage would stop"**, first and repeat launch [count: `sdk-std.jsonl`].
Each gate on its own [count: `gates.jsonl`]: extent, SCI, driver, heap and
start-up call pass. Layout and exit fail.

### 3.1 Layout

Refused in `uniform_from_bound` (`src/core/vmu_native_layout.c` line 776):
`found` stays 0, so no root is found [count: `probe.txt`, 8 hits]. The
uniform initializer, wrapper (`8C1B1364`) and upper wrapper (`8C1B49BC`)
are all found [count].

The one root is the whole entry of the function at `8C078BD8` [code]:

```
8C078BD8  mov.l  @(tx),r6      ; 8C1D0F68
          mov.l  @(rx),r5      ; 8C1C4F48
          sts.l  pr,@-r15
          mov.l  @(upper),r0   ; 8C1B49BC
          jsr    @r0
          mov    #0,r4
```

It then returns 1. Its literals are at `8C078BEC` (TX) and `8C078BF0` (RX)
[count: `chain-facts.txt`].

- **`uniform_root_registers` refuses it at line 527** [count]: walking
  back from the call, it meets `STS.L PR,@-R15` among the literal loads.
  Its fast paths need a prior JSR or the R14..R8/PR prologue before the
  three loads. Neither is there.
- **Rule D9 (`uniform_entry_root`, line 579) refuses it** [count]: D9's
  order is push R14, load R5, load the target, push PR, load R6, mode 0,
  JSR, `MOV R15,R14`. And D9 needs `called_once`.
- **The function is named three times** [count]: at `8C17F838` (a hook
  cell's initial value), at `8C078C3C` (the hook setter's default) and at
  `8C01D2FC` (the game's own hook). The setter `8C078C10` stores three
  defaults into cells `8C17F838`, `8C17F840` and `8C17F848`. The thunk
  `8C078BCC` jumps through `8C17F838`; it is called at `8C078EF0`. The
  game installs its own hook at `8C01CDCC`; that hook (`8C01D2A4`) calls
  `8C078BD8` directly, then does more set-up [code]. So `called_once`
  fails.
- Every naming points at the entry. So every way in enters at the first
  instruction [inference].

### 3.2 Exit

The bare exit check refuses at `exit_discover` line 890 [count:
`probe.txt`]. The rules call (0x37FF) refuses at line 885, in
`crt_bootstrap` line 495 [count: `probe-full.txt`].

- **The exit pair is the accepted one.** At `8C1B5C3C`, it matches
  `exit_pair` and is identical to the launcher's (`8C01D250`) and
  `FMV.BIN`'s (`8C0495F8`) [count]. There is no exec loader, no loader
  prologue and no firmware check [count].
- **The bare check fails** because `firmware_exit_extra`'s census finds
  a load of `8C008300` outside the pair. It sits in the CRT restart
  routine at `8C011D98` (load at `8C011DBC`) [count, code]. The bare
  check has no rule that excuses it.
- **Rule h (family 19) is the accepted form** for "the pair plus one CRT
  restart routine" [record: groups B–D study; console: Kao, bd round].
  Here `crt_prologue` matches. `crt_bootstrap` then refuses: it requires
  the BSS clear to begin at the image end (`physical(begin) ==
  physical(load) + bytes`). Here the clear begins at `8C1C0AC8` and the
  file ends at `8C22D4EC` [code; count].
- **With the BSS begin at the image end, rule h holds** [count]:
  - on the first 0x1B0AC8 bytes, the rules call finds **family 19,
    entries `8C1B5C3C`, `8C1B5C6C`, `8C011D98`, cleanup `8C1B7254`**
    (`probe-cut.txt`); every other gate is unchanged, and only the layout
    still fails (`gates-cut.json`);
  - on the whole file, with a scratch copy of `crt_bootstrap` that also
    accepts a begin inside the image when every byte from there to the end
    is zero, the same family 19 record results (`probe-e2-full.txt`). This
    was an experiment on a copy, not a source change.
  - A cut at the next 32-byte boundary (`8C1C0AE0`) refuses again
    (`probe-cut32.txt`): the begin must equal the end exactly.
- **The existing zero-tail rows do not apply.** They need the file's last
  word to be `DEADDEAD` and the cut 32-byte aligned
  (`kui_vmu_native_program_zero_tail`), and their prefix to end where the
  pool begins (`start_row_extent`). Here the last word is 0, `8C1C0AC8`
  is 8 mod 32, and the pool begins at `8C23F180` [code; count].

## 4. What the reader needs

- **Where the lease goes.** At the bottom of `SPACERACE.BIN`'s pool,
  `8C23F180..8C286180`, as for every family 5 game [count; record]. It
  neither overlaps the program nor meets the stage [count: `pool_call`
  in `gates.jsonl`].
- **Direct start covers this chain** by skipping both hops. The row names
  `SPACERACE.BIN` in place of `1ST_READ.BIN` [code:
  `native_direct_start.c`]. The extra `FMV.BIN` hop is not a problem: it
  is skipped. Its costs are below.
  - The direct-start table is per title (product, version, region, boot
    sectors' CRC-32, launcher size and SHA-256, target name, size and
    SHA-256). A Looney Tunes row extends it. The A1 spec already designed
    it [record: A1 spec 5.1]. Name and size fit the compile-time checks
    (13 characters; 2,217,196 bytes) [code].
  - It acts only with the CD music reader [code: `games_retail.c` 1774].
    With CD music Off the disc runs its launcher, movie and all.
  - **Loss**: the Infogrames movie does not play with CD music On
    [inference].
- **The Ginsu hand-over bytes are new** [code]:
  - `SPACERACE.BIN` reads `8C0080F0..8C0080FD` once at start (`8C1B0290`)
    into a structure at `8C231210`. If byte `+0x0C` is 1 it keeps byte
    `+0x0D` and the path.
  - Its CD play routine (`8C1B0B20`) then adds (`+0x0D` − 4) to the start
    and end tracks. Under `FMV.BIN` that is +1.
  - Its exit branches on the same byte: 1 reboots the disc through the
    BIOS; anything else goes to the BIOS menu. The reader's exit entries
    take over both [inference].
  - After a direct start the stage has put the disc's boot sectors there;
    their bytes `0xF0..0xFF` are spaces [record: F-2 4.4; program:
    `IP.BIN`]. So no shift: each track would likely play one lower than
    with the launcher [inference]. Which tracks the game asks for was not
    traced (the play routine is called through a table).
  - UT differs: its launcher wrote `0x20`, so its game saw the same bytes
    either way [record: F-2 4.4].
- **Which rules extend** [design]:

| Need | Rule kind | Where | New or extended |
|---|---|---|---|
| Start the game | Direct-start row | K-UI | Extends an accepted table (UT US) |
| Layout | A D9 sibling: whole function entry, loads R6, R5, PR push, target, JSR, mode 0; "one way in" from every naming being the entry | K-UI only: layout rules are K-UI's (`vmu_native_layout.h`: "never a reader's recipe"); the reader binds the record as for any uniform layout [code] | Extends D9 (built into the accepted combined K-UI's switches, `KUI_NATIVE_ENTRY_ROOT=1`; this study found no console record of a D9 game) with a new naming proof |
| Exit, E2 | Rule h, with `crt_bootstrap` also accepting a begin inside the image when all bytes from there to the end are zero; under its own rule bit | K-UI; the stage too only if it re-proves exits on the image (step 0) | Extends rule h (console-proved on Kao) |
| Exit, E1 (alternative) | A "zero BSS tail" extent: cut at the restart routine's BSS begin, no mark, any alignment | K-UI and the stage's zero-tail proof (`native_zero_tail_select`), so a reader change | Cousin of the zero-tail rows, new proof form |
| Ginsu bytes | Write `"\"`, 11 spaces, `1`, `5` at `8C0080F0..8C0080FD` after the boot sectors load, for this row only | The stage, unless K-UI hands the boot sectors over (step 0) | **New mechanism** |

## 5. Options and recommendation

### 5.1 The smallest set

1. **Direct-start row** (K-UI). Reuses accepted machinery. Risk low.
2. **Layout rule, D9 sibling** (K-UI). Reuses D9's proof; adds the hook
   naming proof. Risk low to medium: a wrong bind shows as dead controls
   on the console, not as silent damage [inference].
3. **Exit E2** (K-UI). Reuses rule h and its pre-arm. Risk low to medium:
   the widened begin check must stay closed for every other program
   (the corpus step 0 shows it) [design].
4. **Ginsu bytes** (stage). New mechanism. Needed only for the right
   tracks. Risk medium: a reader change, so new reader bytes, recipe
   comparisons, VGA and controls [design].

E2 is preferred to E1: it changes no extent and, if step 0 confirms, no
reader bytes. E1 would save reading 445 KB but needs a new stage proof.

### 5.2 Recommendation

- **Round A, K-UI only: changes 1 to 3.** The game should start with
  music. The owner can hear whether the tracks are right.
- **Round B, only if the music is one track off:** change 4.
- **Spec step 0, on the host, before any build** (read and run, no
  change):
  1. whether the standard reader's stage re-runs exit discovery or
     `crt_bootstrap` on the image, or only replays K-UI's record (decides
     whether E2 is K-UI only);
  2. where the boot sectors at `8C008000` come from on a direct start
     (decides who writes the Ginsu bytes);
  3. the 426-program corpus with the two new rules: every other record
     unchanged.

### 5.3 Work estimate [estimate]

| Step | Size | Effort |
|---|---|---|
| Spec for round A, with step 0 | one session | high |
| Round A build: three K-UI commits (row about 10 lines; layout rule about 40 lines and a host test; E2 about 10 lines and a host test), routes, corpus, package | one session | high |
| Packaging and test list | short | medium |
| Round B, if needed: spec and reader build (stage write, recipe comparison, VGA, reader-inputs fingerprint) | one to two sessions | high |

Round A needs no max effort: each change extends an accepted rule or
table. Round B's Ginsu write has no accepted precedent, so the 14 December
rule says max for its spec. It is a 14-byte write at a fixed place, so
high is likely enough; that is the owner's call. The strongest model is not
recommended for any step; ask the owner before using it.

### 5.4 Console plan for round A

- **Game**: Looney Tunes Space Race (EU), `T15108D` V1.001 E, game program
  CRC-32 `BDDED551`. One launch. Background New, CD music On, Virtual VMU
  Off (the settings of the accepted CD music rounds).
- **Look for**: K-UI starts the game without the Infogrames movie; the
  title has music; a race plays with music and working controls; the
  music changes between screens; exit returns to K-UI. Say whether the
  music sounds like the disc's own (with CD music Off).
- **Controls, at most two**:
  - Kao the Kangaroo (E): rule h's accepted family 19, which E2 widens.
    Needed only if step 0 shows any reader change or any other record
    change; otherwise host checks cover it.
  - Unreal Tournament (US): the accepted direct start, beside a second
    row. Needed only if direct-start code changes beyond the table.
- **Bring back**: the launch record and any stop page.

### 5.5 What stays unmeasured

- No console run of anything here.
- Whether the game fills its pool (2 % lease); `EMU_LEASE` not run.
- Which tracks the game asks for, so the size of the Ginsu shift's effect.
- Whether the game reads anything else the launcher or `FMV.BIN` left
  (beyond `8C0080F0..8C0080FD` and the `GINS` header it does not have).
- `FMV.BIN`'s own start-up and what it clears.
- How often the hook thunk at `8C078EF0` runs (one set-up per thunk call
  was inferred, not traced).
- This Audio64 version against the reader's Audio64 family.
- The stage questions of step 0 (5.2).
- The 50 Hz picture and PAL screens: not considered.

## 6. Effort per step

| Step | Effort | Ultracode |
|---|---|---|
| Recording this study | low | off |
| Round A spec, with step 0 | high | off |
| Round A build and packaging | high, then medium | off |
| Round B, if needed | max by the 14 December rule, or high (owner's call) | off |
