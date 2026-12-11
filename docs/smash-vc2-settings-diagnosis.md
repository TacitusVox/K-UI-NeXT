<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Sega Smash Pack: Virtua Cop 2 drops to the Dreamcast menu (diagnosis)

Status: **diagnosis from the source and one host test, 11 December 2026.
Documentation only. No console run, no K-UI or module built, no log read.**

The owner, 11 December 2026: with CD music On, Smash Pack's main menu plays
CD music and Virtua Cop 2 "kicks back to the original Dreamcast shell, which
is a new phenomenon". "Turning cd music off did not fix VC2 inside Sega Smash
pack." The owner asked for a diagnosis and suspects the same cause behind
the other compilation discs that do not launch.

Written on Fable at max effort, ultracode off, in one session with no
subagents. No independent review was run.

Baseline: K-UI `1ea24df141e9` (`installed` in `docs/gui-lines.json`), the
Smash stages `cc81e63ca4d2`.

Tags: [code] this repository's source; [count] a host run; [console] an
owner's console result; [record] earlier docs; [inference].

## In short

- **Nothing in the Smash route is broken, as far as the source and the host
  test show.** K-UI uses the Smash modules only with one set of settings,
  and the CD music rounds changed two of them [code].
- **With any other settings K-UI starts Smash Pack as an ordinary game and
  says nothing about it** [code]. The collection's own menu then runs, but
  no ordinary reader can start Virtua Cop 2 from it [inference]. That is the
  drop to the Dreamcast menu.
- **The settings the Smash modules need** [code, record]:
  - Virtual VMU **On** (VMU tools; one setting for all native games);
  - Background loading **Off** (Standard);
  - CD music **Off**;
  - RAM patches Off, original boot encoding;
  - SCI microSD, a GDI image.
- **The CD music rounds run with Virtual VMU Off and Background loading
  New (X)** [record: `cdda-bd-round.md`]. Either one alone keeps the Smash
  modules out.
