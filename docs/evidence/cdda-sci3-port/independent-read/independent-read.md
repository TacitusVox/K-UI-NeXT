# Independent read: the CD music readers on SCI3, port spec

Read finished 22 December 2026 (CST). Read-only: nothing in the repository was committed, pushed or
edited. No scratch worktree was made. No reader was built.

- **Subject.** `docs/cdda-sci3-port-spec.md` at `20068c59` (branch `claude/hopeful-franklin-iw92h9`), with
  `docs/evidence/cdda-sci3-port/`. "Spec L…" below is a line of that file.
- **Tags.** [code] read at the cited line. [count] my own count on the spec's evidence files. [host] a host
  compile, syntax only. [records] a record says so. [inference] reasoned, not measured.
- **What this read ran** is listed near the end, with what it did not check.

## Verdict

**Ready after named amendments.** No finding blocks the build as it is designed. Seven amendments (M1 to
M7) belong in the spec before the owner decides and the build starts. Twelve notes follow.

The design itself held up. The option copies the old engine. D1-a is safe for data by the code. The recipe
does what 5.1 says for the standard reader. The digest rules are as 1.3 says. The gaps are in what the
spec does not say about SCI3's console record, in two checks the build lacks, and in the host scenarios.

---

## Must fix in the spec

### M1. SCI3's lending code has no passing console run, and C1 does not require the saved report

- **Severity.** Must fix in the spec, before the owner decides.
- **The claim.** Spec L29 ("In short") and L251 (3.2) class the port claim, release and lending as covered
  "as is". The spec names neither SCI3's console standing for that code nor the one failed run on
  record. 8.1's six pass rules (L800-811) do not ask that the report was saved. R10 (L866) names the
  saved report only for stack depth.
- **Evidence.**
  - The CD music New resident is built as a lender: `KUI_VMU_NATIVE_PERSISTENT_PROBE=1` (spec L159-161;
    `src/experimental/sci3/sci3.c` L64) [code].
  - SCI3's one console pass is the stand-alone New reader on Dead or Alive 2. That reader does not lend
    (`docs/sci3-stage1-result.md` L8-15; no recipe named `Makefile.native-standalone*` sets the switch)
    [records; code].
  - The one console run of a lending module of this driver failed. The Virtual VMU On Standard reader with
    SCI4 went to a black screen after Bootstrap on Skies of Arcadia. The control of the same build got
    further: it ran into the opening movie, where it stops with a failure the owner already knows
    (`docs/evidence/sci4-off-spec/console-2026-12-20.md` L62-88) [records]. The cause is open
    (`docs/sci4-off-spec.md` L710). The record places it "in the new driver, in SCI3's block base or in
    SCI4's step" (`docs/sci4-off-spec.md` L172-178).
  - The Virtual VMU Off packages have not run (`docs/sci4-off-test-delivery.md` L7, L72;
    `docs/sci4-off-delivered-test-delivery.md` L7, L66) [records].
  - Code the failed module and the CD music form share: the byte clock `raw()` (`sci3.c` L374-395), the
    claim and the release (L400-456), the release's read-back that only a lender builds (L412-422), and
    the lent byte functions (L777-792, L817-819). Code they do not share: the lent block function, which
    only the block profile lends (L793-816; a stream reader's table holds none, as today), the block
    capture, SCI4's step and the stream [code].
  - What differs from the old driver at the lending face [code]: the claim ends in the fast setting
    with a check that can fail and latch the fault (`sci3.c` L449-455; the old claim ends in the slow
    rate and cannot fail there, `pp/cdda-new-sci_sd_bus.i`); the lent byte uses one combined flag wait
    and never rewrites SCR (`sci3.c` L374-395, L779-784; the old `transfer` calls `prepare` first); the
    lent select has no wait for the transmitter (L778), and the release has none before the port goes
    off (L400-407; the old release waits, `pp/cdda-new-sci_sd_bus.i`, `kui_sci_sd_release`). SCI3 can
    leave those waits out because its byte clock ends every byte with the transmitter seen empty
    (L383-390). The rest of the release and its read-back follow the old driver's steps (`sci3.c`
    L408-425; old read-back at `pp/cdda-new-sci_sd_bus.i` L996-998). A latched fault makes the loan
    refuse (`src/loader/retail_async.c` L1302-1318). By reading I found no difference on the wire for
    the report save. It has not run.
  - In every mode 66 reader the report save is the only loan. `reader_only()` is constant true
    (`src/loader/vmu_native_passive.c` L420-424), so the save worker's own lease refuses (L1017). The pump
    visit passes no transaction and takes no loan (`src/loader/vmu_native_reader_capture.inc` L288-289, L346;
    `src/loader/vmu_native_background_resident.c` L181-185). The report save takes the lease
    (`src/loader/toy_suite_report_save.inc` L1364) [code]. The compiled worker source uses the lease's
    address at three places only: the pump, that lease and the report save
    (`pp/cdda-worker-vmu_native_passive.i` L6207, L7625, L8861).
  - The save checks the card through the lent bytes before it writes: the card's identity, then its two
    placeholder sectors against stored checksums. It reads both sectors back afterwards
    (`pp/cdda-worker-vmu_native_passive.i` L7544-7586) [code]. So a broken byte clock stops the save
    before a write. A write to a wrong sector is not likely [inference].
  - The page says which: `REPORT SAVED TO SD` or `SAVE FAILED / FILM BOTH PAGES` (`vmu_native_passive.c`
    L1869). `tools/toy_survey.py read` names each slot's state (L11-17). The accepted 19 December runs
    record "saved" for both games (`docs/cdda-combined-19dec.md` L69-75) [records].
