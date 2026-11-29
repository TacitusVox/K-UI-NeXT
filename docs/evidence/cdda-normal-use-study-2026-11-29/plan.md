# The plan agent's draft, as returned

Written from the four studies above as their sceptics corrected them, before the completeness critic read it (`critique.md`). Superseded where `docs/cdda-normal-use-plan.md` differs.

# CD music in regular games: the plan after Test 90 (VGA set aside)

Each statement carries a label for how it was checked:
- **[console]** the owner's reports, as decoded in the repository
- **[host build]** builds, `nm` or disassembly
- **[host model]** arithmetic on the host
- **[code]** reading the source
- **[doc]** a quoted record
- **[inference]** my own reasoning

The four reviews are used as their sceptics corrected them. I edited, staged and committed nothing (`git status` is clean). I left `build/m90` unchanged (still `e33fec99…`). My only output is `/home/user/K-UI-NeXT/build/review7/plan/m90-worker.dis`, a disassembly of the delivered Test 90 worker.

## Short answer

1. **Run the card-error check now. It needs no build.** Compare Test 89's file against Test 90's in Mr. Driller and ChuChu Rocket, in one session. With only the non-VGA TV the comparison is clean: for these two games the two files differ at run time only by the timer study [host build, sceptic C11].
2. **Step 5 cannot simply move the player into the shipped reader.** Three things stop it:
   - **Room.** The installed worker has 384 bytes free beside the virtual VMU. The music needs about 10.3–11.1 KB there [host build; I re-read 384 and 64 myself].
   - **Card.** The installed read-ahead reads about two blocks per heartbeat by programmed transfer. In optional work it never seeks and never sends a card command (`native_readahead_aux.c:376-466`) [code, doc]. It cannot fetch 176 KB/s of audio from another place on the card. The music runs on the Toy test reader's DMA stream and its sliced low reader. The production auxiliary refuses to compile with that low reader (`#error` at `native_readahead_aux.c:31-33`; `toy_cdda_aux_card.inc:34` requires it) [code].
   - **Report.** Every CD music build depends on the Toy worker's report save. The makefile forbids that save beside the virtual VMU (`Makefile.vmu-native-toy-suite:447-448, 491-492, 505-506`) [code].
