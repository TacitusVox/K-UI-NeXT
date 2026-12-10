<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Handoff: Fable analysis and optimization of K-UI

Status: **a handoff, written 10 December 2026 on Opus at the owner's request.
Documentation only.** The owner asked for a handoff so Fable can analyse the
whole project and optimise it. Native CD music has its own handoff,
[cdda-fable-handoff.md](cdda-fable-handoff.md); this page covers everything
else and how the two fit together.

## Read first, in this order

1. This page.
2. `AGENTS.md` (it loads by itself). For this work the rules that matter most:
   - **Fable usage:** never start Fable work yourself, as a subagent, a
     workflow or by any other route, without the owner's go-ahead for that
     step.
   - **Model and effort:** recommend a model, an effort and whether ultracode
     is on at every step.
   - **Scope:** do only the step asked, and ask before any extra build, run or
     review.
   - **Commits:** one behaviour change per source commit, with a console
     comparison before stacking the next. Docs and evidence go in their own
     commits.
   - **Delivery:** manual-copy ZIPs. Run `python3 tools/check_gui_lines.py`
     before building a K-UI, and record each delivered K-UI in
     `docs/gui-lines.json`.
   - **Protected:** Games loading paths, readers, admission manifests, the
     updater, accepted Smash components and worker geometry. Menu, startup,
     branding and updater changes need the owner's explicit scope.
3. [gui-lines.md](gui-lines.md): which K-UI the owner runs and how to build
   one.
4. [accepted-progress.md](accepted-progress.md): what is console-accepted,
   per component.
5. [universal-loader-roadmap.md](universal-loader-roadmap.md),
   [global-launch-policy.md](global-launch-policy.md) and
   [shared-loader-performance-policy.md](shared-loader-performance-policy.md):
   the shared loader rules.
6. [shelved.md](shelved.md): start none of it unasked.

## Where the repository stands (10 December 2026)

**`main` holds everything:**
- `main` is at `f0788416`. The native CD music line's 400 commits were merged
  on 10 December.
- All three K-UI lines in `docs/gui-lines.json` are contained in it: `main`,
  `claude/hopeful-franklin-iw92h9` (regular games, native CD music) and
  `claude/great-darwin-yjmgfi` (Windows CE).
- Neither thread branch has commits beyond `main`.
- `python3 tools/check_gui_lines.py` passes on this page's commit.

**Start Fable from `main`.** It has:
- Bootloader v3, the compressed art and the Games speed work (17 November);
- the Windows CE CD music and RC1 work;
- the native CD music rounds up to round 3.

**On the owner's card:**
- K-UI `1ea24df141e9`;
- the CD music reader `2169b7ca8619`;
- the K-UI Bootloader v3 disc `0e4ab5a`, burned and booting (owner, 17 Nov).

Check `docs/gui-lines.json` (`installed`) for anything newer before building.

## What "optimise" can mean here, ranked by what the owner notices

Each row says how strong its evidence is:
- **[console]:** measured or seen on the owner's Dreamcast;
- **[host]:** measured with the real code on a PC;
- **[estimate]:** worked out, not measured.

| # | Area | Evidence | What is known | First step |
|---|---|---|---|---|
| 1 | **Game launch time** | [console] | Evolution 2 on `f8807cb16561`: 21.7 s from the menu to handoff, then about 35 s more inside the bootstrap, about 55 s in all ([evolution2-f8807cb-measurement.md](evolution2-f8807cb-measurement.md)). The 35 s has no phase capture. Check `accepted-progress.md` for anything newer. | A phase capture of the bootstrap interval, before any change. |
| 2 | **Boot to Home** | [console] rate, [host] sizes | The boot disc reads the whole `runtime.kui` from SD. The owner's measured rate is about 545 KiB/s, so every 100 KB costs about 0.18 s per boot. Distribution K-UIs also embed the Smash bundle, about 405 KB compressed. | Measure the current distribution `runtime.kui`, and how much of it the Smash bundle is. |
| 3 | **Size of runtime.kui** | [host] | [runtime-kui-audit-2026-11-17.md](runtime-kui-audit-2026-11-17.md), measured on `5eece4b72a35`. Tiers: about 77 KB free wins; about 40 KB more in protected code; about 125 KB of developer tools; about 100 KB of working features; about 200 KB [estimate] from -Os on code that is neither protected nor speed-critical. About 520 KB (22%) in all, roughly 0.9 s per boot. | Re-measure on the current K-UI, then take the free wins one commit at a time. |
| 4 | **Boot disc v3** | [console] boots; rest [host] | It boots. The scratch recovery, the GD command timeouts and the retries are exercised only on the host or in Flycast. The owner has not yet sent the "Measure load time" lines. | Ask the owner for those two lines; no change needed. |
| 5 | **RAM** | [host] | The owner says RAM is not a concern (10 of 16 MB). The audit lists the large idle reservations: the GUI bench (1.66 MB), CSO/ZSO/CHD export state (406 KB), storage tests (340 KB). The Sakatsuku hangs (`docs/lease-starves-pool.md`) are a different, game-side memory issue. | Only if the owner asks. |
| 6 | **Code quality** ("ChatGPT slop") | [host] | The audit found duplicated helpers: seven copies of one CRC-32 table, A/B slot persistence copied into each settings module. The larger items are deliberate tools, not slop. | Fold the duplicates in with the free wins. |