- **Why it matters.** The saved report is C1's only view of the lent port. Without a rule, C1 can pass
  with that code broken. A later reader that lends in play would then fail in play.
- **Fix.**
  1. Cite the 20 December record in "In short", in 3.2 and as a risk row in section 10. Say which code is
     shared and which is not.
  2. Add pass rule 7: every launch shows `REPORT SAVED TO SD`, and `toy_survey.py read` lists its slot as
     "report saved". A failed save on SCI3 with a saved control is a failure of the lent port: stop, do
     not stack.
  3. Say in 8.1 that C1 is the first console run of SCI3's lending code in a stream reader. Say that it
     runs only at the report gesture, so a fault there cannot stop play.
  4. Say in 8.2 that a reader that lends in play needs a stage of its own.
  5. Close the open items at spec L184 and L903 with the code above.
  6. Add a decision row (see N10).

### M2. No stack check on the real build

- **Severity.** Must fix in the spec.
- **The claim.** Spec 4.3: the New resident's deepest path goes 212 → 196. Spec L390: "The CD music recipe
  does not run the walk". R13 (L869) leaves the walk out. The stop rules (L593-600) bound size only.
- **Evidence.**
  - 196 is the sketch's figure. The sketch lacks items 4, 5, 6, 8 and 9 of 5.2 and keeps other storage
    (spec L376-380) [code: `links/sci3-toy-sketch.diff`].
  - The recipe's `.kui` target runs no stack tool: only the three symbol tools, the two relocation tools,
    the profile template, the record, the package and the VGA check
    (`docs/evidence/cdda-sci3-port/recipe/make-n/delivered.txt` L49, L138-202, L343-346) [count].
  - The auxiliary's own stack bound charges every low function it calls 352 bytes and trusts that figure
    (`tests/test_toy_cdda_stack_bound.py` L16-20, L38). That test sits in another target
    (`Makefile.vmu-native-toy-suite` L1926-1951), not in the `.kui` target [code].
  - My own walk on the evidence call graphs agrees with the spec for the sketch
    (`out/depth-std-new-toyslice.txt`): `deliver_work` 124, fetch 76, poll 48, take 44, stop 68, the lease
    gateway 204. All are far below 352. The risk is small. It is still unchecked on the real code [count].
  - The check costs seconds. The delivered recipe already compiles with `-fcallgraph-info=su`
    (`delivered.txt`, 123 commands) and the spec's script exists (`scripts/stack_gate_cdda.py`) [count].
