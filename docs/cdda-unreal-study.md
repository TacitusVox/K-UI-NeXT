<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Unreal Tournament: can the CD music reader run with the game itself? (study)

Studied 7 December 2026, by reading the owner's `UTDC.BIN` (US, T15125N) and
the PAL game (T15113D 50) privately, and by running K-UI's admission check on
both. No build and no console test. No game bytes are kept in the repository.
It follows the [diagnosis](cdda-unreal-diagnosis.md): the US disc's launcher
copies the game over the reader's lease.
[Evidence](evidence/cdda-unreal-study/README.md).

## In short

- **K-UI can start `UTDC.BIN` itself.** The launcher leaves nothing behind
  that the game needs. The one value it sets is the same as the disc's own
  `IP.BIN` already holds.
- **There is room, in the game's own memory pool.** The game uses the
  allocator family K-UI already supports (TAIL32, the launcher's family). Its
  pool is `8C312CC0..8CFDD000`, 13.4 MB. The reader's lease of 284 KiB at its
  bottom is 2.2% of it. No arena and no new allocator family are needed.
  This corrects the diagnosis's guess that UT needs a new family.
- **What refuses it today is K-UI's pool proof, for two reasons.** Both are
  the proof being careful, not a wrong pool:
  1. a data word next to the pointer looks like a second load of it;
  2. the game calls its initializer twice, the second time to reset its
     engine.
  With only those two reasons lifted, in a scratch experiment, both UTDC
  and the PAL game pass every other check for New and for CD music.
- **The second call matters to the reader too.** Today the reader turns any
  second call into a stop. In UT that call comes when the engine shuts down,
  either to leave the game or to restart the engine in place. What makes the
  in-place restart happen in ordinary play is not established.
  *Settled by [round 1's study](cdda-unreal-round-1.md): every level change
  restarts the engine.*
- **Sound:** the game uses AUDIO64 (host library 11.0.h.2) and plays its
  music from the disc's audio tracks. Its driver file was not found on the
  disc's file list.
- **Exits:** the game's exits are found (family 9). Its own transfer to the
  web browser is not hooked; with the reader running, choosing the browser
  would restart the console, as UT does today.
- **The PAL game needs no new boot route.** Its `1ST_READ.BIN` is the game.
  The two proof changes alone would admit it, so it could be the first
  console test.

## 1. Can K-UI start `UTDC.BIN` directly?

Yes, by reading. What the launcher passes to the game:

- `UTDC.BIN` reads the block `8C0080F0..8C0080FF` once at start
  (`8C010FFA`). It reads a flag at `8C0080FC`. Only if that flag is 1 does
  it read the next byte and a 12-character program name.
- The launcher writes `0x20` there. Both discs' `IP.BIN` bytes `0xF0..0xFF`
  are spaces (`0x20`), the end of the software-name field. K-UI's stage puts
  the disc's boot sectors in place (`src/loader/retail_stage.c`), so a direct
  start gives the game the same value.
- `FirstGDDA 4` (from `GINSU.INI`) is written by the game only, by its own
  Ginsu code when it hands over to another program
  (`8C044CE2`, called from `8C1D537C`). The normal start does not read it.
- The game loads at `8C010000`, as `IP.BIN` starts any first program.
- The PAL disc boots the same game as `1ST_READ.BIN`, which supports this.

Not established: that nothing else in the game depends on the launcher
(for example a register value at entry). Only a console run settles that.

**What K-UI would need:** a route that starts `UTDC.BIN` in place of the
boot file. Two forms:

- an exact entry: product `T15125N` starts `UTDC.BIN`;
- or a rule: the disc's `GINSU.INI` names a first program, and the boot file
  is the Ginsu launcher. It must not catch discs whose boot file is the game
  and which keep Ginsu only for the browser. The PAL UT disc is one: it
  also carries `GINSU.INI` and `GINXFER.BIN`.

The exact entry is cheap and safe. The rule also covers Quake III (US),
whose `Q3_USA.BIN` would then need the same study.

## 2. Where can the reader's memory go?

| Option | Fits? | Why |
|---|---|---|
| **A. Bottom of the game's own pool** (as every native game) | **Yes** | TAIL32 pool `8C312CC0..8CFDD000`; lease `8C312CC0..8C359CC0` |
| B. The tail the game keeps free, `8CFDD000..8D000000` | No | 140 KiB, less than the lease; Ginsu's areas `8CFE0000` and `8CFF0000` are there |
| C. Stay with the launcher and move the lease | No | The game's program, its zeroed memory and its pool cover everything from `8C010000` to `8CFDD000` |
| D. Take the launcher's lease, then a second one when the game starts | Not now | Needs the reader to follow the transfer (the diagnosis's option 2) |

Option A, with K-UI starting `UTDC.BIN`, is the one that fits.

**The pool.** One TAIL32 allocator: initializer `8C0163FC`, allocate
`8C0164DE`, release `8C0165AC`. The pool is computed at start:

- begin: the end of the game's zeroed memory (`8C312CA0`, read from
  `8C0513AC`), rounded up to 32 bytes, plus 32: `8C312CC0`;
