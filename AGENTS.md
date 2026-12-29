# K-UI work and release requirements

## Scope of each task

Use the owner's current request to determine the scope of a change. The
startup and Games restrictions below belonged to separate integrations.
They do not prohibit later work the owner specifically requests in a menu,
startup, branding, or the updater. Preserve unrelated behavior and follow
the component acceptance and delivery requirements below.

- **Startup.** Keep the v2.0.0 direct startup sequence and splash and chime
  timing. The early-artwork workaround hid a delay. Keep synchronous
  version selection off ordinary CD startup, including work moved behind
  the splash. Cold CD boot uses the
  physical root files. Explicit checked RAM restarts retain bank adoption
  and validation. Preserve every Games component and both physical GUI
  aliases. A startup task alone does not authorize menu or bootloader
  redesigns or additional updater changes.
- **Games integration.** Scope reader work to game loading, bootstrap,
  virtual VMU, read-ahead, compatibility, build, delivery and verification.
  Leave menus, startup, branding and the updater alone during that work
  unless separately requested. The owner authorized Background loading
  New with CD music On, the separate CD music reader, explanations for
  unavailable combinations and diagnostics on 29 November 2026. See
  `docs/cdda-normal-use-plan.md`. From 27 December 2026 the owner has the
  accepted CD music readers in every release and full update
  (`config/distribution.json`), not manual-copy only. When a reader is
  accepted or replaced, put the delivered bytes there too.

## Reader integration and acceptance

Apply performance mechanisms to every applicable launch family by default;
never require another title-specific performance opt-in. Identify the actual
final reader, not only the GUI build, before interpreting a console result.

The current project goal is one maintained, broadly compatible launcher build
which incorporates the lessons already established across the readers and VMU
implementations. Follow `docs/universal-loader-roadmap.md` for integration order
and remaining coverage. Optional VMU and read-ahead depend on each runtime's
proved capabilities; preserve working demand-only and exact-adapter routes
while extending shared support.

Read `docs/accepted-progress.md` before selecting a build recipe, assembling an
update, or requesting console tests. It records component-specific acceptance,
preservation requirements and unresolved integration work. A newer commit or a
successful build does not establish that the selected configuration preserves
accepted behavior.

The current native test source is `f8807cb16561`, recorded in
`docs/shared-launch-coverage-restoration.md` and `docs/evidence/native-shared-f8807cb`.
It is host/linked-qualified, not console-accepted. All twelve changed native
cold families and their actual GUI are one qualified cohort. The eleven
retained CE/Smash/no-VMU physical-disc files remain exact prior bytes.
Default Standard/native-CDDA bindings are exact copies of its qualified GUI
inputs. Preserve them in later GUI builds for this installation. The earlier
7fc bootstrap candidate remains recorded in `docs/shared-native-bootstrap-rollout.md`.
An explicitly older-cohort GUI must select its saved manifest or supply the
matching services; do not silently pair new admission with an incompatible
inherited Standard module. Preserve the exact accepted Smash components.

Before compiling, identify the accepted source/configuration, the intended
behavior change, affected module roles, and the decision a new test answers.
Check actual GUI selection and module presence/absence. Preserve accepted
features and source outside that change; never substitute a convenient older
build to make a package complete.

Updater-only changes preserve reader implementations, recipes and memory
geometry. Current v2 partial packages retain effective installed software;
intended reader changes must be explicit staged replacements. Never recover
historical adapters or add optional loaders merely to complete an updater
package. Checked replacements must not fall back to an older physical root.

Keep VMU-only, prefetch-only, combined, and neither as separate requirements.
Disabling a service does not prove its RAM reservation was released. Native,
disc, CDDA, and WinCE routes have distinct contracts; support on one does not
establish support on the others. Label unresolved behavior explicitly.

Do not repeat settled compatibility matrices for an unrelated GUI/updater
change. Use production routing, filesystem and package checks for preservation;
request console tests only for changed behavior and observable new questions.

## Console measurement checkpoint