- **Fix.** Add to 5.7: run `scripts/stack_gate_cdda.py` on the built New resident against today's. Record
  the depth of fetch, poll, take, stop, `deliver_work`, the cursor feed and the lease gateway. Add stop
  rule 6: a deepest path above today's 212 stops the build for a report. The walk's own rule must hold in
  any case: the deepest path plus 64 within the room the reader has (`tools/check_retail_stack.py` L50,
  L366-367; its default room is 352 − 48, L394, which allows 240). Name the room for this resident in
  the spec. This is a check the spec did not name, so it needs the owner's word (N10).

### M3. The proofs compare builds with one label; the file for the console carries another

- **Severity.** Must fix in the spec.
- **The claim.** Spec 7.2 (L711-721): the `KUI_SCI3=1` and `0` builds differ only in `resident-sci.bin`,
  the stage and the entry, and the `0` build equals the delivered `78b9fec622e6`. Spec L764: the C1 file is
  "labelled with its source commit".
- **Evidence.** The label is a compile flag of 121 commands and the package's stamp
  (`delivered.txt`: `-DKUI_BUILD_ID='"78b9fec622e6"'`, L344 `--build-id`) [count]. The residents, the
  worker and the stage print it (`src/loader/retail_display.c`, `toy_suite_report_save.inc`,
  `toy_survey_stage.inc`, `vmu_native_heap_probe_stage.c`) [code]. So the `0` build equals the delivered
  bytes only with label `78b9fec622e6`. The 7.2 comparison holds only if the `1` build has the same label.
  The file that goes to the console is then a third build, which no proof covers. Stop rule 2 would fire
  on the worker and the Legacy resident if the two labels were compared.
- **Fix.** Name three builds in 7.2:
  (a) switch off, label `78b9fec622e6`: equals the delivered bytes;
  (b) switch on, the same label: the program-by-program comparison with (a);
  (c) switch on, the new label: the console file. Compare (c) with (b): every difference is the label's
  twelve characters or follows from them, accounted word by word.
  Also say at which commit (c) is built, so that its label names a commit that holds the recipe.

### M4. Host tests: scenarios, mutants and one check are missing

- **Severity.** Must fix in the spec. Section 6 is the main guard of this port.
- **The claim.** Spec 6.2 lists nineteen scenarios and 6.4 sixteen mutants. Spec L617-618: whether the
  old engine builds on the host is not established.