- **One console check settles it**: the settings above, then Virtua Cop 2
  from the collection menu ([below](#the-console-check)).
- **The flaw worth fixing is the silence.** K-UI should not start this disc
  on a reader that cannot run its games without saying so
  ([below](#what-to-change-the-owners-decision)).

## What the source says

1. **The Smash stages are the accepted bytes.** Between the RC1 K-UI
   `93f13e84d989`, which passed the owner's hardware checklist on 22 November
   [console], and `1ea24df141e9`, the four stages and two helpers under
   `resources/distribution` did not change [count: `git diff --stat`, no
   entries].
2. **The code that chooses them did not change either.**
   `smash_native_menu_probe`, `smash_collection_probe` and
   `smash_collection_select` in `src/apps/games_retail.c` are outside every
   hunk of `git diff 93f13e84d989 1ea24df141e9` [count].
3. **Both probes return "not selected, no refusal" unless all of these
   hold** [code: `games_retail.c`, the first `if` of each probe]:
   `native_standard`, no child, `emulation_enabled`, `options == 0`, no RAM
   patches, SCI storage, a GDI that is not compressed, scrambled or a CD
   image, and the exact Smash Pack identity.
   - `native_standard` is the Standard reader with CD music Off.
   - `emulation_enabled` is the saved Virtual VMU setting
     (`kui_vmu_emulation_settings_load`), one for all native games.
   - `options` is the whole reader word, so New (X), Legacy (Y), CD music
     and a forced boot encoding each make it non-zero.
4. **This was the rule at acceptance too.** The condition is in the commit
   that brought the K-UI source into this repository (`8f35898a`,
   9 November) and in `93f13e84d989` [count]. The accepted test's own instructions say "Enable Virtual VMU.
   Select Native/Default boot and leave background reading, CD music and RAM
   patches off" [record: `smash-native-menu-test.md`].
5. **The project's host test asserts the silence.** In
   `tests/test_smash_menu_collection_prepare.c`, a request with
   `native_standard=false`, with `emulation_enabled=false` or with
   `options=KUI_GAMES_RETAIL_CDDA` must give "launch goes on, nothing
   selected, no module read".
6. **With the accepted settings the installed source still selects them.**
   `make -f Makefile.smash-menu-ui-tests` with the four packaged stages of
   `resources/distribution` passes at `2a1679b4`, whose K-UI source equals
   `1ea24df141e9`'s [count]:
   "Actual packaged Smash menu loader: production source-bound selection OK",
   and the native, VC2 and Swirl children are admitted.

## What the owner's two runs were

- **CD music On.** Music played in the collection menu, so the CD music
  reader ran. K-UI gives that reader only with New (X) and Virtual VMU Off;
  with Virtual VMU On it refuses the launch with a message [code]. So
  Virtual VMU was Off [inference from code and the owner's observation].
- **CD music Off.** Only CD music was turned off [the owner's words].
  Virtual VMU is then still Off, and the image's Background loading is
  still New (X) unless it was changed. K-UI takes the installed New reader
  with physical VMUs [code]. The Smash modules are not used.

In both runs the collection is an ordinary game to K-UI. Its menu is the
disc's first program and runs. Virtua Cop 2 is a separate Windows CE
program which the menu starts through the disc's own launcher (the disc
carries `GINXFER.BIN` [record: `smash-native-menu-test.md`], the transfer
program Unreal Tournament's launcher also uses [record:
`cdda-unreal-diagnosis.md`]). A reader with a worker cannot follow a game
into a second program [record: `cdda-f2-handover-spec.md`, section 3], and
no native reader serves a Windows CE program. Why the failure ends at the
Dreamcast menu, and not on a reader page, was not established: no log or
report from these runs was read.

"New phenomenon" fits: before the CD music rounds the owner ran Smash Pack
with Virtual VMU On [record: the RC1 checklist].

## The console check

1. VMU tools: Virtual VMU **On**. Remove physical VMUs, as in the accepted
   test.
2. Smash Pack's options: Background loading **Off**, CD music **Off**, RAM
   patches Off, default boot.
3. Start Smash Pack, then Virtua Cop 2 from its menu.

- **Expected:** Virtua Cop 2 starts as on 22 November. The launch log has a
  line beginning "Smash Pack: exact original menu verified".
- **If it still drops to the Dreamcast menu with these settings,** this
  diagnosis is wrong or incomplete. The launch report and the Diagnostics log
  of that run are then the next input.
- Before the next CD music round, Virtual VMU goes back to Off.

## What to change (the owner's decision)

Nothing is built. Two K-UI-only changes are possible; both are in launch
preparation, not in a module:

| Change | What the owner sees | Cost |
|---|---|---|
| **A. Say so.** When the disc is Smash Pack and the settings keep its modules out, refuse the launch with the reason: "Sega Smash Pack needs Virtual VMU On, Background loading Off and CD music Off" | A message instead of a collection whose games cannot start | One small commit, one console check. Opus, high effort |
| **B. Choose the Smash modules whatever the settings are** | Smash Pack always works; its own virtual card is used even with Virtual VMU Off | Changes what an accepted setting means for this disc. Needs the owner's decision first, then the accepted Smash sequence on the console |

A is the smaller step and matches what K-UI already does for the CD music
reader ("Set CD music Off, or Virtual VMU Off").

CD music inside Smash Pack's Virtua Cop 2 and Swirl is separate work: their
modules have no CD music support, and the Windows CE CD music readers have
no Smash save or return. That needs a design study first (Fable, max
effort).

## The other compilation discs

Dorimaga GD Vol 1, DreamOn 4 and Dreamcast Generator fail when a game is
started from their menu, with CD music On and Off [console, 4 December].

- **The kind of cause is the same** [record]: a reader with a worker cannot
  follow a game into a second program.
- **The cure is not.** Smash Pack runs because it has stages of its own for
  its launcher. These discs have none.
- **One thing was never tried** [record: `cdda-background-test-102.md`,
  "Not reported"]: Background loading **Off** with CD music Off. With
  Virtual VMU Off that is the plain reader, which has no worker. Whether
  these discs then run is not established. It is one launch per disc, with
  no build.
- If they do run that way, change A's idea carries over: K-UI names the
  setting instead of offering a reader that cannot run them.

## Not established

- The owner's actual settings in the two runs; they are inferred above.
- Why the hand-over ends at the Dreamcast menu and not on a reader page.
- Whether Swirl and the Genesis games fail the same way with these settings
  (expected for Swirl; the Genesis games use the Smash native stage, which
  is also not selected).
- Anything about the console behaviour of the Smash route on
  `1ea24df141e9` with the accepted settings: that is the check above.
