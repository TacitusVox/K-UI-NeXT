<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: CD music, Looney Tunes Space Race (EU), round A

Written 19 December 2026, about 15:40 CST, at high effort, with the
owner's go-ahead for step 0 and this spec. **Not built. Not run on a
console.** Round A is K-UI only: a direct-start row, layout rule D13 and
exit widening E2. The study is
[cdda-looney-tunes-study.md](cdda-looney-tunes-study.md). Step 0's
evidence is in
[`evidence/cdda-looney-tunes-round-a-2026-12-19/`](evidence/cdda-looney-tunes-round-a-2026-12-19/README.md).

Tags: [code] read in K-UI's source at `efabb32f` or in the program's code;
[count] a host run in this step's evidence; [program] read in the owner's
files; [record] an earlier page; [console] the owner's runs; [inference];
[estimate]; [design] a choice made here.

## Owner decisions and new mechanisms (read first)

1. **No mechanism without precedent is used in round A** [code, record].
   The row extends the direct-start table (Unreal Tournament US, heard on
   the console). D13 extends rule D9 (Re-Volt ×3, accepted 18 December).
   E2 widens rule h (family 19; Kao, accepted). The never-stored record
   follows Vanishing Point's (allocator plus a layout rule).
2. **No reader changes** [count]. The CD music reader replays K-UI's
   record. It never runs the layout or exit rules. All 12 bound readers
   rebuild byte for byte from a tree with both rules.
3. **The music will likely be one track off** [code]. A direct start
   skips the Ginsu hand-over bytes. The game then asks for track N where,
   behind its launcher, it asks for N+1. Round A answers whether the game
   runs with the reader at all. Round B fixes the tracks, if the owner
   hears the difference. Round B is a reader change (section 9).
4. **The Infogrames movie does not play with CD music On** [inference].
   The direct start skips `FMV.BIN`. With CD music Off, the disc runs as
   today, movie and all.
5. **The combined ZIP.** Round A can share a K-UI build and a ZIP with
   design M ([cdda-sg2-plasma-study.md](cdda-sg2-plasma-study.md) 6),
   each change in its own commit (section 5).

## In short