- **Evidence and what is missing.**
  1. **The report save's own sequence.** At the gesture the scheduler quiesces the auxiliary, calls
     `kui_sci_stream_stop()`, requires state 0, releases, and the gateway claims again for the borrower
     (`retail_async.c` L1292-1322; `vmu_native_background_resident.c` L209-227). With music playing the
     stream stands in state 3, and the port is as the auxiliary's hand-back left it
     (`src/loader/toy_wire_ahead.inc` L253-280; `src/loader/toy_wire_stream.c` L418-453). SCI3's byte
     clock never rewrites SCR and needs TDRE seen set (`sci3.c` L374-395). The old bus rewrote SCR before
     every byte (`pp/cdda-new-sci_sd_bus.i`, `prepare`). Scenario 19 checks SCI3 → auxiliary only.
     Scenario 15 is a loan "between two blocks". By reading, the hand-back ends with SCR 0x30 and TDRE
     read set, or with `port.fault` set, so I found no divergence. No scenario shows it. C1 takes this
     path on every launch. The lent part should be the save's own: the identity, two sector reads, two
     writes, two reads back. The existing SCI3 loan scenario only reads (`tests/test_sci3_stream.c`
     L562-581).
  2. **`stop()` entered in each state**: 0, 1, 2 (its own block in flight, and the auxiliary's), 3, 5, 6
     and 7. The loan, the quiesce and `toy_resume_retry` call it (`retail_async.c` L1292-1322;
     `src/loader/toy_movie_ahead.inc` L176-187; `src/loader/toy_resume_verify.inc` L99). Scenario 7
     names no state. Its wait should also be longer than 64 bytes, or "one visit" is not tested.
  3. **A fetch entered with the budget already spent.** The scheduler sets 64 once a visit and may fetch
     twice in it: the block, then the next one ahead with the result ignored (`retail_async.c` L824,
     L838-862, L943, L947). The second can enter with 0 left.
  4. **The fetch ahead left pending**, then the next visit's take and the resumed wait.
  5. **A wrong CRC16**, by DMA and by programmed bytes. No scenario has one, and C1 judges `CRC`.
  6. **An error token**, and **a refused CMD18**.
  7. **The lost byte swept over every position** of the 514, not one position.
  8. **A failed hand-back in `finish`.** SCI3 latches `port.fault` there (`sci3.c` L1149-1152; SCI3 spec
     §10 item 5). The old engine returns `RESET` and does not latch. Spec 6.3 allows the difference
     (L659-662), but no scenario of the CD music form produces it. The auxiliary and the loan read that
     field (M7).
  9. **The music seek as it is written**: it calls `take` first and fetches only when `take` says
     `PENDING` (`src/loader/toy_cdda_aux_card.inc` L222-229). Scenario 3 should script that call.
  10. **A token wait resumed with another polled flag** (item 6's other half; scenario 8 covers the start
      wait only).
  11. **A seeded random run.** Random calls, field writes as the auxiliary makes them, card delays and
      lost bytes, compared call by call. The nineteen scenarios come from the callers as read, and the
      spec itself leaves one path untraced (L539-541). A random run covers the orders nobody listed.
      The auxiliary's writes to copy, by a search for `stream->state=`: state 3
      (`toy_cdda_aux_card.inc` L86, L93; `toy_wire_ahead.inc` L274), state 2 (`toy_wire_ahead.inc`
      L598), `ready`, `kept` and `arrived` cleared, `token_bounded` and `token_budget` set and put back
      (`toy_cdda_aux_card.inc` L221-231), and the bits of `toy_suite_active` it sets.
  12. **Mutants.** No mutant covers: item 3's health check in a stop wait; item 3's rule for a limit and
      a budget that end on the same byte; item 6's token-wait half; item 7's "one visit"; item 9's
      limits. The stop wait's limit of 200,001 has no scenario either. Add one mutant each.
  13. **Item 10's two `#error`s** have no check. Add two compiles that must fail with those texts, and
      show that the stand-alone, lite paced and physical flags still compile.
  14. **The old engine on the host.** A syntax check passes: `sci_stream.c` and `sci_sd_bus.c` compile on
      the host compiler with the New resident's own defines and the three host-test switches, no
      diagnostics (`scripts/host_old66_syntax.sh`, `out/host-old66-result.txt`) [host]. Linking it to the
      model is still open. The spec should say: if the old engine needs a source change to run on the
      model, stop and report, because `sci_stream.c` is a reader input.
- **Fix.** Add the scenarios, the five mutants, the two compile checks and the stop sentence to section 6.

### M5. The lent functions are not deeper on the borrower's stack

- **Severity.** Must fix in the spec. The error is on the safe side.
- **The claim.** Spec L400-414 and R10 (L866): the lent functions are "8 bytes deeper at worst" on the
  borrower's stack, 24 → 32.
- **Evidence.** The 32 is `kui_sci_sd_acquire` with the release below it. The worker's callback does not
  call it. The lease gateway calls it, before the callback (`out/callers.txt`, both links) [count]. The
  gateway runs on the borrower's stack with a 72-byte frame, so the claim stands at 72 + 32 = 104 there.
  The gateway's deepest path is elsewhere, in the pump: 204 with the sketch; today 204 by my walk, and
  220 when the old bus's indirect byte call is added (`out/depth-std-new-today.txt`,
  `out/depth-std-new-toyslice.txt`) [count]. Inside the callback the worker calls `select_card` (8 → 0)
  and `transfer` (24 → 8) through the table (`sci3.c` L778-784, L817-819): 16 bytes shallower. So the
  borrower's stack need is not larger at any point of the loan.