Keep the delivered `f8807cb16561` native candidate unchanged while its console
baseline is pending. Do not stack another performance/compatibility change or
replace that ZIP on the strength of host counts alone. Read-only audits and
documentation may continue. A separately requested fix must identify its
baseline and changed behavior explicitly.

After this checkpoint, make one behavior change per source commit and obtain
the relevant console comparison before stacking the next behavior change.
Keep evidence/documentation commits separate from compiled changes. Compare
first and repeat launches on two or three representative games with the same
image format, storage, reader and VMU options. Record K-UI-to-bootstrap and
bootstrap-to-game separately, plus gameplay/save results when affected.
Record the actual GUI and selected module path/build/payload CRC; a filename,
build label, host instruction count or compile success is not a console timing.
`launch-timing.txt` excludes its own final report I/O and the later bootstrap.
If the combined candidate regresses, isolate or revert against the measured
baseline instead of adding another combined optimization.

## VGA in native reader tests

Merge current Main into the test branch before building a native reader. The
Games and GD Play readers embed their VGA code in their boot stage. A test
that substitutes a reader built on an older branch can drop VGA even with a
current GUI. Prefer the production reader for roles outside the test. For a
changed native reader, use the shared stage in the applicable recipe, run
`make test-game-vga`, and verify the linked catalog and the handoff in the
module the GUI actually selects. [Catalog and hardware status](docs/automatic-vga.md)

## Original executable evidence

For a changed SDK/game family, run the relevant production/linked tests against
the actual supplied executables that are available. Stored hashes, authored
fixtures and a successful compile complement that evidence; they do not replace
an available original. Keep an input inventory with full hashes and distinguish
original-backed execution, authored models, linked admission and console tests.
If an original is unavailable, state that limit explicitly. Never distribute
private game executables, disc data or saves in source/evidence/test packages.
An external reviewer's original-backed result is attributed to that reviewer,
not reported as a local test or Dreamcast execution.

Startup performance is a shared loader requirement. Batch consecutive reads
and keep every SD block CRC check by default across supported launch families;
do not make the same optimization a new title-specific opt-in. Every installed
loader embeds its stage, so audit actual package and GUI-route coverage when
changing shared cold code. A source-only fix or an eight-file subset does not
establish a global installed rollout. See `docs/global-launch-policy.md`.
Carry its shared lifecycle and delivery requirements into every integration;
do not rediscover batching, card-admission cost, return ownership or package
routing after another title reports the same failure. The existing gates are
in `docs/shared-loader-performance-policy.md`, `docs/loader-integration-baseline.md`
and `docs/shared-loader-vmu-regressions.md`.

Before releasing a new GUI, run its production admission path against the
actual packaged module bytes, including collection children and helper owners.
Compiler literal pools can contain record magic; synthetic record fixtures do
not establish that a real linked module is discoverable. Attribute launch delay
to its measured phase: a detached-stage improvement cannot establish a fix for
time spent in GUI preparation before the bootstrap appears.

## Updater baseline

The engine 3 source comparison against Main `2b4b8c673b7c` was made on
5 November 2026. Treat it as a historical record. Check current Main for
the production updater. Reader and gameplay changes require their own
explicit scope. Updater integration must preserve accepted worker geometry.

## Required delivery path

Deliver manual-copy ZIPs by default for this owner. This is the standing rule
for future sessions, not a one-off exception. Include the intended physical
`KUI/` software tree and an exact changed/retained inventory. A GUI replacement
must include identical `KUI/boot.kui` and `KUI/runtime.kui`. Exclude KUPs,
activation records, banks and user data unless the owner explicitly requests
that separate operation. Do not convert a ZIP request into updater repair.
Use America/Chicago date/time with CST/CDT and the actual component build in
new filenames; retain existing delivered filenames and hashes unchanged.

Validate a manual ZIP through cold CD/root boot. Menu Restart K-UI separately
selects saved banks by activation sequence and can launch an older compatible
bank instead of the copied ROOT. Do not delete/move banks or selectors to test
this by default. Confirm the GUI and actual final module path/build/payload CRC;
a matching GUI label alone does not prove a matching reader cohort. Existing
startup report files can be stale because direct ROOT boot does not write them.

