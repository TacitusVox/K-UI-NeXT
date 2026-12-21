<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: SCI4 in the distributed Standard reader without the virtual VMU

Written 20 December 2026 (CST). **Not built. Not run on a console.** For a build at high effort.
A short spec. It adds no driver code: SCI4 is the driver of [`sci4-off-spec.md`](sci4-off-spec.md) ("Off
spec" below), which the owner's console ran on the evening of 20 December. This spec puts that driver into
the reader the distribution ships, `KUI/apps/games/retail-physical.kui`, and leaves every other part of
that file as it is. The base is branch `claude/project-thread-f3qmr9` at `7ce090c0`. The evidence is in
[`evidence/sci4-off-delivered-spec/`](evidence/sci4-off-delivered-spec/README.md): a sketch of the tool as
a patch, two runs of it, nine faults planted against it, and the comparisons quoted below.

Tags: [code] this repository's source at `7ce090c0`, or the reader's recorded source where it says so;
[record] a delivery or console record under `docs/`; [console] run on the owner's console; [host] a host
run of this repository's own code; [count] counted from the compiler's or the linker's output;
[inference]; [design] a choice made here; [owner] the owner's words. The module of this spec has not run
on a console. A [console] tag below belongs to the test module of 20 December or to software that is
distributed today.

Words: the **parent** is the distributed `retail-physical.kui`, sha256 `fa0ef218…76f6`. The **tested
module** is the SCI4 module of the test package of 20 December, `906a8351…76f3`, build `ed076f3bb0fb`. The
**new module** is what this spec builds. A **resident** is a reader that stays in memory while the game
runs; the module holds four of them and its stage starts one. The **old driver** is the SD driver every
distributed reader has: `sd_reader.c`, `retail_sd.c` and `sci_sd_bus.c` in `src/loader`. **Today's
source** is this branch at `7ce090c0`; outside `docs/` it is the source of `ed076f3b`, which built the
tested module.

## In short

- **The owner's request** [owner, 20 Dec, 6:26 PM CST]. Asked how to put SCI4 into the delivered Virtual
  VMU Off reader, the owner chose "Swap the driver in today's module": rebuild the delivered
  `retail-physical.kui` from its recorded source with only the SCI driver exchanged for SCI4.
- **What the console said about the driver** [console, 20 Dec]. In the tested module SCI4 played Skies of
  Arcadia's opening FMV to its end, where the old driver and SCI3 froze. On Dead or Alive 2 its return
  page showed COST16 936 against 1,104 with the old driver that morning: 15.2% less time per sector, and
  four sectors per step on a moving screen instead of three. The owner on play: "A bit better than
  SCI3, and curiously slightly better than the background loader in gameplay."
- **Why the tested module is not the one to ship** [host]. It was built from today's source. Its SCI
  resident is SCI4, but the stage in front of it is 1,648 bytes larger than the distributed one and holds
  work the distributed reader does not have (the start-up fixes, PAL 60 Hz on a TV, the low keep).
  The owner asked for the delivered module with one part exchanged.
- **What this spec builds** [design]. One tool, `tools/build_sci4_physical.py`. It rebuilds the parent from
  its recorded source the way Main's VGA build made it and requires the distributed bytes. It then puts
  the branch's SCI4 driver into that tree, rebuilds the module with the test recipe, and requires every byte
  outside the exchanged resident to be the parent's, or to be explained by the resident having become
  smaller.
- **The module, measured on the sketch** [count; host]:

  | | Parent | New module |
  |---|---:|---:|
  | Module, bytes | 101,072 | 100,284 |
  | Entry and stage in front of the residents, bytes | 56,504 | 56,504 |
  | SCIF, IDE and SCIA residents, bytes | 10,668, 10,428, 12,268 | the same bytes |
  | SCI resident, bytes | 11,140 | 10,352 |
  | SCI resident: free room under its stack, bytes | 12 | 792 |
  | SCI resident: reader's stack, of 1,232 | 1,108 | 976 |

- **Every byte is accounted for** [host]. The three other residents are the parent's bytes. Of the 14,126
  words in front of the residents, 107 differ from the parent's: 2 hold the stage's length and 105 hold
  the address of something that lies behind the SCI resident and moved down with it. The tool checks each
  of the 105 against the two links' symbols and stops at a word it cannot explain.
- **The SCI4 part is the code the console ran** [host]. The new module's SCI resident differs from the
  tested module's in the version text (2.0.0 for 3.0.0-rc.1), the build text, and 20 addresses that moved
  by the 4 bytes the version text is shorter. No instruction differs. The driver file is unchanged since
  `ed076f3b`.
- **What the return page will show** [design]. The exchanged resident names its own build, so a photo
  tells the new module from the parent: `K-UI V2.0.0 LAUNCH` and `BUILD` with the build commit's twelve
  characters, where the parent shows `BUILD F8807CB16561`. The three other residents and the stage keep
  the parent's text.
- **K-UI does not change** [host]. The checks by which K-UI `8132389774cc` and the test K-UI
  `90dc5a7618f5` admit this module give the new module the answers they give the parent.
- **Host checks** [host]. Two runs of the tool give the same module. Nine of nine planted faults are
  stopped, each by its own check. The reader-inputs digest stays `e3d7cf57…f273`; the seven distributed
  SD readers and the three test modules of 20 December still rebuild to their recorded bytes.
- **The console stage** [design]. Three launches with Background loading Off, Virtual VMU Off and CD music
  Off: the parent on Dead or Alive 2 (the one control), the new module on Dead or Alive 2, the new module
  on Skies of Arcadia. A module-only ZIP; the owner's K-UI stays.
- **The distribution does not change in this build** [design]. `resources/distribution` and its pins move
  only after a console pass and the owner's word. Section 13 says what that step will take.
- **Not measured.** Nothing of the new module on a console. No launch from IDE, from the
  SCIF port or with Background loading On through this module: those run the parent's own residents, and
  the host shows their bytes unchanged.

## 1. Baseline, scope and rules

### 1.1 The base [code; record]

- **The parent.** `resources/distribution/apps/games/retail-physical.kui`, sha256
  `fa0ef2183584baba718a3910cb1a712fae907be8adc19dd7963f70a6e21d76f6`, 101,072 bytes, envelope build
  `5032d31d211d`, payload 101,008 bytes, CRC32 `E6EC7B4D`. `config/distribution.json` pins it. Main
  (`fa292790`) and this branch hold the same file.
- **How the parent was made.** `tools/build_vga_sd.py` names it in its second group: source
  `e79da8cee44d95cda518721df7a97a83965ee2c3` ("the recorded source" below), build label `f8807cb16561`,
  `Makefile.dc`'s target `retail-physical`. The tool builds that source, requires the module shipped
  before the VGA build (`2791f905…199f`, 76,336 bytes), puts Main's VGA stage change `5032d31d211d` into
  the tree, builds again, requires the residents unchanged, and labels the envelope `5032d31d211d`. Run
  on this branch it gives the distributed bytes of all seven SD readers
  ([`unchanged.txt`](evidence/sci4-off-delivered-spec/unchanged.txt)) [host].
- **The driver.** `src/experimental/sci3/sci3.c` with `KUI_SCI3` and `KUI_SCI4`. Its unpaced capture has
  SCI4 since `ed076f3b` (Off spec section 5). The file has not changed since.
- **The test recipe.** `Makefile.retail-physical-sci4-test` builds `Makefile.dc`'s `retail-physical` with
  SCI3 or SCI4 in its SCI resident, or neither, into a directory of its own (Off spec 8.2).
- **The layout gate's twin.** `tools/check_retail_loader_layout.py` since `04778281` knows SCI3 and SCI4
  in the ordinary SCI resident and reads SCI4's capture (Off spec 8.3).
- **The console result.** [`evidence/sci4-off-test/console-2026-12-20.md`](evidence/sci4-off-test/console-2026-12-20.md).

### 1.2 Scope [design]

In this build:

1. `tools/build_sci4_physical.py` (section 7) and its test (9.2).
2. One optional variable in the test recipe, `KUI_SCI_BUILD_ID` (section 8).
3. The new module, built by the tool at the build's own commit, with its record.
4. A module-only package for the console stage (section 11).

Not in this build:

- No change to `resources/distribution`, `config/distribution.json`, `Makefile.dc`, any delivered recipe,
  `sci3.c`, the layout gate or K-UI.
- Not `zso-boot.kui` and `lzo-boot.kui`. They come from the same recorded source and have an SCI resident
  of their own with the old driver. The same exchange would apply; it is a step of its own.
- Not the stage's own driver. The stage reads the game's start with its own copy of the old driver before
  any resident runs. That copy stays, so the time from K-UI to the game's first frame is unchanged.
- Not the Background readers, not Virtual VMU On (parked by the owner on 20 December until the virtual
  VMU is redone), not more map slots in the room SCI4 frees.

### 1.3 Rules this spec works under [AGENTS.md; owner]

| Rule | How it is met |
|---|---|
| Game readers stay on the old driver; another driver only behind a switch (15 December) | The owner's choice of 20 December moves this one reader. SCI4 stays behind `KUI_SCI3` and `KUI_SCI4`, which only the test recipe sets. Every other reader keeps its driver. |
| The delivered `f8807cb16561` candidate stays unchanged; a separately requested fix names its baseline and its changed behaviour | Baseline: the parent, `fa0ef218…`. Changed behaviour: the SD driver of its SCI resident becomes SCI4, which is SCI3 as section 10 of [`sci3-spec.md`](sci3-spec.md) lists its differences from the old driver, with the speed step as Off spec section 7 lists it. Nothing in the distribution is replaced on host counts: section 13. |
| One behaviour change per source commit; docs and evidence apart | Section 12.1. |
| The reader-inputs digest stays, or every accepted reader is shown to rebuild | It stays `e3d7cf57…f273` in this build: the tool is no reader input and the recipe is a test recipe (9.4). It moves in the acceptance step, with that proof (section 13). |
| Changed components keep their real embedded builds; settled readers are not rebuilt for a label | The three other residents keep `f8807cb16561` and their bytes. The exchanged resident names the commit that built it (section 5). |
| Manual-copy ZIP with an exact inventory; a module-only delivery names the K-UI | Section 11.2. |
| At most two controls, one launch per game on the baseline and one on the change | One control, on one game (11.4). |
| Do only what the step names; say what is unmeasured | Sections 12 and 15. |
| VGA in a changed native reader | The new module's stage is the parent's VGA stage, word for word but for 107 words that are sizes and addresses (6.3). The tool requires the handoff and the profile in the linked stage, as `tools/build_vga_sd.py` does. |

## 2. The parent, and which file is on the card

### 2.1 Four files have carried this name since November [record]

| sha256 | Envelope build | Bytes | What it is |
|---|---|---:|---|
| `2791f905…199f` | `f8807cb16561` | 76,336 | The reader before the VGA build (`3f757bc2:resources/distribution`) |
| `fa0ef218…76f6` | `5032d31d211d` | 101,072 | Main's VGA build: the same residents behind a stage with the VGA catalog. **Distributed today. The parent.** |
| `0a08c6e5…` | `6df3ccca1988` | 102,252 | Start-up fixes, round 1 of 6 December: a test package built on `fa0ef218…` ([record](evidence/startup-fixes-round-1/qualification.json)). Not in the distribution. |
| `bfc27162…` | `116aa23527c4` | 102,716 | The low keep of 9 December: a test package built on `fa0ef218…` ([record](evidence/freestyle-low-keep-2026-12-09/qualification.json)). Not in the distribution. |

All four show `BUILD F8807CB16561` on a return page, because that page is drawn by a resident and the
residents have been the same bytes throughout.

### 2.2 Why the distributed file is the parent [design]

"The delivered `retail-physical.kui`" is the file the distribution holds. The two test rounds were never
accepted into it. The exchange would apply to either of them as well (their record names the same parent
and the same residents), but a module with SCI4 and the start-up fixes together would be two unaccepted
changes in one file. That is not built here (section 17, question 1).

### 2.3 What is on the owner's card [console; inference]

Not known for this file, and the stage does not need to know. The owner's diagnostics files of 20 December
show the sibling `retail-native-dual.kui` as package `5032d31d211d`, the distribution's generation
([`evidence/sci4-off-spec/console-2026-12-20.md`](evidence/sci4-off-spec/console-2026-12-20.md)). The
morning's Dead or Alive 2 page showed `BUILD F8807CB16561`, which all four files above show. Since that
evening the card holds whichever test module was copied last. The package therefore brings the parent
itself as its control (11.2), so the console stage compares two known files.

## 3. What the console ran on 20 December, and what differs here

### 3.1 The result [console]

From [`evidence/sci4-off-test/console-2026-12-20.md`](evidence/sci4-off-test/console-2026-12-20.md), with
Background loading Off, Virtual VMU Off and the three modules of build `ed076f3bb0fb`:

| Game | The old driver (control) | SCI3 | SCI4 (the tested module) |
|---|---|---|---|
| Skies of Arcadia | freezes in the opening FMV | freezes in the opening FMV | plays the FMV to its end, with a stall of about two seconds at the place the others freeze; COST16 867 |
| Dead or Alive 2 | not run that evening | not run that evening | plays; COST16 936, 4.16 sectors per step |

The installed reader with the old driver on Dead or Alive 2 the same morning: COST16 1,104, 3.57 sectors
per step ([`evidence/sci4-spec/return-page-2026-12-20.md`](evidence/sci4-spec/return-page-2026-12-20.md)).
The card was rewritten between the two, so 1,104 against 936 is not a same-card measurement. Section 11
gets one.

### 3.2 The tested module against the new module [host]

| Part | Tested module `906a8351…` | New module |
|---|---|---|
| Entry and stage | Today's source: 58,152 bytes | The parent's: 56,504 bytes, 107 words differing (6.3) |
| SCIF, IDE and SCIA residents | The parent's code with today's version text and the test build's label | The parent's bytes |
| SCI resident | SCI4, version text `3.0.0-rc.1`, build text `ed076f3bb0fb` | The same code and data, version text `2.0.0`, its own build text |

[`tested.txt`](evidence/sci4-off-delivered-spec/tested.txt) compares the four residents of both, run by
run. In the SCI resident 26 runs differ: 6 are text (the version, and the build) and 20 are addresses of
things that lie behind that text and moved by the 4 bytes it is shorter. No run is anything else. The text
lies behind all of the resident's code, so every instruction of the driver is at the address it had on the
console. [`sizes.txt`](evidence/sci4-off-delivered-spec/sizes.txt): no function has another size.

The same file lists the texts the tested module's stage holds and the new module's does not: `LEFTOVER
CLEARED BEGIN END VB`, `PAL 60 HZ ON TV:`, `LOW AREA KEPT:` and the catalog rows of those features. They
are today's source; the distributed reader never had them. Section 10 says why the driver does not depend
on them.

## 4. The exchange [design]

### 4.1 Three files go into the parent's tree

The tool first has the parent's tree on disk: the recorded source with Main's VGA stage change, built, its
module the distributed bytes (section 7, steps 1 to 5). Into that tree go three files, each as the
build's own commit holds it:

| File | In the parent's tree before | What it is there for |
|---|---|---|
| `src/experimental/sci3/sci3.c` | absent | The driver |
| `Makefile.retail-physical-sci4-test` | absent | Builds the module with that driver in its SCI resident |
| `tools/check_retail_loader_layout.py` | the recorded source's own, older | The layout gate that knows SCI3 and SCI4 |

Nothing else of today's source enters. The tool stops if the tree already holds either of the first two
files. Before it replaces the gate it runs the tree's own gate on the parent's module, then the
revision's gate on the same module, and requires the same answer from both
([`tool-faults.txt`](evidence/sci4-off-delivered-spec/tool-faults.txt), fault 9). The instruction gate,
`tools/check_retail_instructions.py`, is the same file in the recorded source and today [code].

### 4.2 What the recipe does in that tree

`make -f Makefile.retail-physical-sci4-test BUILD_ID=f8807cb16561 KUI_SCI3=1 KUI_SCI4=1
KUI_SCI_BUILD_ID=<build> retail-physical`

The recipe was written against today's `Makefile.dc` and includes the tree's, which is the recorded
source's. It works there unchanged because every name it relies on exists there with the same meaning
(`RETAIL_SCI_SRC`, `RETAIL_SCI`, `RETAIL_SCI_LINK`, `RETAIL_NATIVE_SCI_DEFS`, `RETAIL_PHYSICAL_DIR`,
`force-build-id`) [code; host]. Its own two guards stop the build if the SCI resident's list no longer
holds the three files of the old driver, or its link no longer exports the old run reader. What it does is
what Off spec 8.2 says: the SCI resident is linked with `sci3.o` where `sd_reader.o` stood, without
`retail_sd.o` and `sci_sd_bus.o`, without the old engine's export, and the module goes to
`build/retail-physical-sci4-test`. Its module rule runs both gates on that directory.

Were a name to change its meaning in some later source, the result would be a module whose SCI resident
is still the parent's, or whose other parts moved. The tool refuses both (section 6).

### 4.3 What the compiler sees [host]

The driver is compiled with the recorded source's headers (`sci_stream.h`, `sci_sd_bus.h`,
`retail_async.h`) and flags, which are older than today's. The result is the tested module's resident but
for its text (3.2). The stage's thirteen objects were compared as compiled, section by section, between
the parent's tree and the same tree after the exchange
([`stage-objects.txt`](evidence/sci4-off-delivered-spec/stage-objects.txt)): twelve are the same, and
`retail_stage_asm.o` differs in one section, `.resident_blob`, 44,504 bytes against 43,716. So the link is
given the same stage with a shorter block of residents at its end.