- end: the constant `0CFDD000` in the same memory area, minus 32 at the top;
- bytes: `0xCCA340` (13,411,136).

PAL: `8C313760`, `0xCC98A0` (13,408,416).

**Why K-UI refuses it.** K-UI finds the initializer's pointer in two literal
slots, `8C05B17C` and `8C05B224`. For each, it proves the call and its pool.
Both calls prove, with the same pool. Then:

1. **The false second load.** K-UI refuses a slot if any other halfword
   decodes as a load of it. The halfword at `8C05B178` is `D000`. That is
   the low half of the data word `0CFDD000`, the pool's end constant, just
   below the slot. Read as code, it loads the slot. It is never run as code.
   (The same at `8C05B220`.)
2. **Two calls.** K-UI accepts exactly one proved startup call. The second
   (`8C05B1E0`) is reached only from the engine's shutdown (`8C058B00`). It
   first calls what is probably the heap's shutdown (`8C016456`), then
   initializes the same pool again.

The scratch experiment ([diff](evidence/cdda-unreal-study/heap-exp.diff)):
skip a load halfword that is a 4-aligned word right below the slot, and
keep the first of two proved calls. Result
([output](evidence/cdda-unreal-study/sweep.txt)):

| Program | As built | With the two rules lifted |
|---|---|---|
| US `UTDC.BIN` | New refused, CD music refused | Both admitted: exits 9, TAIL32, pool `8C312CC0`, placed |
| PAL `1ST_READ.BIN` | New refused, CD music refused | Both admitted: exits 9, TAIL32, pool `8C313760`, placed |
| US launcher (control) | New refused, CD music admitted | Unchanged |

The experiment's rules are not proposals. A real rule needs a proof that the
word is data (the data-word idea of round 2), and a rule for two calls with
the same pool. Their reach over the 426 programs is not measured.

**The lease and the pool's use.** The lease takes 2.2% of the pool. Whether
UT fills its pool closely enough for that to matter
([the standing note](lease-starves-pool.md)) is not measured.

## 3. The second initializer call

The reader's stage patches the initializer's entry after the first call.
Any later call stops the game at the low return hook ("Exactly the first
initialization is supported", `src/loader/vmu_native_passive_stage.inc`).

In UT the engine's shutdown (`8C058B00`) makes that call. It is reached from
two places:

- `8C05A984`: when the engine's main loop ends and no exit is asked for
  (`[8C2584E4]` = 0). The game shuts the engine down and starts it again in
  place (`braf` back into the start-up at `8C059082`).
- `8C05AD9E`: afterwards, if `[8C2584E4]` is 0, the same restart; otherwise
  the exit dispatcher (`8C05B240`).

The menu command `browser` (`8C186160`) sets both `[8C2584E4]` and the exit
choice. The other strings around it are the network menu's (`disconnect`,
`seganet`, `account`, `resetISP`). The exit dispatcher has five literal
copies; only the paths above were read.

So, with today's reader:

- leaving for the browser or the system menu stops at the reader's page.
  That is harmless: the game was leaving.
- an in-place engine restart during play would also stop. Whether one
  happens in ordinary offline play is **not established**. Nothing found
  ends the main loop in a match, but not every path was read.

Two ways to handle it:

| | How | Cost |
|---|---|---|
| R1 | Keep the stop. Test whether play ever reaches it. | Nothing in the reader. A console run answers it. |
| R2 | Re-lease: the patched entry jumps to a short piece of code in the lease itself. It moves the pool's begin past the lease again and runs the original entry. | Reader work. The low readers' 12 and 24 free bytes are not needed, because the code lives in the lease. Needs the original entry's first instructions kept. |