Only when the owner explicitly requests KUP delivery, use the current Main producer:

    python3 tools/make_update.py staged/KUI test.kup
    python3 tools/make_update.py staged/KUI release.kup --full --channel stable

The normal tools/update_package.py build command also creates v2. Its explicit
build-legacy command is only for engine bootstrap/migration fixtures. Never
qualify a new delivery with a frozen old decoder or a Python-only verifier.
The producer compiles the actual current C consumer and validates the exact
output before publishing it. Keep its source fingerprint/report with evidence.
An explicitly requested KUP ZIP has exactly one .kup. Source/evidence archives
are separate from the install payload. The producer's KUP defaults do not
override the owner's standing manual-copy ZIP delivery rule.

Use the actual staged software inventory, not a compiled count/catalog.
Changed .kui components retain their real embedded builds; do not retag them
or rebuild settled readers merely to obtain one cohort label. Raw helpers,
release audio/assets and catalogues are typed and pinned by full SHA. Stage
only intended software; never cards, saves, preferences, credentials or games.
A GUI replacement must contain engine revision3 and matching
reader admission. A reader-only ZIP requires an identified matching running
GUI and source route; do not assume a saved bank uses copied ROOT files.
Do not disable game ABI/admission guards to force a package to run.

## One K-UI for every thread

Two threads change K-UI at once (regular games with CD music; Windows CE). A
K-UI built from one thread's branch alone drops the other's K-UI work (21 Nov
2026: K-UI `1c71ba3afa17` lacked the owner's 160-slot map, so Test 84 was
refused for three games). Before building a K-UI for delivery, run
`python3 tools/check_gui_lines.py` from its clean checkout: it fetches every
line in `docs/gui-lines.json` and fails if the build lacks one of their code
commits. Merge the line it names, rebuild each line's delivered modules from
the merge and compare their bytes, then build. Record each delivered K-UI as
`installed` in `docs/gui-lines.json`. A module-only delivery runs
`--installed-has <the K-UI change it needs>` and otherwise brings a K-UI; its
README tells the owner to confirm the Diagnostics page's first line first,
naming the build it should show. The owner checks that line before every
run (8 December 2026): never ask for a photo of it; their check records
which K-UI ran. Read a console result only against the K-UI build its logs
or that check name. Details: `docs/gui-lines.md`.

## Explicit KUP operation semantics

This section documents the retained updater, not the default delivery workflow.

Partial updates retain the effective running software, including checked
bank replacements and deliberate absence. They never revert omitted bank
components to an older physical root. FULL packages supply their GUI and
complete intended software; omitted software stays absent. User data remains
shared and is never part of a software package. Explicit REMOVE is for
software paths only. Package/snapshot identities are independent of GUI and
reader build IDs and include flags/configuration identity.

Wire v2 deliveries require flag2 and engine revision3. Engine2 GUIs have a
confirmed shared-data routing defect and must not be selected by revision3.
The one-time bootstrap updates BOTH KUI/runtime.kui and KUI/boot.kui and selects
the fixed root, preserving bank folders and user data. A root-only replacement
does not update an already selected GUI's compiled updater implementation.
Use the actual running fallback for partial overlays; stale saved selection must not
prevent a valid root-based test. Preserve old banks and user files during
engine setup; do not silently install optional workers. KUP selection and
Restart K-UI apply only to an explicitly requested updater operation. Normal
manual ZIP tests use cold direct ROOT boot. Restart uses worker 126; update uses 120.

Read-only software open/stat wrappers are GUI-only. Writes and all user data
bypass them; raw pinned reads are verified before use. Root setup/verification
uses physical bypass helpers, never the currently selected bank alias.

Run focused v1/v2 codec, producer/current-consumer, snapshot/power-cut,
ZIP/folder, boot/handoff, software-wrapper, shell and native GUI checks.
Keep the header-only normal-root boot path. Do not repeat settled game
matrices for an updater-only change. Source/host checks are not console tests.

## Main integration and updater source preservation