## 5. Labels [design]

A page of the reader says which build drew it. Five parts of the module hold that text: the stage and the
four residents, each `K-UI V2.0.0 LAUNCH` and `BUILD f8807cb16561` in the parent.

- The whole module is built with `BUILD_ID=f8807cb16561`, as the parent was. The stage and the three other
  residents therefore keep their text, and with it their bytes.
- The SCI resident alone is given `KUI_SCI_BUILD_ID`: the first twelve characters of the commit the tool
  takes the three files from. It is new code and says so.
- The envelope carries the same twelve characters, as Main's VGA build labelled its envelope with its own
  revision.

| Where | Parent | New module |
|---|---|---|
| K-UI's log line when it loads the module | `Package 5032d31d211d (101008 bytes)` | `Package <build> (100220 bytes)` |
| Return page after a Standard launch from the SD card on the SCI port | `K-UI V2.0.0 LAUNCH`, `BUILD F8807CB16561` | `K-UI V2.0.0 LAUNCH`, `BUILD` and the new label |
| The stage's own stop pages; pages of the SCIF, IDE and SCIA residents | `BUILD F8807CB16561` | the same |

A page draws its text in capitals, so the label's letters appear as capitals there. The version stays
`2.0.0`: it is the recorded source's text, and this spec changes no text but the one label. The tool
requires the new label exactly once in the SCI resident and the parent's label nowhere in it
([`tool-faults.txt`](evidence/sci4-off-delivered-spec/tool-faults.txt), fault 5).