- **Fix.** Split table 4.4 into "called by the gateway" and "called by the borrower". Correct R10 and
  spec L903. Spec L182 also says the lent functions sit in `.vmu_sd_lease`; the map shows only the gateway
  there (`links/std-new-toyslice/reader.map` L105-110).

### M6. The same-object proof does not cover the lines commit 1 edits

- **Severity.** Must fix in the spec. One line.
- **The claim.** Spec L512: "SCI3's own form is unchanged, byte for byte (7.1)". The 7.1 row (L705) uses
  the flags of the stand-alone, lite paced and SCI4 physical test recipes.
- **Evidence.** None of those recipes sets `KUI_SCI3_SLICE`, `KUI_SCI3_REVIVE` or `KUI_SCI3_RETRY`
  (`Makefile.native-standalone-sci3-test`, `Makefile.vmu-native-vmu-lite-paced-sci3-test`,
  `Makefile.retail-physical-sci4-test`) [code]. Commit 1 edits the `#if KUI_SCI3_SLICE` block
  (`links/sci3-toy-sketch.diff`). So the edited lines are compiled out in every listed comparison. The
  host tests do build SCI3's own slice (`tests/run_sci3.sh` L83-84), which checks behaviour, not bytes.
- **Fix.** Add to the row: the stand-alone flags and the Background lending flags, each with
  `-DKUI_SCI3_SLICE=1`, and the option flags `KUI_SCI3_REVIVE` and `KUI_SCI3_RETRY` where they build
  (`scripts/same_object.py` takes extra flags after `--`). Or reword L512 to what is proved.

### M7. The contract table leaves out four things

- **Severity.** Must fix in the spec. Table 3.3 is what the build is held to.
- **Evidence and fix.** Add a row or a sentence for each:
  1. **`take`'s `PENDING`.** The music seek fetches only when `take` returns no block with `PENDING`
     (`toy_cdda_aux_card.inc` L222-229). Both engines do return it (`sci3.c` L1214; old engine in
     `pp/cdda-new-sci_stream.i`) [code]. The row at spec L275 does not say the result is part of the
     contract.
  2. **The scheduler reads `stats.polled`** to end a bounded visit (`retail_async.c` L838, L862) and
     ignores the result of its fetch ahead. Spec L274 and the "other fields" row name only the auxiliary.
  3. **`port.fault` is latched in more cases, and the spec does not carry that to the music.** SCI3
     latches it on a failed hand-back and on a claim whose last check fails (`sci3.c` L1149-1152,
     L449-455; SCI3 spec §10 items 5 and 1, `docs/sci3-spec.md` L737-741). The old engine returns
     `RESET` from a failed hand-back and does not latch (`pp/cdda-new-sci_stream.i` L1167-1181,
     L1298-1299). Both drivers latch on a byte that times out and on a release that does not read back.
     Spec 6.3 allows the difference in the host comparison (L659-662). Table 3.3 says "same" for the
     auxiliary's refusals (L279) and R9 says "unchanged" (L865). The auxiliary stops for good on that
     field (`toy_cdda_aux_card.inc` L285-286) and the loan refuses (`retail_async.c` L1302-1318). So
     after one failed hand-back the music and the report save are gone until the next launch. Today the
     read fails and later reads are still tried. Both engines fail that read at once (`retail_async.c`
     L475). Say so in 3.3 and R9.
  4. **SCI3's entry rule.** `sci3.c` L32-33: every entry runs at IMASK 15. The spec never mentions it.
     By reading it holds for the CD music entries: the lease gateway refuses below IMASK 15
     (`vmu_native_background_resident.c` L173-175), the auxiliary's gate masks before it calls the low
     table (`src/loader/native_readahead_aux_entry.S` L64-67, L211), and neither old driver file nor the
     SCI3 stream changes SR [code]. The game's two entries are the scheduler's and do not change.