3. **Recommended: option C.**
   - The music goes in an image of its own inside the 284 KiB lease.
   - That image lives in a separate CD music reader. It is the Toy test reader with the installed VMU worker in place of the Toy worker (Test 82's composition).
   - CD music On chooses it. The installed `f8807cb16561` module stays untouched and serves CD music Off.
4. **Next builds, one change each:**
   - 91: the music moves out of the worker, and the study goes.
   - 92: the report is saved without the Toy worker.
   - 93: Virtual VMU On runs beside the music, through a save.
   - Then the K-UI route and the module for normal use, once the owner decides the points in section 4.
5. **Estimate.**
   - Step 5 acceptance: about 7 console rounds. That is 5 if nothing regresses and the Toy reader's owed rules are already closed, and 10 if not.
   - AUDIO64: 2–3 more.
   - Step 6: at least 5–7, after a host study [inference].
6. **What sets the pace** is console rounds (one behaviour change each) and the owner's decisions. Faster building does not shorten it [inference].

## 1. Step 5: how to build it

### Room, in bytes

| Part | Installed f8807cb16561 | Test 90 | What the music needs | How checked |
|---|---:|---:|---|---|
| Worker (72 KiB): free | 384 | 64 | About 10,300–11,100 beside the VMU. A link of the installed worker with Test 90's three music objects overruns by 10,912–10,944 | host build |
| Virtual VMU code in the worker | About 13,100, plus about 2,400 in passive.o | Compiled out of every Toy CD music build | — | host build |
| Auxiliary code: free | 1,888 of 8,192 | 288 | Card side 2,028; the Toy stream about 6,400–6,700 | host build |
| Auxiliary data page: free | 3,128 | 32 | — | host build |
| Auxiliary stack: deepest / usable | 964 / 4,080 | 1,052 / 1,776 | — | host build (repository tool) |
| Arena | 196,608 of block cache (384 blocks) | 184,320, holding a 62-raw-sector window, stream buffers and tables, "keep", and a 32 KiB ring. About 52 bytes free | Ring 32,768 plus about 4,000 | host build; my arithmetic from the `toy_wire_ahead.inc` offsets |
| New low resident | 32 below its stack (about 800 if the stack moved up) | Test 66's sliced reader, 772 larger | The sliced token | host build |
| Lease | 0x47000. K-UI accepts only the compact value, with a flags word of 0 (`native_dual_reader.h:48-56`) | same | — | code |

### Heartbeat

| Fact | Value | How checked |
|---|---|---|
| Rate during music | 59.3–59.8 per second (KOF, ChuChu, Driller, Tetsuman); 58.6 Sega GT; 54.8 Nasubi | console |
| Masked window | Mean 1.06–1.60 ms, longest 3.14–3.41 ms. About 73–80 ms per second of music; KOF about 95 | console, host model |
| One late heartbeat tolerated | About 121 ms (Driller), 140–209 ms (MANATEE 1), but only about 48 ms just after KOF's key-on | host model on console rows |
| Skips (SR.BL, G2 DMA, stack) | 0 in all 28 output reports of Tests 85–90 | console |
| Call sites | Two exist: the fast completion of controller-only batches, which runs in both VMU modes, and the reader-only mixed completion, which needs the Toy switch MIXED_PAD. There is no call in the VMU-On completion of batches that carry the virtual card's traffic, and that completion runs no read-ahead TICK either | code (`vmu_native_passive.c:2565-2594`, `2611-2656`, `2670-2770`); host build: two call sites in the delivered worker, at 8c10457e and 8c10461c |
| GD entry and SCI interrupt | Both run with SR.BL set, and the output refuses to run then | code, host build |

**Correction to a reviewer.** The fast site is not VMU-On-only, and it is reachable in Toy builds:
- The split capture does not test `reader_only()` (`vmu_native_split_controller.inc:51-56`) [code].
- The repository's call-site test counts 274 fast and 277 mixed completions, each calling the consumer [doc].

Which site served each console session is not counted. What has never run with music is the VMU-On completion, and it has no call at all.

### Options

| | A: in the combined worker | B: one service, two hosts now | C (recommended): own image, in a CD music reader of its own |
|---|---|---|---|
| **Where** | The worker, beside the VMU and the read-ahead | An image in the Background arena, plus a music-only lease | The image in the lease's arena. The installed VMU worker plus three call sites. The Toy auxiliary, stream and sliced residents as in Tests 85–90 |
| **Room** | 384 against about 11 KB: does not fit. Making it fit means moving the map and the auxiliary and cutting the cache, which is C's move done inside the worker | Background host: as C. Lease host: about 25–28 KB reading block by block (unmeasured) up to about 60 KB the Toy way, all from the game's own pool | Worker: call sites only, about 100–200 of its 384 [inference]. Image: about 11–12 KiB, taken from the window: 62 → about 57 raw sectors, so the largest request it serves falls from 60 to 55 sectors [host model, code]. A bigger lease would be refused by the installed K-UI |
| **Card** | Needs the Toy stream. The installed auxiliary can neither hold it nor take the sliced reader | Same. On the Standard routes there is no SCI route at all | The Toy stream, as on the console |
| **Heartbeat** | The fast site exists. The mixed and VMU-On sites must be added; the stack at the VMU-On site is unproven | Lease host needs: a BL-clear exit tail in the shared low resident (32 B free), a rate limiter below one field, and a TMU1 backstop that shares the stream's timer. Idle-call cadence is unmeasured; Driller sends 0.12–0.16 commands a second during music | As A |
| **Section 2 contract** | Worker and auxiliary spans and the cache all change: new bounds, relocation, stack, allocator and lifetime proofs. VMU Off and VMU On both change, because one file serves both | As C, plus a fifth configuration (the music-only lease) with its own proofs. Pool sizes are recorded for four programs only; Tokyo Xtreme Racer's pool leaves 272 bytes (host reading) | Lease size unchanged, so no pool or K-UI geometry change. A third relocated image needs bounds, relocation, stack, the arena's partition and its release. Music with VMU Off and music with VMU On become two more requirements. A music image that is not used stays reserved and must be reported as such |
| **K-UI and scope** | Replaces `retail-native-dual.kui`, which collides with the checkpoint; or a new file, which needs menu work | As C, plus a standalone-plus-lease route | CD music On with Background New selects the new file. That needs the `shell.c` coupling (menu work, owner's word; the CE line shares those lines), reasons, and `check_gui_lines`. Builds 91–93 need none of it |
| **Preserves** | Must change f8807cb16561 | As C | f8807cb16561 untouched. Also preserved: the Toy Commander and MDK2 adapters, Smash, CE, the eleven retained files, the bindings, physical VMU behaviour, virtual saves |
| **Reaches** | The Background route only: 82 structural; 77 with the installed module (80 with the SDK-proof and heap records a test stage carries); 56 MANATEE alone plus 16 with both drivers; 6 games on the console | Plus up to 125 games of the 215 that route to standalone today (97, plus 28 refused today for pool overlap). Upper bound: no heartbeat gate, and 45 of the 215 have only one short audio track | As A now. The same image is what step 6 would host |

**Why C.**
- It is the only option that fits beside the virtual VMU without growing the lease.
- It keeps the checkpointed reader byte for byte.
- It uses the one audio card path the console has proved, in six games over six rounds.
- It produces the piece that step 6 would host, without committing now to a heartbeat nobody has measured.
- It matches the roadmap's own wording for step 5: "the menu's CD music setting choosing it".

**Costs of C the owner should know:**
1. Its read-ahead is the Toy window, not the 192 KiB block cache, so loading must be compared against the installed reader.
2. The Toy reader's owed rules from `fmv-stream-reader-plan.md` must be closed before it is offered for normal use:
   - a standing stream ended after a time;
   - images without a valid EDC;
   - the borrowed timer checked by its registers;
   - a stop page of its own;
   - Toy Commander's pump beside the installed worker.

   Some may already be closed by Tests 83–90's switches; I did not check.
3. By design it rebuilds about 6.25% of blocks from their CRC: one byte is lost per 8 KiB run [code, console].
4. It needs A2 and A1 twins of the file.

## 2. The next builds

**Rules for every build:**
- Merge current Main first. Remote `main` is still `31279870`, which HEAD contains (I checked with `git ls-remote` today).
- Run the host checks, including `make test-game-vga` and `tools/check_native_test_vga.py`.
- Keep evidence and documentation commits separate from compiled ones.
- Deliver a module-only manual-copy ZIP, with `check_gui_lines.py --installed-has` and a README asking for the Diagnostics page's first line.
- No title-specific opt-in: Toy Commander's movie hooks are never the delivery mechanism.

**Settings for every round:**
- The SD card and images as in Tests 85–90.
- Background loading On – New (X), with CD music Off. The test module stands in for `retail-native-dual.kui`, and the owner keeps his own file.
- Composite or S-video.
- K-UI `aaaba0ea3640` or `53a33ec708ab`, the same one for every module in a session.
- A new blank STREAM.TXT.
- Cold boot for each launch, about 2 minutes of music each, and the report saved while music plays.

| # | The one change (baseline) | Question | Games | The report must show | It fails if |
|---|---|---|---|---|---|
| S0 | None: Test 89's file and Test 90's | What doubled Test 90's card errors | Mr. Driller and ChuChu, files alternated 89, 90, 89 | The outcomes table below | — |
| 91 | Base: Test 89's behaviour at the current base (study out, its `CD W` row back). Change: the music's code and state moved into an image of its own in the arena | Does the move change anything? It frees about 11 KB of worker room for the VMU | Driller, ChuChu, KOF; Virtual VMU Off. Test 89's file runs again in the same session | Within Test 89's same-session values: rebuilt ±1 point; re-reads; 59–60 heartbeats/s; L2; longest masked window ≤3.4 ms; no ring begun again (Driller, KOF); ChuChu ≤1 dry; game reads and CRC 0 unchanged; window counters reported | A ring begun again where 89 had none; rebuilt or re-reads up; slower loads; the game's sound or play wrong; a stop |
| 92 | The report and its gesture move from the Toy worker into the music image. The gesture must not collide with the installed worker's own held-report stop (`passive.c:2715-2722`) | Can results be saved without the Toy worker? | Driller, KOF, Tetsuman (VMU in before launch) | The same rows as 91, and the file intact | The report missing or damaged; any of 91's failures |
| 93 | Virtual VMU On: the installed worker in place of the Toy worker, with music calls at the fast, mixed and VMU-On completions. Control in the same session: HEAD's installed recipe with no music, because it carries Main's worker changes since e79da8ce (`09b8bdbd`, not in any delivered reader) | Does the music keep up beside the virtual card, through a save? | Tetsuman, ChuChu, Driller (games that save to the virtual card in its slot); Virtual VMU On; back up the virtual card files first | Heartbeats by completion kind; longest wait between looks during the save; card loans to the virtual card; rings run dry or begun again; the save made, power off, and the reload shows it | A save lost or damaged; a stop; the music stops for good; heartbeats near 0 outside saves |
| — | The owed reader rules above, each its own build where it is not already closed | — | — | — | — |
| 94 | K-UI: CD music On with Background New selects the new file (93's module under that name), with reasons where it cannot | The route and its reasons (menu work, owner's word) | One admitted game, one refused, Toy Commander or MDK2 | The Diagnostics line, the launch log, the module path and CRC | The wrong module; adapters lost; CE routes changed |
| 95 | The module for normal use: Toy admission, hooks and report removed; a result record; A2 and A1 files | Acceptance as section 3 of the roadmap has it | 93's games, VMU On and Off | Launch, music through loading, a save, a power cycle, the reload; first and repeat launch phases against the installed reader with CD music Off; path, build and CRC | Any of those lost; loading worse than the owner accepts |

**Why 91 stays within the one-change rule.** Removing the study reverts to a baseline already measured: S0 measures exactly that behaviour, since Test 89's file is it, apart from the inert stage. The only new change in 91 is the move.

### What the card check's outcome does to build 91

All figures in the first column are console results. Predicted bands are inference.

| Result | Reading | Effect on 91 |
|---|---|---|
| Test 89's file about 6.4–6.9% rebuilt with ≤0.4 re-reads/s, and Test 90's file 11–12.3% with 1–1.5/s (Test 90 at 8–10% reads the same way) | The study's late chip reads land during a card run | Build as planned. Add the rule "no sound-chip read while a card run may receive" to the output and to AUDIO64's design |
| Both files about 6.5% | Not the study. Test 90's own session differed, most likely the VGA display, which is now gone | Build as planned. The VGA question is parked with VGA |
| Both files about 12% | Something at the console changed since Test 89's round (card, adapter, cable) | Hold 91 until it is found: compare programmed-block time (1.22 ms), the game's own overrun rate (2.1%), and `CD W`'s overruns inside runs (about 20/s predicted). From then on, every round runs its baseline in the same session |
| Test 89 normal, but its `CD W` row shows far more than 3 overruns a second inside runs | A second cause outside the study | Hold 91 and isolate it first |

Baselines [console]: Driller 6.38% rebuilt and 0.18 re-reads/s under Test 89, 11.79% and 1.20/s under Test 90. ChuChu 6.74% and 0.31/s, then 12.06% and 1.28/s. The game's own reads were 203/2 and 11,621/245, CRC 0, 1.22 ms per programmed block.

**The timer study is removed in 91, whatever the outcome.**
- Its question is answered: no chip timer reads back as a count, so step 4's clock is TMU0 corrected.
- It is the prime suspect for the doubled errors.
- Removing it gives back Test 89's 256 bytes of room, and the `CD W` row that the card question needs.

Test 89's TB reads come before the card visits; they leave with the Toy report in build 95.

### Side builds

Each is its own round, built off 91, not stacked on 92–93:
- **Cadence counters for step 6.** Read-only counters in RAM only: GD calls and idle calls while the drive plays, gaps over 33/66/133/266 ms, and which timer each audio stream borrowed. Games: Driller, ChuChu, Sega GT, Tetsuman, KOF, POD.
- **AUDIO64.** See section 3.

## 3. Where the rest fits

- **AUDIO64 (step 4): after 93.**
  - It first needs a second host reading of `reading.md` §4, which only one reviewer has done.
  - The first build: a ring at 0xD000–0xFFFF; channels 62 and 63 by their playing bytes, keyed again after a group stop; the clock from TMU0 corrected. 0x18C, SCIEB and the cursors are read alongside, read-only, and never during a card run.
  - Games: Toy Commander (1.80d.2), Shadowman or Toy Ranger (1.80g.3), and one game that carries both drivers.
  - It takes 2–3 rounds, and the six hybrid builds (with MANATEE 1's layout) are a family of their own.
  - It reaches the 10 AUDIO64-only games of the 82, plus those of the 16 two-driver games where AUDIO64 is the one that runs. MDK2 keeps its adapter.
  - After 91 the music image can grow at the window's expense, about 0.43 sectors per KiB.
- **Step 2's leftovers.**
  - The pans by ear (KOF, Tetsuman) and a play seen ending under the hold need no build: ask for them in any round.
  - The stream kept through a key-on (least lead 56–60 ms there) and KOF's overruns inside a run (about 75/s, about 10 re-reads/s, no ring run dry) wait until after acceptance, unless a round shows a gap.
  - Step 3's unrun builds (MANATEE 1 before 1.01.37, NAMIHEI, 2.00.0b, 2.02.04, 2.02.05) are extra games on any round, with no build.
- **Where the VMU work meets this.**
  1. **The hot-plug stop.** `fail(0x47)` fires on a missing or garbled port-A reply in a controller-only batch. That check is the installed New reader's own [code; host model by two reviewers; one sceptic wants a photo]. Under C the music reader's worker is the installed worker, so the stop comes along with it.
     - The no-build check (`reading.md` §3: installed reader, Tetsuman, a VMU inserted at the start-up screen, three repeats plus a Background Off control, with photos) can share S0's session.
     - Until it is fixed, put the VMU in before launch.
     - Separately, with Virtual VMU On, a VMU pushed into the virtual slot stops the game by design.
  2. **Virtual VMU On with music is build 93's question.** What is new there:
     - there is no music call at the VMU-On completion;
     - the virtual card's SD writes take the card from the audio stream (Test 82's loan). The ADPCM ring covers only about 177–270 ms;
     - the stack at the new site;
     - the save journal's ordering.

     Outside VMU access, controller-only batches probably dominate: Silver's observer saw 28 sub-unit requests in about 1,228 schedules [console, doc; inference for other games].

## 4. The owner's decisions, and the estimate

| Decision | Recommendation |
|---|---|
| 1. The form of step 5: A, B or C | C |
| 2. Bring the Toy reader's stream and sliced residents into a module for normal use (FMV plan decisions 5–7, for this module only), or design a new audio path in the installed reader | Bring it in, as the separate CD music module. A new path means a host study and at least 2 more rounds |
| 3. How music is chosen: CD music On selects the new file (menu change), or the module replaces `retail-native-dual.kui` and plays with CD music Off (no K-UI change, but it hits the checkpoint, and "Off" no longer means silent) | CD music On, with the K-UI built under `check_gui_lines`. Keep the file swap for test rounds only |
| 4. The f8807cb16561 checkpoint | Keep it unchanged, as the CD music Off reader and the loading baseline. Say which file is on the card: `09c1480c` or Main's `8afd7790`. Their game-time parts are the same and both name f8807cb16561, so the launch record's module CRC tells them apart |
| 5. Main's worker changes since e79da8ce | Accept them with 93's same-session control |
| 6. Virtual VMU On in step 5's acceptance | Required: it is the owner's usual setting |
| 7. Order | S0 → 91 → 92 → 93 → AUDIO64 → 94/95. Step 6's host study runs alongside; its cadence round once 91 exists; its builds last |
| 8. CD music On where no music can run | Refuse with the reason and the setting, as K-UI does today. Driver-level silence is known only in-game (result record) |
| 9. The Diagnostics line | A launch-time reason first. The in-game result later: it needs a reader record plus a K-UI read, which is startup or menu work |
| 10. ADPCM only, or 16-bit as well | ADPCM only. The 16-bit way stays a Toy switch |
| 11. Music prepared ahead | Not now |

| Stretch | Console rounds |
|---|---|
| S0 | 1 session, no build |
| Builds 91, 92, 93 | 3 (4 if 93 needs a second pass) |
| Owed reader rules | 0–3 (I did not check what Tests 83–90 already close) |
| Builds 94 and 95 | 2 |
| **Step 5 in all** | **About 7 (5–10)**; each regression adds one. The roadmap said 2–3 and `reading.md` 3–4: because the audio's card path is the Toy reader, step 5 contains the FMV plan's own module, the VMU beside the stream, and the report's move |
| AUDIO64 | 2–3 |
| Step 6 | A cadence round, then at least 5–7 after a host study |

## Could not establish

- Which completion site served each console session.
- How many controller-only batches a Virtual VMU On session completes.
- The stack depth at a VMU-On site.
- Whether Tests 83–90's switches close the owed rules.
- How long a virtual-card save holds the card.
- The Toy window's loading performance against the 192 KiB block cache.
- Whether Main's `09b8bdbd` worker change has run on a console. It may already have run inside the Toy workers; not checked.
- S0's outcome.
- Which reader file is on the owner's card.
- Pool sizes, idle GD-call cadence and spare timers (for step 6).
- No game executable is here, so there are no original-backed linked tests.

## Scope notes (AGENTS.md)

- **Checkpoint.** Builds 91–93 stand in temporarily, as Tests 79–90 did. Replacing f8807cb16561 (option A, or C without the menu change) needs the owner's word.
- **Menu and startup.** `shell.c`'s CD music coupling and a Diagnostics line are menu work. A startup read of a reader record is startup work. Both are excluded until the owner authorizes them.
- **K-UI.** Any K-UI build needs `check_gui_lines`, an `installed` record in `gui-lines.json`, both aliases and engine revision 3, and admission tested on the packaged bytes.
- **FMV stream reader plan.** It is not approved; C needs its decisions 2 and 5–8 for the new module.
- **Section 2.** Two new requirements: music with VMU Off, and music with VMU On.
- **User data.** Back up the virtual card before 93.
- **Delivery.** Manual-copy ZIPs, CST filenames, no KUPs, banks or user data.
- **VGA.** The stage stays in every build; host VGA checks only, no console VGA test.