Considered: giving all five parts the new label. That would change the three other residents' bytes for
a label alone, which AGENTS.md rules out, and the page of an IDE launch would then claim a build that
changed nothing for it.

## 6. Every byte accounted for [host]

### 6.1 The parts

The payload is the entry (8,192 bytes), the stage, and at the stage's end the four residents as plain
bytes in the order SCIF, SCI, IDE, SCIA (`src/loader/retail_stage.S`, `.resident_blob`). The tool reads
the four `resident-*.bin` of each build and requires each payload to end with exactly those four, in that
order. What lies in front must have one length in both: 56,504 bytes.

### 6.2 The three other residents

The SCIF, IDE and SCIA residents must be the parent's bytes, and the SCI resident must not be. The layout
gate's answers for the three (size, memory end, stack) must be the parent's.

### 6.3 The entry and the stage: the account

The tool walks the part in front of the residents in 32-bit words and compares each with the parent's. A
word that differs must be one of two things, or the tool stops and names the offset and both values:

1. **A size.** The pair (old, new) is the stage's length in the parent and in the new module.
2. **An address that moved down with its symbol.** The old value is at or behind the end of the SCI
   resident's copy in the parent's stage (`__retail_resident_sci_blob_end`); the new value is lower; and
   among the symbols of the parent's stage and entry at the nearest address at or below the old value,
   one has an address in the new link that the new value lies the same distance above.