---

## Notes

### N1. Pass rules 3 and 4 have no floor for small counts
Spec L803-807 (rules 3 and 4) judge OVR as a share of BLOCKS. No counter of the accepted 19 December
runs is on record (the report file leaves the row out, spec L185-187; no page photo is in
`docs/evidence/cdda-combined-19dec/console-2026-12-19/`). In a short run BLOCKS can be small, and one
overrun then moves the share past the rule. Fix: say below which BLOCKS count the share is read, not
judged.

### N2. The owner's card may still hold the SCI4 test K-UI
`docs/gui-lines.json` lists test K-UI `90dc5a7618f5` (20 December) with "Afterwards put back … K-UI
8132389774cc". The C1 README names `8132389774cc` (spec 7.6). Add one line: if the Diagnostics line names
`90dc5a7618f5`, put `8132389774cc` back first. Pass rule 1 would catch it only after the round.

### N3. The recipe
- The dry run uses the standard reader's switches only (`scripts/recipe_check.sh`). C1 moves only that
  reader, so this is enough now. Repeat it with each reader's switches before that reader moves.
- The draft's `RESIDENT_FLAGS +=` is target-specific and not `private`; the SCI4 recipe uses `private`
  (`Makefile.retail-physical-sci4-test`). It does no harm today. `private` is the safer form.
- A reused build folder fails at the link, loudly. Spec L501-502 asks for fresh folders and a script
  that refuses a folder that is not empty. The script it would copy has no such check
  (`docs/evidence/cdda-stream-ports-round-1/build.sh`), so that check is new work.
- I confirmed by reading: the `override` is needed (`Makefile.vmu-native-background` L7-10), the Legacy
  freeze is needed (`Makefile.vmu-native-dual-readers` L15-16), the object keeps its frozen flags because
  its path is reused (`Makefile.vmu-native-toy-suite` L381), and the test recipe is not a digest input
  (`tools/stage_distribution.py` L60) [code].

### N4. The hook put-back depends on the low layout and is not in table 3.5
The stage puts back code words always, and variable words only when the armed control block or the heap
original differs (`include/kui/stage_hook_putback.h` L6-22). The variables' start moves 0x8c007e00 →
0x8c0077a0, the control block to 0x8c0077c0 and the heap original to 0x8c007800
(`gates/symbol-headers-std.diff`). So the range the rule calls variables grows from 128 to 1,760 bytes,
and its upper 1,632 are unused. By reading, the result is the same for a write that comes down from
above, as Monaco's does (`docs/cdda-hook-putback.md` L256-257, L476-479): it meets the heap original
first, so the variables are put back. The counts on the put-back line change. Add the row to 3.5.

### N5. `game_stack_symbols.py` can refuse a new image by chance
It fails when any word or instruction of the whole reader happens to name the two words
(`tools/game_stack_symbols.py` L5-19). It passed on the sketch links (spec 4.6). The real code is other
bytes. Stop rule 5 covers a failure. Add: do not loosen the tool; report.

### N6. Merge Main before commit 1, not only before the VGA check
Spec L733 asks for the merge in 7.4. The commit list (5.5) and the order (section 9) do not have it. A
merge can move the digest. Put it first and run 7.1 on the merged tree.