## Decisions only the owner can make

- **Developer tools to keep or drop** (audit, "Owner decisions"):
  - SCI async probe, 59 KB;
  - the GUI copy of Advanced benchmarks, 22 KB and 1.7 MB RAM;
  - the Recovery investigation probes, 25 KB;
  - the salvage trials, 21 KB.
- **Working features to keep or drop:**
  - Storage tests, 39 KB;
  - BBA/LAN support, 35 KB;
  - on-console CSO/ZSO/CHD export, 27 KB;
  - the DreamShell ripper import, 18 KB;
  - uncommon BMP formats, about 5 KB.
- **-Os for code that is neither protected nor speed-critical:** a speed
  trade-off. `shell_draw.o` measured 55–66% slower redraws at -Os, so it
  stays -O2.
- **Whether the Smash bundle should stay embedded in the distribution K-UI**,
  or be loaded only when Smash Pack starts. This touches accepted Smash
  components, so it is protected.

## Suggested plan, with a model for each step

Ask the owner before each step. Steps marked Fable use the owner's Fable
usage.

| Step | What | Model, effort | Console? |
|---|---|---|---|
| 1 | **Study:** the launch phase budget. Turn item 1 into a phase-by-phase account from existing logs and source, and say which capture would close the 35 s gap. | **Fable, max** | No; may ask for one capture |
| 2 | Re-measure the audit on the installed K-UI's source with the distribution recipe, Smash bundle included. Update the audit page. | Opus, medium | No |
| 3 | The free wins, one commit each: KOS console output no-ops, the floating-point `sscanf`, the IP-stack stub, the two unused icons, the linker padding, the small duplicates. | Opus, high, from the audit's own fix lines | One cold boot and Home check for the batch |
| 4 | Whatever the owner chose to drop from the lists above: one commit per tool, behind a build flag that is off by default. | Opus, high | Cold boot, plus the menus touched |
| 5 | **Design:** -Os for code that is neither protected nor speed-critical. Choose the object list, mark what must stay -O2, and define the console speed check. | **Fable, max** for the list; Opus, high to build | Yes: menu speed and FTP |
| 6 | **Design, protected, owner scope:** the Smash bundle, and launch-path changes that come out of step 1. | **Fable, max** | Yes |

Every K-UI delivered from this plan must also contain the CD music line
(`check_gui_lines.py`). Build it from a merge, never from `main` alone.

## Lessons from the 17 November session

- **Flycast's built-in BIOS cannot stand in for the real one.** It emulates
  the GD-ROM functions, so the boot disc's stage 1 booted there but hung on the
  console. Stage 1 lacked KOS's G1 bus reactivation; fixed in `0e4ab5a5`.
  Treat Flycast as a screen and layout check only.
- **KOS builds the GUI at -O2,** not -Os (`KOS_CFLAGS` in `.deps/kos/environ.sh`;
  the generic `build/dc/%.o` rule adds no -O flag).
- **File savings move in 8 KiB steps:** the KOS linker script pads `.text`.
  Measure combined cuts together.
- **Literal pools can contain record magic,** so search for a whole empty
  placeholder, not the magic alone (see `tools/boot_disc.py`).
- **Don't commit in the checkout while `make test` runs.**
  `test_make_updater_repair` refuses when the git state changes mid-run.
- **This container has 4 CPUs,** so a workflow runs 2 agents at a time.
  Merge duplicate findings before verifying them; the first audit's
  double-check would have taken about ten hours.
- **Tools in this environment:**
  - Flycast is headless: `dc-boot-shot IMAGE SECONDS OUT.png`.
  - The toolchain is in `.deps/sh-elf`; source `.deps/kos/environ.sh` before
    building.
  - The GDB SH simulator (`sh-elf-run -v`) counts cycles for small,
    freestanding code.

## Records this page draws on

- [runtime-kui-audit-2026-11-17.md](runtime-kui-audit-2026-11-17.md): the size
  audit.
- [boot-disc-v3.md](boot-disc-v3.md): the boot disc, its review and its limits.
- [cdda-fable-handoff.md](cdda-fable-handoff.md): the native CD music thread.
- [evolution2-f8807cb-measurement.md](evolution2-f8807cb-measurement.md): the
  launch-time baseline.