On the sketch ([`account.txt`](evidence/sci4-off-delivered-spec/account.txt) lists all 107):

| Kind | Words | What they are |
|---|---:|---|
| Size | 2 | The stage's length, 92,816 becoming 92,028, at payload offsets 0x2c and 0x11c: both in the entry, which copies the stage |
| Address, 788 lower | 5 | The boundaries behind the SCI resident as the stage names them: where the SCI resident ends and the IDE resident starts, where the IDE resident ends and the SCIA resident starts, and where the SCIA resident and with it the stage's bytes end |
| Address, 800 lower | 100 | 27 objects of the stage's zero-initialised data and the mark of its end. That data starts on the next 32-byte boundary behind the stage's bytes: 16 bytes of padding in the parent, 4 in the new module, so 12 more than 788 |

No word is anything else. All 105 addresses lie in the stage's code, between payload offsets 0x2040 and
0x7430; its read-only data starts at 0x7820. Every other word of the entry and the stage, 14,019 of
14,126, is the parent's: the rest of the code, and behind it the texts, the VGA catalog, the capability
record K-UI reads (`KUIPPHY1`, at payload offset 0xd800), the stage's initialised data and its trampoline.

800 is a multiple of 32, so every object of the stage's data keeps its alignment to a cache line; the
linker would see to that in any case. The stage's memory now ends at 0x8ce43928 instead of 0x8ce43c48,
inside the same limit the gate checks.

### 6.4 The SCI resident

It is the one part that is new. Three checks stand for it in the tool, and one comparison in the record:

- The layout gate passes the directory and reports `sci3` for the SCI resident alone, with SCI4's capture
  as one function that calls nothing (552 bytes on the sketch). The gate also holds the resident to its
  limits: it ends at 0x8c0074e8 where the parent's ended at 0x8c0077f4, and its stack needs 976 of 1,232
  bytes where the parent's needed 1,108.
- It names its own build once and the parent's nowhere (section 5).
- It differs from the parent's.
- In the build's record: it is the tested module's resident but for text (3.2), and `sci3.c` is the file
  of `ed076f3b`.

### 6.5 Why the rule is this strict

The account accepts two kinds of word because the exchange can produce only those two: the link places
the same objects in the same order, and one block at the stage's end is shorter. A word of any third kind
means something else changed, and a person should look at it. The rule has refused nothing on the sketch.
It is not to be widened in the build: a stop is reported (12.3).

The rule is also exercised where a real build cannot reach it, on made-up words (9.2).

### 6.6 What this does not prove

That SCI4 reads a card correctly. That rests on the Off spec's host model and deliberate faults, and on
the console's result of 20 December. The account shows that nothing else in the module can behave
differently from the parent because of its bytes.

## 7. The tool [design]

`python3 tools/build_sci4_physical.py OUTPUT [--revision REV] [--jobs N]`

Like `tools/build_vga_sd.py`: the SH toolchain on `PATH`, KOS's `environ.sh` sourced, an output folder
that does not exist yet, a temporary worktree that the tool removes. `REV` defaults to `HEAD` and names
the commit the three files of 4.1 are taken from; its first twelve characters are the new label. The tool
uses `ROOT`, `git`, `sha`, `GROUPS`, `BASE`, `compile_roles` and `source_update` of `build_vga_sd`, and
`envelope`, `flatten_elf` and `verify` of `runtime_package`. It copies none of their code: a change to
how the parent is replayed is then one change.