- **The refusal today** [count]: K-UI refuses `SPACERACE.BIN` (2,217,196
  bytes, CRC-32 `BDDED551`) with "SDK not recognized". Two checks fail:
  the layout (no accepted root form) and the exit (rule h's BSS begin).
- **Round A**: three K-UI source commits, one behaviour each:
  1. the direct-start row for `T15108D` V1.001 E;
  2. layout rule D13, a root that is a whole hook function's entry;
  3. exit widening E2: rule h accepts a BSS clear that begins inside the
     image when every byte from there to the end is zero.
- **Step 0, prototyped on a scratch tree** [count]: with both rules,
  `SPACERACE.BIN` is READY, record `9ab18b18…34a7`. The 426 programs and
  the nine kit rows give byte-identical results in every variant. All 12
  readers rebuild byte for byte.
- **Yield** [estimate]: one disc, Looney Tunes Space Race (EU). Full
  music needs round B.
- **Console**: one launch with CD music On. One optional launch with CD
  music Off, to compare the music. No other control: host checks cover
  every other program.

## 0. Baseline identities [record]

| Part | Identity |
|---|---|
| Branch head | `efabb32f` (docs only since `3b9385f0`; no change under `src`, `include`, `config`, `resources` or the Makefiles) [code] |
| K-UI, installed | `3b9385f0698b` (`docs/gui-lines.json` "installed"); make log SHA-256 `f4dae8f9…e882` |
| Standard CD music reader | `78b9fec622e6`: 380,096 bytes, SHA-256 `3d55f24f…4ec4`, word `0xFFA407FF`. Recipe: the E1b line plus `TOY_EXIT_J=1 TOY_R3_ROWS=1` |
| Expendable, CART readers | `1ad3ccc4bb61`, `be05b52800ec` |
| Kit readers | C `03257f9f6577`, D `1926a68fb9b8`, F `0ccfad3329b7`, G `b3ece7eaa825`, H `b945d92b2d6a`, I `3a739b73687d`, J `f9f17ea86b5e`, L `c40c5bbee67a`, V `eefb4ae97ab7` |
| Reader-inputs fingerprint | `b09e5b5f…95f6` (`config/distribution.json`) |

The game's files [program]: launcher `1ST_READ.BIN` 108,344 bytes
(`b1948018…fbc7`); `FMV.BIN` 497,980 bytes; game `SPACERACE.BIN`
2,217,196 bytes (`9183b340…5c10`); `IP.BIN` 32,768 bytes, CRC-32
`E52F29A4`. Full hashes are in the evidence README.

## 1. Step 0: the answers

### 1.1 Does the stage re-prove the exits, or only replay K-UI's record?

**It only replays K-UI's record** [code, count].

- The CD music reader compiles `KUI_NATIVE_CACHED_RESOLUTION`
  (`Makefile.vmu-native-compat`). Its stage calls
  `kui_vmu_native_resolution_cache_replay`
  (`vmu_native_passive_stage.inc`). That checks the wire, the digest and
  the image's SHA-256, then takes the record's exits as they are.
- `replay_sdk_roles` re-proves exits only for the deferred-maple form and
  the literal-pool family. Family 19 is neither.
- The reader never compiles `KUI_NATIVE_EXIT_RULES` or the layout rules.
  The toy-suite Makefile says so: "never the rules' own code".
- The family 19 pre-arm (`vmu_native_crt_bootstrap_stage.inc`) checks the
  record's shape, the entry's place in the image and the captured window
  bytes. It never checks where the BSS clear begins.
- With both switches absent, every changed file preprocesses to the
  base's text: 6 K-UI objects and 8 standard reader objects
  (`outputs/pp-compare.txt`) [count].
- All 12 readers rebuilt from the scratch tree equal the combined round's
  bytes (`outputs/reader-rebuild.txt`) [count].
- So D13 and E2 are K-UI only. The reader-inputs fingerprint still moves,
  because `vmu_native_layout.c`, `vmu_native_exit.c` and their headers
  are reader inputs (`b09e5b5f…` → `10227a13…` on the scratch tree)
  [count]. The build must show the readers unchanged and record the new
  value (section 4, check 2).

### 1.2 Where do the boot sectors at `8C008000` come from after a direct start?

**From the disc's own `IP.BIN`, read by the stage** [code, count].

- The stage (`retail_stage.c`) reads 16 sectors of `IP.BIN` to
  `KUI_RETAIL_IP_ADDRESS`, `8C008000`. It stops with "IP CHECKSUM
  CHANGED" if their CRC-32 differs from the manifest's.
- It then runs bootstrap 2 at `8C00E000` with the stack at `8C00F400`
  (`retail_stage.S`). It does not run bootstrap 1.
- `IP.BIN` bytes `0xF0..0xFF` are 16 spaces (`0x20`)
  (`outputs/track-facts.txt`) [count].
- Bootstrap 2 names nothing in `8C008000..8C0080FF`: its 12 literals
  below `8C010000` are in `8C00E000..8C00FC00` and `8C0000E0`. The three
  literals that name the area (`IP.BIN` offsets `0x58FC`, `0x593C`,
  `0x5B30`) sit in bootstrap 1 [count].
- **Who can write those bytes**: only the stage. K-UI cannot: it hands the
  stage a CRC of the unchanged sectors, and its RAM patches touch only the
  executable [code]. So writing them is a reader change (round B).
- **Will the music be one track off? Very likely yes** [code]:
  - the game reads `8C0080F0..8C0080FD` once (`8C1B0290`) into a structure
    at `8C231210`. Only if byte `0x0C` is 1 does it keep byte `0x0D`;
  - its play routine (`8C1B0B20`) adds (byte `0x0D` − 4) to the start and
    end tracks only in that case;
  - `FMV.BIN` writes 1 and 5 there, so behind the launcher each track is
    one higher. After a direct start byte `0x0C` is a space, so there is
    no shift.

### 1.3 D9's console status

**Accepted** [record]. Group E round 1b: Re-Volt (PAL, J, US) on the
standard reader, accepted on the console 18 December
([cdda-group-e-round-1b-port.md](cdda-group-e-round-1b-port.md)). The
reader was later merged into `78b9fec622e6`. Re-Volt (US) has been the
control in later accepted rounds and played each time. Corpus ids 962,
963 and 964 carry "layout rule D9" today [count].

### 1.4 The corpus with both rules in a scratch K-UI

**Nothing else changes** [count].

- Harness: `evidence/cdda-cl-batch2-failure/real_route_prod.sh`, each
  file compiled with its object's switches from K-UI `3b9385f0698b`'s make
  log, plus the round's switches where the Makefile would add them
  (`make_log.py`). Standard reader `78b9fec622e6`, rule mask `0x37FF`.
- Five variants: base tree; scratch tree with the switches off; D13 only;
  E2 only; both. All five give the 426 rows byte for byte as the combined
  round's `std-426.jsonl`: READY 203, UNSUPPORTED 156, POOL_OVERLAP 42,
  POOL_SMALL 15, READER_TOO_OLD 8, POOL_STAGE 2 (`outputs/corpus-426.txt`).
- The family 19 and 20 programs keep their records: Conflict Zone ×2,
  Dragonriders ×2, Kao ×2, MoHo, MagForce Racing ×2. So do all the D1 to
  D11 and R14 layout-rule rows, Re-Volt's D9 included.
- The nine kit readers on their own rows, both switches: identical to the
  combined round's (`outputs/kits-compare.txt`).
- The chain (`evidence/cdda-a1-direct-start/route_paths.sh`,
  `outputs/lt-summary.txt`):

| Variant | Launcher | `FMV.BIN` | `SPACERACE.BIN` |
|---|---|---|---|
| base, off, D13 only, E2 only | READY `fab8c5b1…` | READY `3c9f1ba7…` | UNSUPPORTED, "SDK not recognized" |
| both | the same | the same | **READY `9ab18b18…34a7`**: "exit rule family 19", "layout rule D13", "allocator syMalloc 2.01". Not stored: the repeat launch builds again |

- The layout found (`outputs/probe.txt`): call `8C078BE0`, TX slot
  `8C078BEC`, RX slot `8C078BF0`, RX `8C1C4F48`, TX `8C1D0F68`. The exit:
  family 19, entries `8C1B5C3C`, `8C1B5C6C`, `8C011D98`, cleanup
  `8C1B7254`. They match the study's addresses [count, record].

### 1.5 Controls

**None needed for other programs** [design], by the 13 December rule.

- The change reaches only this title. Host checks show every other
  program's route and record unchanged (1.4), and every reader's bytes
  unchanged (1.1).
- Kao (E) is not needed: no reader change, and Kao's record is unchanged.
- Unreal Tournament (US) is not needed: the direct-start code does not
  change; only a table row is added.
- The one launch worth adding is the same disc with CD music Off
  (section 6). It is the music's reference, not a control for other
  programs.

### 1.6 Which tracks the game asks for

[code, count: `outputs/track-facts.txt`]

- Play path: one caller (`8C151D6C`) maps a music id through `8C151FB4`,
  then calls the play routine through a table.
- The map: ids 5 to 16 give tracks 5, 6, 7, 13, 14, 10, 11, 12, 8, 9, 15,
  16. Any other id gives 0, and nothing plays.
- Callers of `8C151D6C`: `8C118332` passes id 5; `8C151E08` passes an id
  read through `8C0CBCFC`. That second caller's ids were not traced.
- The disc (`disc.gdi`): track 1 data, 2 audio, 3 data, 4 to 16 audio,
  17 data.

| Route | Tracks played for ids 5..16 |
|---|---|
| Behind the launcher (CD music Off today) | 6 to 17. Id 16 would ask for track 17, a data track |
| Direct start (round A) | 5 to 16, all audio. Track 4 is never asked for |

Which route gives the intended piece on each screen cannot be settled on
the host [inference]. The disc's own behaviour, with CD music Off, is the
reference.

## 2. The code changes

Each commit changes one behaviour. Build on `efabb32f` (or the combined
branch head, section 5).

### 2.1 Commit 1 (K-UI): the direct-start row

`src/core/native_direct_start.c` [design; record: A1 spec 5.1]:

- Defines after UT's: `LT_EU_TARGET "SPACERACE.BIN"`,
  `LT_EU_TARGET_BYTES 2217196u`, `LT_EU_LAUNCHER_BYTES 108344u`, a
  comment naming the disc.
- The same two `_Static_assert`s as UT's row, for the new target. The
  name is 13 characters plus its zero; it fits.
- A second row:

      {"T15108D","V1.001","E",UINT32_C(0xe52f29a4),LT_EU_LAUNCHER_BYTES,
       {<1ST_READ.BIN's SHA-256, b1948018…fbc7>},
       LT_EU_TARGET,LT_EU_TARGET_BYTES,
       {<SPACERACE.BIN's SHA-256, 9183b340…5c10>}},

- The opening comment names this spec beside the F-2 spec.

`tests/test_native_direct_start.c`:

- Two rows. Each row is found for its own values, and not when any one
  differs (product, version, region, boot file, size ±1). Each row's
  launcher and target checks take only its own CRC, size and hash.
- Neither row is found for the other's disc.

Host tests: `make test-native-direct-start`, `make
test-shared-game-launch`.

No switch: the table is under the existing `KUI_NATIVE_DIRECT_START`.
Alone, this commit turns a reboot into K-UI's refusal for this disc
with CD music On (the game is still refused) [code: `games_retail.c`
about line 1774].

### 2.2 Commit 2 (K-UI): layout rule D13

Switch `KUI_NATIVE_HOOK_ENTRY_ROOT`. The text is the scratch patch's
part 1 to 3 (`evidence/…/scratch_patch.py`), with tests added.

- `include/kui/vmu_native_layout.h`: `KUI_VMU_NATIVE_LAYOUT_RULE_D13 9u`
  under the switch.
- `src/core/vmu_native_layout.c`, under the switch, inside D9's
  `KUI_NATIVE_ENTRY_ROOT` region:
  - `entered_at_entry`: over the whole image, no BRA, BSR, BT, BF, BT/S
    or BF/S targets an address inside the function (after its first
    instruction, before its end). No 4-aligned P1 or P2 word names such
    an address. At least one word names the entry.
  - `uniform_hook_root`: at a JSR: `MOV.L @(d,PC),R6` (TX) at −8;
    `MOV.L @(d,PC),R5` (RX) at −6; `STS.L PR,@-R15` at −4; the upper
    wrapper's literal into Rt at −2, Rt in R0..R3; `JSR @Rt`; `MOV #0,R4`
    in the delay slot; `entered_at_entry` over the six instructions.
  - `uniform_hook_roots`: scans the JSR index; refuses if more than one
    root matches.
  - In `uniform_from_bound`, after D9's pass: D13's pass, only when no
    root was found.
  - In `layout_from_bound`, after D9's pass, under the D12 bit:
    `applied=KUI_VMU_NATIVE_LAYOUT_RULE_D13`.
  - Buffers stay 4-aligned (`raw_alignment` gives 4 for every rule but
    D3 and D4) [code].
  - `#error` if `KUI_NATIVE_HOOK_ENTRY_ROOT` is set without
    `KUI_NATIVE_ENTRY_ROOT` or `KUI_NATIVE_LAYOUT_RULES`.
- `src/apps/games_native_cache.inc`, under the switch:
  - the store condition gains `layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D13`.
    A D13 record is never stored, as Vanishing Point's;
  - the log names "D13".
  - **The rule-key lists do not change.** A first prototype added D13 to
    them. That changed every program's asked keys [count]. Never storing
    the record makes a key unnecessary.
- `Makefile.dc`: `GUI_HOOK_ENTRY_ROOT ?= 1`, 0 or 1 only, adding
  `-DKUI_NATIVE_HOOK_ENTRY_ROOT=1` to `$(GUI_ENTRY_ROOT_OBJECTS)`
  (layout, resolution cache, `games_retail`, heap). An error if it is 1
  while `GUI_ENTRY_ROOT` is 0. Add it to `entry-root.config`, so the
  objects rebuild when it changes.
- `tests/test_vmu_native_layout_rules.c`, under the switch (authored
  code, as D9's block):
  - the root at a function entry named by one word, and by three words:
    found, by D13 only; D9's pass and the earlier passes refuse it;
  - refused: a word naming an interior address; a BRA or BT into the
    function; no word naming the entry; R5 loaded before R6; no PR push;
    a delay slot other than `MOV #0,R4`; Rt = R4; a JSR target other than
    the upper wrapper; two matching roots;
  - D13's number is 9 and differs from every other rule's; its buffers
    are 4-aligned.
- `tests/test_games_native_cache.c`: a D13 record with an allocator is
  never stored; the asked keys of a D9 and a D2 record are as before.
- Test wiring: the layout rules test runs in `tests/run_native_exit_rules.sh`
  (`make test-native-exit-rules`); the cache test in its states there and
  in the Makefile's `test-games-native-cache` builds (the
  `-DKUI_NATIVE_ENTRY_ROOT=1` build is the model). Add a state, or a
  build, with the switch on. Keep every existing state as it is, so the
  off text is still tested.

### 2.3 Commit 3 (K-UI): exit widening E2

Switch `KUI_NATIVE_CRT_ZERO_BSS`. The text is the scratch patch's parts 3
and 4, with tests added.

- `src/core/vmu_native_exit.c`, under `KUI_NATIVE_EXIT_RULES` and the
  switch:
  - `crt_zero_bss(p,bytes,load,begin)`: begin lies strictly inside the
    image, and every byte from begin to the image end is zero;
  - in `crt_bootstrap`, the begin check becomes "begin is the image end,
    or (relaxed and `crt_zero_bss`)". With the switch off, the original
    line stays verbatim (`#else`);
  - `kui_vmu_native_exit_crt_zero_bss(image,bytes,exits)`: true for a
    family 19 or 20 record whose restart routine's begin literal
    (routine + `0x44`) is not the image end.
  - Only the relaxed (rules) call takes it. The bare check is unchanged.
- `include/kui/vmu_native_exit.h`: the declaration, under the switch.
- `src/apps/games_native_cache.inc`, under the switch: the store
  condition gains `!kui_vmu_native_exit_crt_zero_bss(…)`. Such a record
  is never stored. The rule-key lists do not change.
- `Makefile.dc`: `GUI_CRT_ZERO_BSS ?= 1`, 0 or 1 only, adding
  `-DKUI_NATIVE_CRT_ZERO_BSS=1` to `$(GUI_EXIT_RULE_OBJECTS)` (exit,
  resolution cache, `games_retail`, patch, heap). Add it to
  `island-pair.config` (or a new config file), so the objects rebuild
  when it changes.
- `tests/test_vmu_native_exit_rules.c`, under the switch (authored
  family 19 and 20 images, as rule h's block):
  - begin inside the image, zeros to the end: found by the rules call,
    refused by the bare check;
  - one nonzero byte after begin: refused; begin at the load address or
    before it: refused; begin past the end: refused;
  - begin at the image end: found, as today;
  - the helper is true only for the inside-begin record.
- `tests/test_games_native_cache.c`: an E2 record is never stored; a
  family 19 record with begin at the end (Kao's form) is stored as today.
- Test wiring: as commit 2, a state or build with the switch on in
  `tests/run_native_exit_rules.sh` and the cache test's builds. The
  existing states, the CRT pre-arm test among them, pass unchanged.

### 2.4 Commit 4 (record): the reader-inputs fingerprint

After check 2 (section 4) passes: `config/distribution.json`
`reader_inputs_sha256` takes the new value from `tools/stage_distribution.py
--print-reader-inputs`. Nothing else changes.

### 2.5 Commit 5 (docs and evidence)

The build's outputs, the package inventory, and `docs/gui-lines.json`
"installed" on delivery. Separate from every source commit.

## 3. The build

- K-UI: `make -f Makefile.dc` from a clean checkout of commit 4, as the
  combined round's K-UI, keeping `make.log`. `boot.kui` and `runtime.kui`
  identical.
- Readers: none. Every reader file stays the installed one. They are
  rebuilt only to check bytes (section 4, check 2).
- Switch-off builds for checks 7 and 8: `GUI_HOOK_ENTRY_ROOT=0
  GUI_CRT_ZERO_BSS=0`, and each alone.

## 4. Host checks (for the build)

1. **K-UI lines.** `python3 tools/check_gui_lines.py` passes from the clean
   checkout.
2. **Readers unchanged.** `--print-reader-inputs` gives a new value.
   Then `evidence/…/rebuild_readers.sh` at commit 3 rebuilds all 12
   readers. Each equals its delivered SHA-256
   (`evidence/cdda-combined-19dec/outputs/reader-builds.txt`). Only then
   commit 4. If any differs, stop and report.
3. **Text unchanged with the switches off.** `pp_compare.sh` between
   `efabb32f` and commit 3, with the new build's make log (switches 0)
   and the standard reader's build log: every object "same".
4. **The 426 and the kits.** `real_route_prod.sh` with the new make log
   and the standard reader: rows byte-identical to
   `evidence/cdda-combined-19dec/outputs/sdk/std-426.jsonl`. Each kit
   reader on its rows: identical to the combined round's.
5. **Looney Tunes.** `route_paths.sh` with the new make log: launcher
   READY `fab8c5b1…`, `FMV.BIN` READY `3c9f1ba7…`, `SPACERACE.BIN` READY
   `9ab18b18…34a7` with "exit rule family 19" and "layout rule D13", not
   stored.
6. **Tests.** `make test-native-direct-start`, `make
   test-shared-game-launch`, `make test-native-exit-rules` (layout rules,
   exit rules, CRT pre-arm and cache states), `make
   test-games-native-cache`, `tests/test_games_native_witness.py`.
   `tools/stage_distribution.py --verify-gui` passes on the packaged
   K-UI.
7. **Withdraw by 0.** With both switches 0, K-UI's objects equal the
   `3b9385f0698b` build except the build label's objects and
   `native_direct_start.o` (commit 1's row).
8. **Each switch alone** gives the step 0 results: `SPACERACE.BIN` stays
   UNSUPPORTED; the 426 unchanged.
9. **The real admission path.** K-UI's production admission against the
   packaged reader bytes on the card paths, as the combined round did
   (`realprod.sh`). The standard reader must take `SPACERACE.BIN`'s
   record.

## 5. Delivery

- A manual-copy ZIP, named in CST with the K-UI build, for example
  `kui-<build>-looney-tunes-round-a-2026-12-19-<HHMM>-CST.zip`.
- Changed: `KUI/boot.kui` and `KUI/runtime.kui` (identical, the new
  K-UI). Retained: every reader file, listed by SHA-256 in the inventory,
  checked against K-UI's selector. No KUP, banks, cards or user data.
- README in the ZIP: confirm the Diagnostics page's first line shows the
  new build before the run.
- Record the K-UI as "installed" in `docs/gui-lines.json` in the docs
  commit.
- **Sharing with design M.** If design M is ready in time, one K-UI
  carries both: this spec's commits 1 to 3 and design M's N1, each in its
  own commit, in either order. Reader M is a new file; the standard
  reader stays as it is. Then:
  - checks 4 and 5 run on the combined tree: only `SPACERACE.BIN` and
    design M's targets (1230, 1231, 891) move;
  - check 2 includes reader M's own rebuild;
  - the console run adds design M's launches; the controls stay at most
    two in all.
  - If design M is not ready, round A ships alone. It does not wait.

## 6. Console run

One launch. Background New, CD music On, Virtual VMU Off, RAM patches
Off.

| Run | Game | Settings | Look for |
|---|---|---|---|
| 1 | Looney Tunes Space Race (EU), `T15108D` V1.001 E, game program `SPACERACE.BIN` CRC-32 `BDDED551` | CD music On | K-UI starts the game with no Infogrames movie. Music on the title. Start a race: does it load, play music and take the controls? Does the music change between screens? Exit to K-UI. Note any silent screen |
| Optional | The same disc | CD music Off | The movie plays. Which piece plays on the title and in the first race? It is the music's reference |

- **Why the optional launch** [design]: step 0 predicts each piece one
  track lower than the disc's own (1.2, 1.6). The CD music Off launch is
  the only way to hear the disc's own piece on the same screen. If the
  owner already knows the soundtrack, skip it.
- **No other control** [design]: section 1.5.
- The picture may sit low: the known 50 Hz picture on the owner's TV
  [record: [pal-50hz-on-tv.md](pal-50hz-on-tv.md)].
- Bring back `launch-timing.txt`, the launch report and
  `KUI/SURVEY/STREAM.TXT`, and a photo of any stop page.

How to read the result:

| Result | Reading |
|---|---|
| Runs, music plays, same pieces as CD music Off | Accept. Round B not needed |
| Runs, music plays, different pieces (or a silent screen) | Accept the start. Round B's trigger (section 9) |
| A K-UI page names CD music | The direct start's checks refused (row, launcher or target). Read the launch report's "CD music:" line |
| Starts, then dead controls | D13's bind is wrong. A diagnosis at high |
| Hangs or resets later in play | Read [lease-starves-pool.md](lease-starves-pool.md) first; the pool fill is unmeasured |
| Exit does not return to K-UI | The family 19 pre-arm or E2's record. A diagnosis at high |
| Stops on a reader page | Read the page. If it names the check, a diagnosis at high |

## 7. Yield [estimate]

- One disc: Looney Tunes Space Race (EU), corpus id 677. It is the only
  copy in the corpus.
- Likely: it starts and plays with music (rules and reader all have
  accepted precedents; the pool lease is 2 % of the pool).
- Likely: the pieces are one track off until round B.
- Risks: the pool fill, this Audio64 version, and anything `FMV.BIN` or
  the launcher left in memory that the game reads (section 8).

## 8. Not established

- No console run of anything here.
- The music's correctness. The id caller at `8C151E08` was not traced.
  Which screen asks for which id is not known.
- Whether the game fills its pool. `EMU_LEASE` was not run.
- This Audio64 version (11.0.g.1) against the reader's Audio64 family.
- Whether the game reads anything else that `FMV.BIN` or the launcher
  left, beyond `8C0080F0..8C0080FD`.
- The boot sectors' CRC-32 on the owner's card: `E52F29A4` is the
  bundle's `IP.BIN`. No console record names it yet.
- Repeat launches: the record is never stored, so each launch builds it
  again. The build time is not measured; `launch-timing.txt` will show it.
- Saves (Virtual VMU Off), Background Standard, the 50 Hz picture.
- The checks in section 4: not run in this step except their prototypes
  (1.1, 1.4).

## 9. Round B: the trigger only

- **Trigger**: run 1 plays, and its pieces differ from the disc's own
  (CD music Off), or a screen is silent where the disc plays music.
- **Change** [design]: the stage writes `"\"`, 11 spaces, `1` and `5` at
  `8C0080F0..8C0080FD` after the `IP.BIN` check, for this row only.
- It is a reader change: new reader bytes, recipe comparisons, VGA and
  controls. It has no accepted precedent. It gets its own spec.

## 10. Effort, per step

| Step | Effort | Ultracode | Why |
|---|---|---|---|
| Round A build (commits 1 to 5, host checks) | high | off | a build from a written spec |
| Packaging and test list | medium | off | packaging |
| Recording the console result | medium | off | recording |
| A diagnosis whose page names the check | high | off | tracing |
| Round B spec, if triggered | max by the 14 December rule (no precedent), or high (a 14-byte write at a fixed place); the owner's call | off | a new mechanism |

No step here is judged to need the strongest model.


## 11. Amendments from the round A build

Written 19 December 2026, CST, by the build of sections 2 to 4 (branch
`ltv-build`, commits `24cd9e0d` to `190f0b61`), which shares one K-UI
with design M (section 5) and the Viva stack spec. Each is the smallest
choice consistent with precedent where the spec did not fit the base.
None changes the design. Evidence:
[evidence/cdda-looney-tunes-round-a-2026-12-19/build-checks/](evidence/cdda-looney-tunes-round-a-2026-12-19/build-checks/README.md).

1. **The base is design M's K-UI source, not `efabb32f`.** The commits
   sit on `7ad39aa8` (K-UI `6e6ba115ca11`'s source, N1 on), as section
   5 allows. Check 3 compares commit 3 with `7ad39aa8`. Check 7's base
   is `7ad39aa8` built in the same worktree with the same build ID as
   the new K-UI, so that only source can differ.
2. **Check 7 compares objects without debug sections**
   (`sh-elf-objcopy -R .comment -g`), as design M's record did. Raw
   objects also differ in debug line numbers wherever a header moved
   (`vmu_native_exit.h` gains a declaration under the switch). Without
   them, only `native_direct_start.o` differs [host-checked].
3. **Check 2 rebuilds 13 readers:** the combined round's 12 (standard,
   Expendable, CART, C, D, F, G, H, I, J, L, V) and reader M, each by
   its own recipe, against design M's list
   (`evidence/cdda-sg2-round-1/outputs/reader-builds-c4.txt`).
4. **Check 4 with design M.** Besides the 426 with the standard reader
   (no limit), the standard reader and reader M run at the two boot
   limits design M used (7,704,576 and 4,730,880 bytes). Every file
   equals design M's own run with its K-UI. So, against the combined
   round, only design M's three targets (1230, 1231, 891) move in the
   corpus, and `SPACERACE.BIN` outside it [host-checked].
5. **Check 9 is the runs of checks 4 and 5.** The combined round's
   `realprod.sh` is `real_route_prod.sh` over the 426 and the kits with
   the packaged reader files. Checks 4 and 5 use the same packaged
   bytes (standard `3d55f24f…`, M `f64a4fc7…`, the kits from their
   evidence folders). The standard reader takes `SPACERACE.BIN`'s
   record there (check 5).
6. **Two existing fixtures change under the E2 switch** (commit 3),
   each with the original kept in `#else`:
   - `tests/test_vmu_native_exit_rules.c`: rule h's refusal with begin
     at the image end − 4 had zeros after begin, which E2 now admits in
     the rules call. Its last byte is made nonzero, so it stays a
     refusal case.
   - `tests/test_games_native_cache.c`: the exit-rule tests author
     families 19 and 20 with an arbitrary begin literal. They are
     written in Kao's form (begin at the image end), so "stored as
     today" is what they test.
7. **Test wiring.** Two cache builds (`test-games-native-cache-hook-entry-root`,
   `test-games-native-cache-crt-zero-bss`, both in
   `test-gui-launch-preparation`) and two states in
   `tests/run_native_exit_rules.sh` (`hook`, `zerobss`). The witness
   test counts the users of `GMCACHE_LIST_FIXTURE_FLAGS`, so it names
   the two builds, in a test-only commit (`190f0b61`) after the pin.
   That file is not a reader input [host-checked].
8. **Delivery is held.** The build stops before packaging: no ZIP and
   no `installed` entry in `docs/gui-lines.json`. The delivered K-UI is
   the one that also carries the Viva stack spec (its section 6).
9. **`--verify-gui` runs on the delivered K-UI.** Check 6's
   `tools/stage_distribution.py --verify-gui` ran on the K-UI that
   carries this round and the Viva stack (`6cb08771e479`), not on
   commit 4's intermediate build. It passes.