### N7. The Toy Commander's movie can stutter without the resume, and no rule asks
D1-a is safe for data (confirmed below). The cost is time: a lost byte in that path is a stop, a start
and a new token wait. Spec L798 asks only whether music was heard. Add to the line per game: any stutter
or dropout the control did not have. This needs the second control (D4).

### N8. Time per block (R6) is unmeasured, and C1 cannot see it
SCI3's take turns each word and runs the CRC in C (`sci3.c` L1192-1198). The old take uses Test 53's
assembly CRC, which the spec calls "speed only" (L238). By reading, the difference is a few thousand
instructions a block: tens of microseconds. One block is 0.33 ms on the wire at 12.5 MHz
(`docs/sci3-spec.md` L183) [inference; not measured]. That is small, not nothing. C1 takes no video
and judges no load time (spec L815). A slower take would show as a longer load, or as music dropouts
while the game loads. Fix: run the host count the spec offers before C1 (D9, minutes). Or say in 8.1
that the line per game also notes a load that felt longer than the control's.

### N9. Item 10's wording
"`#error` for any Toy suite mode other than 66" must not fire where no Toy mode is set. The three SCI3
recipes in the tree set none. Write the condition out in the spec. Also say that the first `#error` ends
the spec's own floor measurement, SCI3 in the CD music layout without the option (13,916 bytes, spec
L254, L369): it cannot be made again on the new source.

### N10. Decisions the table lacks
- **D7.** Run the stack walk on the built reader as a gate (M2). Cost: seconds. Recommended: yes.
- **D8.** Go to C1 while the cause of the 20 December black screen is open (M1). The CD music reader
  lends only at the report save, so that code cannot stop play in C1. Recommended: yes, with pass rule 7.
- **D9.** The host instruction count of the take before C1 (N8; spec L908-910). Minutes. Recommended, or
  the line in 8.1 instead.

### N11. The rebuild scripts hold a fixed worktree path
`h1.sh` and `readers.sh` name `/home/user/K-UI-NeXT/.claude/worktrees/dfdiag`. It exists today. The build
should check that before it relies on them.

### N12. Small wording
- Spec L903 and L184 can be closed (M1, M5).
- Spec 8.1 should say that page 2/2 is the only place the four counters appear in this reader, so each
  photo must be legible. The report file does not carry them (spec L185-187).
- Spec 8.1 names no changed and retained inventory for the ZIP (AGENTS.md, required delivery path). The
  19 December ZIP had one (`docs/evidence/cdda-combined-19dec/package-INVENTORY.json`).

---

## Confirmed by this read

- **D1-a is safe for data.** Without the resume a lost byte is an overrun and a reread; a block reaches
  the game only after its CRC16 (`sci3.c` L1185-1216). The scheduler retries up to eight times, then
  reports an I/O error (`retail_async.c` L463-475), as today. Nothing waits for state 4: the old engine
  uses bits 8 and 16 only in its resume branches and in `stop` (`pp/cdda-new-sci_stream.i` L986, L1233,
  L1305, L1407). The auxiliary's loops that watch `stats.polled` have other exits
  (`toy_resume_verify.inc` L106-124; `src/loader/native_readahead_aux.c` L704-730). `toy_resumed_blocks`
  feeds counters only [code].
- **The gap table 3.1.** For mode 66 the switch chain turns on the sliced waits, the verified resume with
  its wake, the strict reread, the assembly CRC and the placement. No other switch of the chain is used
  in `sci_stream.c` or `sci_sd_bus.c` (`sci_stream.h` L6-51; `sci_stream.c` L54-55, L112-114, L292,
  L751) [code: the chain worked out by hand and a grep]. That is rows A to G. I did not diff the two
  preprocessed engines again.