Fixed in the tool: Main's VGA revision `5032d31d211d56389ed2c845f7a8663cf79aae63`; the parent's sha256;
the names of the three files, of the two build directories and of the four residents in their order.

Steps, each of which stops the tool with a sentence if it fails:

1. Find the one `retail-physical` role in `build_vga_sd.GROUPS`: its source, its label, its recipe.
2. Make a worktree at that source and link `.deps` into it.
3. Build the role with its label. The module must be the file shipped at `build_vga_sd.BASE`.
4. Apply Main's VGA stage change with `source_update` and build again. Enveloped as `5032d31d211d`, the
   module must have the parent's sha256.
5. Copy the parent's files out of the tree (`parent/`): the SCI resident has one fixed place in the tree,
   and the next build links the new one there.
6. Exchange: the two absent files must be absent; the tree's gate and the revision's gate must read the
   parent alike; write the three files.
7. Run the recipe as in 4.2. A failed build is reported with the end of its log.
8. Account for the module against the parent's files (6.1 to 6.3).
9. Check the SCI resident's label, the gate's answer, and the VGA handoff and profile in the linked stage
   (6.4, 1.3).
10. Envelope the payload with the new label and write the output.

The output folder:

| Path | What |
|---|---|
| `release/retail-physical.kui` | The new module |
| `parent/`, `sci4/` | Of each build: `stage.bin`, `stage.elf`, `stage.map`, `entry.elf`, `entry.map`, and each resident's `.bin`, `.elf` and `.map` |
| `account.txt` | Every differing word in front of the residents: offset, both values, its kind, its symbol |
| `qualification.json` | The revision; the tool's own commit and whether its tree was clean; the recorded source, the label and the VGA revision; the parent's and the new module's sha256, size, envelope figures and whole gate answers; the three retained residents' sha256; the exchanged resident's sha256, size and label beside the parent's; the account's counts; the sha256 of each of the three files taken |
| `f8807cb16561-original.log`, `-vga.log`, `-sci4.log`, `.log` | The three builds' output and the note of the exchange |

**Twice the same** [host]. Two runs from one commit gave the same module, the same `.bin` files, the same
`account.txt` and the same `qualification.json`. Ten of the kept `.elf` files differed, in their debug
sections only (they hold the temporary tree's path), and four `.map` files in the names LTO gives its
partitions on each run ([`tool.txt`](evidence/sci4-off-delivered-spec/tool.txt)). A run takes about nine
seconds at four jobs.

**Not a reader input** [code; host]. `tools/stage_distribution.py` counts as reader inputs the recipes
without "test" in their name, the loader's sources, what those recipes name, and a fixed list of tools.
This tool, the test recipe and `sci3.c` are none of these, and no distributed file is this tool's output
yet. With the sketch in the tree the digest is unchanged
([`unchanged.txt`](evidence/sci4-off-delivered-spec/unchanged.txt)). They become inputs in the acceptance
step (section 13).

## 8. The recipe's one new variable [design]

In `Makefile.retail-physical-sci4-test`, inside the block that `KUI_SCI3=1` opens:

    ifneq ($(KUI_SCI_BUILD_ID),)
    build/retail/sci/src/loader/retail_display.o: private RETAIL_FLAGS := $(filter-out -DKUI_BUILD_ID=%,$(RETAIL_FLAGS)) -DKUI_BUILD_ID='"$(KUI_SCI_BUILD_ID)"'
    endif

`retail_display.c` is the one source of a resident that holds the build text, and
`build/retail/sci/` is the SCI resident's own object directory. `private` keeps the value from the
objects that file depends on. `RETAIL_FLAGS` is a simply expanded variable in the recorded source and
today, so taking it apart here loses nothing. `Makefile.dc` already compiles that object again on every
run (`force-build-id`).

Unset, the recipe's commands are the same as before: the three test modules of 20 December, built by the
changed recipe at their label, have their recorded bytes
([`unchanged.txt`](evidence/sci4-off-delivered-spec/unchanged.txt)) [host].

## 9. Host checks [host]

### 9.1 The tool's own checks, and nine faults planted against them

[`tool-faults.txt`](evidence/sci4-off-delivered-spec/tool-faults.txt): a run without a fault passes; then
each fault changes one thing while the tool runs and the tool must stop with the sentence of the check
that is meant to catch it.

| # | Planted | The tool says |
|---|---|---|
| 1 | The pinned parent is another file | Main's VGA build not reproduced |
| 2 | The recipe builds SCI3 without the speed step | The layout gate does not report SCI4's capture in the SCI resident alone |
| 3 | The recipe builds the old driver | The SCI resident is still the parent's |
| 4 | The exchange is built with another build label | Another resident changed: scif |
| 5 | The exchanged resident gets no label of its own | The SCI resident does not name its own build |
| 6 | One letter of a text in the stage changes | The entry or the stage differs from the parent's at payload offset 0x787c |
| 7 | A text in the stage grows by four bytes | The entry and the stage changed their length |
| 8 | The recorded source already holds a driver file | The recorded source already holds `src/experimental/sci3/sci3.c` |
| 9 | The revision's gate reads a module differently from the recorded source's | The revision's layout gate reads the parent differently from the recorded source's |

Nine of nine. Not planted: a change inside SCI4's capture. The layout gate stops those inside the recipe,
and Off spec 8.3 planted four.

### 9.2 The account's own test

`tests/test_sci4_physical_account.py` runs the rule of 6.3 on made-up words, with no toolchain: it accepts
an equal word, the size, and an address that moved with its symbol (at the symbol, inside it, and by
either of two names of one address), and it refuses nine things: two lengths that differ or are no whole
words, a changed instruction, the size the wrong way round, an address in front of the resident that
moved, an address that moved by another distance than its symbol, one that now points at another symbol,
one that moved up, and a parent whose stage does not name the resident's end. Given a folder the tool
wrote, it also rebuilds both payloads from the kept files, requires the parent's sha256 and the module's,
and requires the recorded counts from the rule
([`account-test.txt`](evidence/sci4-off-delivered-spec/account-test.txt)).

`Makefile` gets a target `test-sci4-physical` that runs it without a folder, and `test` depends on it, as
`test-sci3` does.

### 9.3 K-UI's admission

With Virtual VMU Off K-UI admits `retail-physical.kui` by its package layout and its capability record,
not by its bytes (Off spec 1.1). Both checks, cut out of the source of K-UI `8132389774cc` and of the test
K-UI `90dc5a7618f5`, give the sketch's module every answer they give the parent
([`admission.txt`](evidence/sci4-off-delivered-spec/admission.txt)). The build repeats this on its own
module.

### 9.4 What must not move

[`unchanged.txt`](evidence/sci4-off-delivered-spec/unchanged.txt), with the sketch in the tree:

- The reader-inputs digest is `e3d7cf57769b1e0c4da15976ea06eaa81cded40a1d1c01feb1ea584da958f273`.
- `sci3.c` is the file of `ed076f3b`.
- The three test modules of 20 December rebuild to their recorded bytes (`cf4cdcea…`, `c198ebc3…`,
  `906a8351…`).
- `tools/build_vga_sd.py --revision 5032d31d211d` rebuilds all seven distributed SD readers to the
  distribution's bytes.

### 9.5 The package audit is no gate for this module

`tools/check_retail_physical.py` refuses the parent's directory and the new module's directory with the
same sentence each time: the recorded source's own audit asks for clean committed source, and with
`--allow-dirty` for the ordinary layout; today's audit says the image "lacks exact current compile
provenance: resident-scif". Tried once on the hand-made tree, not a script. The distributed module was
qualified by `tools/build_vga_sd.py`'s checks, not by this audit, and the new module is qualified by this
tool's.

## 10. Why the new module should behave as the tested one

### 10.1 What a resident gets from its stage [code]

The stage brings up the card and reads the game's start with its own copy of the old driver. It then
copies the chosen resident to its address and calls its entry with four things: the game's map, the card
as the stage's driver left it (`struct kui_retail_storage`), the firmware's vector and the display state
(`init(&manifest,&card,firmware,&display)` in `src/loader/retail_stage.c`; the same statement in the
recorded source and today). The resident clears its own zero-initialised data before anything else
(`src/loader/retail_resident.S`, `.Lzero_bss`). SCI3 was designed to stand in this place: it keeps the
old driver's two state structures exactly, no field added, moved or resized (`sci3.c`, its opening
comment).