Verify the current remote Main head before integration or delivery, and preserve
its unrelated changes. The owner explicitly authorized publishing the current
reader, VMU and Smash sources for review; the older updater-only prohibition on
importing game sources does not apply to this integration. This authorization
adds no gameplay repair or change to accepted worker geometry.

Keep the exact Standard/CDDA GUI admission manifests and build configuration.
Preserve the optional embedded-module provider and intended bundle; it may serve
root/inherited reads, never a pinned bank replacement. Run the actual
update_work/production-filesystem flow and the real settings APIs when changing
updater integration.

For an explicitly requested updater-engine bootstrap only, use:

    python3 tools/make_updater_repair.py staged/KUI repair.zip --kup-output test.kup

This is not the normal manual-copy ZIP producer. It generates identical
physical boot.kui/runtime.kui, ROOT selection records,
and one embedded KUP identical to the standalone output. Historical repair,
switch, add-on and test-bundle CLIs require --legacy-fixture and are not ordinary
delivery tools.

Flat app RAW software is positively owned by the '*-helper.bin' contract.
Launch settings, selection records and generated '*-session.bin' files remain
shared data even beside loaders; packages must reject them. The frozen
`tests/fixtures/updater-engine2` sources are deliberately broken negative
witnesses only, never production decoders, validators, packagers or build inputs.

Retain `update_addon.check_sources` and the historical517 source record unchanged.
`make test-updater-source-preservation` is the explicit historical GUI-only
add-on preservation check. The generic `test-updater` target exercises current
functional updater behavior during this authorized reader integration; it must
not silently rewrite the historical record or weaken the guard.

## Owner's standing request: model and effort per step

From 1 December 2026, the owner asks for a recommendation at every step of the
work: which model to use, what effort, and whether ultracode is on. Usage is
limited, and the owner keeps the strongest model (Fable) for truly difficult
work.
- **Strongest model, max effort:** studies, design decisions and console-result
  diagnoses where a wrong conclusion costs console rounds.
- **High effort:** implementation from a written spec.
- **Medium or low effort:** packaging, records and routine reading.
- **Ultracode:** on only for multi-agent studies or reviews whose question is
  broad.

From 8 December 2026: never start work on Fable yourself, whether as a
subagent, a workflow agent or by any other route, without the owner's
go-ahead for that step. A recommendation of the strongest model is advice,
not approval. Say plainly that the step would run on Fable and use the
owner's Fable usage, and ask first. On 8 December a study started on Fable
from an Opus session hit the owner's Fable limit within minutes.