R1 first; R2 only if a console run reaches the stop in play.

## 4. Sound

- The game carries Shinobi 1.73, CRI ADX (ADXT 5.88, ADXF 5.77) for its
  voices (`DMTUT%02d.ADX`, `TRAININGVOICE`), and the AUDIO64 host library,
  `Audio64 Ver 11.0.h.2 Build:Nov 05 2000`.
- Its music is the disc's audio tracks: a `CDTRACK` setting and AUDIO64's
  CD functions (`acCdInit`). Both discs have 23 tracks, 19 high-density
  audio. `GINSU.INI`'s `FirstGDDA 4` agrees.
- It loads its sound driver by a setting, `AudioDriver` (section `Sound`),
  whose built-in default is `../GDROM/Audio64.drv`. The library itself
  knows the names `audio64.drv` and `midida.drv`. No sound driver image is
  inside the program.
- Neither disc's file list has an AUDIO64 driver. The US disc's only `.DRV`
  files are the browser's two `MANATEE.DRV`. So the driver's file, and its
  build, are **not established**. The disc's `UNREALTOURNAMENT.INI`
  probably names it; it was not read. (The US corpus row says `MANATEE`,
  from the launcher and the browser's files; the PAL row, `AUDIO64`, is
  the game's.)
- Whether the game takes AICA channels 62 and 63 is not established. The
  AUDIO64 census class for PAL UT is "picker linked, no caller found"
  ([group B study](cdda-group-b-exit-study.md)).

What this means: the reader's AUDIO64 work (Tests 93 to 100) applies by
family. Whether UT's driver build behaves like Toy Commander's is only
answerable on the console or from the driver file.

## 5. Exits

- K-UI finds the exits (family 9) in UTDC and in the PAL game. Its audit
  marks them not guarded (`guarded_exits` false), as for many admitted
  programs.
- The exit dispatcher `8C05B240` shuts the game's systems down, masks
  interrupts, then by `[8C219FDC]`:
  - 1: the game's own Ginsu transfer (`8C1D4FEA`) to `2_DP.BIN`, or
    `2_ACC.BIN` if `[8C218A90]` is set: the browser and the dial-up set-up;
  - 2: `8C1D4F20` (not read);
  - otherwise the system menu through the firmware (`8C014E28`).
- The firmware path is the one the reader already catches.
- The transfer is not hooked. With CD music On, choosing the browser would
  copy the browser over the reader's lease and restart the console. That is
  what UT does today, at start. A hook there would send it to the reader's
  stop and K-UI's menu instead. It can wait until UT plays.

## What a build round would hold

One behaviour change per commit, each with its console comparison:

1. **K-UI proof, two rules:** a data-word rule for the false second load,
   and a rule for a second call with the same pool (choose the startup
   call). The PAL game is then admitted with no other change. First test:
   PAL UT with CD music On.
2. **K-UI route for US UT:** start `UTDC.BIN` (exact entry). Test it first
   with CD music Off (the route alone), then On.
3. **Only if needed:** R2 re-lease in the reader; the browser transfer hook.

## Console questions

| Question | Run |
|---|---|
| Does the game run when K-UI starts `UTDC.BIN` itself? | US UT, CD music Off, after change 2 |
| Does the music play, with the game's sounds intact? | PAL UT, CD music On, after change 1 |
| Does play ever reach the second initializer call? | Either, a long session with map changes and the options menu; a RETURN page would show it |
| Does the lease starve the pool? | The same long session |

## Model and effort

| Step | Model | Effort | Ultracode |
|---|---|---|---|
| Choosing the two proof rules and the route form (a design decision) | Strongest | Max | Off |
| One sweep: the rules' reach over the 426 programs | Opus | Medium | Off |
| The K-UI round from a written spec | Opus | High | Off |
| Reading the console result | Strongest | Max | Off |

## Not measured

Left out to keep to this step, as the owner's rule asks:

- the two rules' reach over the 426 programs (one sweep, about an hour of
  the cheaper model's time);
- the disc's `UNREALTOURNAMENT.INI` (where the sound driver is), and the
  driver's build;
- whether UT takes channels 62 and 63;
- every path into the engine's shutdown and the exit dispatcher's other
  callers;
- how full UT keeps its pool;
- Quake III (US)'s `Q3_USA.BIN` under the same questions.