### 10.2 Both ends of that hand-over are the code the console ran [host]

- **The receiving end.** The SCI resident is the tested module's but for text (3.2).
- **The giving end.** The stage's objects were compared as compiled between the parent's tree and the
  tree whose module the console ran ([`stage-objects.txt`](evidence/sci4-off-delivered-spec/stage-objects.txt),
  second half). Nine of thirteen are the same in every section, among them the four that bring up the
  card, read from it and release it: `sd_reader.o`, `retail_sd.o`, `retail_storage.o`, `sci_sd_bus.o`.

### 10.3 What differs between the two stages [host; code]

Four objects. `retail_stage.o` differs in 10 of its 27 code sections: the stage's main function (3,752
bytes in the parent, 4,800 in the tested), the VGA handoff, and code only the tested stage has (PAL 60 Hz
on a TV, the low keep). `retail_display.o` differs in the version and build text and in the two addresses
of the texts behind it, `hash.o` in one function (`kui_crc32_capture`), and `retail_stage_asm.o` in the
residents it embeds.

What the stage does with the card reads the same in both sources. Fourteen lines of `retail_stage.c` name
the storage layer: twelve calls (`kui_retail_storage_init`, `_name`, `_blocks`, `_acquire`, `_read_run`,
`_stop`, `_release`), the card's declaration and the type of a resident's entry. They are the same text
in the same order in the parent's tree and in the tested module's source, and so are the two statements
that enter a resident [code].

### 10.4 What follows, and what does not [inference]

The new module is the distributed stage starting the SCI4 resident through a hand-over whose two ends are
each code the console has run. The console has not run this pair together: the distributed stage has only
ever started the old driver, and the SCI4 resident has only ever been started by today's stage. Nothing
found on the host makes that a difference to the driver. Section 11 puts it on the console before
anything is accepted.

## 11. The console stage [design]

### 11.1 What it has to answer

1. Does the new module start and play the two games the tested module played?
2. Did the new module run, by its own label on the return page?
3. What is COST16 on Dead or Alive 2 beside the parent's, on the same card on the same day?

### 11.2 The package

Module-only, a manual-copy ZIP as the owner's standing rule asks. No K-UI in it.

| Path in the ZIP | What |
|---|---|
| `KUI/apps/games/retail-physical.kui` | The new module, as the tool wrote it |
| `CONTROL/KUI/apps/games/retail-physical.kui` | The parent, `fa0ef218…`: the distribution's file, byte for byte |
| `README.txt`, `inventory.json`, `SHA256SUMS.txt` | |

Its name carries the Central date and time and the new module's build, as
`KUI-SCI4-Reader-VMU-Off-<date>-<time>CST-<build>.zip`. The inventory names the one changed file with its
build, payload, CRC32 and sha256, and says that everything else on the card is retained. The README:

- names the Diagnostics page's first-line build for either K-UI the owner may have installed,
  `8132389774cc` or the test K-UI `90dc5a7618f5`, and asks for no photo of it. Both admit the new module
  (9.3). The delivery needs no K-UI change, so `tools/check_gui_lines.py --installed-has` has no commit
  to ask about; the delivery record says so;
- names the settings for every launch: Background loading Off (Standard), Virtual VMU Off, CD music Off;
- asks the owner to keep a copy of the card's own `retail-physical.kui` first, as on 20 December;
- gives the three launches of 11.3 with the file to copy before each, and a cold boot after each copy;
- says what the return page of each should show on its `BUILD` line (section 5);
- says what to do at a black screen, as the README of 20 December did
  ([`package-README.txt`](evidence/sci4-off-test/package-README.txt)): press the return combination once,
  say whether the return page appears, and photograph the reader's own page if that appears instead;