From 14 December 2026, the owner asked to recalibrate: max effort was being
recommended for nearly every spec, and usage is short. This default replaces
the list above where they differ:
- **Max:** only a mechanism with no accepted precedent (for example F-1
  later kinds round 3's late route bind), or a console stop whose cause the
  page does not show.
- **High:** specs that reuse accepted machinery or extend an existing rule,
  table or form to new titles (for example rounds 1, 1b and 2 of F-1 later
  kinds); every build from a spec; the independent read; a diagnosis whose
  page names the failing check, which then only needs tracing.
- **Medium:** a diagnosis where the page points straight at a known check,
  step 0 reruns, spec amendments, recording results, packaging and counts.
- **Low:** housekeeping: commits, evidence copies, simple questions.
- **Fable:** only with the owner's go-ahead, and only after Opus at max has
  tried and the answer is still unsettled.
A high-effort spec that misses something usually costs one fix round, which
is still cheaper than running every spec at max. Ultracode stays off unless
a study's question is broad.

## Owner's standing request: do only what the step names

From 5 December 2026. The owner's usage is limited and is not to be spent
unasked, whether or not the owner is watching.
- Do the step that was asked for and what its written spec names: its
  measurements, its checks, its one review. No more.
- Before any further measurement, build, sweep, rerun or review pass beyond
  that, ask the owner first, with what it would answer and roughly what it
  costs.
- Where something is left unmeasured for that reason, say so plainly in the
  record and the report. Do not widen the work to close it.

## Owner's standing request: few controls

From 13 December 2026: "let's limit the amount of controls so I'm not
running a thousand controls each round."
- A console run has at most two controls. Choose each for the code the
  round changes, and say in the README why it is there.
- A change that reaches only named programs (a title route) needs no
  control when host checks show every other program's route, record and
  reader bytes unchanged. Say in the record that host checks cover them.
- From 15 December 2026: one launch per game. "I'm only running one video
  of each. Asking me to do two takes way too much time." Do not ask for a
  first and a repeat launch; a timing run is one video per game on the
  baseline and one on the change. Where a change only acts on a repeat
  launch (S3's stored record), ask the owner first.

## Owner's standing request: keep K-UI trim

From 25 December 2026, about the next boot disc, whose loader takes a K-UI
of up to 8 MiB: "I meant to just keep K-UI pretty trim, or rather not to
bloat it out of proportion." The larger limit is headroom, not a size to
grow into. Give K-UI's file size before and after with any K-UI change
that adds to it.

## Owner's standing request: a test list with every ZIP

From 18 December 2026: every time a ZIP is delivered, also write in the
chat exactly what the owner needs to test for that round: the K-UI build
to confirm on the Diagnostics line, the settings, each game to run (disc,
region, executable CRC-32) and what to look for, the control and why, and
the files to bring back. Keep it short; the README stays in the ZIP.

## A reader's lease can starve the game

A reader that keeps running beside the game (Background New, CD music)
takes a lease from the bottom of the game's SDK pool. A game that fills its
pool gradually then hangs later, with no reader page, even though K-UI's
quarter rule passed it (Sakatsuku 2, 6 December 2026). When a game hangs
only with such a reader, read
[docs/lease-starves-pool.md](docs/lease-starves-pool.md) before any other
study. For Sakatsuku 1 and 2, a reader of their own is designed, not built:
[docs/cdda-small-lease.md](docs/cdda-small-lease.md).

## Which SD driver each thread uses (owner, 15 December 2026)

The owner: "we are going to finish CDDA work on the old reader but for any
future work (WinCE) we will likely use SCI2."
- CD music and the other game readers stay on the old SCI driver. Their
  accepted behaviour was tuned against it (stream timing, overruns, the
  card lease). Do not move a game reader to SCI2 as part of CD music work.
- SCI2 (`docs/sci2-ripper.md`) stays behind its own switch
  (`KUI_SCI2_RIPPER`, or a new switch for a new use) and off in every game
  reader recipe. If `config/distribution.json`'s reader-inputs hash moves
  because of SCI2, show that every accepted reader rebuilds to its
  delivered bytes before going on.
- Windows CE may move to SCI2. Treat that as a reader change: its own
  spec, a switch, the 24 Windows CE recipes compared before and after, and
  console runs. Host tests are not console results.
- SCI2 in K-UI's own launch preparation (the program read before any
  reader runs) is a K-UI change: the readers stay byte-identical, and it
  needs `launch-timing.txt` before and after.
- List the SCI2 thread in `docs/gui-lines.json`, so that every K-UI built
  from either thread carries the other's work.
- One behaviour change per source commit; docs and evidence in separate
  commits; tag each claim as host-checked or console-run.

**Changed 21 December 2026 for the regular-games thread, CD music
included.** The owner: "I'd like you to build the SCI3 from this point
forward (we can test it on the settled titles later)", then, asked whether
the CD music readers move too: "Include CD music readers".
- New reader builds in this thread use SCI3 (`docs/sci3-spec.md`, merged
  from `claude/project-thread-f3qmr9` as `088fd7bb`). This replaces the
  first bullet above for this thread.
- Accepted readers keep their delivered bytes until the owner tests the
  settled titles on SCI3. Prove every accepted reader rebuilds to its
  delivered bytes whenever the reader-inputs hash moves.
- The CD music readers need their own port spec first
  (`docs/cdda-sci3-port-spec.md`). Specs for this move are
  written at max or extra-high effort, at the owner's request.
- A run already delivered on the old driver (Deep Fighter diag A) keeps
  it, so its result answers its own question.
- Windows CE and K-UI keep the rules above.

## Shelved work

When the owner asks what is left to fix (for example "What can we still
fix?"), bring up [docs/shelved.md](docs/shelved.md). Do not start any of it
unasked.