- **SCI3 follows the caller's polled flag** (`sci3.c` L1039-1056, L1088-1089). It has no reread rule of
  its own in a stream reader (`KUI_SCI3_RETRY` is the Standard reader's, L26) [code].
- **D2.** K-UI starts every CD music module on the New resident (`src/apps/games_retail.c` L1169-1173,
  L2105-2106) [code].
- **Offsets and states.** The struct layout, the state numbers, `open`'s test of the saved `sptr`
  (`sci3.c` L1235-1239; old engine `pp/…sci_stream.i` L1046-1049), `take`'s results and `poll`'s unused
  flag match [code].
- **The lent table** has the same shape in a stream reader: select, byte, `loan_ticks`, no block function
  (`sci3.c` L777-819; old table in `pp/cdda-new-sci_sd_bus.i`). The worker sends no slow byte through it
  (`pp/cdda-worker-…` L7547; `retail_async.c` L1300-1301), so SCI3's fault on a slow byte (`sci3.c`
  L782) cannot fire [code].
- **A loan does not depend on the select line in state 0** (spec L539-541 leaves it open). The loan
  releases the port first, and both releases deselect (`sci3.c` L406; old release in
  `pp/cdda-new-sci_sd_bus.i`). The auxiliary's stream start was not traced for this [code].
- **The recipe**, for the standard reader: the two changed commands and the two traps are as 5.1 says
  (`recipe/make-n/`) [count].
- **The digest rules** of 1.3 (`tools/stage_distribution.py` L55-101) [code].
- **Admission.** CD music with Virtual VMU Off, by descriptor (`games_retail.c` L1160-1176, L1484-1488)
  [code]. `docs/gui-lines.json` names `8132389774cc` as installed, and the three commits of 7.6 are its
  ancestors [count: `git merge-base --is-ancestor`].
- **The records C1 cites**: MagForce Racing and Jet Coaster Dream accepted on `78b9fec622e6` on
  19 December; the Toy Commander on `f178e0bc09d5` on 5 December (`docs/accepted-progress.md` L59-66,
  L149-164) [records].
- **Interrupts.** Neither old driver file changes SR, and SCI3's stream does not (M7 item 4) [code].
- **Fixed low addresses** in the auxiliary, the worker and the route code are upper limits. The layout
  only moves down, so none is crossed [code: `git grep`].
- **The cited files exist**: the admission harness, the reader list, the rebuild scripts, the walk.

## What this read ran

All output is beside this file, with `SHA256SUMS`.

| File | What it is |
|---|---|
| `scripts/depth_named.py`, `out/depth-std-new-today.txt`, `out/depth-std-new-toyslice.txt` | the deepest path below each named function, from the spec's two call graphs. Indirect calls are marked and not followed |
| `scripts/callers.py`, `out/callers.txt` | who calls the claim, the release, the stop and the engine functions, in both graphs |
| `scripts/host_old66_syntax.sh`, `out/host-old66-*.txt`, `out/host-old66-*.log` | the old engine's two files through the host compiler, syntax only, with the New resident's defines and the three host-test switches. Both exit 0 with no diagnostics. The two `.log` files are empty for that reason |

## Not checked

- No build of the option exists, so nothing here is about the real code.
- The spec's counts (sizes, links, dry runs) were read against the evidence files, not made again.
- `h1.sh`, `readers.sh` and the replay tools were not run.
- Table 2.1 (the 15 readers' labels and hashes) and most rows of table 3.5 were not checked line by line.
- About fifteen of the spec's line citations were spot-checked. All matched. The rest were not checked.
- The auxiliary's `toy_wire_rewind` and `toy_wire_stand` paths were not traced. The field tally of the
  auxiliary catches names that contain "stream"; a pointer under another name would be missed.
- The adapters' recipes (D6) and the Deep Fighter replay tree (D5) were not read.
- Whether Main moved since the merge was not looked up.
- Nothing ran on a model or on a console.

## Verdict

**Ready after named amendments**: M1 to M7. None of them changes the design. M1 and M2 each add a decision
for the owner (N10).