- says why launch 1 is there (11.4) and what counts as a pass (11.5);
- says that the new module may stay on the card afterwards, and what to put back otherwise: the owner's
  own copy, or `CONTROL`, which is the file the release ships.

### 11.3 The launches

| # | File copied to the card first | Game | Returns |
|---|---|---|---|
| 1 | `CONTROL/KUI/apps/games/retail-physical.kui` | Dead or Alive 2, into a match as on 20 December | A photo of the return page |
| 2 | `KUI/apps/games/retail-physical.kui` | Dead or Alive 2, the same way | A photo of the return page |
| 3 | no copy: the file of launch 2 | Skies of Arcadia, through the opening FMV | A photo of the return page, and whether the FMV played to its end |

One diagnostics file saved at the end is welcome and not required: K-UI's log names the package and its
payload at each launch that came back.

### 11.4 Controls [AGENTS.md, 13 and 15 December]

One control, launch 1, on one game. It is there because COST16 depends on where the game lies on the
card, and the card was rewritten on 20 December after the morning's 1,104 was photographed. The parent on
the same card and day is the baseline the tested module never got.

No control on Skies of Arcadia. The old driver froze in its FMV in the test package's control on 20
December, and the owner knows that failure from before.

If the owner would rather not run launch 1, launches 2 and 3 still answer questions 1 and 2. Question 3
then stays where it is now: 936 beside an earlier 1,104.

### 11.5 Reading the result

Expected, from the same resident code on 20 December [console; inference]: launch 1 near 1,104 (earlier
readings on this game were 1,084 and 1,104), launch 2 near 936, launch 3 near 867.

| What comes back | Reading | Then |
|---|---|---|
| Launch 2's page says `BUILD F8807CB16561` | The parent ran: the copy did not land, or K-UI loaded another file | Nothing is concluded. Copy again |
| Launch 2 or 3 does not start, stops on a page or goes black, where the tested module played | The distributed stage and the SCI4 resident do not work together as section 10 expects | Not accepted. The page is recorded. A diagnosis follows on the owner's word |
| Launch 2 plays, COST16 at most 1,048 and below launch 1's | **Pass on Dead or Alive 2.** The reader grants four sectors per step on a moving screen. Launch 1's minus launch 2's is the same-card gain | |
| Launch 2 plays, COST16 above 1,048 or not below launch 1's | The gain of 20 December is not there. The resident is the same code, so the card and the launch are looked at first, then the stage | Not accepted yet. Ask before another launch |
| Launch 3 plays the FMV to its end | **Pass on Skies of Arcadia**, as on 20 December | |
| Launch 3 freezes in the FMV | On 20 December SCI4 passed that place with a stall of about two seconds, so the game is near its limit there. One freeze does not show the exchange failed. The page's COST16 beside 867 says whether the reader was as fast | Recorded. The owner decides whether to launch once more |

### 11.6 What this stage cannot show

- A launch that this module serves with one of its other three residents: from IDE, from the SCIF port,
  or with Background loading On. Their bytes are the parent's (6.2) and the stage's words are accounted
  for (6.3); no console launch of them is asked for.
- Any other game, and a long session.
- The same-card gain on Skies of Arcadia.

## 12. The build [design]

### 12.1 Commits

On `claude/project-thread-f3qmr9`. Main is fetched first; if it has moved it is merged before the source
commits, as AGENTS.md asks before a native reader is built. When this was written Main was `fa292790` and
the branch contained it.

1. **Source:** `Makefile.retail-physical-sci4-test` gets `KUI_SCI_BUILD_ID` (section 8).
2. **Source:** `tools/build_sci4_physical.py`, `tests/test_sci4_physical_account.py`, and `Makefile`'s
   `test-sci4-physical` (sections 7 and 9.2).
3. **Evidence:** the build record, `docs/evidence/sci4-off-delivered-build/`. It is what
   [`collect.sh`](evidence/sci4-off-delivered-spec/collect.sh) writes when it is run with `faults` at a
   clean checkout of commit 2: the script runs the tool twice there, so the new module carries commit 2's
   first twelve characters. The module that is delivered comes from one more run of the tool for that
   commit (`--revision` names it once the branch has later commits), and its sha256 must be the record's.
4. **Docs:** the delivery record and the package's evidence (README, inventory, sums, the script that
   made the ZIP).

No commit changes `sci3.c`, the layout gate, `Makefile.dc`, K-UI, `resources/distribution` or
`config/distribution.json`.

### 12.2 What the build takes from the sketch

[`sketch.patch`](evidence/sci4-off-delivered-spec/sketch.patch) is the tool, its test and the recipe's
variable as measured here. The build may take the three files as they are; it reads them against this
spec first, and the spec decides where they differ. The `Makefile` target is not in the sketch.

### 12.3 Stop rules

The build stops and reports, without a workaround, if at its own commit:

- the tool stops at any step, or two runs give two modules;
- a figure differs from the sketch's other than the label and what the label changes (the sha256 of the
  module and of the SCI resident, and the CRC32). The figures: module 100,284 bytes, payload 100,220, in
  front of the residents 56,504, SCI resident 10,352, the three retained residents' sha256
  (`f0e778a0…`, `8f6a542f…`, `fe758a9f…`), the account's 2 and 105 words, the stack's 976 bytes, the
  capture's 552 bytes with no call;
- the comparison with the tested module shows a run that is neither text nor a moved address;
- either K-UI's admission answers differently for the new module than for the parent;
- one of the nine planted faults is not caught by its own check;
- the reader-inputs digest is not `e3d7cf57…f273`, a test module of 20 December no longer rebuilds to its
  recorded bytes, one of the seven distributed SD readers no longer does, or `sci3.c` is not the file of
  `ed076f3b`;
- Main has moved and the merge touches `sci3.c`, the recipe, the layout gate, `tools/build_vga_sd.py` or
  `tools/runtime_package.py`.

One case is not a stop. If Main has moved and its merge changes the loader's own sources, the three test
modules of 20 December cannot come out of the merged tree with their recorded bytes, whatever this build
does. Their rebuild and the comparison with the tested module are then run in a worktree at `7ce090c0`
with this build's two source commits applied, and the record names that worktree's commit.

The account's rule is not widened, and the driver, the gate and the recipe's existing lines are not
changed, to get past a stop.

### 12.4 Before the package

- Main is contained in the branch (recorded with its commit).
- VGA, as AGENTS.md asks for a changed native reader: `make test-game-vga` is run and recorded. It tests
  today's source; this module's stage is the parent's, so what stands for the module itself is the account
  and the tool's check of the linked stage. In the account the catalog and the handoff's instructions are
  among the 14,019 unchanged words, and seven of the 105 addresses are those of the VGA data the handoff
  uses, which moved with that data (`_native_vga_profile` three times, `_native_vga_sha` and
  `_native_vga_adler` twice each).
- The ZIP is read back: every entry against `SHA256SUMS.txt`, `CONTROL`'s file against the distribution's.
- The checks of 12.3 are listed in the record with their results.

## 13. After a console pass: into the distribution [design]

Not part of this build. It happens on the owner's word, as a step of its own with a short record:

1. **The file.** `resources/distribution/apps/games/retail-physical.kui` becomes the new module, the very
   file the console ran, and its pin in `config/distribution.json` becomes that file's sha256.
2. **The reader inputs.** The distribution then ships a file this tool made, so its inputs join the
   fingerprint: `tools/build_sci4_physical.py`, `Makefile.retail-physical-sci4-test` and
   `src/experimental/sci3/sci3.c`, added to the fixed list in `tools/stage_distribution.py`. They have to
   be named there because that tool finds none of them by itself: it leaves out a recipe with "test" in
   its name, and no other recipe names `sci3.c`. The headers `sci3.c` includes are inputs already. The
   layout gate stays out, as every `tools/check_*` does by that tool's rule: it decides no byte of the
   module. `reader_inputs_sha256` moves once.
3. **The proof AGENTS.md asks for when that digest moves.** The list of inputs before and after differs
   by exactly those three paths. Six SD readers rebuild to their distributed bytes by
   `tools/build_vga_sd.py --revision 5032d31d211d`, and the seventh by
   `tools/build_sci4_physical.py --revision <the label's commit>`.
4. **The label's commit has to stay reachable**, because `--revision` reads the three files from it. A
   squash merge or a rebase merge of this branch would leave it out of Main's history. So the pull request
   is merged with a merge commit, as pull request 40 was (`fa292790`), or the owner tags the commit.
5. **`tools/build_vga_sd.py` keeps rebuilding `fa0ef218…` for this role.** After acceptance that file is
   the parent and no longer the distributed one. A check that compares all seven of that tool's outputs
   with the distribution, as this spec's `unchanged.txt` does, then compares six.
6. **The record.** An entry in `docs/accepted-progress.md`. Earlier records that call `fa0ef218…` the
   distributed file are history and stay as written.

No K-UI change is needed for it (9.3).

## 14. Considered and not built [design]

- **Shipping the tested module.** It passed on the console, but its stage is today's source (3.2). The
  owner chose the delivered module with one part exchanged.
- **Building the reader from today's source behind a switch in `Makefile.dc`.** The same stage, a changed
  delivered recipe, and a moved digest.
- **Padding the new resident to the old length**, so that no word in front of it differs at all. The
  module would then be the output of no link, and the stage would copy 788 bytes of padding over the
  start of the resident's own data at every launch. That is harmless only because the resident clears
  that data afterwards (10.1), a property nothing else relies on. The rebuild with an account says the
  same thing with a module the linker made.
- **Splicing the resident into the parent's bytes without a rebuild.** The entry holds the stage's length
  and the stage holds 105 addresses that depend on it.
- **SCI4 in the stage's own reads as well.** That would shorten the launch; it is a second change of
  behaviour, and not asked for.
- **`zso-boot.kui` and `lzo-boot.kui` in the same step.** Two more modules and two more questions for the
  console. They can follow this one with the same tool shape.
- **More map slots in the freed room.** 792 bytes free would hold 66 more slots of 12 bytes (Off spec
  section 3). K-UI and the reader agree on 64 today; changing that is a step of its own.
- **A pin of the driver's sha256 in the tool.** The record names it (`qualification.json`), and a rebuild
  with `--revision` takes the same file by construction.

## 15. What stays unmeasured

- Everything about the new module on a console, until section 11 is run.
- The same-card gain of SCI4 on any game.
- Launches through the SCIF, IDE and SCIA residents with the new module in place: host only.
- The time from K-UI to the game's first frame. The code that sets it is the parent's; it is not timed.
- The lag between sound and picture at the end of Skies of Arcadia's FMV, seen on 20 December, has
  nothing to compare with: the old driver freezes before that point.
- No independent read of this spec or of the sketch.

## 16. Effort per step [AGENTS.md, 14 December table; owner, 20 December]

| Step | Model and effort |
|---|---|
| This spec | Fable 5.2 at max: the owner's choice on the card of 20 December |
| The build, commits 1 to 3 of 12.1 | Opus at high: a build from a written spec, and the owner's standing choice for this thread |
| The package and the delivery record | Medium |
| Recording a console pass | Medium |
| A console stop whose page does not show its cause | Max; Fable only with the owner's word |
| Acceptance (section 13) | Medium |

Ultracode stays off.

## 17. Open questions for the owner

None blocks the build.

1. **The parent.** This spec builds on the distributed file. If SCI4 is wanted on top of the start-up
   fixes and the low keep of 9 December instead, the same exchange applies to that module; it would be two
   unaccepted changes in one file, and a build of its own.
2. **Launch 1.** The one control. Skipping it costs only the same-card comparison (11.4).
3. **Before acceptance.** Whether the two games are enough, or the owner's usual set should run on the new
   module first. It may simply stay on the card meanwhile.
4. **`zso-boot.kui` and `lzo-boot.kui`.** Whether they follow.
5. **How pull request 41 is merged**, once the module is accepted: with a merge commit, or with a tag on
   the label's commit (section 13, item 4).
