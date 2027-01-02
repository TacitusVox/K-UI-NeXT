# K-UI accepted progress

## RC1 updater and console checklist · 22 November 2026

The owner reported that the repaired RC1 GUI `93f13e84d989` passed the full Dreamcast hardware checklist. The checklist covered installing the complete update and restarting K-UI, cold booting the matching physical SD install, and checking native games, WinCE CD music, virtual saves and Sega Smash Pack handoffs. The repaired full package carries the GUI and the same 103 other managed files as the first RC1 candidate.

The owner specifically confirmed that **4x4 Evolution CD music works** on this build. The earlier report had established that the game launched and its menu WAV audio played. This adds a CD music result for the tested game. Other kernel variants retain their individual evidence in the [World Party group](wince-cdda-wwp-group-test.md) and [Bust-A-Move 4 group](wince-cdda-bam4-group-test.md) records.

## K-UI 3.0 RC1 generic WinCE reader · 22 November 2026

The owner promoted the everyday generic reader `ce-boot.kui` build `91b0540103f0` for RC1 and subsequent full nightlies. It supersedes the previous generic acceptance at `7b216f2e1136`. This build enables video-memory transfers and uses the adaptive 16-reception slow window with two doublings. RAM pooling and read-ahead are disabled. The file is 85,300 bytes with payload CRC32 `6829D405` and SHA-256 `a75e0ce9010708953b707aad5db975bb83f9ee20f5657ddf4fdea8cf014acabd`.

The five original CD music roles retain their accepted `1ba2fa7e7040` payloads. Ducati World and Virtua Cop 2 Japan keep their own fixes. The distribution manifest pins each component at its individual build.

## Standing delivery rule — 2026-11-06

The owner uses manual-copy ZIPs as the default delivery workflow. This persists
across sessions and supersedes historical wording that treats ZIP delivery as
a one-off exception or instructs future tests to use KUPs. KUP delivery or
updater-engine repair requires a separate explicit request. A GUI ZIP includes
both identical physical aliases; normal ZIP delivery excludes activation
records, banks and user data. The current Games/boot implementation is unchanged
by this documentation correction.

## Current console checkpoint — f8807cb16561

The delivered `KUI-Shared-Game-Launch-06NOV2026-2210-UTC-f8807cb.zip`
(SHA256 `dc607c3e89ab6bac5c718b738bca9990ffd85ec39abb308140de280c4a7503e9`)
remains the unchanged native timing candidate. Host/linked qualification is
recorded under `evidence/native-shared-f8807cb`. The owner's Evolution 2 capture
now measures 21.704 seconds before handoff on Background New, VMU On, actual
module payload CRC `9B37B199`; the owner reports another approximately 35 seconds
inside bootstrap, about 55 seconds total. The latter interval has no phase
capture. See [the measured baseline and shared preflight gap](evolution2-f8807cb-measurement.md).
This is a slow console baseline, not performance acceptance. Sonic live-IRQ
acceptance and a same-configuration repeat comparison remain unavailable.
Capture GUI/module identity and both launch phases with usual matching options;
retain the automatically generated launch record. Existing operation-count
improvements must not be presented as measured console speed-ups.

Recipe note of 16 November 2026: the delivered module is reproduced by
`Makefile.vmu-native-background-compact` with this label at the candidate's own
source (public commit `e79da8ce`) alone. On the source that carries the Toy
test sources (imported by `f216fac` and `e1104f4`) the same recipe gives the
candidate's worker, and low residents and a block-cache auxiliary that are not
the candidate's (same sizes; 390, 6 and 3,074 bytes differ). The cold stage
differs already by Main's own work between the candidate and those imports. Do
not build the New reader from that source for delivery before this is resolved.
The trace is in `evidence/toy-wire-stream-82/installed-recipe-on-this-source.log`
and the item in the owed list of `fmv-stream-reader-plan.md`.

The subsequent [read-only review](review-06nov2026.md) confirms that all four
delivered CE/CDDA modules already contain the VRAM-copy and folded-CRC changes;
ordinary `ce-probe.kui` remains omitted. It also confirms that menu Restart
may select a stale bank, while cold ROOT boot bypasses selectors. The physical
card is unavailable, so existing banks are not assumed present or absent.
Claude's original-backed SA1 result is recorded as an external report only.

## CD music round 1: on the console 5 December, f178e0bc09d5, 2026-12-05

Fifteen launches on K-UI and reader `f178e0bc09d5`
([reading](evidence/cdda-b2-round-1/console-2026-12-05/reading.txt)).
The three known games as before, and the US Toy Commander plays on the
reader. Rules b, c, d and f: every disc run starts and runs (Toy Racer:
160 s of music, one ring run dry). Rule a: three of five run; **Kanon
reaches one of its own exits and ends on the reader's page (code
`0x100`), and Monaco Grand Prix restarts; neither cause is known.** Boku
no Tennis Jinsei is silent for want of two free stream ports, a listed
cause. The PAL Giga Wing's picture sits low on the owner's NTSC set.
**Rule e has not run:** the owner's launch was the other F1 disc
(V1.011), which is still refused as the study says. The soft resets and
Motto Pro Yakyuu's refusal were not reported. Nothing is withdrawn. Later
the same day: rule e's disc (V2.002) starts and plays; the soft reset on
rules a, b, c, e and f is caught by the reader (its page, code `0x100`);
Kanon leaves at the start and Monaco restarts before the bootstrap
screen, both unexplained
([handoff note](cdda-handoff-2026-12-05.md)).

## CD music round 1 (six exit rules, a new K-UI and reader): built and delivered 5 December, f178e0bc09d5, 2026-12-05

Built from the B2 study's written spec and delivered; **not yet run on a
console** ([record](cdda-b2-round-1.md),
[host tests](evidence/cdda-b2-round-1/host-tests.txt),
[K-UI checks](evidence/cdda-b2-round-1/kui-checks.txt)). The owner, 5
December: "Build B2 round 1 then tell me what we have left before CDDA is
done". Baseline: Test 105's reader (`0b7ba38f8142`) and K-UI
`8e1161da2808`; both are in the archive's `CONTROL/` in their exact
bytes. It is host/linked-qualified only.
- Delivered: `KUI-CD-Music-Round-1-05DEC2026-0948-CST-f178e0b.zip`
  (SHA-256 `c1b9168d...8fe1`), manual copy. `KUI/boot.kui` and
  `KUI/runtime.kui` are one file, K-UI build `f178e0bc09d5`, 3,847,860
  bytes, payload CRC32 `ADDF6248`.
  `KUI/apps/games/retail-native-cdda.kui` is build `f178e0bc09d5`,
  353,464 bytes, payload CRC32 `ABE8FA2E`; its report still says
  `TEST 105`. A blank report file of 100 slots. No updater package,
  activation record, bank or user data.
- What changed: K-UI runs today's exit check first; only where it fails,
  and only with a reader that publishes the record `KUIXRL01`, it runs
  the check once more with six rules (families 12 to 17), exactly one of
  which must give the result. The reader gets no rule code: its stage and
  worker accept the six new families and its entry publishes the record.
  The US Toy Commander with Virtual VMU Off now takes the CD music
  reader; with it On it keeps its adapter. One Diagnostics line names
  AUDIO64. Nine source commits, `54e34656` to `f7ebaa8e`, one behaviour
  each, and `f178e0bc` for the distribution's record of reader sources.
- The owner's 426 programs, read in place: the 14 the study named, each
  by exactly one rule, and no other program's result changed
  ([result](evidence/cdda-b2-round-1/corpus-426.txt)). One of the 14
  (Motto Pro Yakyuu Team wo Tsukurou) is then refused by the pool rule,
  as the study said.
- Preservation, measured: with the new switch off the reader is Test
  105's delivered file byte for byte. With it on, at one label, both low
  readers, the VMU profile, the small worker and the auxiliary are the
  same bytes; the worker's shape check and the stage's record decoding
  differ; worker room 1,504 to 1,408 bytes free. All 24 Windows CE
  recipes, the installed New reader's, Test 84's and the Standard
  physical reader build the same bytes before and after
  ([list](evidence/cdda-b2-round-1/other-modules.txt)). Of the K-UI's 270
  objects, 265 equal the installed K-UI's; three are this round's and two
  differ in the build label alone. No updater, menu, start-up or branding
  source changed. `tools/check_gui_lines.py` passes; Main is `31279870`.
- Not established: anything on a console; that every exit of each game
  is found (the soft reset is the check); whether the 14 play their music
  (Toy Racer needs a port rule and is expected to drop out); K-UI's time
  for the second pass, which was not timed. `tests/test_asm_audit.py` and
  the recipe's older test collection were not run.
- The delivered K-UI is recorded as `installed` in `docs/gui-lines.json`;
  no owner's log names it yet, so a console result is read against the
  build its Diagnostics page names.

## All-tests round Part A: on the console 19 December, K-UI cc6766ddcea1 with reader V′, 2026-12-19

One launch per game, no video ([delivery record](cdda-all-tests-19dec.md),
[console evidence](evidence/cdda-all-tests-19dec/console-2026-12-19/)).
Background New (X), CD music On, Virtual VMU Off, RAM patches Off. The
owner: "Accept Viva reader". **Accepted: reader V′ `639839a7adba` for
Viva Rock Vegas (PAL, T-45003D50, `148A42B9`): menus and a race with
music ([stack diagnosis](cdda-viva-stack-diagnosis.md),
[spec](cdda-viva-stack-spec.md)). K-UI `cc6766ddcea1` is accepted for
that route.** The owner noted "pretty decent input lag" and a frame
rate under 30; whether the prototype runs this way without a reader is
not established. Not accepted yet: design M (Star Gladiator 2 trial ran
and saved a report; Star Gladiator 2 J froze; Plasma Sword U was refused
for card fragmentation) and Looney Tunes round A (froze after the
bootstrap); both are under diagnosis. No control: host checks cover
every other route. Not measured: Background Off and CD music Off for
Viva, repeat launches, Virtual VMU On.

## Combined round: on the console 19 December, K-UI 3b9385f0698b with kit L fix L1, 2026-12-19

One launch per game, no video ([delivery record](cdda-combined-19dec.md),
[console evidence](evidence/cdda-combined-19dec/console-2026-12-19/README.md)).
Background New (X), CD music On, Virtual VMU Off, RAM patches Off. The
owner: "Accept all three". **Accepted: kit L fix L1 `c40c5bbee67a` for
Redline Racer (J, T15002M, `48F9DCCB`) ([diagnosis](cdda-kit-l-redline-diagnosis.md));
Jet Coaster Dream (J, T40902M, `8075A988`) and MagForce Racing (US,
T40208N, `FF1143D5`) on the standard CD music reader `78b9fec622e6`.
K-UI `3b9385f0698b` is accepted for those routes; it keeps the accepted
kits C, F, G, H, I and J unchanged.** Not accepted: reader V
`eefb4ae97ab7` for Viva Rock Vegas (PAL), which dies after choosing a
race type (and, on the standalone with CD music Off, after choosing a
vehicle); Background Off is not measured. The 17 copies were not run. No
control: host checks cover every other route. Not measured: CD music Off
for these games, repeat launches, Virtual VMU On.

## C-L batch 2 trial readers: on the console 19 December, K-UI 0bc8f83d42a4 with kits C and J, 2026-12-19

One launch per game, no video ([port record](cdda-cl-batch2-port.md),
[console evidence](evidence/cdda-cl-batch2-port/console-2026-12-19b/README.md)).
Background New (X), CD music On, Virtual VMU Off. The owner: "Accept C and
J". **Accepted: kit C `03257f9f6577` for Lake Masters Pro (J); kit J
`f9f17ea86b5e` for Airforce Delta (J, US) and Deadly Skies (EU). K-UI
`0bc8f83d42a4` is accepted for those routes; it keeps batch 1's accepted
kits G, F, H and I (Disney) unchanged.** Deadly Skies' picture sits a third
low, the known 50 Hz picture on the owner's TV. The control Re-Volt (US)
played. Not accepted: kit L `273f0f6037af` for Redline Racer (J), which
stops at its allocator probe (not yet diagnosed). Not measured: CD music
Off for these games, repeat launches, Virtual VMU On.

## C-L batch 1 trial readers: on the console 19 December, K-UI 91be66b004e8 with kits F, G, H and I, 2026-12-19

One launch per game, no video ([port record](cdda-cl-batch1-port.md),
[console evidence](evidence/cdda-cl-batch1-port/console-2026-12-19/README.md)).
CD music On. The owner: "Accept those four". **Accepted: kit G `b3ece7eaa825`
for Cool Boarders Burrrn (J); kit F `0ccfad3329b7` for Vanishing Point (US and
EU); kit H `b945d92b2d6a` for Vigilante 8 Second Battle (J); kit I
`3a739b73687d` for Disney's Magical Racing Tour (US and EU). K-UI
`91be66b004e8` is accepted for those routes.** The standard `78b9fec622e6`,
Expendable `1ad3ccc4bb61` and CART `be05b52800ec` readers stay; the control
Re-Volt (US) played. Vanishing Point, Vigilante 8 and Disney play with input
lag or choppiness; the owner thinks Disney is slow with CD music Off too, so
the lag is shelved as deeper than CD music ([shelved.md](shelved.md)). Not
accepted: kit I for Centipede (US), which stops with 0x100 and is shelved
([diagnosis](cdda-kit-i-centipede-diagnosis.md)); kit D `1926a68fb9b8` for
Yamazaki (J) and Rogue Spear (EU), under diagnosis
([diagnosis](cdda-kit-d-diagnosis.md)). Not measured: CD music Off for the
accepted games, repeat launches, Virtual VMU On.

## The combined build: the installed pair K-UI 58dc682931a2 with the CD music reader 713ffc33dbcf, 2026-12-15

The combining spec ([cdda-combining-build-spec.md](cdda-combining-build-spec.md)) found [code] [record] that
this pair already carries every accepted piece: F-1 later kinds rounds 1, 1b, 2 and 3; A1, S1 and S5 in the
reader; S2 and the launch-preparation speed-up in K-UI. Left out: round 2b's reader switch `TOY_HEAP_DIRECT`
(delivered, not accepted; it would admit Cool Boarders Burrrn 169 and readmit the shelved Roadsters) and the
shelved sound-memory read. The owner: "Installed pair is it". **K-UI `58dc682931a2` with the CD music reader
`713ffc33dbcf` (and the CART reader `be05b52800ec` retained) is the combined build.** Nothing was built; no
console run beyond the accepted rounds'. Cool Boarders 169 stays refused.

## K-UI launch-preparation speed-up (scan index, K2, appended timing file) on the console 15 December, 58dc682931a2 with the CD music reader 713ffc33dbcf, 2026-12-15

Seven first launches, no video, timed by `launch-timing.txt`
([delivery](kui-launch-prep-speed-delivery.md),
[console evidence](evidence/kui-launch-prep-speed/console-2026-12-15/README.md),
[independent read](evidence/kui-launch-prep-speed/independent-read.md)).
Part A on CONTROL `4a668b1a8459` (timing file only), Part B on
`58dc682931a2` (plus the scan index and the K2 GMCACHE presence map; the
owner chose the three changes in one build and accepted the second 8 KiB
step). CD music On, Background New (X), Virtual VMU Off.
**`total.action_to_ready`: Vigilante 8 (PAL) 23.1 s to 11.2 s, Star Wars
Demolition (PAL) 19.6 s to 10.7 s, Dave Mirra (PAL) 16.8 s to 11.3 s;
Suzuki Alstare (PAL, control) 4.6 s on a stored-record hit.** The owner:
all four reached their titles with music. Not measured: repeat launches,
K-UI's free heap during preparation, Virtual VMU On, the physical disc
preflight and launches that build the index but search little (record
Not established). The owner: "All played, accept". **K-UI `58dc682931a2`
is accepted for launch preparation with the S5 reader `713ffc33dbcf`; it
carries S2 and round 2b's rows, and is carried into the next combining
build.**

## CD music reader, fix S5: the cached route bind on the console 14 December, 713ffc33dbcf with K-UI 5e555cf70a86, 2026-12-15

Four launches on the CD music reader `713ffc33dbcf` with S2's K-UI
`5e555cf70a86` ([delivery](cdda-s5-cached-route-bind-delivery.md),
[console evidence](evidence/cdda-s5-cached-route-bind/console-2026-12-14/README.md)).
Baseline: the S2 run (same K-UI, S1's reader `84b6a23bde6c`). CD music On,
Background New (X), one launch per game. Under `TOY_ROUTE_BIND_CACHED` the
late route bind's discovery and finder run in a guarded cached scope when
CCR reads 0. **COLD 40 took about 2 s instead of about 18 s on Dave Mirra
(PAL), which reached its game 16 s sooner; about 1 s instead of about 5 s
on F1 Racing Championship (PAL); about 1 s on Suzuki Alstare (PAL), first
measured.** Each read `COLD 40 CCR 00000000`. The control, Vigilante 8:
Second Offense (PAL), read `00000121` and timed as before. Not run: music
and play past the intros; the independent read of `713ffc33`. The owner:
"Accept S5 and spec". **The CD music reader `713ffc33dbcf` with K-UI
`5e555cf70a86` is accepted for the cached route bind; every title accepted
on S1's reader `84b6a23bde6c` keeps that acceptance, and S5 is carried into
the next combining build.**

## K-UI, fix S2: the prefix SHA from the whole-file pass on the console 14 December, 5e555cf70a86 with the CD music reader 84b6a23bde6c, 2026-12-15

Four launches on K-UI `5e555cf70a86` with S1's CD music reader
`84b6a23bde6c` unchanged ([delivery](cdda-s2-prefix-sha-delivery.md),
[console evidence](evidence/cdda-s2-prefix-sha/console-2026-12-14/README.md),
[independent read](evidence/cdda-s2-prefix-sha/independent-read.md)). The
baseline is S1 Part B: the same reader with K-UI `24e67e824a4c`. CD music
On, Background New (X), one launch per game. K-UI takes the zero-tail
prefix SHA-256 from the whole-file pass's 64 KiB marks. **K-UI's phase (A
to the reader's first screen) was about 2 to 3 s shorter on Dave Mirra
(PAL), Star Wars Demolition (PAL) and Vigilante 8: Second Offense (PAL)**
(18/20, 21/23, 24/27 s; video marks, +/-1 s); each reached its game.
F1 Racing Championship (PAL), which S2 does not change, reached its intro;
its shorter K-UI phase (about 8.5 s against 16 s) is probably its stored
repeat record on the same reader, not S2 (inference; no
`launch-timing.txt`). Dave Mirra still waits about 18 s on COLD 40 (fix
S5). Not run: music and play past the intros. The owner: "Accept S2 and
build S5 with Suzuki". **K-UI `5e555cf70a86` is accepted for the prefix
SHA speed-up with the CD music reader `84b6a23bde6c`; S2 is carried into
the next combining build, which starts from a clean `build/` (the
independent read's M1).**

## CD music reader, fix S1: the cached zero-tail check on the console 14 December, 84b6a23bde6c with K-UI 24e67e824a4c, 2026-12-15

Four launch rows from the CD music reader `84b6a23bde6c`, K-UI
`24e67e824a4c` unchanged ([delivery](cdda-s1-zero-tail-cache-delivery.md),
[baseline](evidence/cdda-s1-zero-tail-cache/console-2026-12-14-baseline/README.md),
[console evidence](evidence/cdda-s1-zero-tail-cache/console-2026-12-14-partB/README.md)).
CD music On, Background New (X), one launch per game. Under
`TOY_ZERO_TAIL_CACHED` the stage's zero-tail check runs in the extent
scope's operand-cache scope. **The check took about 1 s instead of about
3 s on Dave Mirra (PAL), Star Wars Demolition (PAL) and Vigilante 8: Second
Offense (PAL)** (video marks, +/-1 s each); each reached its game or the
black before it. Control F1 Racing Championship (PAL) reached its intro.
Dave Mirra still waits about 18 s on COLD 40 (the caches-off route bind,
[diagnosis](evidence/cdda-cold40-dave-mirra-diagnosis/README.md); fix S5).
Not run: music and play past the intros. The owner: "Accept S1 and spec
S5". **The CD music reader `84b6a23bde6c` with K-UI `24e67e824a4c` is
accepted for the zero-tail speed-up; every title accepted on A1's reader
`75805fbde542` keeps that acceptance, and S1 is carried into the next
combining build.**

## CD music reader, fix A1: Dave Mirra on the console 15 December, 75805fbde542 with K-UI 24e67e824a4c, 2026-12-15

Four slots from the CD music reader `75805fbde542`, K-UI `24e67e824a4c`
unchanged ([delivery](cdda-disc-check-a1-delivery.md),
[console evidence](evidence/cdda-disc-check-a1/console-2026-12-15/README.md)).
With CD music On, Background New (X) and Virtual VMU Off, the reader leaves
the game's BIOS disc check (and the early pair's head) unhooked under
`TOY_DISC_CHECK_PASS`. **Dave Mirra Freestyle BMX (PAL and US) went past
their start with no page and played with CD music** (92.1 s and 115.4 s,
none dry; `CD RL ST` 1). Controls Suzuki Alstare (US disc, not the PAL the
README named) and F1 Racing Championship (PAL) played as in round 3 (32.0 s
and 58.9 s, none dry; the reader's heartbeat costs equal round 3's). The
owner found the input lag "a bit better... still noticeable but games are
playable now" (not measured; nothing in A1 aims at it) and Dave Mirra's
launch still slow into and out of the bootstrap (the zero-tail cost, fixes
S1 to S4 not built). Not run: the games' own exit, saves. The owner: "Accept
Dave Mirra". **The CD music reader `75805fbde542` with K-UI `24e67e824a4c`
is accepted for Dave Mirra ×2; Suzuki ×2 and F1 Racing Championship keep
their round 3 acceptance and played again on it.**

## K-UI, F-1 later kinds round 3: Suzuki and F1 Racing Championship on the console 14 December, 24e67e824a4c with 40a75f064390, 2026-12-14

Seven slots from the CD music reader `40a75f064390`, K-UI `24e67e824a4c`
([delivery](cdda-f1-later-round-3-delivery.md),
[console evidence](evidence/cdda-f1-later-round-3/console-2026-12-14/README.md)).
With CD music On, Background New (X) and Virtual VMU Off, the reader waits
for programs that set their interrupt table up after their start and binds
the serial route at a later take-over (bit 25). **Suzuki Alstare Extreme
Racing (PAL and US) and F1 Racing Championship (PAL) played with CD music**
(50.1 s, 73.1 s and 73.6 s, none dry; `CD RL ST` 1, no refusal). Controls
POD SpeedZone (US) and Monaco Grand Prix Racing Simulation 2 On-line (PAL)
played (51.8 s, none dry; 54.6 s, 2 dry). **Dave Mirra Freestyle BMX ×2
stopped** at the 0x100 page: the stage hooks the game's BIOS disc check as
an exit ([diagnosis](evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis.md));
fix A1 is specified ([spec](cdda-disc-check-a1-spec.md)). The owner
reported input lag in Suzuki (less in F1 Racing Championship), not measured
with CD music Off, and slow zero-tail launches (diagnosed as ours, unrelated
to the stop). Not run: the games' own exit, saves. The owner: "Accept and
build A1". **K-UI `24e67e824a4c` with the CD music reader `40a75f064390` is
accepted for Suzuki ×2 and F1 Racing Championship; Dave Mirra ×2 wait for
A1.**

## K-UI, F-1 later kinds round 1b: Vigilante 8 on the console 14 December, 8eec1e9b3db7 with ccc4bb8af0f3, 2026-12-14

Four slots from the CD music reader `ccc4bb8af0f3`, K-UI `8eec1e9b3db7`
([delivery](cdda-f1-later-round-1b-delivery.md),
[console evidence](evidence/cdda-f1-later-round-1b/console-2026-12-14/README.md)).
With CD music On, Background New (X) and Virtual VMU Off, K-UI recognises
the second start-up form of controller driver family 3 (bit 23).
**Vigilante 8: Second Offense (PAL and US) played with CD music** (38.5 s
and 36.9 s, none dry); round 1's fault code 5 stop is gone. Control MDK2
(PAL) played (27.0 s, none dry); Star Wars Demolition (PAL) as in round 1
(46.8 s, 8.97 dry a minute). The owner reported input lag of nearly a
second in Vigilante 8 and less in Star Wars, and the same lag with CD music
Off, so it is not the CD music reader's. The slower start with CD music On
is round 1's unstored zero-tail record (each launch hashes the prefix
again). Not run: the games' own exit, saves; the lag with Background
loading Off. The owner: "Accept Vigilante 8".
**K-UI `8eec1e9b3db7` with the CD music reader `ccc4bb8af0f3` is accepted.**

## K-UI, F-1 later kinds round 2: on the console 14 December, 31305dc93085 with 76ed0379abc9, 2026-12-14

Five slots from the CD music reader `76ed0379abc9`, K-UI `31305dc93085`
([delivery](cdda-f1-later-round-2-delivery.md),
[console evidence](evidence/cdda-f1-later-round-2/console-2026-12-14/README.md)).
With CD music On, Background New (X) and Virtual VMU Off, K-UI admits the
three programs that call their heap initializer a second time through a
second slot (reviewed call rows, reader bit 24; the reader points the second
slot at Unreal Tournament's accepted heap-restart handler). **Rippin'
Riders (US), Snow Surfers (PAL) and Spec Ops II (PAL) played with CD
music** (80.5 s, 18.2 s and 214.8 s; none dry); each got past its second
heap start to the report save. Spec Ops II's music is quiet because of the
game's own music level (CD mixers 6 of 15 at the save), not the reader.
Controls: Spec Ops (US) and POD SpeedZone (US) played (61.6 s, 66.2 s;
none dry). Not run: the games' own exit, saves. The owner: "Snow Surfers
worked and I accept Round 2's results".
**K-UI `31305dc93085` with the CD music reader `76ed0379abc9` is accepted.**

## K-UI, F-1 later kinds round 1: Star Wars Demolition on the console 14 December, e3690f642191 with 005d600b1889, 2026-12-14

Seven slots from the CD music reader `005d600b1889`, K-UI `e3690f642191`
([delivery](cdda-f1-later-round-1-delivery.md),
[console evidence](evidence/cdda-f1-later-round-1/console-2026-12-14/README.md)).
With CD music On, Background New (X) and Virtual VMU Off, K-UI admits the
four programs whose file ends in the start-up stack's zero tail, by
reviewed rows (reader bit 26). **Star Wars Demolition (PAL T13010D-05 and
US T23003N) played with CD music** (72.2 s and 93.5 s; 12 and 9 rings run
dry, 9.98 and 5.77 a minute). **Vigilante 8: Second Offense (PAL and US)
stops** on the reader's page, fault code 5 at `8C0305F8` (value
`AC0305FC`, expected `FFFFFFFF`), with no report saved: under diagnosis,
not accepted. Controls: POD SpeedZone (US) played (43.9 s, 0 dry); Sega
Extreme Sports (E) stopped once on the shelved 0x100 page (the same values
as 11 December, on another reader) and played on its second launch
(108.9 s, 1 dry). Not run: the games' own exit, saves. The owner accepted
Star Wars Demolition ×2 as heard: "Yes to both questions, no need to wait
for Fable".

## K-UI, pd 1.07 round 4: on the console 14 December, fb41effd8238 with 36dda6dc085a, 2026-12-14

Two slots from the CD music reader `36dda6dc085a`, K-UI `fb41effd8238`
([delivery and result](cdda-early-sdk-pd107-round-4-delivery.md)). With CD
music On, Background New (X) and Virtual VMU Off, K-UI now admits the last
two pd 1.07 programs: Godzilla Generations (J), whose syMalloc 1.01
start-up call goes through a wrapper, and Monaco Grand Prix Racing
Simulation 2 (J), by layout rule D2 for family 5 and a reviewed start-up
row. No other program's answer changes on the host. Both played with CD
music (122.6 s and 60.5 s), none dry; Monaco 2's serial route was bound
again twice with no refusal. Not run: the games' own exit, saves. The
owner: "Yes accept it, and start the F-1 study on Opus max".
**K-UI `fb41effd8238` is the accepted K-UI** (boot.kui and runtime.kui
identical, SHA-256 `c7da5740ecbcf5ba8cc7576b96f0efa764d0a8dd1920a8d06a26352b792af717`,
payload CRC32 `6E9593C4`); it supersedes `98e7183e1f40`. **`36dda6dc085a`
stays the accepted CD music reader**, unchanged. The CART lease reader
`be05b52800ec` stays accepted for CART and Super Speed Racing.

## CD music reader and K-UI, pd 1.07 round 3: on the console 13 December, 36dda6dc085a with 98e7183e1f40, 2026-12-13

Seven slots from the CD music reader `36dda6dc085a`, K-UI `98e7183e1f40`
([delivery and result](cdda-early-sdk-pd107-round-3-delivery.md)). With CD
music On, Background New (X) and Virtual VMU Off, K-UI now admits five more
pd 1.07 programs whose syMalloc 1.01 pool ends exactly 32 bytes past main
RAM (the RAM-end tolerance): Incoming (J), Puyo Puyoon (J, retail and
Taikenban), Seventh Cross (J) and Tetris 4D (J); no other program's answer
changes on the host. All five started and played, none dry; the owner
heard music in all but Seventh Cross, whose CD track the game paused after
5.9 s. The controls PenPen TriIcelon (J) and POD SpeedZone (US) played as
before. Open, listed in [shelved.md](shelved.md): the report pages' Start
did not reboot for Tetris 4D and both Puyo Puyoon discs. Not run: the
games' own exit, saves. The owner: "Yes accept it, and start the round 4
study on Opus max".
**K-UI `98e7183e1f40` is the accepted K-UI** (boot.kui and runtime.kui
identical, SHA-256 `b4fb080b24685837ded06f5a7c6516e7caa8cdfb84d1b7b904130b6bca41f3bd`,
payload CRC32 `1A03FAF3`); it supersedes `3ec361b0fabb`. **`36dda6dc085a`
is the accepted CD music reader** (SHA-256
`9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1`, payload
CRC32 `E09EB6B7`); it supersedes `372697beaff9`. The CART lease reader
`be05b52800ec` stays accepted for CART and Super Speed Racing.

## CD music reader and K-UI, pd 1.07 round 2: on the console 13 December, 372697beaff9 with 3ec361b0fabb, 2026-12-13

Five slots from the CD music reader `372697beaff9`, K-UI `3ec361b0fabb`
([delivery and result](cdda-early-sdk-pd107-round-2-delivery.md)). With CD
music On, Background New (X) and Virtual VMU Off, K-UI now admits the three
Japanese PenPen programs (868, 869, 870: controller pd 1.07 as family 5,
syMalloc 1.01 as family 7, syBt 1.01 exits as rule 21), and changes no other
program's answer on the host. The three played 45.7, 44.1 and 28.3 s of
music, none dry; the controls Wetrix+ (U) and POD SpeedZone (US) played as
before. The independent read found no defect (four notes in the record).
Not run: saves, longer play. The owner: "Yes accept it, and write round 3's
spec on Opus Extra".
**K-UI `3ec361b0fabb` is the accepted K-UI** (boot.kui and runtime.kui
identical, SHA-256 `79bbe379…a1a14d24`, payload CRC32 `16658C6C`); it
supersedes `d72ce8cbc8c1`. **`372697beaff9` is the accepted CD music
reader** (SHA-256 `df4e520a…d65dbba5`, payload CRC32 `0FCE9C54`); it
supersedes `2e92c839c1aa`. The CART lease reader `be05b52800ec` stays
accepted for CART Flag to Flag (U) and Super Speed Racing (J). The three
PenPen programs (J) count as playable with CD music.

## CART lease reader and K-UI: on the console 13 December, be05b52800ec with d72ce8cbc8c1, 2026-12-13

Two slots from the CART lease reader `be05b52800ec`, K-UI `d72ce8cbc8c1`
([delivery and result](cdda-early-sdk-cart-lease-delivery.md)). With CD
music On, Background New (X) and Virtual VMU Off, K-UI sends CART Flag
to Flag (U) and Super Speed Racing (J), and only those two programs (size
and CRC-32), to `KUI/apps/games/retail-native-cdda-cart.kui`: the CD
music reader with a 0x37000 lease (34 read-ahead slots, the 32 KiB ring
unchanged), the CART table-check fix (`8f3c7cac`) and the GD stop page.
The 0x47000 lease had starved both games' pools at start-up
([study](cdda-early-sdk-cart-sound-buffer-study.md)). CART played 51.6 s
and Super Speed Racing 55.6 s of music, none dry. Not run: a control,
saves, loading time. The owner: "Yes accept it, and build round 2 on Opus
high with the PenPen memory check first".
**K-UI `d72ce8cbc8c1` is the accepted K-UI** (boot.kui and runtime.kui
identical, SHA-256
`689a70ba4765f2f11184ce17cf714b3b233ff249c1211ca80b980cd72d15a802`,
payload CRC32 `82D75FCF`); it supersedes `daa1ec0316e1`. **`be05b52800ec`
is the accepted CART lease reader** (SHA-256
`7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5`,
payload CRC32 `248E4A31`), for those two programs only. The CD music
reader for every other game stays `2e92c839c1aa`. CART Flag to Flag (U)
and Super Speed Racing (J) count as playable with CD music.

## CD music reader and K-UI, early SDK round 1: on the console 12 December, 2e92c839c1aa with daa1ec0316e1, 2026-12-12

Six slots from reader `2e92c839c1aa`, K-UI `daa1ec0316e1`
([delivery and result](cdda-early-sdk-round-1-delivery.md)). K-UI and
the stage learn pd 1.09's controller driver as family 4 and syInt
1.05's loop-built interrupt table (`TOY_EARLY_SDK`, bit 29, Virtual VMU
Off only). Wetrix+ (US) played 99.8 s of music, none dry, refused
before. CART Flag to Flag (US) stops before the game at the stage's
table check (phase 0A, 07): it selects syInt's nesting mode, whose
install routine the stage does not yet recognise in syInt 1.05
([diagnosis and fix spec](cdda-early-sdk-cart-spec.md)); a fix round
follows. Controls KOF Dream Match 1999 (US), POD SpeedZone (US) and Toy
Commander (PAL) play, none dry; Toy Commander's overruns were higher
(26.5 a second against 11.8, one run each; not established whether the
build). Not run: Super Speed Racing (J), the one-track discs. The owner:
"Yes accept it, and build the CART fix".
**`2e92c839c1aa` is the accepted CD music reader,** SHA-256
`2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865`,
payload CRC32 `0AFE03D3`; it supersedes `87b0cf7e4123`. **K-UI
`daa1ec0316e1` is the accepted K-UI** (boot.kui and runtime.kui
identical, SHA-256
`c68262f3509a04b893ebc52abf97984390c18b63e4c23483f3f57ed3176dacec`,
payload CRC32 `4703A32C`); it supersedes `70cec325e38a`. Wetrix+ (US)
counts as playable with CD music; Wetrix+ (PAL) as a copy by evidence.

## CD music reader, stream ports round 1: on the console 12 December, 87b0cf7e4123, 2026-12-12

Eight slots from build `87b0cf7e4123`, K-UI `70cec325e38a`
([delivery and result](cdda-stream-ports-round-1-delivery.md)). The
stage's port-split list (`TOY_PORT_SPLIT`) rewrites the sound split of
seven exact programs from 0/64/0 to 0/62/2 before the game starts; for
Bangai-O also 29 voice pairs to 28. Coaster Works (US) 66.0 s, Boku no
Tennis Jinsei (J) 54.8 s, Bangai-O (US) 177.1 s and Bangai-O (PAL)
43.8 s of music, each silent before; controls Toy Commander (PAL), POD
SpeedZone (US) and ChuChu Rocket as before; none dry, no error. Jet
Coaster Dream 2 (J) played 21.0 s of music with no picture on the
owner's composite cable; cause not established, shelved
([shelved.md](shelved.md)). Not run: Jet Coaster Dream (J), Coaster
Works (PAL), Bakuretsu Muteki Bangaioh (J). The owner: "Yes accept it, I'm on a regular composite. I don't know that I've ever seen Jet Coaster Dream 2's picture, but this is kind of a side issue I suppose. Just leave it in a shelved section with the note that it's almost done. I think the issues in that game are aside from the CD audio work."
**`87b0cf7e4123` is the accepted CD music reader,** SHA-256
`971504bfa0cf78c7c17e742d6c57f4551696a17ce0d545518ae3acd76702a701`,
payload CRC32 `941D4D47`; it supersedes `99d6c6eb6b93`. Coaster Works
(US), Boku no Tennis Jinsei and Bangai-O (US, PAL) count as playable
with CD music.

## CD music reader, room round 2: on the console 12 December, 99d6c6eb6b93, 2026-12-12

Four slots from build `99d6c6eb6b93`, K-UI `70cec325e38a`
([delivery and result](cdda-room-round-2-delivery.md)). Three worker
buffers that are never alive together share the report's 4 KiB block
(`TOY_CDDA_SHARE`); the worker has 4,612 bytes free below its stack (was
4). POD SpeedZone (US), KOF Dream Match 1999 (US), Toy Commander (PAL)
and Ms. Pac-Man (US) played and saved their reports, none dry, no error.
Open: Toy Commander's card rates are above its 8 December session (not
yet compared with `CONTROL/`); Ms. Pac-Man fell silent between screens
until a pause (roadmap round 5). The owner, asked whether to accept:
"Yes accept it". **`99d6c6eb6b93` is the accepted CD music reader,**
SHA-256 `81a6e354487ccfff277b1e975f68922da288633afa01b2b17b399fca444ee1fd`,
payload CRC32 `066693A1`; it supersedes `5e4a7842d3c6`.

## CD music reader, TMU2 set back before the game: on the console 11-12 December, 5e4a7842d3c6, 2026-12-12

Three slots from build `5e4a7842d3c6`, K-UI `70cec325e38a`
([delivery and result](cdda-tmu2-reset-round-1-delivery.md)). The stage
writes FFFFFFFF to TMU2's reload and count just before bootstrap 2.
KOF Dream Match 1999 (US) 47.8 s, MagForce Racing (E) 44.1 s, EOS (E)
57.0 s of music, none dry, no error. MagForce's TMU2 control reads
`0020` at the first stream (`0120` on `4cb9553b3834`): no underflow, so
its clock runs true. The owner: "Magforce worked that time without
issues. Strange. No games had issues that round". Asked whether to
accept: "Yes accept it and count magforce as playable".
**`5e4a7842d3c6` is the accepted CD music reader,** SHA-256
`75f02bbcea9395e1fc3e6707a7fa278deea3d80619d85dbb21a7aec84f2a9650`,
payload CRC32 `38C335E8`; it supersedes `4cb9553b3834`. MagForce Racing
(E) counts as playable with CD music. The US disc still has no CD music.

## CD music reader, the game window for MagForce's stack: on the console 11 December, 4cb9553b3834, 2026-12-11

Five slots from build `4cb9553b3834`, K-UI `70cec325e38a`
([delivery and result](cdda-magforce-stack-round-1-delivery.md)).
MagForce Racing (E) now starts and plays music (20.6 s, 0 dry); it goes
to its demo at the main menu, as the US disc does with CD music Off
(the cause is K-UI's leftover timer reload, not the reader:
[study](cdda-magforce-title-demo-study.md); a reader with the fix,
`5e4a7842d3c6`, was delivered the same night; MagForce, KOF and EOS ran on it without a fault; accepted 12 December:
[record](cdda-tmu2-reset-round-1-delivery.md)). KOF unchanged. The Sega Extreme Sports control stopped
once on the 0x100 page, after its loading screen: the game's own
fatal-error exit, cause not established. Two more launches on this build
played 101.2 s and 189.0 s, 0 dry; the owner could not repeat the stop,
and it is listed in [shelved.md](shelved.md). The owner, asked whether
to accept: "Yeah, proceed with your recommendations".
**`4cb9553b3834` is the accepted CD music reader,** SHA-256
`6b6f3400959d5545448f6301bb9bbeb881f175c4f7fb8f179a875d1e3770182f`,
payload CRC32 `AE6C8BF6`; it supersedes `f44a296bc308`.

## CD music reader, the fixed wait for every stream: on the console 11 December, f44a296bc308, 2026-12-11

Five reports from build `f44a296bc308`, K-UI `70cec325e38a`
([delivery and result](cdda-wait-all-round-1-delivery.md)). Streams
without a spare timer now wait 2.62 ms after a lost byte. Monaco GP RS2
On-line: 0 rings dry (6.90 a minute before), blocks read again 66 (335);
Monaco Grand Prix (US): 0 dry (1); Racing Simulation - Monaco GP (PAL,
17701D): 1 dry (4), the only cut the owner heard. POD SpeedZone, also
without a timer: 0 dry in 119.5 s. KOF unchanged. The owner: "put a pin
in this ... as working". **`f44a296bc308` is the accepted CD music
reader,** SHA-256
`dc73195526d9288cf8ab27ca2866236447670cfeff89371db1632572466d60db`,
payload CRC32 `224AC624`; it supersedes `e6a7c70c3103`.

## CD music reader, the serial route re-bind: on the console 11 December, e6a7c70c3103, 2026-12-11

Four reports from build `e6a7c70c3103`, K-UI `70cec325e38a`
([delivery and result](cdda-sci-route-rebind-round-1-delivery.md)).
Monaco Grand Prix (US) now plays CD music: 93.6 s, 0 streams not begun
(2,337 with `2169b7ca8619`), the route bound again 3 times with no
refusal, one ring run dry; the owner heard it cut out once or twice.
KOF Dream Match 1999: unchanged, no re-bind. Monaco GP RS2 On-line
(PAL): no re-bind, 6.90 dry a minute, within its earlier runs. Boku
Doraemon: no page. **`e6a7c70c3103` is the accepted CD music reader,**
SHA-256 `3fc2e406729e292e3d7377002904cef95cba37b79441ea6ea218b4f9a02e6844`,
payload CRC32 `37D7A327`; it supersedes `2169b7ca8619`. Monaco GP RS2 (PAL, 17701D), the same day: music, the route bound again
2 times, no refusal, 3.36 dry a minute; its picture sits low on the
owner's TV (no TV 60 Hz entry). Not established: the skips of streams
without a spare timer.

## CD music reader, the EDC rule (Test 105): on the console 5 December, 0b7ba38f8142, 2026-12-05

Seven reports from build `0b7ba38f8142`
([reading](evidence/cdda-background-test-105/console-2026-12-05/reading.txt)).
POD SpeedZone, PAL Toy Commander and ChuChu Rocket, two launches each:
the rule never acted, no ring run dry, no play refused or lost, no first
error, no timer let go, rates inside each game's earlier sessions. The
forced launch of ChuChu Rocket: three windows given up, then none, the
model's row exactly, and the game played. **Test 105 is the measured
baseline.** Toy Commander, first run on Test 104's code: every stream had
a spare timer. The owner noted a possible slight lag in Toy Commander,
"nothing substantial"; the reports show no cause and it was not compared
with `CONTROL/`. On launch times, the owner: "Didn't notice anything
substantial with launch times" (no stopwatch times were asked for).

## CD music reader, the EDC rule (Test 105): built and delivered 5 December, 0b7ba38f8142, 2026-12-05

Built from the written spec and delivered; **not yet run on a console**
([record](cdda-background-test-105.md),
[checks](evidence/cdda-background-test-105/host-tests.txt)). The owner, 5
December: "Build From the spec either the B2 study or the EDC study,
whichever you think I should test first." Baseline: the delivered Test 104
reader (`1693ca28a8cd`), K-UI `8e1161da2808`; both unchanged. It is
host/linked-qualified only.
- Delivered: `KUI-CD-Music-Reader-Test-105-05DEC2026-0524-CST-0b7ba38.zip`
  (SHA-256 `6fe31fbc...0ce4`), module-only.
  `KUI/apps/games/retail-native-cdda.kui` is build `0b7ba38f8142`, 353,260
  bytes, payload CRC32 `078F71A7`. `FORCED/` is the same source built to
  answer every sector as failed (353,196 bytes, `DAA40DB7`, row `CD EC`),
  for one launch and never left on the card. `CONTROL/` is Test 104's
  delivered file in its exact bytes. A blank report file of 100 slots. No
  K-UI, updater package, bank or user data.
- One behaviour change behind `TOY_WIRE_SHUT`: a window that holds nothing
  is given up when its next sector fails its check a second time, read
  whole; after three such in a row no window is opened for the session.
  Commits `892c9f9a` (the rule), `38ffba75` (`TEST 105` and the row
  `CD E OW ER WT BAD ST SRC`), `0b7ba38f` (the forced build's switch; with
  it off, commit 2's module byte for byte).
- Preservation, measured: with every new switch off the clean checkout
  builds Test 104's delivered file byte for byte. With the rule on, at
  one label, both low readers, the VMU profile and both workers are Test
  104's in every byte and one function of the auxiliary differs
  (`toy_wire_rewind`); 63 others moved by 68 bytes.
- Room: auxiliary main code 348 bytes free, front page 2,600, kept block
  8, worker 1,504, private stack 1.61 times, report text 102 places at
  its widest.
- Checks: the rule's model with every row of the spec's table (34 cases),
  15 of 15 wrong versions caught, the forced build's model, the report's
  fit and tool; on the delivered and the forced file the linked checks
  with both stack audits, VGA (64 profiles), package and the installed
  K-UI's admission; `check_gui_lines.py --installed-has 72ffad13`. One
  independent read before packaging found nothing that stops delivery.
- Read a console result against this entry's limits: the rule has acted
  on the computer's model only, and no console run has had a window given
  up for an error; `SRC` 2 means a data track stored as 2,048-byte
  sectors (no windows from the start, not the rule); the launch times are
  the owner's impression, not stopwatch times; the recipe's older test
  collection stops at an older report test on Test 104's source and this
  one alike.
- Console question: POD SpeedZone, PAL Toy Commander and ChuChu Rocket
  against Test 104, each launched twice, with Virtual VMU Off, Background
  loading On - New, CD music On; then one launch of ChuChu Rocket with
  `FORCED/`. Hoped for: all as Test 104 with `ER` 0, `ST` 0, `SRC` 1; the
  forced launch plays with `OW` 3, `ER` 3, `ST` 33, `SRC` 0.

## CD music reader, the EDC rule's study and written spec: written 5 December, 2026-12-05

Host study, nothing built or delivered
([study and spec](cdda-edc-rule-study.md),
[evidence](evidence/cdda-edc-study-2026-12-05/README.md)). The owner, 5
December: "do the B2 study first. Upon conclusion of that study, do the
EDC study. Don't build either zip, just finish the studies." Baseline:
Test 104 (`1693ca28a8cd`), K-UI `8e1161da2808`. Every count is a reading
of the computer's model of the reader, of scratch builds of a prototype,
or of console reports already in the repository.
- What the plans owed: the window accepts a sector only if its EDC
  agrees, and the plain path does not look at the EDC. On a raw image
  without a valid EDC every read that follows another opens a window that
  fails first. On the model, every EDC stale, 41 reads of four sectors:
  40 windows opened and given up, 2.6 million card bytes, 241 of the
  game's calls. Data exact.
- The console has not had it: the 95 reports of Tests 68 to 98 hold
  3,621 windows, none given up for an error.
- Corrected the same day after one independent read of commit
  `f0fe8b99`. It found that the first rule, which counted a window at its
  ninth try, is not reached by a game whose disc calls come about a frame
  apart: the waiting read gives its window up after a quarter second
  first. Confirmed in the code and, with a clock added to the scenario,
  on the model: at six of the eight paces run the first rule changed
  nothing.
- The rule as corrected: a window that holds nothing for the game, whose
  next sector has failed its check twice running, the second time read
  whole by programmed reads, is given up there and counted. Three such
  windows in a row with no sector accepted between them end the windows
  for the session (four after accepted sectors: the first only begins the
  row). The check is not loosened (decision of 29 November).
- In code: one condition and four statements in `toy_wire_rewind` under a
  new switch (`TOY_WIRE_SHUT`, off by default). The row is kept in the
  word that holds the address of the sector accepted last; "no more
  windows" clears the flag `suite_raw` already asks.
- On the model, every sector failing, 41 reads of four: today 40 windows,
  1,775 programmed blocks, 2.6 million card bytes; with the rule 3
  windows, 19 blocks, 0.5 million. The same three windows at every pace
  run down to ten rounds of the game's loop a second; not reached at
  five. A good image gives the same counts with and without it, and the
  whole reader's test passes with it (468,386,124 checks, the rule's word
  0 throughout).
- Also found: the window refuses a sector whose header carries another
  address than its place, and the plain path does not look. Such an image
  behaves as one with stale EDC fields (measured). A sector with another
  mode byte than the track's is refused by both paths.
- One failing sector among good ones: as today, or one window more in
  reads of one or two sectors. Not bounded by the rule.
- One new report row, `CD E OW ER WT BAD ST SRC`.
- Not measured for the corrected rule, the owner having stopped further
  measuring: its size and room, the function comparison, the linked
  checks, the report's fit, its wrong versions beyond two, and the log's
  line-for-line comparison. The first form's are in the evidence (72
  bytes of the auxiliary's 416 free; its row 96 of the worker's 1,600; 13
  of 15 wrong versions told apart). The corrected rule has had no
  independent read; the round's read before packaging is its first.
- The round, when asked for: the rule; the test number and the row; a
  test-only build that forces the failure for one launch. Module-only
  against K-UI `8e1161da2808`; three games.
- The owner's decisions, each with a recommendation in the study: the
  corrected form or the first; for the session or a way back; the forced
  launch; three later options; and which round is built first, this one
  or study B2's round 1.
- Not console-tested: all of it. Not established: that any image in the
  owner's library has such sectors. Next for this line: the build from
  the spec (high effort), when the owner asks for it.

## CD music reader, group B's exit check (study B2) and round 1's written spec: written 5 December, 2026-12-05

Host study, nothing built or delivered
([study and spec](cdda-group-b-exit-study.md),
[evidence](evidence/cdda-b2-study-2026-12-05/README.md)). The owner, 5
December: "do the B2 study first. Upon conclusion of that study, do the
EDC study. Don't build either zip, just finish the studies." Baseline:
Test 104 (`1693ca28a8cd`), K-UI `8e1161da2808`. All counts are host
readings of the owner's 426 startup programs, read in place.
- Group B (39, only the exit check fails): six rules, each one
  arrangement of exit routines the check knows in parts, admit 14. On the
  whole launch check (record, replay, K-UI's pool rules for the 284 KiB
  lease) 13 would be offered the CD music reader; Motto Pro Yakyuu Team wo
  Tsukurou is then refused by the pool rule. Of the other 25: 12 are held
  only by the scanner reading a data word as a branch, 6 are launcher
  discs, 7 have exit code of their own.
- Preservation, measured on a prototype of the production code: with the
  rules tried only after today's check fails, all 426 programs give
  today's answer, and the 122 that give a record today give the same
  record digest. The 14 records replay without any rule code, so the
  reader's stage needs none.
- Round 1's spec: K-UI runs today's check, then one second pass with the
  rules if the module publishes a new 16-byte record; a result through
  exactly one rule gets a record of its own form (exit families 12 to 17,
  record kind 6; detector epoch unchanged). The reader gets the six
  record rows and the record, no rule code. Two build conditions, both
  off by default, keep every other module byte for byte: the record
  forms (on in K-UI and in the reader) and the rule code (K-UI only).
  Commits: groundwork, one per rule, the US Toy Commander's route, the
  K-UI's driver line.
- Corrected the same day after one independent read against the code; no
  count changed. K-UI refuses a second-pass result for a program whose
  controller start-up is the deferred form, where the stage runs the
  exit check itself (none of the 14). The sentence on screen is the same
  for every cause of a refusal, so the console rows go by the
  Diagnostics log, whose lines the spec now names. Rule d's question is
  asked beside the compact loader only (measured on the 426 programs).
  New tables: each rule alone gives each of the 14 the same record as
  all six together.
- Without the exit hooks the reader is not safe as it stands; that way
  belongs with the roadmap's step 6.
- AUDIO64, a first look at 173 programs: the shared port picker is the
  SDK library's own (75 let it pick, 48 open ports from their own code,
  50 not classed). Toy Ranger carries Toy Commander's allocator at other
  addresses; Toy Racer has a later version of the engine and ranges over
  all 64 ports.
- The owner's decisions, each with a recommendation in the study: one
  delivery for the six rules; how strictly rule c holds Giga Wing's
  loader; the launcher discs left out; Toy Racer's and Toy Ranger's port
  rules as later rounds.
- Not console-tested: every rule. Next for this line: round 1's build
  from the spec (high effort), when the owner asks for it.

## CD music reader, the timer rule (Test 104): on the console 5 December, 1693ca28a8cd, 2026-12-05

Console, 5 December, the delivered file on six of the seven regression
games (POD SpeedZone, ChuChu Rocket, KOF Dream Match 1999, Mr. Driller,
Tetsuman, Sega GT; Toy Commander not run) and Nasubi no Heya
([files and reading](evidence/cdda-background-test-104/console-2026-12-05/owner-notes.txt)).
The owner reported no difference in the six. Their reports: no ring run
dry, no play refused or lost, no first error, rates inside Test 103's; no
timer let go, no wait ended by the clock. **Test 104 is the measured
baseline for the next round**, with Toy Commander owed its first run on
it.
- New facts from the rows: ChuChu Rocket, KOF, Mr. Driller, Tetsuman,
  Sega GT and Nasubi no Heya leave TMU1 free (control 0000, reload and
  count all ones) and the reader used it for every stream; TMU2 is not
  free in any of them (control 0020). POD SpeedZone leaves neither free:
  all 272 streams ran without a timer, as they must have in Tests 102 and
  103.
- Nasubi no Heya (T14305M): about 5 frames a second, then a lock-up, with
  the CD music reader and with the normal reader (`43d9c8be4c02`) alike.
  Not the borrowed timer and not the CD music. The owner, 7 December,
  with Background loading Off and CD music Off: "arguably (somehow) even
  worse than before". So no reader's per-free check causes it. The owner:
  not a priority. Parked.
- The owner asked whether every test is needed. From here a round whose
  comparisons show the shared paths unchanged asks for three games (POD
  SpeedZone, PAL Toy Commander, one ordinary game), not seven; the full
  seven before a module becomes the one for normal use.

## CD music reader, the timer rule (Test 104): built and delivered 5 December, 1693ca28a8cd, 2026-12-05

Built from the written spec and delivered; **not yet run on a console**
([spec and As built](cdda-background-test-104.md),
[evidence](evidence/cdda-background-test-104/host-tests.txt)). The owner,
5 December: "Go ahead and build test 104 from spec". Baseline: the
delivered Test 103 reader (`f32be88a41f8`), K-UI `8e1161da2808`; both
unchanged. It is host/linked-qualified only.
- Delivered: `KUI-CD-Music-Reader-Test-104-04DEC2026-2138-CST-1693ca2.zip`
  (SHA-256 `d19e27f7...1c66`), module-only. `KUI/apps/games/retail-native-cdda.kui`
  is build `1693ca28a8cd`, 353,068 bytes, payload CRC32 `0BBC8915`;
  `CONTROL/` is Test 103's delivered file in its exact bytes; a blank
  report file of 100 slots. No K-UI, updater package, bank or user data.
- Three source commits, one behaviour change behind `TOY_WIRE_WHOSE`:
  `27ea3895` the rule, `6b64d005` the report (`TEST 104`, rows `CD T` and
  `CD TF`), `1693ca28` the rule's six words moved behind the stream's
  state. The third was not in the spec: the comparison with Test 103
  showed the first had changed the block-receiving code by shifting the
  state's fields, which the spec promises unchanged. `df32f521` adds
  checks only and changes no byte of the build.
- Preservation, measured: with the switch off the clean checkout of the
  delivered commit builds Test 103's delivered file byte for byte. With
  it on, both low readers, the VMU profile and the worker's resident copy
  are Test 103's in every byte, the stage's own code is Test 103's, and
  58 of the auxiliary's 77 functions are equal, the whole receiving path
  among them. The rest differ by the rule or by a 28-byte offset shown
  with a control build.
- Room: front page 2,600 bytes free (the rule is 1,484), kept block 8,
  stream's state 300, worker 1,600, private stack 1.61 times, report text
  181 places at its widest. The module is 224 bytes shorter than Test
  103's.
- Checks: the linked checks with both stack audits, VGA (64 profiles),
  package, the installed K-UI's admission, `check_gui_lines.py
  --installed-has 72ffad13`; the rule's model with every row of the
  spec's tables; the model with the rule beside the model without it over
  12 courses (equal counters, write logs differing only as the spec
  says); 113 of 113 wrong versions caught; the whole reader's test and
  the music's card test. One independent read before packaging found no
  fault in the code and 13 gaps in the tests, since closed.
- Read a console result against this entry's limits: the let-go paths
  have run on the computer's model only; a game cut between its own read
  and write of the timer start or priority register would be read as
  using the timer (it would show as a bar with first let-go reason 2 or
  5); in the whole reader's model the clock ends some armed waits because
  that model's clock moves only when read, and the report's count of
  clock-ended waits on a console should be 0.
- Console question: the seven regression games against Test 103 with
  Virtual VMU Off, Background loading On - New, CD music On, one report
  each while music plays; Nasubi no Heya with CD music On and Off if at
  hand. Hoped-for: all as Test 103, no timer barred or let go; the new
  rows then say which timer each game leaves free.

## CD music reader, the timer rule's written spec (Test 104): written 5 December, 2026-12-05

A written spec, nothing built or delivered for it
([spec](cdda-background-test-104.md)). The owner, 5 December: "Work on the
written spec now." Baseline: the delivered Test 103 reader (`f32be88a41f8`,
K-UI `8e1161da2808`), which is unchanged.
- Two source commits, one behaviour change. Commit 1, switch
  `TOY_WIRE_WHOSE`: between waits the borrowed timer holds what the game
  left in it (today the reader's own values, for the whole stream); the
  reader looks at the timer before every write and compares it with what
  it read back after its last one; a timer the game has touched is not
  written where the game wrote, is given up, and is not borrowed again
  until the next launch; the vector base is asked again at every look; a
  wait under a timer gets the game's clock behind it, at twice its length.
  Commit 2: `TEST 104` and two report rows (`CD T`, `CD TF`), which say
  for the first time whether the streams had a timer, which, whether one
  was given up and what it held, and what both spare timers looked like
  at the session's first stream.
- The rule's code goes into the front page Test 103 made (4,084 bytes
  free); its session memory takes 32 of the kept block's 36 free bytes.
- Found while writing: the register look sees a taken timer sooner than a
  clock, which stays as the last resort; the count must be read before
  the control, or a timer of the reader's own is now and then taken for
  the game's; a give-up has to outlast the stream, which forgets
  everything at its next start; today's report does not say whether the
  music's stream has a timer at all.
- Of Test 81's limits: 2 and the second half of 3 closed where the
  registers show the game's hand, 4 closed at every look, 8 closed by the
  rows; the first half of 3, 5 in part and 7 stay, with a start by the
  start bit alone under an armed wait (0.2% to 7% of the playing time in
  the regression games, if the music's stream has its timer).
- One module-only delivery: both commits, `CONTROL/` Test 103's file in
  its exact bytes. Console: the seven regression games against Test 103,
  and Nasubi no Heya with CD music On and Off if it is at hand.
- Not established: every size; anything on a console; the give-up paths
  anywhere but on the computer's model, since no game is known to touch a
  borrowed timer; how the console's timer registers read back (the rule
  compares with read-back pictures for that reason).

## CD music reader, the room round (Test 103): on the console 5 December, f32be88a41f8, 2026-12-05

Console, 5 December, the delivered file on the seven regression games (POD
SpeedZone and PAL Toy Commander twice each): the owner noticed nothing
different from Test 102. Nine reports, all build `f32be88a41f8`: no ring run
dry, no play refused or lost, no first error; the probe in the new page
passed at every launch. Blocks read again 0.18 to 0.49 a second outside Toy
Commander (Test 102: 0.18 to 0.66), 3.67 and 2.41 in Toy Commander (4.42,
3.07). K-UI's part of the launch: POD 7,634 ms first and 5,403 repeat (7,578,
5,334)
([reading](evidence/cdda-background-test-103/console-2026-12-05/rates.txt)).
`CONTROL/` not run. **Test 103 is the measured baseline for the next round
(the timer rule)**; a test module, not an accepted component. The entry as
delivered follows.

### As delivered, 4 December

Built from the written spec (entry below) and delivered as
`KUI-CD-Music-Reader-Test-103-04DEC2026-1704-CST-f32be88.zip`
(SHA-256 `fea853b935a7e7d38877b1f5ea9a62ea82bd060d1559d97864b652c3bf6dfb39`), module-only, manual copy, against K-UI
`8e1161da2808` ([record](cdda-background-test-103.md#as-built-4-december-2026),
[evidence](evidence/cdda-background-test-103/host-tests.txt)). The owner,
4 December: "Go ahead and build test 103 from the spec". Not run on a
console. A test module, not an accepted component; Test 102
(`b2d83178c68f`) stays the measured baseline until the console result.
- Two source commits, no change in what a game gets. `e7894ddff0e3`
  (SLIM): the worker's two virtual-VMU blocks are stand-ins of 20 and 96
  bytes. `f32be88a41f8` (PAGE): the worker's end, the map and the shared
  state lie one 4 KiB page lower, and the freed page is a front page of
  the auxiliary for code. The delivered file has both (353,292 bytes,
  CRC32 `5283B16D`); `CONTROL/` has the first only (349,100 bytes, CRC32
  `E20319B0`).
- Room, measured: the worker 224 bytes free in Test 102, 5,824 after SLIM,
  1,728 after PAGE; the front page 4,084; the auxiliary's main code 15 as
  before.
- With both switches off the source builds Test 102's delivered file byte
  for byte; with PAGE off, `CONTROL/`'s. SLIM leaves both low readers, the
  observing worker and the auxiliary equal to Test 102's in every byte.
  PAGE changes six words in each low reader, each lower by 0x1000, as the
  spec measured. Test 102's host counts are unchanged; the linked, VGA and
  package checks pass; the installed K-UI's admission checks admit both
  files.
- One form the spec did not expect, explained from its source line: two
  words of the worker are higher by 0x1000, both from one range check on
  the lease. Three departures from the spec's wording, none in what is
  built into a launch (the record lists them).
- New at every launch: twelve bytes of code in the front page are called
  once. A wrong answer stops on the stage's text page, `PHASE 0000000B`,
  `DETAIL 00000103`. Not yet seen on a console.
- One independent read of both commits against the spec before packaging:
  no fault that would fail on a console. It found the stand-ins' size check
  not compiled (fixed in a check-only commit, `b2bd73d2`; all three files
  rebuild byte for byte with it) and one effect the spec did not weigh: the
  low reader's interrupt-entry code moves to the other half of the
  instruction cache's index, which may move rates and nothing else.
- Older gaps met and left as they are: the suite's parts check as a make
  target (its test was run by hand on `CONTROL/`'s build and passes), the
  report's host test (expects TEST 95), the report tool's test, the quiet
  check's sub-builds.

Console test asked of the owner: the seven regression games with Test
102's options, reports saved, timing files for POD SpeedZone and Toy
Commander; `CONTROL/` only if something differs. Then: all seven as Test
102 makes Test 103 the baseline and the timer rule the next round.

## CD music reader, the room round's written spec (Test 103): written 4 December, 2026-12-04

A written spec, nothing built or delivered for it
([spec](cdda-background-test-103.md)). The owner, 4 December: "Go ahead
with the room round. Stop after writing the spec". Baseline: the delivered
Test 102 reader (`b2d83178c68f`, K-UI `8e1161da2808`), which is unchanged.
- Two source commits, no change in what a game gets. SLIM: the worker's two
  virtual-VMU blocks (4,160 and 1,452 bytes) become stand-ins of 20 and 96
  bytes. PAGE: the worker's end, the map and the shared state move down one
  4 KiB page, and the freed page becomes a front page of the auxiliary for
  code. One module-only delivery: the delivered file has both, `CONTROL/`
  the first only. Console: the seven regression games against Test 102.
- Three corrections to the design note, made in the note too. Each of the
  two small low readers changes in six numbers, each lower by 0x1000
  (measured in the delivered files and in the compiler's output); they
  cannot stay byte for byte as Tests 84 to 102 held them. The auxiliary
  does not move down: one page lower its EDC table, read through the cache,
  cannot be placed clear of the stream's block buffers and tables. One new
  start-up check: twelve bytes of code in the new page are called once a
  launch, and a wrong answer stops on the blue page with fault 11, code
  0x103.
- Cache lines, worked out and not measured: the map's records, which the
  low reader reads for every card block, leave the block buffers' lines for
  lines nothing else uses; the shared state comes onto the lines of the
  auxiliary's stack.
- Room expected, not built: worker 224 bytes free today, about 1,600 after
  both; the front page 4,084.

Not built: every size, the forms of the changed words in the worker and the
auxiliary, the fix-up tool on the wider span, and anything on a console.
Built and delivered the same day: the entry above.

## CD music reader, the sweep's first sitting on Test 102's file: read 4 December, 2026-12-04

A console result, nothing built or delivered for it
([record](cdda-background-test-102.md), its last section;
[files](evidence/cdda-background-test-102/console-2026-12-04-sweep)). Eleven
untried discs of the 82 launched on the delivered Test 102 reader
(`b2d83178c68f`, K-UI `8e1161da2808`).
- Four more play, by ear and by report, with no ring run dry: F1 World Grand
  Prix (US), F1 World Grand Prix II (PAL), Jah-Mong, Zusar Vasar. Eleven
  discs play now.
- Coaster Works (US) is silent: its report gives the reason Jet Coaster
  Dream 2 and Bangai-O have, no two stream ports left for the music. With
  regional copies not run, that cause covers seven discs of group A.
- Kitahe Photo Memories asked for no CD music where it was played; a screen
  fault there is open.
- Three demo discs fail: Dorimaga GD Vol 1 stops on the worker's page (code
  0x100, every other number zero: a patched exit of the game's or a refusal
  by the low reader, and this test build's page does not keep which);
  DreamOn Volume 4 and Dreamcast Generator restart the console. On this file
  a game that leaves to the console's menu restarts at once with no page
  (read in the delivered machine code), so a restart does not prove a crash.
- Panzer Front: black screen after the bootstrap. Spec Ops Omega Squad: a
  launch record only, nothing said.

**The same four with CD music Off, the same day** [console]: all four fail
as with CD music On, where an installed New reader takes the game. The
owner: "This probably isn't a CD music issue". Agreed. On Dorimaga and
DreamOn 4 the disc's menu comes up and the fault comes when a game is
started from it: discs of several programs, which a reader with a worker
stops at by design (the SDK's program loader is among the exits it patches;
a read aimed at the worker's memory is refused). About twenty of the 426 are
such discs by title. They and Panzer Front leave the CD music list; they are
a Games loading matter of their own, not planned. My first reading, that
Dorimaga stopped before its first controller poll, is withdrawn: the page's
zero frame rows say only that the worker had seen no controller transfer.

Still open: Spec Ops, Kitahe's screen fault, and whether the four run with
Background loading Off. Not console tests of anything new: Test 102's file
is unchanged and stays the baseline.

## CD music reader, where its next room comes from: design note, 2026-12-04

A design note, nothing built or delivered for it
([note](cdda-reader-room-note.md)). Measured in the delivered Test 102
reader (`b2d83178c68f`): worker 224 bytes free, auxiliary code 15, auxiliary
stack 132 above what its check asks, arena full. The worker still links two
blocks of the virtual VMU's memory, 4,160 and 1,452 bytes, which this reader
only zeroes and reads. The installed K-UI checks the lease's size only, so a
reader file alone can replace them with stand-ins and move the worker's end
down a page, which gives the auxiliary 4,096 bytes of code. Proposed as one
module-only round with no behaviour change, after the sweep is read and
before the timer and EDC rules. Not built; the cache lines of the moved
pages are a design gate. Corrected the same day by the written spec (the
entry above): the auxiliary gets the page in front and does not move, and
the low readers change in six numbers each.

## CD music, the plan toward every CDDA game: written 4 December, 2026-12-04

A plan, nothing built or run for it ([plan](cdda-coverage-plan.md),
[every disc by group](evidence/cdda-coverage-plan-2026-12-04/coverage.txt)).
Of the 426 discs with CD audio tracks in the owner's library, K-UI offers the
CD music reader to 82; seven play by ear and by report (Test 102). The other
344 are stopped by a check of the game's program before music is asked: the
exit check alone 39, the worker's placement 51, no controller hook 43, no
heap family or start-up call 148, no card-interrupt family 63. Host counts
over the corpus of 20 November, necessary and not sufficient. Order
proposed: the owner tries the untried discs of the 82 on Test 102's file; a
host study of the 133 (which needs the game programs uploaded again); then
one fix or one widening a round. The module for normal use and Virtual VMU On
follow the reach work. Supersedes the order of `cdda-normal-use-plan.md`; its
findings and the owner's decisions of 29 November stand.

## CD music reader, a data read ends the play that stands: delivered 4 December, b2d83178c68f, 2026-12-04

Delivered: `KUI-CD-Music-Reader-Test-102-04DEC2026-0954-CST-b2d8317.zip`, the CD
music reader only, for the installed K-UI `8e1161da2808`
([record](cdda-background-test-102.md),
[evidence](evidence/cdda-background-test-102/host-tests.txt)). One change
against Test 101, behind `TOY_CDDA_PICKUP`: a data read of the game's seen
while the drive plays ends the play, as STOP does, and the music returns with
the game's next PLAY. Test 84's KEEP (status 3 through a play's reads) is
compiled out with it. Every title on the CD music reader. With the switch off
the source builds Test 101's bytes; the auxiliary and the low residents are
Test 101's to the byte. Host and linked checks pass. Console, 4 December, POD
SpeedZone twice, ChuChu Rocket and PAL Toy Commander
([evidence](evidence/cdda-background-test-102/console-2026-12-04/rates.txt)):
no ring run dry in any session and no cut-out heard. POD: 0 in 306 s of music
(Test 101: 8 in 134 s), every play but the last ended by a read of the
game's, 3 PLAYs in the routine that had 3 before, the drive playing at the
save in a race: POD sends PLAY after its load. ChuChu Rocket: 2 plays ended by a read, 0 run dry
(1 before). Toy Commander as Test 101, with blocks read again at 4.42 a
second against 3.6 (not heard; one play of 3.4 minutes, to be seen again in
a longer one). The measured baseline for the CD music reader, with Test 101
(`25e890cc3fde`) its control; a test module, not an accepted component. Not
known: what a real console does at POD's loading screen by ear. Regression
set, 4 December, the same file
([rates](evidence/cdda-background-test-102/console-2026-12-04-regression/rates.txt)):
KOF, Mr. Driller, Tetsuman, Sega GT and a 9.3-minute Toy Commander play, no
ring run dry and nothing wrong heard; Toy Commander's blocks read again 3.07
a second there, so the 4.42 was that one session's. Toy Racer refused before
launch as in Test 93 (the K-UI's check of the game program, "terminal exits
not resolved" by the library table); shelved at the owner's word. Three older gaps met and
left as they are: the report's host test expects TEST 95, the quiet check's
sub-builds do not say RESERVE off, and the report tool's host test stops at
its slot rows.

## CD music reader, why POD SpeedZone's music breaks while it loads: studied 4 December, 2026-12-04

Read in the source and in the owner's console reports of Tests 84 to 101;
nothing was built or run for it ([study](cdda-read-during-play-study.md)).
POD sends PLAY three times a session and never PAUSE or STOP, and reads its
disc 596 times while a play stands. The reader kept the play going through
those reads (Test 84's KEEP), the game's reads have the card first, and the
music's 0.22 s in hand ran out: 6 to 9 rings run dry a session. ChuChu Rocket
does the same with 2 reads and one dry ring. A drive has one pickup: by this
project's own roadmap and by two emulators' models, read not run, a data read
ends the music. Proposed Test 102, one change: a data read during a play ends
the play. Built as Test 102 (above). Keeping the music through a load was
weighed and not chosen: it reverses "data first" and no console does it.

## CD music reader, a fixed wait behind every lost byte of the music's card stream: delivered 4 December, 25e890cc3fde, 2026-12-04

Delivered: `KUI-CD-Music-Reader-Test-101-04DEC2026-0631-CST-25e890c.zip`, the CD
music reader only, for the installed K-UI `8e1161da2808`
([record](cdda-background-test-101.md),
[evidence](evidence/cdda-background-test-101/host-tests.txt)). One change
against Test 100, behind `TOY_CDDA_WAIT`: the audio's card stream, where it
has its timer, waits 2,048 ticks (2.62 ms) behind every byte lost inside a
run instead of receiving on at once. Every title on the CD music reader; the
movie window's stream unchanged. With the switch off the source builds Test
100's bytes. Host and linked checks pass. Console, 4 December, PAL Toy
Commander and KOF Dream Match 1999: no ring run dry in 18.6 minutes of Toy
Commander's music (Test 100: 5.4 to 9.7 a minute) and none in KOF; no cut-out
heard. Blocks read again 3.6 a second in Toy Commander (7.4 to 7.8; the model
said 0.5: the rest is not identified and not heard) and 0.32 in KOF (9.9).
The measured baseline until Test 102's console result (above); a test
module, not an accepted component. Regression set, 4 December, the same
file: Mr. Driller,
ChuChu Rocket and POD SpeedZone as before Test 101 (Mr. Driller at the quiet
floor; ChuChu Rocket 1 ring run dry and POD 8, the ones these games had in
every earlier round, from their own disc reads during a play). Tetsuman and
Sega GT not run. It is Test 102's control. Two older gaps met and left as
they are: the report's host test expects TEST 95, and the quiet check's
sub-builds do not say RESERVE off.

## CD music reader, why the music's buffer runs dry: studied 4 December, 2026-12-04

Read in the source, in Test 100's reports and in the owner's PAL program, and
modelled on the host; nothing was built or run on a console
([study](cdda-dry-rings-study.md),
[evidence](evidence/cdda-dry-rings-study-2026-12-04/README.md)). The card stream
is given up and begun again 7.4 to 7.8 times a second, for blocks that lost
two bytes. After a restart the stream refills with nothing in hand and is
received on at once behind each lost byte, into the same burst of the game's
sound commands: restarts come in rows, and about four on end empty the
music's 224 ms. The model gives Mr. Driller's counts with no game load and,
with the game's command trains fitted to the re-reads alone, Test 100's other
counts. Proposed Test 101, one change: the audio's stream, where it has its
timer, waits 2.62 ms behind every lost byte inside a run (8 bytes of the
auxiliary's 23). Not built: Test 100 (`07c486869f56`) stays the measured
baseline.

## CD music reader, slots 62 and 63 reserved in Toy Commander's own table: delivered 3 December, 07c486869f56, 2026-12-03

Delivered: `KUI-CD-Music-Reader-Test-100-03DEC2026-2236-CST-07c4868.zip`, the CD
music reader only, build `07c486869f56`, manual copy, for K-UI `8e1161da2808`
([record](cdda-background-test-100.md)). One change against Test 99: at every
heartbeat the reader keeps slots 62 and 63 marked in use in the game's own
table, for the verified PAL V1.021 and US V1.022 programs only, so the game's
allocator passes them by. Host model, linked stack audit, and the linked rule
run over both of the owner's programs: pass. Console, 4 December, PAL: 0
channels taken (Test 99: 7), 1,188 s of music, no game sound missed; rings run
dry 9.7 a minute are the remaining fault. The measured baseline for the next
change; a test module, not an accepted component.

## CD music reader, why Toy Commander takes ports 62 and 63: studied 3 December, 2026-12-03

Read in the owner's PAL and US programs, not run
([study](cdda-toy-commander-port-study.md)). The game hands ports out from its
own table of 64 slots (flags at `0x8c0d9068`, the same in both programs) and
never reads the driver's playing bytes; a one-shot keeps its slot after its
sound ends and the game goes on writing that port's pitch, volume and pan each
frame. Test 99 (`a7625b8b30dc`) stays the measured baseline: 1,126 s of music,
7 takes of about 25 s. Proposed Test 100, one change: reserve slots 62 and 63
in the game's table, for those two programs only. Built as Test 100 (above).

## CD music reader, the reserve with the game's sounds respected: delivered 1 December, a7625b8b30dc, 2026-12-01

Delivered: `KUI-CD-Music-Reader-Test-99-01DEC2026-0950-CST-a7625b8.zip`, the CD
music reader only, build `a7625b8b30dc`, manual copy, for K-UI `8e1161da2808`
([record](cdda-background-test-99.md)). Test 98's marks kept through silences,
with its two faults mended (the game's play over a mark seen; its end left at
0 until the next prime). Test 97 stays the baseline in CONTROL/. Console test
pending. Not an accepted component.

## CD music reader, the music's channels reserved: delivered 1 December, 3ad66f7f623a, 2026-12-01

Delivered: `KUI-CD-Music-Reader-Test-98-01DEC2026-0807-CST-3ad66f7.zip`, the CD
music reader only, build `3ad66f7f623a`, manual copy, for K-UI `8e1161da2808`
([record](cdda-background-test-98.md); Tests 96 and 97 in
`cdda-background-test-96.md` and `-97.md`). Under `TOY_CDDA_RESERVE` AUDIO64's
ports 62/63 stay marked playing from the driver's first look on. Test 97
(`794746c77700`) is the measured baseline: its best run had 777.8 s of music,
but 6 takes held about 42 s each. On the console 1 December: a regression
(music for about half the long run, 12 takes, 103 registers put back); Test 97
stays the baseline. Not an accepted component.

## CD music reader, AUDIO64's pitch writes lend the music: delivered 30 November, 8b886f19c13e, 2026-11-30

Delivered: `KUI-CD-Music-Reader-Test-95-30NOV2026-1611-CST-8b886f1.zip`, the CD
music reader only, build `8b886f19c13e`, manual copy, for K-UI `8e1161da2808`
([record](cdda-background-test-95.md)). One change against Test 94's, behind
`TOY_CDDA_LEND=1`: under AUDIO64 the game's pitch writes to the idle channels
spend none of the play's starts over; two within about a second lend the music
until a quiet second. Console test pending. Not an accepted component.

## CD music reader, AUDIO64's channels taken back: on the console 30 November, b2748fb1cfe3, 2026-11-30

Delivered: `KUI-CD-Music-Reader-Test-94-30NOV2026-0620-CST-b2748fb.zip`, the CD
music reader `KUI/apps/games/retail-native-cdda.kui` only, build
`b2748fb1cfe3` (commit `b2748fb1`), a manual copy with no updater catalog
entry, for the installed K-UI `8e1161da2808` ([record](cdda-background-test-94.md)).
One change against Test 93's reader, behind `TOY_CDDA_RETURN=1`: under AUDIO64
a play whose channel the game took is lent, not ended, and gets channels 62/63
back once both ports' playing bytes have read 0 for a second; every AUDIO64
key-on is made as the driver's own (a key-off strobe with no loop bit, the
registers, the key-on). Report label TEST 94, with RT (returns and holds) in
RING's place. Designed by a study workflow, implemented, reviewed twice by
independent workflows (no finding blocking), host and linked checks on a clean
checkout with the owner's AUDIO64 images read in place; earlier recipes
byte-identical; MANATEE and NAMIHEI unchanged; the installed K-UI's admission
admits the module. The worker has 0 free bytes. Run on the console on 30
November 2026 ([record](cdda-background-test-94.md), Console result): the music
came back after 12 of 14 takes in a 21-minute Toy Commander session, but the
game's writes to the idle channels 62/63 restarted the ring about 76 times, and
the owner heard the music die until a pause and resume. Most likely those
restarts used up the play's eight starts over. Mr. Driller unchanged. Not an
accepted component.

## CD music reader under AUDIO64: on the console 29 November, 77d257cadb52, 2026-11-29

Delivered: `KUI-CD-Music-Reader-Test-93-29NOV2026-1541-CST-77d257c.zip`, the CD
music reader `KUI/apps/games/retail-native-cdda.kui` only, build
`77d257cadb52` (commit `77d257ca`), a manual copy with no updater catalog
entry, for the installed K-UI `8e1161da2808` ([record](cdda-background-test-93.md)).
One change against Test 92's reader, behind `TOY_CDDA_AUDIO64=1`: the output
also admits AUDIO64's 18 standalone builds (1.80 a to g, 1.90 b to h) and plays
on channels 62 and 63 from a ring at 0xD000..0xFFFF, keyed on again after the
driver's stops, clocked by TMU0 corrected, under Rule F1; the MIDI/DA hybrids
are refused (PROOF 2). Under MANATEE and NAMIHEI only Test 89's two read-only
timer reads (TB) come out. Report label TEST 93. Host and linked checks on a
clean checkout, with the owner's 24 AUDIO64-lineage images read in place;
earlier recipes byte-identical; the installed K-UI's admission admits the
module. The PAL Toy Commander takes this reader; the US one keeps its adapter.
Run on the console on 29 November 2026 ([record](cdda-background-test-93.md),
Console result): the PAL Toy Commander played its CD music under AUDIO64 (483 s
in a 17-minute session, no guard line lost, no stop of the driver's), but the
game took channel 62 for its own sounds seven times, and each time the music
stayed off until the next track; the ring also ran dry 15 times (short breaks).
Mr. Driller as Test 92. Shadowman made no CD play; Toy Racer was refused before
launch (SDK not recognized by the CD music reader). Not an accepted component.

## CD music reader, the standing-stream rule: on the console 29 November, cca6e3320613, 2026-11-29

Delivered: `KUI-CD-Music-Reader-Test-92-29NOV2026-1031-CST-cca6e33.zip`, the CD
music reader `KUI/apps/games/retail-native-cdda.kui` only, build
`cca6e3320613` (commit `cca6e332`), a manual copy with no updater catalog
entry, for the installed K-UI `8e1161da2808` ([record](cdda-background-test-92.md)).
One change against Test 91's reader, behind `TOY_WIRE_STAND=1`: a read-ahead
window's stream that has stood still for room for half a second is ended
(halt, CMD12, the SCI level, DMA channel and timer given back) and the
window keeps its verified sectors. Report label TEST 92, with the count SS.
Host and linked checks on a clean checkout; earlier recipes byte-identical;
the installed K-UI's admission admits the module. The auxiliary's spare code
room is used up. Run on the console on 29 November 2026 ([record](cdda-background-test-92.md),
Console result): nothing heard or measured changed (Mr. Driller 6.40% rebuilt,
0.17 to 0.18 re-reads a second, the control 6.38%; KOF, Tetsuman and ChuChu
Rocket as before; launch times as Test 91's), and the rule acted 0 to 2 times
a game. The control (Test 91's file) stopped once, on its first launch after
Virtual VMU was set Off in the same session (the low guard's page, code 100);
unexplained, not repeated. Not an accepted component.

## CD music from the menu, part 1: on the console 29 November, 8e1161da2808, 2026-11-29

Delivered: `KUI-CD-Music-Reader-Test-91-29NOV2026-0245-CST-8e1161d.zip`, K-UI
build `8e1161da2808` (commit `8e1161da`) and the CD music reader
`KUI/apps/games/retail-native-cdda.kui`, build `8e1161da2808`, a manual copy
with no updater catalog entry ([record](cdda-background-test-91.md)). At the
owner's word of 29 November: CD music On with Background loading New (X) and
Virtual VMU Off starts the CD music reader; Toy Commander and MDK2 keep their
exact adapters; Virtual VMU On, discs CD music cannot use and the reader's own
check are refused with the setting that starts the game. The reader is Test
89's, labelled TEST 91, on Test 90's stage with Main's VGA fix. The owner's
`retail-native-dual.kui` stays for CD music Off. The K-UI carries Main
`31279870` and the Windows CE line `3f757bc2`, and links Main's Standard
binding `vga-standard.h`.

Built with the release script; of 270 K-UI objects against `aaaba0ea3640`
263 are identical, 2 differ in the build ID, and `games_retail.o`,
`native_vmu_standard.o` (Main), `problem_report.o`, `shell.o` and
`shell_draw.o` differ. Host checks only: the route on FAT32 and exFAT on the
packaged reader (0x801 stages what CD music Off stages), the options, both
lines' suites, the owner's modules admitted in their roles, two review
workflows with every finding checked and 59 mutations.

Run on the console on 29 November 2026 ([record](cdda-background-test-91.md),
Console result): every CD music launch took the CD music reader at its own
path and played (Mr. Driller, KOF Dream Match 1999, Tetsuman Menkyokaiden);
the card's repairs are back at Test 89's (Mr. Driller 6.4% rebuilt, 0.17 to
0.18 re-reads a second, the same with Test 89's own file in the same
session); the repeat launch reused its proof (6.71 s to 5.34 s); the
Diagnostics lines and the Virtual VMU refusal showed as built; Toy Commander
kept its adapter, with the adapter's known slow movies and gameplay. Not an
accepted component: the reader is a test module (report kept) until 95.

## Large programs K-UI cannot check are refused: console test pending, aaaba0ea3640, 2026-11-27

Delivered: `KUI-Background-Large-Games-27NOV2026-0918-CST-aaaba0e.zip`, GUI build `aaaba0ea3640` (commit `aaaba0ea`), GUI only
([record](background-launch-checks.md)). It is `53a33ec708ab` with two
launcher changes the owner asked for on 27 November: a large program K-UI
cannot hold, and so cannot check, is no longer started with the Background
reader on (refused as "too large for the Background reader yet", with the
setting that starts it), and a refused launch's reason is logged again
after the launch timing, where it can be read.

Built with the release script; of 888 objects `games_retail.o` and
`main-runtime.o` differ from `53a33ec708ab`. No reader module changed and no
reader input. Host checks only: the launcher suites, 8 mutations, and the
production preflight on the 426 originals against `53a33ec708ab` launch by
launch: with the console's startup memory only Evil Dead - Hail to the
King, Incoming and NBA Hoopz answer differently (refused instead of started
unchecked); with little memory free also Mortal Kombat Gold, Mat Hoffman's
Pro BMX, Aero Dancing i, L.O.L., Expendable and Millennium Soldier.

Not accepted by this delivery: nothing of it has run on a console. The
large games themselves are deferred by the owner ("We can come back to the
big games later"); they start with Background loading Off.

## A program too large for K-UI to hold: console-confirmed for Plasma Sword, 53a33ec708ab, 2026-11-27

Console result of `53a33ec708ab`, 27 November 2026 (the owner's saved
diagnostics log, which names the build): Plasma Sword with Background
loading on is refused by the large-program check, with the setting, and
does not reach the reader's stop screen. The one read in pieces took 12.3 s.
Tokyo Xtreme Racer and ChuChu Rocket were not reported under this build.


Delivered: `KUI-Background-Large-Programs-27NOV2026-0252-CST-53a33ec.zip`, GUI build `53a33ec708ab` (commit `53a33ec7`), GUI only
([record](background-launch-checks.md)). It is `d41a04f40f23` with one
launcher change and its review corrections: a program K-UI cannot hold in
memory is searched, while it is read once for its CRC, for the code the
Background reader's SDK check needs, and the launch is refused where that
code is absent (Plasma Sword, Star Gladiator 2 and, when it cannot be held,
Shenmue, of the 426 programs).

Console result of `d41a04f40f23`, 27 November 2026 (one photograph, no log):

- Tokyo Xtreme Racer boots with Background loading on. First console result
  for the pool rule; the route (the reader-only module, Virtual VMU Off) is
  inferred, and only the boot was reported. That module records no survey.
- Plasma Sword still ended on the reader's stop screen. K-UI could not hold
  its 9.07 MiB program (it has under 8 MiB free on the console), gave no
  answer and started the module. The host checks of `d41a04f40f23` had no
  memory limit and reported a refusal the console does not give.

Built with the release script; of 888 objects only `games_retail.o` differs
from `d41a04f40f23` and from a build of Main. No reader module changed and no
reader input. Host checks only: unit and launcher tests with the allocation
refused, the production preflight on the 426 originals under the console's
two logged memory limits, 45 mutations, an independent review.

Not accepted by this delivery, and not changed by it:

- A large program that has the reader's code still gets no answer and is
  started unchecked (6 to 16 of the 426, among them Evil Dead, Incoming and
  NBA Hoopz). With Virtual VMU Off the reader runs its own check; by the
  host check it refuses all of them.
- With Virtual VMU On every launch without K-UI's answer stops in the reader
  at storage start, for want of a prepared card. By reading and a host run
  of the stage's admission; not seen on a console. Whether K-UI should
  refuse these launches is the owner's decision.
- A program K-UI cannot hold never gets the reader-only module.

## Two checks before a Background launch: on the console 27 November (one of two confirmed), d41a04f40f23, 2026-11-26

Delivered: `KUI-Background-Launch-Checks-26NOV2026-2356-CST-d41a04f.zip`, GUI build `d41a04f40f23` (commit `d41a04f4`), GUI only
([record](background-launch-checks.md)). Its source is Main `3f757bc2` (the
3.0 RC1 source; no K-UI source changed on Main since the RC1 build commit
`93f13e84`) with four launcher commits. Two are the changes the owner's
handoff of 26 November decided:

- the combined Background module is not offered where its lease would take
  more than a quarter of the game's SDK pool (Tokyo Xtreme Racer and eight
  other programs of the 426);
- a Background launch whose executable K-UI's own SDK check does not
  recognize is refused before the launch, with the setting that starts the
  game (Plasma Sword and 60 others; under Legacy (Y) 243 more, which New (X)
  runs with the reader-only module as before).

Two are corrections from an independent review: every refusal names one
whole setting that starts the game, and a combined module is seeded only
with the image's own saved mapping, so that neither check can be passed by
through another game's record.

Built with the release script; of 888 objects only `games_retail.o` differs
from a build of Main. No reader module changed and no reader input: the
distribution fingerprint is unchanged. Host checks only. Until the owner
reports, `64ae07435de5` stays the reference for the regular games on the
test card, and the 3.0 RC1 K-UI `93f13e84d989` for everything this K-UI
shares with it.

Not accepted by this delivery: Tokyo Xtreme Racer through the reader-only
New module (untested), the Standard reader's virtual card for the nine
small-pool programs (unchanged, not examined, untested), and the cost of
the first checked launch of each image with Virtual VMU On (not measured).

## One K-UI for both threads: on the owner's test card since 22 November, 64ae07435de5, 2026-11-21

Delivered: `KUI-One-KUI-Both-Threads-21NOV2026-2308-CST-64ae074.zip`, GUI build `64ae07435de5` (commit `64ae0743`), GUI only
([record](one-kui-both-threads.md)). Its source merges Main `4441e92c`, the
Windows CE line to `b7c92e0c` (the source of `1c71ba3afa17`, then CD music
round 2 and Virtua Cop 2's bootstrap-2 repair) and the regular games' line
(the owner's Test 83 GUI line `4d4dcff77494` and reader line
`1d80f771f081`, Tests 83 and 84 behind their switches).

It is built as `1c71ba3afa17` is (that recipe rebuilds the owner's file byte
for byte): the owner's Standard binding `9e3295bcfaec`, the Smash bundle
`cc81e63ca4d2` (identical to the owner's), launch timing, nightly off. It
is not built as `4d4dcff77494` was (owner-source README: nightly
`build_gui` with `KUI_GITHUB_NIGHTLY=1`, the default preserved Standard
manifest, no bundle). Native routes decide as `4d4dcff77494` (160-slot
Background map, standalone New for overlapping SDK pools, cached
mappings); Windows CE routes decide as `1c71ba3afa17`, with one text
changed: a CE map-full refusal uses the regular line's wording. Every
delivered module of both lines rebuilds byte-identical from `64ae0743`.

State of the regular games' line: the owner's reader `1d80f771f081`
(`313ac3bd...5f1c`) with the GUI line `4d4dcff77494` ran on the console in
Test 83 (20 Nov 2026), a test configuration, not accepted components
([Test 83](toy-wire-stream-test-83.md)). Test 84's module `4abc63b0cc58`
(`597d8eac...`) ran on 21 Nov under `1c71ba3afa17`, whose 64-slot map
refused three games ([Test 84](cdda-background-test-84.md)). Its re-run
under this K-UI came on 22 November and the controls on 26 November (the
same document, Console result): the owner's logs name `64ae07435de5`, the
160-slot map admits Bangai-O, MDK2 and Omikron, and the launches decide as
recorded there. Test 85's module `b9cff7086258` (the CD music heard) ran
on the console on 27 November 2026: POD SpeedZone played its music, ChuChu
Rocket and KOF Dream Match 1999 stayed silent for want of a place for the
ring in sound memory ([Test 85](cdda-background-test-85.md), Console
result). Test 86's module `0af5d9ce889c` (the ring as ADPCM in the sound
driver's own spare memory) ran the same day: ChuChu Rocket played its
music, KOF Dream Match 1999 played it in pieces, its ring running dry
twice a second ([Test 86](cdda-background-test-86.md), Console result).
Test 87's module `a54a75c8645b` (the sound driver's count as the ring's
clock, the whole soft window for a sound output, a cheaper way of the
frames into the ring) ran that evening in all three games: KOF played its
music steadily, 146 s with no ring begun again; ChuChu Rocket played 26
minutes, a piece of over seven among them, with three short breaks beside
the game's own reads; POD SpeedZone broke six times in 102 s, reading
through its race ([Test 87](cdda-background-test-87.md), Console result).
Test 88's module `9e105c4e8d25` (the output given to every MANATEE build:
four families by their version bytes and running mark, after each of the
corpus's 27 builds was read and run on an ARM7 model) ran on the console
the same night in six games: two builds new to it played their music with
no ring begun again, MANATEE 2.02.02 (Mr. Driller, 135 s) and 1.01.40
(Tetsuman Menkyokaiden, 36 s); KOF Dream Match 1999 played as under Test
87; Bangai-O was silent with its reason, as built; Nasubi no Heya ran
slowly, by the owner's account, with 1.5 s of music and nothing counted
against the output, its cause open; Maken X asked for no CD music and a
Pro Yakyu disc left no launch record. No build of MANATEE 1 before
1.01.37 and no NAMIHEI build has run ([Test 88](cdda-background-test-88.md),
Console result). Test 89's module `d4d5871818df` (the drive on the sound
chip's clock and held, a second at most, while its ring primes; the
planes' pans from the game's mixers where it pans the two inputs apart;
the stream's reasons, the run's least lead and the chip's timers B and C
in the report, read only) ran on the console on 28 November 2026 in eight
games: every MANATEE game played as under Test 88, the planes with the
pans KOF Dream Match 1999 and Tetsuman Menkyokaiden set; Jet Coaster Dream
2 was silent with Bangai-O's reason; Quake III Arena's PAL disc restarted
the console, its loader's program overwriting the Background reader, a
known limit of that game on Background ([Test 89](cdda-background-test-89.md),
Console result). Test 90's module `43d9c8be4c02` (Test 89's with the sound
chip's three timers measured in the report, read only, and Main's
automatic VGA fix merged in its stage) ran on the console on 28 November
2026 in four games: no timer of the chip reads back as a count from the
processor's side, so AUDIO64's clock is TMU0 corrected; the music as under
Test 89; the card's blocks rebuilt from their CRC about twice Test 89's,
attributed on 29 November to the study's own late reads of the chip (the
owner: composite cables; on the host, the only run-time difference for
three of the games), to be confirmed by the next round's control launch;
a VMU pushed in at a game's start-up screen stopped the
launch, most likely at a check the installed New reader shares, not yet
witnessed ([Test 90](cdda-background-test-90.md), Console result). None
of the six
is an accepted component: each is a
test module in the New reader's place, with the virtual VMU off. What is
left of CD music in regular games is laid out in
`universal-loader-roadmap.md` (CD music in regular games: what is left).
The host study of 29 November found that step 5 is not a move of the
player into the reader that ships. The installed `f8807cb16561` worker
has 384 bytes free beside the virtual VMU, against about 11 KB of music,
and the music's card path is the Toy stream reader's. Its proposal is a
CD music reader of its own, with `f8807cb16561` unchanged
(`cdda-normal-use-plan.md`); the owner chose it on 29 November, and Test
91 delivered it that day (above, `8e1161da2808`) and ran it on the console:
the route works and the card's repairs are back at Test 89's. The owner has reported no Windows CE or Smash Pack run
under it; for those `1c71ba3afa17` and the 3.0 RC1 K-UI `93f13e84d989`
remain the references.

## Repository GUI with the installed WinCE routes: console test pending, 069d612cadea, 2026-11-17

The owner's GUI `00d8ed67d9ad` was built from source in no repository. Its
Windows CE routes are now in this repository ([routing record](wince-gui-routing.md)):
the generic `ce-boot.kui` with its map record, Armada's legacy `ce-probe.kui`
and the all-on route with its dedicated card. Built as `00d8ed67d9ad` is,
3,408 of 3,412 functions are byte-identical to it.

Delivered: `KUI-WinCE-GUI-Routes-16NOV2026-1928-CST-069d612.zip`, GUI build
`069d612cadea`, GUI only. It binds the owner's Standard module
`retail-boot.kui` `9e3295bcfaec`, as `00d8ed67d9ad` does. `00d8ed67d9ad`
remains the reference until the owner reports the package's four tests.

## WinCE CD music for Bust-A-Move 4's group: Puzzle Bobble 4 and Virtua Cop 2 (JPN) console-tested, 9e89e778370f, 1ac7e667c0d3 and 949be40865cf, 2026-11-22

**Result (21 Nov 2026, [record](wince-cdda-bam4-group-test.md#result-21-nov-2026)):**
- **Puzzle Bobble 4:** works with CD music On.
- **Virtua Cop 2 (JPN):** stopped in bootstrap 2 with BOOTSTRAP ALTERED
  STREAM SOURCE MAP.
  - Cause: its IP.BIN runs Sega's play-history recorder with its stack at
    the stream map's end.
  - Fix: test build `1ac7e667c0d3` (source `e8b3f744` and `1ac7e667`)
    reinstalls the map and work pages after that bootstrap, for that
    IP.BIN only.
  - A stage copy that fails its proof stops on BOOTSTRAP 2 SCRATCH COPY
    REFUSED.
  - Every other module is byte-identical. Virtua Cop 2's, with the switch
    off, rebuilds as `9e89e778370f`.
  - Delivered: `KUI-WinCE-CD-Music-Virtua-Cop-2-Fix-21NOV2026-2154-CST-1ac7e66.zip`.
  - Console result (21 Nov 2026): the repair works. Windows CE starts and
    the game passes its memory-card check. The reader then stops on GD
    function 6, a stream piece into video memory, which only the generic
    module takes (`KUI_CE_VRAM_DMA`).
  - Test build `949be40865cf` (source `0414c2d0` and `949be408`; review
    follow-up `1ac6f424`, no module change): Virtua Cop 2's CD music reader
    takes those pieces, with the Armada all-on reader's 1 KiB stack for room.
    - Every other module is byte-identical.
    - The GUI sources of K-UI `1c71ba3afa17` and `64ae07435de5` admit it
      with the owner's kernel.
    - Delivered:
      `KUI-WinCE-CD-Music-Virtua-Cop-2-Video-Memory-22NOV2026-0004-CST-949be40.zip`,
      with the previous module and a layout-only control under
      `IF-NEEDED/`.
    - Console result (22 Nov 2026): Virtua Cop 2 ran perfectly with CD
      music On (owner). Accepted: `ce-cdda-6c09543a5680.kui`
      `949be40865cf`, payload CRC `C1FEC7A6`
      ([result](wince-cdda-bam4-group-test.md#console-result-of-949be40865cf-22-nov-2026)).
- **Not tested:** the other five games.

CD music On for seven more WinCE kernels that carry Bust-A-Move 4's sound
system unchanged ([record](wince-cdda-bam4-group-test.md)):
- Puzzle Bobble 4;
- Virtua Cop 2 (JPN);
- Caesars Palace 2000 (US and PAL);
- Get!! Colonies;
- Marionette Company 2;
- Hello Kitty: Magical Block.

The method is round 1's. Each kernel's record is derived from the kernel
itself (`tools/wince_cdda_bam4_kernels.py`). Each module carries a
`KUICDK01` record of sound profile 2, which GUI `1c71ba3afa17` already admits
(source `9e89e778`).

Rebuilt from that tree, all byte-identical:
- the five accepted CD music modules (`1ba2fa7e7040`);
- the ten other round-1 modules (`1c71ba3afa17`);
- Ducati's test module (`d7fd810eb837`);
- the GUI `1c71ba3afa17`.

Super Runabout is excluded. It plays its sound through `MANATEE.DRV`
without DirectSound.

Delivered: `KUI-WinCE-CD-Music-BAM4-Group-21NOV2026-2037-CST-9e89e77.zip`,
the seven modules only.

## WinCE CD music: Ducati World's repeat count, console-tested, d7fd810eb837, 2026-11-21

**Result (21 Nov 2026, [record](wince-cdda-ducati-repeat-test.md#result-21-nov-2026)):**
- The first race plays its CD track: the PLAY was accepted and started
  once, with no refusal, recovery or fault.
- The owner found the music itself a ten-second loop, judged it the game's
  own, and asked not to pursue it.
- A second race, which is expected to stay silent, was not reported. The
  player rebind it would need is not pursued for now.


Ducati World asks for 1,000 repeats of its race track. The stream model
refused any count above 15, so the game was silent in round 1. Source
`d7fd810e` saturates such a count to 15 (endless), only in Ducati World's
module ([record](wince-cdda-ducati-repeat-test.md)). Rebuilt from that tree:
- the five accepted CD music modules are byte-identical to `1ba2fa7e7040`;
- the ten other round-1 modules are byte-identical to `1c71ba3afa17`;
- Ducati's module with the switch off is byte-identical to `1c71ba3afa17`.

Known limit: the player binds one process per console session, and Ducati
runs each race in a new process, so only the first race can play.

Delivered: `KUI-WinCE-Ducati-Music-Test-21NOV2026-1929-CST-d7fd810.zip`, with:
- Ducati's module `d7fd810eb837` (payload CRC `3FB89B1C`);
- the everyday candidate `ce-boot.kui` `91b0540103f0`, in place of the
  read-ahead test build still on the owner's card;
- round 1's module in `IF-NEEDED/`.

The GUI stays `1c71ba3afa17`.

## WinCE CD music for World Party's group: console result, 1c71ba3afa17, 2026-11-21

**Result (21 Nov 2026,
[record](wince-cdda-wwp-group-test.md#result-21-nov-2026)):**
- Railroad Tycoon II plays.
- 4x4 Evolution's menus play the game's own WAV files, and its race music is
  not yet observed.
- Ducati World was silent: the model refused its repeat count of 1,000
  ([test](wince-cdda-ducati-repeat-test.md)).
- With CD music Off, 4x4 Evolution crashed after its intro was skipped, on
  the read-ahead test build `1a5f46776c0c` still installed as `ce-boot.kui`.
  On the candidate `91b0540103f0` it runs, with CD music Off and On.
- 4x4's occasional video lag is the same with CD music Off, so it is the
  reader's, not CD music's.
- Ducati World plays its first race with `d7fd810eb837`.

CD music On for eleven more WinCE kernels that carry World Party's sound
system unchanged ([record](wince-cdda-wwp-group-test.md)): Ducati World,
Championship Surfer, The Next Tetris Online, Railroad Tycoon II, 4x4
Evolution, Starlancer, Hidden and Dangerous (US, PAL), Atari Anniversary,
Hoyle Casino and Who Wants to Beat Up a Millionaire. Each kernel has its own
module `ce-cdda-<first 12 hex digits of its SHA-256>.kui`, built from the
accepted recipe with that kernel's derived record (source `2f19afa2`), and the
GUI admits such a module by its `KUICDK01` record (source `1c71ba3a`). The five
accepted CD music modules rebuild byte-identical to `1ba2fa7e7040`.

Delivered: `KUI-WinCE-CD-Music-World-Party-Group-21NOV2026-1550-CST-1c71ba3.zip`,
the GUI `1c71ba3afa17` (Main `4441e92c` with the route, the owner's Standard
binding `9e3295bcfaec`, the Smash bundle, launch timing) and the eleven
modules; the reference GUI `00d8ed67d9ad` in `IF-NEEDED/`. Until the owner's
report, the CD music set `1ba2fa7e7040` and the GUI `00d8ed67d9ad` stay the
references.

## WinCE CD music set accepted: 1ba2fa7e7040, 2026-11-21

**Accepted (21 Nov 2026, owner):** smooth gameplay with CD music On in Armada
and in the other CD music games; Armada's music no longer plainly repeats (one
abrupt switch back to the first song was the game's own PLAY command; the GD
service keeps no play state). The measured Armada run: worker time 1.8% of
play (9.6% before), 10 worker steps of 8 ms or more in 244 s (236 in 105 s
before), the busiest second as with the music silent, and the music's fresh
PCM never below 566 ms ([result](wince-cdda-chain-test.md#measured-run-21-nov-2026)).
The five modules on the card (`830BD7EA`, `23A93E11`, `0074D23C`, `F219336E`,
`8C21F910`) replace `7b216f2e1136` as the accepted CD music modules. The
makefiles now build them by default; the previous set rebuilds byte-identical
with `KUI_CE_SLOW_WINDOW=64 KUI_CE_SLOW_ADAPT=0 KUI_CE_CDDA_EMERGENCY_PIO=0
KUI_CE_CDDA_CHAIN=0` ([the pin](wince-cdda-chain-test.md#the-pin)).


On top of the worker fix below (smooth gameplay, but Armada's music
repeated): the music's card stream restarts where it stops
([record](wince-cdda-chain-test.md)). Source `1ba2fa7e` adds
`KUI_CE_CDDA_CHAIN` (controller only): a restart's token search goes on for up
to eight more slices inside the interrupt or GD call that needs it, and a fast
overrun is refetched by DMA at 6.25 MHz while the reader's slow window is
armed. Default 0: the five CD music modules rebuild byte-identical to
`7b216f2e1136`, and with the emergency switch alone to `06341c5a3681`. Test
build `1ba2fa7e7040` (adaptive window, emergency and chain): payload CRCs
`830BD7EA`, `23A93E11`, `0074D23C`, `F219336E`, `8C21F910`, and the Armada
gameplay timing `A2F1FE09`. Delivered as
`KUI-WinCE-CD-Music-Chain-Fix-21NOV2026-1415-CST-1ba2fa7.zip` (SHA256
`b932e05403cd410446097d1d2b9c6311e1302fd541c9712d547bde164f8ec134`) with the
`52a946122537` set in `IF-NEEDED/`. Gates pass; stack worst cases unchanged.

## WinCE CD music worker fix: console-tested, music repeats in Armada, 06341c5a3681, 2026-11-21

**Result (21 Nov 2026):** Armada: smooth gameplay, but its music repeated;
Worms: fine. No model underrun (GAPS 0): CE mixes 155 ms ahead of the play
cursor, and without the worker's programmed receptions the music's DMA chain
stopped at each restart inside an interrupt or GD call until the worker's next
visit ([result](wince-cdda-emergency-pio-test.md#result-21-nov-2026)).


The fix for the CD music On gameplay lag ([record](wince-cdda-emergency-pio-test.md)).
Source `06341c5a` adds `KUI_CE_CDDA_EMERGENCY_PIO` (Makefile.armada-stream,
Makefile.armada-vmu-a2; controller only): the music worker receives by
programmed transfers only while the music plays with at most half a second of
fresh PCM (until one second), not whenever it is urgent; DMA otherwise,
prefill included. Default 0: the five CD music modules rebuild byte-identical
to `7b216f2e1136`, the adaptive set to `52a946122537`. Test build
`06341c5a3681`: the five with the adaptive window and the change (payload
CRCs `91A2A1AE`, `69175F62`, `D841F413`, `D87C83F5`, `EE540C64`), and the
Armada gameplay timing with the change (`C9D6F9C6`). Delivered as
`KUI-WinCE-CD-Music-Worker-Fix-21NOV2026-1345-CST-06341c5.zip` (SHA256
`c80bb79a35fe104ae401b768b075ffd2900c6af26de6c864f2c82f85e04ec9f9`) with the
card's `52a946122537` set in `IF-NEEDED/`. Gates pass; stack worst cases
unchanged. `52a946122537` stays the card's set until the owner reports.

## Armada CD music On gameplay timing: console-tested, cause found, 32b3bbb33e39, 2026-11-21

**Result (21 Nov 2026):** run 1 (music) lagged; run 2 (the music never
queued) had no lag. K-UI took 15% of gameplay with the music, 2% without; the
worker 10.1 s of 105 s, 236 of its 1,437 steps 8 ms or longer (239 ended
urgent), the longest 173 ms; 8,530 of the music's 27,371 card blocks were
programmed receptions. The game read the same 7,212 sectors in both runs, for
the same time. The cause is the worker's programmed receptions while the music
is urgent ([result](wince-cdda-play-timing-test.md#result-21-nov-2026)).


A measurement of where CD music On costs Armada's gameplay, not a fix
([record](wince-cdda-play-timing-test.md)). Source `32b3bbb3` adds
`KUI_ARMADA_CE_PLAY_TIMING` to Makefile.armada-stream. With the default (0)
the five CD music modules rebuild byte-identical to `7b216f2e1136`, and the
movie timing build to its earlier bytes. Two modules of build `32b3bbb33e39`
on the movie timing reader (fixed 64-reception window, low reader
byte-identical): run 1 with the music (payload CRC `9E73BA00`), run 2 the same
with the music never queued (`E9655CBD`). Their six report rows cover the
window after the intro movie: K-UI's time with the music worker's, the game's
64 KiB reads with and without music grants while they ran, the transport's
counts and the worker's steps. Delivered as
`KUI-Armada-CD-Music-Play-Timing-21NOV2026-1304-CST-32b3bbb.zip` (SHA256
`69efd1fee70345c96cb31fbde2eec809d67b5cf2a92d0fd42f510eca0de9065b`) with the
card's `52a946122537` module in `IF-NEEDED/`. Route: Armada (US), CD music On,
Virtual VMU Off. Gates: the stream excerpt, layout and relaxed-call checks;
stack worst case 656 of 2,000 bytes. Host: `test-armada-ce-play-timing`.

## WinCE CD music readers, adaptive slow window: console-tested, not at parity, 52a946122537, 2026-11-21

**Result (21 Nov 2026, owner):** with CD music On, Armada's intro keeps a tiny
lag and its gameplay lag returns (VMU On: intro lag gone, the same minor
gameplay lag); Bust-A-Move 4 okay, maybe a tiny lag; both Worms games a tiny
gameplay lag, movies fine. Gameplay is a tiny bit worse with CD music On than
Off, so CD music On stays opt-in. The owner then reported that the whole set
ran (they copy each ZIP's whole `KUI` folder) and plays about the same as the
installed `7b216f2e1136` set, with the movies fixed ([result](wince-cdda-adaptive-test.md#result-21-nov-2026)).


The generic module's adaptive slow window (16 receptions doubling to 64,
console-run with CD music Off) in the five CD music modules: `ce-cdda-armada`,
`-bam4`, `-worms`, `-wwp` and `ce-armada-all-on` ([record](wince-cdda-adaptive-test.md)).
Source `52a94612` adds the switches to Makefile.armada-stream and
Makefile.armada-vmu-a2; the defaults rebuild all five accepted modules
byte-identical to `7b216f2e1136`. Test build `52a946122537` (`KUI_CE_SLOW_WINDOW=16
KUI_CE_SLOW_ADAPT=2`), delivered as
`KUI-WinCE-CD-Music-Adaptive-Test-21NOV2026-0852-CST-52a9461.zip` (SHA256
`79b257caf083395542c66362a454736cde01c1c0f50c6eec8da1a94eba24b4ee`) with the
installed five in `IF-NEEDED/`. Gates: the four readers end exactly at their
`0x8c00d800` limit and the combined one at `0x8c00d7e0`; regions unchanged
(`0xf60`, `0x760`); stack worst cases 512 to 516 of 2,000 and 504 of 976; the
stream excerpt, layout and relaxed-call checks pass for each. Host:
`test-ce-cdda-reader`, 50,229 checks in each configuration. `7b216f2e1136`
remains accepted until the owner reports CD music On for these games.

## WinCE RAM pool and read-ahead: console-tested, read-ahead not adopted, two builds of 1a5f46776c0c, 2026-11-21

**Test 2 result (21 Nov 2026):** against the candidate `91b0540103f0`, Maximum
Pool the same, RE2 the same, Super Producers about the same (owner); the
owner ended the test there. The rings show read-ahead's condition met in
those streams (Super Producers 98% exactly sequential), so it either ran
without a visible gain or did not run; no measurement build carries it.
Read-ahead is not adopted and stays off by default; the pool stays for CD
music and the VMU; `91b0540103f0` remains the everyday candidate
([result](wince-pool-readahead-test.md#result-of-test-2-21-nov-2026)).

**Test 1 result (21 Nov 2026):** seven launches on seven kernels (two CE 2,
five CE 3, one of them outside the 19 surveyed), each played until the owner
ended it, no failed request, no refused command. The pool was reserved on
all seven; each running kernel kept the lowered RAM end, and the pool's 16
pages stayed untouched where CE had used them without the pool. The streamed
reads match the adaptive session's ([result](wince-pool-readahead-test.md#result-of-test-1-21-nov-2026),
[evidence](evidence/wince-pool-session-2026-11-21.json)).


Two behaviour changes to the generic `ce-boot.kui`, off by default, each with
its own test build ([tests](wince-pool-readahead-test.md),
[design](wince-unified-runtime.md)):

- **Universal RAM pool** (`c6745ab2`, Makefile.dc `KUI_CE_POOL_KIB`): the stage
  finds CE's ROM header by its structure and lowers its RAM end by the pool
  before NK runs; the relay proves the pool and the patched word survived
  bootstrap 2. Test build `1a5f46776c0c`: the adaptive timing probe with a
  64 KiB pool, unused (`KUI_WCE_PROBE=2 KUI_CE_SLOW_WINDOW=16
  KUI_CE_SLOW_ADAPT=2 KUI_CE_POOL_KIB=64`), 93,816 bytes, payload CRC
  `FCE53735`, SHA-256 `ac6600b1ca16e046efc365b6719b85e86cee9d0157b7c8edba2c8aaaed95e446`. Delivered:
  `KUI-WinCE-Pool-Timing-Test-21NOV2026-0006-CST-1a5f467.zip` (SHA256 `0099aa561f62f04be3176eec5b0efe64726a9b08d1453a0f828a31e5c28b1ce4`), with a blank 64-slot
  `KUI/WCEDATA/WCEDATA.BIN` (file id `bcd16a2e664c9574b66cfcc07c0e384c`), both restore modules
  in `IF-NEEDED/` and the PC tools.
- **Read-ahead** (`1a5f4677`, `KUI_CE_READAHEAD`): after two sequential reads
  the background reader streams on into the pool while no request is active;
  the next read takes it from there. Test build `1a5f46776c0c`: the candidate
  `91b0540103f0`'s reader with the pool and read-ahead (`KUI_CE_SLOW_WINDOW=16
  KUI_CE_SLOW_ADAPT=2 KUI_CE_POOL_KIB=64 KUI_CE_READAHEAD=1`), 86,884
  bytes, payload CRC `2C8248D8`, SHA-256 `2c6bf8d2cbebc984bf3b1a470f0ba8aa6fc80eeed3f4d900781eed3016cc4958`. Delivered: `KUI-WinCE-ReadAhead-Test-21NOV2026-0006-CST-1a5f467.zip`
  (SHA256 `ca7c2205ea4c6c6bd870211fc5bfaef3371c5232ece9a852e8d8b9878afeed6d`), with both restore modules in `IF-NEEDED/`.

Gates on the exact bytes: the GUI's seven production admission cases on FAT32
and exFAT for each module; the PVR write-width check on both residents of
each; the layout checker (read-ahead resident ends at `0x8c00da40`, limit
`0x8c00dc00`, stack worst case 416 of 976 bytes; the probe's resident is the
adaptive probe's). Every delivered module rebuilds byte-identical from
`1a5f4677` with its own switches: `ce-boot` `7b216f2e1136`, the data, VRAM,
timing and window-16 probes, the candidates `41e3450bc94d` and `91b0540103f0`,
the four `ce-cdda` modules and `ce-armada-all-on`. Host suite at
`1a5f4677`: every C suite and script passes; the unittest gaps are the known environment ones (`test_asm_audit`'s console macro, `test_cover_png_rows`, `test_internet_preview`, `test_wince_release_package` without `.deps/bearssl`), and `test_splash_assets`' known stall was run around, as before.

Not answered: read-ahead's timings (no measurement build has room for it), CD
music On and VMU On (their modules have neither change), kernels not yet run.
`7b216f2e1136` remains the accepted generic module and `91b0540103f0` the
pending everyday candidate.

## WinCE reader candidate 2: console test pending, 91b0540103f0, 2026-11-21

The generic `ce-boot.kui` for everyday use with both console-tested changes:
PVR stream pieces (`a660354d804c`) and the adaptive slow window
(`871c4c7784b4`). Recipe: the generic build at `91b0540103f0` with
`KUI_CE_SLOW_WINDOW=16 KUI_CE_SLOW_ADAPT=2` (`KUI_CE_VRAM_DMA=1` is that build's
default); its sources are `871c4c77`'s (the later commits are documents).
Delivered: `KUI-WinCE-Reader-Candidate-20NOV2026-2208-CST-91b0540.zip` (SHA256
`fc8d440f3b964f97feaed588bf3bd11d5c6f191a9423e7ee3c24d9616a513cea`): the module
(85,300 bytes, payload CRC `6829D405`, SHA-256
`a75e0ce9010708953b707aad5db975bb83f9ee20f5657ddf4fdea8cf014acabd`) and the
installed `7b216f2e1136` in `IF-NEEDED/`. Gates: background resident ends at
`0x8c00d740` (limit `0x8c00d800`), stack worst case 348 of 2,000 bytes, the PVR
write-width check on both residents, the GUI's seven production admission
cases. Host suite at `871c4c77`: every make target passes; the unittest
failures are the known environment gaps (`test_asm_audit`'s console macro,
`test_cover_png_rows`, `test_internet_preview`, `test_wince_release_package`)
and `test_splash_assets`, whose boot art is not RGB565-exact since `3c80b58e`
(the failing comparison's diff of 307,200 pixels stalls the run); none is in
the reader. The README explains Armada's `ce-probe.kui` route with CD music
Off and leaves the owner the choice between Armada's virtual VMU there and
this reader. The window stays 64 by default; the switch is a build setting.

## WinCE adaptive slow window: console result, 871c4c7784b4, 2026-11-21

A measurement build, not a candidate: the timing probe with one change, the
6.25 MHz window after a DMA overrun starting at 16 receptions and doubling,
up to 64, while overruns at 12.5 MHz come within 8 receptions of a window's
end; a later one halves it again (Makefile.dc `KUI_CE_SLOW_WINDOW=16
KUI_CE_SLOW_ADAPT=2`, the generic module's background reader only;
[record](wince-adaptive-window-test.md)). Delivered:
`KUI-WinCE-Adaptive-Window-Test-20NOV2026-2111-CST-871c4c7.zip` (SHA256
`bb31ca45ae44966a9c99c521233cfdfd2809590fca89d3add08816f7af12b62a`): the module
(93,096 bytes, payload CRC `C3140C14`, SHA-256
`b5932b2a83bd00472345349d162d1e6fa3866126250d49a5ec9130b29463548e`), a blank
64-slot `KUI/WCEDATA/WCEDATA.BIN` (file id `1333bb630d269579d578c20d04aa86f3`),
the installed `7b216f2e1136` in `IF-NEEDED/`, and the PC tools.

Evidence: host tests of the policy in two shapes and of the CE background
reader with it, nine policy mutations each caught; the GUI's production
admission of the exact bytes (seven cases, FAT32 and exFAT); the background
resident ends at `0x8c00ddc0`, the probe layout's limit, stack worst case 392
of 528 bytes. From the same commit with the switch at 0, the generic module's
six delivered configurations and the five CD-music and Armada modules rebuild
their delivered or installed bytes. The run list leads with Armada US (CD
music Off): its intro, for the echo, and its gameplay, for the lag.

Result (the owner, seven complete slots, every stage report naming
`871c4c7784b4`): Armada "may have had some incredibly small echo with the intro
video but it was largely unnoticeable", gameplay "worked great"; Super
Producers' audio better, its movie still "heavily lagged at the end"; Worms
Armageddon and Super Runabout fine; Maximum Pool "trash"; RE2 stuttered during
its first movie. Armada's first launch showed the old text screen at the
combination: with CD music Off the GUI sends Armada to its legacy module
`ce-probe.kui` whenever that is installed ([routes](wince-gui-routing.md)).
With `ce-probe.kui` moved off the card, both Armada slots ran this module.
The window followed the contention: Super Producers and RE2 ran near the
shortest window (25% and 30% of blocks at 6.25 MHz, against 21% and 29% at a
fixed 16), Super Runabout near the longest (66%, against 24%), Maximum Pool
between (49%, against 38% at 16 and 65% at 64). No read failed. Armada's intro,
Maximum Pool and Super Producers read flat out or nearly (the next request one
frame after each read ends) ([record](wince-adaptive-window-test.md#result-21-nov-2026)).

## WinCE reader candidate: console result, 41e3450bc94d, 2026-11-21

The generic `ce-boot.kui` for everyday use with both console-tested changes:
PVR stream pieces (`a660354d804c`) and the 16-reception slow window
(`9313dad06594`). Recipe: the generic build at `41e3450bc94d` with
`KUI_CE_SLOW_WINDOW=16` (`KUI_CE_VRAM_DMA=1` is that build's default). Its
payload differs from that commit's 64-reception build in the one window byte,
and that build's payload is `a660354d804c`'s with the build ID swapped.
Delivered: `KUI-WinCE-Reader-Candidate-20NOV2026-2002-CST-41e3450.zip` (SHA256
`4adf42ae05416b060b36edabe579ae77406a3e9f959832b8730157e701d47d01`): the module
(85,236 bytes, payload CRC `47EEC0FF`, SHA-256
`ace07b8e9af93191662fe028774b96c16f5e23d54f6fe8f0ec34e96f36dce697`) and the
installed `7b216f2e1136` in `IF-NEEDED/`. Gates: background resident ends at
`0x8c00d700` (limit `0x8c00d800`), stack worst case 348 of 2,000 bytes, the PVR
write-width check on both residents, the GUI's seven production admission
cases. The run list leads with Armada US, CD music Off. The window stays 64 by
default until this candidate's result.

Result (the owner, CD music Off): Armada's intro movie is "back to how it was
before, bad echo and slightly choppy"; Armada's gameplay lag is gone ("Actual
gameplay is super smooth"); Super Producers' movie had the same echo, its
picture relatively smooth until the last 5 or so seconds; KISS Psycho Circus
and Virtua Cop 2 no problems; Worms Armageddon no problems, "maybe slight lag in
the audio with the intro movies"; Super Runabout no problems.

Correction (21 Nov 2026): Armada did not run this module. With CD music Off
the GUI sends Armada to its legacy module `ce-probe.kui` whenever that is
installed, as the owner's card has it ([routes](wince-gui-routing.md)); the
run list overlooked the route, and the adaptive-window test showed it (its
first Armada launch ended on `ce-probe.kui`'s text screen). Armada's two
results therefore describe `ce-probe.kui`, not the 16-reception window:
plausibly the echo because that module predates the slow refetch, and the
smooth gameplay because no CD music streams with CD music Off (inferences).
The 16-reception window has no Armada result. The window stays 64 by default.

## WinCE slow-window test: console result, 9313dad06594, 2026-11-21

The owner: "That seemed to fully fix Super Producers"; Super Runabout
"flawless"; Maximum Pool still slow in menus; Sno-Cross and RE2 still hang
(RE2 differently each run). The rings: streamed reads 12-17% faster at the
median, half-clock blocks roughly halved, overruns per block up 15-70%, no
read failed ([results](wince-slow-window-test.md)). Armada US was not in the
run (with CD music Off it uses this module only when `ce-probe.kui` is absent).

### Delivery

A measurement build, not a candidate: the timing probe `5c1cdd89387b` with
one change, the 6.25 MHz window after a DMA overrun cut from 64 receptions to
16 (Makefile.dc `KUI_CE_SLOW_WINDOW=16`, the generic module's background reader
only). Its payload differs from a 64-reception build with the same label in
that one byte. Delivered:
`KUI-WinCE-Slow-Window-Test-20NOV2026-1847-CST-9313dad.zip` (SHA256
`12be4232ca56333edea18bcabc355f36409409b14397a85b62a9bbbe66b73226`): the module
(93,000 bytes, payload CRC `41969797`, SHA-256
`5876c63d292231cd38970fee4626e33d5cb16cdb62ed552fa36f9a38ba4d0863`), a blank
64-slot `KUI/WCEDATA/WCEDATA.BIN` (file id `49201ca448c8f448cd43f6514335f36d`),
the installed `7b216f2e1136` in `IF-NEEDED/`, and the PC tools.

Evidence: the SCI stream and CE background reader host tests at 16 and 64
receptions; the GUI's production admission of the exact bytes (seven cases,
FAT32 and exFAT); the background resident ends at `0x8c00dd60` (limit
`0x8c00ddc0`), stack worst case 392 of 528 bytes. From the same commit, with
the default window, the generic module in all four configurations and the five
CD-music and Armada modules rebuild their delivered or installed bytes.
Console behaviour is untested: the session is the test
([timing session 1](wince-timing-session-1.md#the-next-test-a-shorter-slow-window)).

## WinCE timing session probe: data received, 5c1cdd89387b, 2026-11-20

The owner ran eight launches with no VMU inserted; results:
[timing session 1](wince-timing-session-1.md). No read stalled in any window.
Overruns, from bus contention during streams, slow the paced movie and
animation reads 1.4 to 1.8 times, and RE2's halts begin with nothing
outstanding. Wild Metal's load ran at the clean rate.

### Delivery

A measurement build, not a candidate: the generic `ce-boot.kui` with
`KUI_WCE_PROBE=2` ([timing session](wince-data-probe.md#timing-session-kui_wce_probe2)),
for the movie freezes (Resident Evil 2, Sno-Cross, Super Producers), Maximum
Pool's lag, Urban Chaos's lurches and Wild Metal's load. It reads exactly as
the installed `7b216f2e1136` does (`KUI_CE_VRAM_DMA=0`), so KISS and Virtua
Cop 2 still stop on the PVR refusal in it. The owner swaps it in for one
session and puts `7b216f2e1136` back afterwards.

Delivered: `KUI-WinCE-Timing-Session-20NOV2026-0158-CST-5c1cdd8.zip` (SHA256
`652f8a627816322a2e81c5dd0fe1943e3848a4ae3d1fffb1c41e041787b5d2bd`): the module
(93,000 bytes, payload CRC `9AAC3E84`, SHA-256
`0a3bc111a5485892fee080497275c154f74233d64cbf65cc2152772acd0d0037`), a blank
64-slot `KUI/WCEDATA/WCEDATA.BIN` (1,075,314,688 bytes, file id
`968e4806ba74f2f47e03e0c6f383cb8f`), the installed `7b216f2e1136` in
`IF-NEEDED/`, and the decoder and miner in `PC-TOOLS/`.

Evidence: the end-to-end host test (take conditions, underflows, failed,
aborted and reset reads, a wrapped ring decoded with its saturations and
carries, a dump cut inside the ring), the miner test, mutation checks on each
new behaviour, two adversarial reviews (no defect left in the reader; the
decoder, miner, docs and test findings fixed), the GUI's production
admission of the exact bytes on FAT32 and exFAT, and the build gates
(background resident ends at `0x8c00dd60`, limit `0x8c00ddc0`; stack worst
case 392 of 528 bytes). From the same commit, `KUI_WCE_PROBE=1` rebuilds
`88ff969d505c` and the default build `a660354d804c` byte for byte. Console
behaviour is untested: the session is the test.

### Rechecked against Main and the Test 83 reader line, 2026-11-20

Main is still `4441e92c`, which both test builds already contain. A trial merge
of `claude/hopeful-dijkstra-r2g7c4` at `9fd8e907` (the Test 83 survey and the
owner's reader and GUI lines, not on Main) rebuilds, with each delivered
label: the generic module with the PVR change off (`7b216f2e1136`), on
(`a660354d804c`), the timing probe (`5c1cdd89387b`) and the data probe
(`88ff969d505c`), and the four CD-music modules and `ce-armada-all-on.kui`
(`7b216f2e1136`), each byte for byte. That line changes native readers only;
the two delivered ZIPs stand as they are. The owner's GUI line (`4d4dcff7`,
the GUI the Test 83 runs used) admits both delivered modules in the GUI's
seven production WinCE cases on FAT32 and exFAT (`tests/test_wce_probe_admission.py`
built from that line's source); its WinCE launches are not console-tested.

## WinCE PVR stream test: both games pass on the console, a660354d804c, 2026-11-20

The owner's result: "the video memory fix worked for both of the games" (KISS
Psycho Circus (US) and Virtua Cop 2 (JPN), CD music Off). No launch report was
sent, so the GUI and the module's payload CRC as launched are not confirmed by
the console. The CD-music modules keep the refusal; whether the change can take
them still needs their resident space audited.

One behaviour change to the generic `ce-boot.kui` against the installed
`7b216f2e1136`: DMA stream pieces into PVR video memory, which stopped KISS
Psycho Circus and Virtua Cop 2 in session 1 ([record](wince-vram-stream.md)).
CPU pointers into video memory stay refused, as before. The CD-music and
Armada modules are unchanged: from the same tree they rebuild their installed
`7b216f2e1136` bytes, as does `KUI_CE_VRAM_DMA=0`.

Delivered: `KUI-WinCE-VRAM-Stream-Test-20NOV2026-0035-CST-a660354.zip` (SHA256
`744e817bae8eb2f6f471de731a9f7511d3d076321aeb9880f976397eb12cd13b`): the module
(85,236 bytes, payload CRC `9CF2A176`, SHA-256
`72dc006d86650b24daaec15e6a8ecb1575aa1cf7de8be409cc027658511dc8d5`) and the
installed `7b216f2e1136` in `IF-NEEDED/`. Console test: KISS Psycho Circus
(US) and Virtua Cop 2 (JPN) with CD music Off and Virtual VMU Off. With CD
music On they still use the unchanged `ce-cdda-*` modules.

## WinCE data session 1: data received 2026-11-19, 88ff969d505c

The owner ran 17 games with this probe on 19 Nov 2026; the control run on
`7b216f2e1136` behaved about the same. Results:
[session 1](wince-data-session-1.md). KISS and Virtua Cop 2 stopped on the
PVR refusal above; the movie freezes and lag led to the timing session.

### Delivery

Rebuilt on main `cdfc131b` (merge `88ff969d`, after the artwork/theme changes):
`KUI-WinCE-Data-Session-18NOV2026-1406-CST-88ff969.zip`
(SHA256 `76720dfdf28dabb61664e0e6ade4c84d4e7bd4409f0caa60f68249893fa968f1`),
module 92,456 bytes, payload CRC `F20C6F56`. Its payload equals `e154b0b315a1`'s
and `19ff02faaec4`'s except the build ID; probe-off still rebuilds `7b216f2e1136`
byte for byte, and the GUI admission passes on the merged harness. This is the
package to use; it replaces `KUI-WinCE-Data-Session-17NOV2026-1311-CST-e154b0b.zip`
(SHA256 `531d1e15...`, payload CRC `705B8B72`).

### Earlier build of the same probe: 19ff02faaec4

A measurement build, not a candidate: the generic `ce-boot.kui` with
`KUI_WCE_PROBE=1` ([data probe](wince-data-probe.md)). The owner swaps it in
for one bulk session and puts the installed `7b216f2e1136` back before the
GUI `069d612cadea` tests. No GUI change; both GUIs admit it as they admit
`ce-boot.kui`.

Delivered: `KUI-WinCE-Data-Session-17NOV2026-0150-CST-19ff02f.zip` (SHA256
`ed1a5598010d1209ce9f6a1f3ea9cd2a53d8cf7d864c192afb43a0d17601df40`): the probe
module (92,456 bytes, payload CRC `E74008FC`, SHA-256
`5c1d82902426c82fb110880fac651e9111726760ffb39d97cb6ea356ad1d72f3`), a blank
64-slot `KUI/WCEDATA/WCEDATA.BIN`, and the installed `7b216f2e1136` in
`IF-NEEDED/`.

Superseded the same night: `KUI-WinCE-Data-Session-17NOV2026-0041-CST-c25e9f5.zip`
(SHA256 `cf03119e73ae3819148f515d20cde9aa76035d64dd15717b683c611278a3aad8`,
module `c25e9f5e203b`, CRC `FFD43455`) was sent before the review finished; it
lacks the second status read after a failed stage write and the full RAM
clear. The first build (`a257f13ec7d1`) was never sent. Console results belong
to whichever module the session's stage reports name (their build field).

Host evidence: the FAT32/exFAT lookup and its refusals, the end-to-end
claim/session/dump on FatFs cards (contiguous and fragmented, red, yellow,
interrupted claim, damaged seeds, a reader fault, a cut-off dump, a retried
write), the GUI's production admission of the exact module bytes, the miner,
and the build gates (resident ends by its 0x8c00ddc0 limit; stack worst case
392 of 528 bytes, calls into IPA-split clones counted).
`KUI_WCE_PROBE=0` rebuilds `7b216f2e1136` byte for byte. Console behaviour is
untested: the first session is the test.

## Pending console test: branch build 5eece4b72a35, 2026-11-17

`KUI-Branch-Test2-17NOV2026-1105-CST-5eece4b.zip`
(SHA256 `b67abd8e37c00a67cb227b5a53e47d91a62e9cf36164fe51fa922991f62db24b`) tests
branch `claude/cool-pasteur-kxjg6b` at `5eece4b72a35c1f3a8c028cc3cffdae2ff3cbfbc`.
Since test 1 (`f094fa8f40f3`) it changes only three things:

- the startup splash art, stored compressed and inflated once;
- the launcher artwork, stored compressed and inflated on first use;
- the boot disc, now [K-UI Bootloader v3](boot-disc-v3.md).

`git diff f094fa8..5eece4b7` touches no Games, reader, admission, manifest or
updater source.

It contains only:

- `KUI/runtime.kui` and `KUI/boot.kui`: identical, 2,350,288 bytes (test 1:
  3,149,564), build `5eece4b72a35`, payload CRC `501F990A`,
  `KUI_SMASH_LAUNCH_TIMING=1`, no embedded module bundle;
- the test-1 `zso-boot.kui` (`5B99D20D`) and `lzo-boot.kui` (`C87D6A7C`), byte for byte.

Optional: the Bootloader v3 CD in the redundant layout (copies at FAD
11881/44891/77901, SHA256 `c58ead09…`), the same bootstrap in the single-file
layout (`79aafb87…`), and `tools.kui` (`F16A3520`). Everything else on the
card is retained. Test 1's exclusions still apply: no Windows CE games and no
Smash Pack with this GUI.

Evidence is host and emulator only. Flycast boots both CDIs and the GUI;
the stage-1 damage cases are in [the boot disc record](boot-disc-v3.md). This
does not replace or re-baseline the `f8807cb16561` timing candidate.

## Pending console test: branch build f094fa8f40f3, 2026-11-17

`KUI-Branch-Test-17NOV2026-0743-CST-f094fa8.zip`
(SHA256 `52326c0fd1e90d98c9843cbe93c226b6bb0731af76a530bd0ecab1f2fc9ae3a8`) tests
branch `claude/cool-pasteur-kxjg6b` at `f094fa8f40f38754eb96cbf4f77f4ecc75fb35e5`:
menu redraw/vblank, Games paging/letter steps/tiles/catalogue/cover lookups,
single-pass launch hash, music session sharing and nonblocking song steps,
ZSO/LZO span streaming, the boot RAM canvas and the GitHub-link header credit.
It contains only `KUI/runtime.kui` and `KUI/boot.kui` (identical, build
`f094fa8f40f3`, payload CRC `41595CFA`, `KUI_SMASH_LAUNCH_TIMING=1`, no embedded
module bundle), `zso-boot.kui` (`5B99D20D`) and `lzo-boot.kui` (`C87D6A7C`), plus
an optional bootstrap CDI and `tools.kui` (`BAD48C5D`). Everything else on the
card is retained untouched. `e79da8ce`, Main `d69b7b01` and `e2761a9a` each rebuild
the delivered ZSO/LZO loaders byte for byte with build `f8807cb16561`, so the
loaders' only change is `7775e61`.

The GUI is test-only. It lacks the Windows CE routes of the installed
`00d8ed67d9ad` ([routing record](wince-gui-routing.md)): the test excludes Windows
CE games and the owner restores the previous GUI afterwards. It also omits the
embedded same-commit Smash stage bundle (`retail-smash-menu`, `-native-menu`,
`-vc2`, `-swirl`): built identically, Main `d69b7b01` gives a 3,141,340-byte
`runtime.kui`, this GUI 3,149,564 (the branch adds 8,224 bytes) and the delivered
`f8807cb16561` GUI 3,554,464, so the 405 KB difference is the bundle. Smash Pack
would read the card's stages instead, the unestablished-cohort case that earlier
gave slow collection startup and VC2 stops, so the test excludes Smash Pack too. This does not
replace or re-baseline the `f8807cb16561` timing candidate.

## WinCE Armada: Virtual VMU On accepted, cb07c6454454, 2026-11-09

The setup was the owner's US raw Armada GDI with CD Music On, GUI
`00d8ed67d9ad`, booted cold from ROOT. With it, `ce-armada-all-on.kui`
`cb07c6454454` (payload CRC `F86EA178`) does three things:

- plays the intro as smoothly as VMU Off ("mostly smooth. Maybe a tiny bit
  of lag/reverb exists");
- plays CD music in game;
- saves on the virtual card. The test was: load the existing save, save
  again, power off, cold-boot, then load. The owner replied: "Tested
  Armada's saves and it works fine. CD Music also plays fine."

VMU Off `ce-cdda-armada.kui` `8cdbc0a351f8` (CRC `4E747363`) is the
owner-approved VMU Off reader ("overall it sounds great"). Both are
timing-diagnostic builds. See
[the VMU On record](armada-vmu-on-audio-fix-test.md) and
[the movie timing record](armada-movie-timing-test.md).

Pending console test: `7b216f2e1136`. It puts the same two reader changes
into every WinCE module:

- the generic module;
- the Armada, BAM4, Worms and WWP CD music modules;
- Armada VMU On, without the timing rows.

It was delivered as `KUI-WinCE-Reader-Fixes-09NOV2026-1633-CST-7b216f2.zip`.

Owner result, 9 Nov 2026: Worms Armageddon works with CD Music On and Off
("it runs fantastic"). That run used `ce-cdda-worms.kui` and the generic
`ce-boot.kui`. Not yet reported:

- Bust-A-Move 4;
- Worms World Party;
- other titles on the generic module;
- the package's two Armada modules.

Until they are, the modules they replace remain their reference. Those
modules are in the package's `IF-NEEDED/`. The Smash Pack CE modules and
`ce-probe.kui` are unchanged.

## Sega Smash Pack accepted: cc81e63ca4d2, 2026-11-06

The owner accepts the collection integration as complete after this exact
sequence succeeded in one uninterrupted console session:
`VC2 -> Shining Force -> PS2 -> Sega Swirl -> VC2 -> ALL OTHER GAMES -> VC2`.
This includes repeated VC2 launches after both the saving games and the rest
of the collection, the condition that previously failed. This acceptance
supersedes the pending/rejected status of the earlier candidates below; their
individual failures remain historical evidence.

The accepted software is local source
`cc81e63ca4d29f51b02bdd49e95d8cedbe689d7d`, identical in source tree
`6f4814f643f5a39fd4728e79d3703167bb40e741` to published commit
`6d489a90276776a4d62e4f68b9efdc3161c6c1c0`. The tested archive is
`K-UI-Smash-cc81e63ca4d2-SCI-DAMAGED-BLOCK-CANDIDATE.zip`, SHA256
`eb469340a2a6732a356a77536ca8a04a261740c3bca0620e84266f06c204ca6b`.
Its embedded/standalone KUP SHA256 is
`3c85ac9927a7ade59f69001babbb33a88175c54b592589b86e59a9c13e476209`.
Retain these exact tested bytes; a documentation or merge commit is not a
new tested binary, and no replacement package is required for this acceptance.

Preserve the current VC2/Swirl helper components, the native72KiB worker,
independent background-reader ownership, original Genesis options/Save Game,
working returns, shared-card admission and loading improvements. The shared
SCI lost-byte quarantine, bounded same-LBA retry, normal CMD18 batching and
full block CRC checks are now part of this accepted baseline. Do not restore
an earlier helper/decoder, bypass validation or retune individual games to
recreate it. This collection acceptance does not qualify untested loader
families or turn the separate generic CE audit into an installed global rollout.

VC2 still takes a long time to load; the owner supplied no new duration or
VMU-on/off comparison in this acceptance. Record that as an optional future
performance investigation, not a remaining Smash completion blocker. Do not
start another VC2 change or request another console run without a new request.
If revisited, preserve this accepted baseline and measure the complete phases
before applying the existing shared batching/card-admission lessons. Work
counts alone do not establish a user-visible speedup. See
[the shared policy](global-launch-policy.md) and
[the accepted read-recovery repair](sci-damaged-block-reread.md).

## Universal loader integration started: 2026-11-06

The owner requested an ordered roadmap and implementation toward one broadly
compatible maintained build. Start from Main `d393b859a9ee`; the roadmap is
`universal-loader-roadmap.md`. Shared correctness and reproducible deployment
come before new service memory layouts, native SDK extensions, coordinated
CDDA streaming and broader lifecycle/format/transport coverage.

The first integration targets generic CE payload-write width, a recorded
ordinary/CE/CDDA build plan, fail-closed cold-rollout output and actual native
service geometry reporting. It preserves the accepted collection components
and existing worker reservations. The already merged CE completion fixes and
SCI lost-byte guard remain required in affected rebuilt readers.

This entry records authorized scope, not console acceptance, completed global
deployment, new virtual-card support for DOA2 or a CDDA/FMVs performance result.
Record build/package outcomes and any refused family before offering a new
installation. Keep accepted Smash gameplay and return results above intact.

### Shared pre-bootstrap follow-up

The owner reports almost twenty seconds before bootstrap in Power Stone 2 on
the first consolidated test and explicitly rejects per-game performance fixes.
The follow-up is in `shared-gui-launch-preparation.md`: common GUI card
admission and snapshot batching, plus launch-scoped reuse of a freshly verified
frontend recovery checkpoint. It preserves all twenty non-GUI files from the
72db614 test, the accepted collection and game-time worker geometry.

Existing executable/history batching and aligned GUI decoders are preservation
requirements, not new achievements. New tests bind those actual defaults and
compare the new shared paths with single-read/full-checkpoint controls.
The owner now reports Power Stone 2 reaches bootstrap in about four seconds
on 9d6680a, versus almost twenty seconds before. Record this as the reported
preparation improvement, separately from bootstrap and save/return coverage.

### Native bootstrap services: 7fca3e3 candidate

The owner asks to carry the faster Smash bootstrap lessons into shared native
stages while retaining VMU hooks, and recalls about two seconds through Smash
bootstrap. Exact dbadd source/binary comparison established three later changes:
cached whole-executable CRC, fresh metadata/snapshot batching and removal of
native informational holds. Older cached extent/replay/FAT work was already
installed and must not be claimed again as missing.

`shared-native-bootstrap-rollout.md` records the new 26-file candidate,
five-service coverage, preserved workers/geometry/Smash bytes and qualification.
The GUI's exact Standard and retained native-CDDA manifests are promoted to
the default resource paths without rebuilding these binaries. The owner now
reports no noticeable improvement with the new build ID. The exact final
reader was not captured, so this neither establishes a bootstrap speedup nor
diagnoses an updater failure. Treat the bootstrap performance change as
unaccepted. No universal two-second target or new compatibility claim follows
from the owner's Smash comparison.

The owner's explicit scope is Games only. Freeze startup/splash, menu,
branding and updater implementations during this integration. Prioritize
shared preparation and bootstrap mechanisms across every applicable route;
record their actual installed coverage and final reader identity. Do not send
another performance candidate based only on a changed GUI label or model counts.

### Shared Games-only follow-up: eeed38bd540e

The branch now implements shared CE kernel-read reuse, indexed advisory native
hints, cached immutable discovery on a miss, same-invocation native role-proof
reuse, zero default cold photo holds and final-reader source reporting.
All13 cold build roles/16 aliases qualify. Five current native workers and nine
additional live components preserve their complete initialized code/geometry
against the retained 7fc cohort, apart from permitted build labels. Accepted
Smash files remain exact. No startup/menu/splash/updater source changed.

`shared-game-launch-performance.md` and `evidence/games-eeed38b` record scope
and implementation evidence. Default Standard/CDDA inputs now bind this exact
cohort. The manual test avoids KUP installation and explicitly backs up the
two saved selection records so copied physical files cannot be masked by a
bank. Those records, banks and user data are not overwritten by the archive.
Ordinary CE's `ce-probe.kui` path collision remains an explicit deployment gap.
The new binaries have no console speed or compatibility acceptance yet.

Delivered manual test: `KUI-Games-Manual-06NOV2026-1424-CST-eeed38b.zip`,
SHA256 `17ff15b9fc3ac08255e52549ade2b9936f70e427e99a0643bb09ed3777ae3d28`.
The archive contains28 software files and its README/BUILD/LICENSE, with no KUP,
activation records or user data. `evidence/games-eeed38b/delivery.json` records
the actual final source-reader fingerprints. Back up the two selection records
outside their active directory for this manual ROOT test; keep them for restore.

## 0a hardware report: damaged reconstructed block reaches the sector parser

The owner's three0a2ddd9bb9b6 photos show FN12 PIO_TRANSFER in the original VC2
driver, loading `VC2/BIN/COMMON/F_COMMON.BIN`. The sector parser rejects a header
after0x69800 bytes. The accepted source block retains a DMA lost-byte marker;
the mapper succeeded and the bus fault flag is clear. The blue pages are the
now-visible terminal report. This package retained91fa's actual current helper
and arbitration code; it did not roll them back. Fresh-first startup is still
not reliable.

An old-production negative control now demonstrates that CRC erasure repair
can accept a wrong block with an invalid raw-sector header. Shared SCI source
now rejects all reconstructed blocks and uses its existing bounded same-LBA
retry/programmed-I/O fallback before game delivery. Normal batching, CRC checks,
buffer geometry and current helper implementations remain required. This is
a supported repair to the observed failure path, not proof of the console's
exact corruption or a declaration that every freeze is solved. See
[the repair and evidence](sci-damaged-block-reread.md).

## 91fa hardware rejection: repeated VC2 fails before its VMU message

The owner tested the delivered91fa package and reported this exact sequence:
`VC2 -> Menu -> Play -> return to main -> Sega Swirl -> Shining Force -> PS2 -> Vectorman -> VC2 -> VC2 loading screen -> Dead`.
The first VC2 visit reached play and returned. The later visit froze after the
bottom-right Loading message disappeared, before the visible VMU message.
On a working run, that interval contains another approximately5–7 seconds of
SD activity before the VMU message and opening credits. No new LED behavior,
error code, framebuffer color or failing instruction was reported for the
failed run. Do not infer those details.

91fa is not accepted as a reliable VC2 fix. Its reproduced drive-status/VMU
loan defect remains a valid software correction; this report does not establish
that defect as the freeze cause. The latest failure is specifically before
the visible VMU check, which does not prove virtual-card code is inactive.
Trace the loading-to-VMU handoff and repeated-launch state against this exact
sequence. Do not request another console run merely to recheck a speculative
reset or a code path already excluded by actual compiled configuration.

The separate audit's generic CE completion fixes do not alter this native
foreground/MMU/PIO configuration. Shipping those alone would not constitute
a new VC2 test. Preserve current workers, options/Save Game, graphics policy,
loading improvements and working returns while obtaining new evidence.

## Broader audit follow-up; delivered91fa remains unchanged

The owner requested a systematic shared loader/VMU review after the repeated
VC2 regressions. The delivered91fa package fixes the verified VC2 GD-control
arbitration race and preserves its actual embedded/staged four-module quorum.
It is still awaiting console confirmation; no later audit fix is in that ZIP.

The separate audit source corrects stale GUI bundle-object selection, a shared
CE removed-callback flag that blocks VMU loans, and a missing DMA-end wake on
failure of an active CE transfer. Old-source controls reproduce all three;
new regressions are part of the normal test targets. Native GD preprocessing,
current workers and all collection gameplay/return code remain preserved.
Affected installed CE cohorts have not been rebuilt by this audit. See the
[findings, evidence and open gaps](shared-loader-audit-2026-11-06.md) before
assembling another update or claiming these source fixes have rolled out.

## Current hardware failure: VC2 also fails as the first selection

The owner now reports VC2 loading its VMU and then freezing on a cropped white
screen even as the first game after boot. Later selections can freeze black.
Repeated earlier successful launches do not establish reliable startup. The
native RAM-retirement candidate946 is not accepted as a solution; a
cleanup-only explanation cannot account for this fresh first-selection case.

An active-runtime defect has been identified independently of that cleanup:
while the virtual-card worker borrows the SD reader, the low GD gateway
returns -1 for non-request control calls. The original VC2 WSEGACD drive-status
call at return RVA23CE converts any nonzero result to C0000185 without retry.
The existing request-only wait gate therefore leaves a permanent-error race
in a normal, otherwise idle reader. Source-admitted control calls must wait
for the actual borrower to release ownership and then execute normally; they
must not receive invented results. CHECK's status4 already sleeps/retries in
this exact driver and EXEC retains its existing busy behavior.

The correction is limited to VC2's high GD-wait helper and its component
identity. Swirl's helper, collection return controllers, native72KiB worker,
Genesis options/Save Game, graphics copy policy and read batching are outside
this change. The original driver error branch and the old linked wait gate
are required regression controls. A software reproduction of that race does
not establish that it caused every photographed console freeze.

## Later-reentry candidate: retire collection-native game RAM

The next candidate preserves075e's working initial sequence and cache fix.
Only the collection-native terminal return gains the existing CE return's
dead-RAM clear. The call occurs after successful worker retirement, original
argument capture and hardware/cache quiescence, before any new capsule read.
It never executes on BUSY/refusal and does not apply to generic session or
background-reader returns, which may retain live high-RAM objects.

The accepted profile's complete remaining reader/code/data/stack closure is
below AC010000. The old high game/worker frame is never resumed after this
boundary. This closes a retirement difference: SAMPLE leaves upper RAM
intact, and the CE fixed graphics allocator can return its prior contents
without clearing them. No actual bad graphics-buffer read was captured; the
change is a supported clean-retirement candidate, not a proven freeze cause.

CE controllers, immutable helpers, raw readers, native worker/reservation,
original options/Save Game and game read paths are preserved. The native
terminal controller grows only to add the clear; its low bounds/stack and
captured context must still pass linked checks. See
[the retirement note](smash-native-ram-retirement.md).

## 075e hardware result: initial sequence passes; later VC2 freezes after Start

After delivery of075e785e9308, the owner reports playing Sega Swirl, Shining
Force, Phantasy Star II and VC2 successfully, then every other game in the
collection successfully. On the subsequent VC2 run, pressing Start to enter
its main menu caused a small diagonal picture shift and a freeze.

Preserve the one-bit direct cache-entry writeback correction and the working
games, native options/Save Game, return paths, workers and helpers. The initial
Swirl → SF → PSII → VC2 sequence is now reported working. The remaining symptom
is a later VC2 title-to-menu transition; do not call it the same before-title
failure, infer an exact order for the other eight games, or claim a captured
PVR register fault from the picture shift alone. No new loading time was given.

The source package remains075e; no additional gameplay fix is established by
this report. Its current source is available for review in PR31; live Main
still has the preceding eddbb01 source at this checkpoint. Further changes
must address a supported later-reentry defect and retain this hardware progress.

## Warm-entry follow-up: correct terminal cache writeback

The current follow-up starts from the exact published Main eddbb01 tree. It
changes one bit of the terminal cache-array address: F4000008 to F4000000.
The former selects associative writes. CE calls this cleanup before disabling
its MMU, so writing a physical tag back through the associative interface can
miss or mismatch the game's virtual translation and silently do nothing.
The following CCR invalidation can then discard dirty data. Direct entry
writes avoid that translation dependency and retire every dirty cache entry.

This is a confirmed cleanup defect, not a captured cause of the console black
screen. The low64KiB firmware/IP area is deliberately preserved across returns
and is not all covered by the earlier bounded low-reader publication. Losing
dirty bytes there violates that preservation contract. Which live bytes were
affected in the reported console run remains unknown.

The source change preserves all instruction bytes, loop length and linked
controller geometry; only the literal's association bit changes. No worker,
helper, native options/save flow, game read path or return routing changes.
The new linked-instruction cache test models the documented SH7750 hardware
semantics and includes the old literal as a failing control. Console warm-order
acceptance still requires the exact Swirl → Shining Force → PSII → VC2 check.
See [the cache-retirement note](smash-cache-retirement.md).

## Current review handoff: VC2 fails after the multi-game sequence

The owner reports that Sega Swirl → collection → Shining Force → collection →
Phantasy Star II → collection → VC2 fails with a black screen **before VC2's
title** on the current ca96612c27fc candidate. This is a warm-start failure,
not the later VC2 Return action. The precise failing instruction and logo
boundary are unknown. Do not describe the current package as fully accepted.

The owner requested publishing the current work to Main for independent review.
No production game fix was made after ca966; preserve its Genesis options/Save
Game flow, the existing VC2 return work, current workers and all integrity
checks. Read [the review handoff](vc2-warm-launch-review.md) for established
results, exact preservation boundaries and limits of the read-only audits.

## e371 hardware result and required Genesis save menu

After the requested VC2-first/title/Return check, the owner reports that it
"actually worked" on e3714617ad28. Do not invent a separate after-Swirl result,
a new timing, or an all-game matrix. Preserve the CE controller/startup layout,
both helpers and the72KiB worker.

The owner identifies a functional regression: Shining Force and Phantasy Star
II need the original emulator options menu to commit cartridge SRAM to the
VMU. The direct A+B+X+Y+Start shortcut skips that menu, so instructions to finish
its Save Game action before that combo were unusable. The follow-up removes
the2-byte combo hijack. The original combo must open options with Save Game;
only explicit Return to Menu reaches the existing checked117F0 reset hook.
Retain the original dirty-save confirmation. Draining VMU I/O does not create
a cartridge save which the engine has not requested.

The RPG flow is: save within the RPG, A+B+X+Y+Start to open options, select Save
Game and wait for completion, then Return to Menu. Source/linked checks prove
those paths; durable progress after power loss remains a console check.

## cd3f hardware result: black screen; startup preservation failed

The owner reports that the next passive-reader candidate now gives a black
screen and rejects further startup regressions during return-only work. The
exact black-screen boundary was not supplied; do not silently claim it occurs
at a specific logo, on a fresh launch, or only after Return. This candidate is
not accepted. No successful startup or return result supersedes that report.

The earlier claim that the assembler installer matched eb6 was too narrow.
Its linked bounds changed. Compared with the console-booted3337 baseline,
the candidate writes456 more initialized/BSS bytes before NK, relocates its
saved previous-E0 cell and runtime, and changes the high copy entry. Identical
raw512 and helper41152 bodies do not establish equivalent startup behavior.
No concrete low-RAM owner conflict or failing instruction has been found;
the black-screen cause remains unproved. The bounded original NK replay stops
at its first unauthored device access and cannot certify later boot behavior.

Return-only follow-ups must hold the actual3337 startup write-address trace,
copy entry, runtime window, initialized extent and BSS/previous-hook addresses
fixed. Verify actual linked state and forwarding behavior, not an assembler
source hash alone. Reclaiming space inside exit-only code is permitted only
with the same full IEEE CRC and all integrity predicates intact; gameplay
workers, immutable helpers and ordinary read implementations remain pinned.
An exact footprint is a containment boundary, not hardware acceptance or a
diagnosis of the reported black screen.

The bounded follow-up fits the complete current return repair inside the
accepted7340-byte VC2 and7500-byte Swirl images. Only the controller's exit-time
CRC changes to a complete bitwise IEEE implementation; ordinary reader/worker
and helper bytes stay unchanged. The linker pins copy/runtime/BSS addresses,
and the new actual-instruction startup contract compares cache publication,
write addresses, forwarding and preserved CPU state against3337. Both baseline
self-controls and candidates pass; the expanded cd3f image fails that gate.
This restores an explicit startup containment contract while retaining the
canonical raw repair, all13 guards and the full destination CRC. It is not a
rollback to older workers or an assertion that console startup is repaired.

## 02ec hardware result: white display during VC2 startup

The owner reports a white, reduced display area after a logo described as
"VM2" while testing the protected-reader candidate. The photo contains no
RET diagnostic. Whether this was VC2 first after power-on or after Swirl was
not supplied. Do not silently identify that logo or transfer the earlier3337
fresh-boot acceptance to this candidate. Neither raw-reader return repair nor
the after-Swirl transition is hardware accepted on02ec.

The bounded installer audit found no register/SR clobber or new graphics MMIO.
However,02ec added a512-byte startup write at B400..B600 and validated it after
helper loading. A full-game ownership contract for that extra saved copy was
not established. This is a changed startup behavior, not a proved explanation
of the photographed display.

The next candidate removes that capture and its startup CRC: its installer is
byte-exact eb6. The authenticated initialized return controller instead carries
the current reader's260-byte prefix; its252-byte zero tail is reconstructed.
Every build must match the fresh linked resident and raw512 file against that
asset and the reviewed full-image SHA. No old worker supplies these bytes.
Both validation boundaries check the complete logical512 bytes against the
original launch-sealed CRC, while the prefix also belongs to controller code
CRC. After freeze/quiesce/cache-off/MMU-off the controller restores all512
bytes at8100 and checks the actual destination before executing it. No new
B400 capture, memory lease or changed integrity expectation remains.

Both profiles pass linked recovery, refusal, late-install and original-source
checks. These establish software behavior, not console startup or return
acceptance. The next console check is full power-off, VC2 first through its
title and Return, then Swirl Return followed by VC2. Preserve the72KiB native
worker, immutable helpers, native/Swirl return fixes and all sector CRCs.

## eb6 hardware result: VC2 return fails the raw512 integrity check

The owner reports `RET CE010004`, detail `00000800` with the eb6 candidate.
The CE01 prefix confirms the revised controller executed. Only predicate11,
the full512-byte raw reader at8100, fails; the other12 predicates pass. The
refusal precedes helper retirement, hardware quiescence and outer-capsule I/O.
This identifies the failing integrity domain, not a bad SD card or a particular
writer. No result for the after-Swirl AM2 freeze was supplied for eb6.

The bootstrap raw reader was authenticated before NK and during helper
hydration, but its continued immutability through a complete CE game had no
separate preservation contract. The hardware result disproves that lifetime
assumption. Exact-source review found WSEGACD reads of8100 and the original
game's reset route, but no established writer; missing middleware and firmware
internals limit attribution. Do not claim a particular game write was proved.

The02ec follow-up captured the complete admitted512 bytes into presumed unused space in
the existing low return lease. It validates that reserved copy against the
original sealed CRC before publishing the return hook. Both return integrity
checks validate that copy. After quiesce/cache-off/MMU-off, it restores8100 and
checks the complete destination against the same sealed CRC before any reader
instruction can execute. The old execution check is moved to its execution
boundary, not removed or refreshed from changed live bytes. Changed saved
code or padding still refuses; a failed restore refuses before SD I/O.
That extra capture is superseded by the initialized-image design above.

## 3337 hardware result: Swirl returns; subsequent VC2 freezes

The owner confirms `3337e554b21c` returns from Sega Swirl to the collection
menu. Preserve that accepted private-callback dispatch. The owner then launched
Virtua Cop2 in the same session: its VMU loads, Sega and then AM2 logos appear,
then the display becomes white and freezes before the main screen. The owner
explicitly confirmed this was **after Swirl return**, not the first game after
a fresh boot. A subsequent full-power-cycle comparison on this same build
**successfully boots VC2 first**. Preserve that accepted fresh boot and treat
the after-Swirl startup failure as a separate transition failure.

VC2's own return still freezes with `RET CE000004`, detail `00000000` on that
fresh run. Unlike the old d04 predicate, the3337 mask path should only call
that failure with a nonzero mask. Audit the executed controller, diagnostic
arguments/display and actual delivery selection before treating the displayed
zero as an identified failed predicate. No exact new loading time was supplied.

Actual linked replay passes the Swirl(owner4)→outer(owner1)→VC2(owner3) receipt
sequence. The
new VC2 helper and low reader independently clear their declared mutable
workspace before use. Those checks exclude the demonstrated stale receipt or
private-state hypotheses within their modeled boundaries; they do not prove
hardware, interrupt, audio or graphics state is safe after a CE return.

The source audit also found omitted PVR-interface/sort-DMA retirement steps in
the shared return quiesce. However, VC2's original SAMPLE executes the same
original cleanup again before loading CE. This is an independent ownership
gap, not an established explanation of the later white freeze. Do not ship a
speculative device reset as a diagnosed VC2 repair. See
[the bounded source audit](evidence/vc2-after-swirl-render-state-source-2026-11-06.json).
The same3337 fresh-first comparison is now accepted as described above. Do not
repeat that test or call the after-Swirl failure a fresh-start regression.

The follow-up restores original MAIGO's complete main-RAM retirement clear
after quiescence/MMU-off and before loading the outer capsule. It also checks
the previously omitted PVR-interface/sort DMA owners before RAM replacement.
This restores an original return contract; it is not yet a hardware-confirmed
white-screen repair. The exact packaged3337 diagnostic chain renders nonzero
failure masks in replay, and package/ROOT/helper checks found no supported
stale selection. A separate CE01 error prefix will identify the executing
controller revision without dropping any guard. VC2 return remains open.
See [the RAM lifetime record](smash-ce-return-ram-lifetime.md).

## d04 hardware result: both CE returns fail

The owner reports `d04dd36fdc7b`: selecting Return in Sega Swirl reboots the
entire console, rather than returning to the collection menu. The Virtua Cop2
combo freezes with `RET CE000004`, detail `00000000`. That is the controller's
initial runtime/integrity validation refusal, before idle-state retirement or
outer-capsule I/O. It currently combines several checks and does not identify
which one failed. Do not call this a working CE-return package or infer that
Swirl completed the same path. Preserve the native-return/loading baseline
and the restored CE PIO helper-loading policy while investigating.

The original Swirl frontend now reproduces d04's reboot in37 executed SH
instructions: its privileged wrapper calls the private MAIGO callback at8300
with argument0 / return address419a6. The controller incorrectly treated that
private argument as BIOS function0 and forwarded it to real firmware. The
follow-up recognizes the source-owned private callback separately, including
the original fallback thunk, while unrelated firmware commands still forward.
This repairs the demonstrated dispatch error; the later3337 console result is
recorded above.

The actual frozen helper initializer and three original raw config reads were
also composed with d04's controller validation. All controller/runtime, raw512
and helper41152 bytes remained unchanged, and validation passed. That does not
locate VC2's later hardware refusal. The follow-up preserves all13 predicates
and reports their failure bitmask on the second RET line. It does not bypass
integrity validation or claim a VC2 repair without the resulting live evidence.

The owner's current scope is to finish the four demonstrated save paths and
their loading/return behavior, then close Smash Pack. The owner reports that
Google lists no save support for the other eight Genesis titles. This is an
owner report, not an independent source/runtime verification; it is not a
request to continue title-by-title save integration. Reopen that work only if
contrary evidence appears. Preserve the lessons in the shared loader policies
and reusable checks; the eventual target remains a universal loader.

## d70 hardware result: native return works; CE regressions remain

The owner reports that `d70c4cf1acc0` works with the speed improvements
"more or less" retained. This accepts the previously failing native return
as reported; there is no new exact timing or phase-TXT capture. Preserve its
strict original-video transport and the shared allocation epoch.

Virtua Cop 2 is reported broken again. The failure point and whether this was
a fresh launch or a launch after another game were not supplied. Do not mark
VC2 accepted from helper hashes alone. The audit found a separate unqualified
change in the helper-hydration raw reader: it switched from the accepted
forced-PIO supply to DMA/poll. Ordinary CE reader and frozen helper bodies
match the accepted route, but that does not prove hardware equivalence of the
complete loader. The proposed narrow repair restores the accepted hydration
policy while retaining the outer loader's current batched DMA reads.

Swirl return briefly blacks the display, then shows a distorted frozen image.
The existing normal CE E0 exit enters a terminal diagnostic renderer; it does
not implement a menu reload. This is an unfinished return path, not evidence
that a completed CE return was tested successfully. A return controller must
prove complete helper/reader idle before freezing traffic and retiring CE.

Red RET flashes on otherwise successful returns are diagnostic progress drawn
by the loader, not game errors. The follow-up records these checkpoints in RAM
and retains visible fault reports only for failures. VMU Tools entry also
unconditionally reads SD preferences while blocking navigation; the follow-up
loads those settings when their rows are selected. Neither UI change is a
new native game-loading speed claim.

## 9f hardware result: 18-second selection; returned-outer video refusal

The owner reports about 18 seconds from native selection to the Start Game /
Resume menu on build `9f470e548ad2`. Native return still fails: the owner reports
`RET B4C2CD76`, detail `00000000`. This is a reported whole-selection time,
not a new phase-TXT total or acceptance of the loading/return goal.

The reason exactly matches `CRC32("SMASH TIMING ORIGINAL VIDEO REFUSED") |
0x80000000`. The returned outer reached its loader preparation and attempted a
KOS-only VID1 capture from the game's current PVR state. The source regression
was reproduced: the original KOS framebuffer-zero state passes, while nonzero,
blanked and 320×240 game states fail that guard. This identifies the 9f refusal;
it does not retroactively identify the individual stage behind 5ca's broad105.
See [the evidence record](evidence/smash-native-return-9f470e548ad2.json).

The d70 candidate carried the strict original 80-byte VID1 instead. Its
diagnostic return runtime grows from 516 to 596 bytes, all covered by its CRC;
the restored outer has a blank VID1 slot immediately after its 368-byte return
seed. The gate copies the validated record only after the outer capsule CRC
passes. Initial GUI capture remains unchanged; returned outer uses the carried
KOS record rather than recapturing game video. No video-mode guard is widened,
no timing is synthesized, and the worker/reader code remained unchanged. Its
later native console result is recorded above. The current follow-up makes
successful progress markers RAM-only.

## Historical 5ca result: broad return progress window

The owner tested build `5ca9697` with Shining Force and selected Return to Menu.
The photographed last display was `RET 00000105`, detail `00000000`. Startup
seemed marginally better, but no exact new elapsed time was reported. Native
return still fails; this build is not accepted as a return or loading solution.

`105` is a progress marker, not an error code. In 5ca its uninstrumented span
covers the raw-reader probe, outer-capsule reads, complete CRC checking and
transfer into the outer entry. The photo does not identify which individual
stage stopped or prove that all those operations completed.

The subsequent 9f visibility build added granular return progress and made outer-stage
progress visible on the current framebuffer. Return-only outer markers110→116 distinguish C entry through the BOOT2 relay.
Outer error reason is `CRC32(message) | 0x80000000`, with the original detail. It retains the 5ca allocation-epoch behavior and
accepted 72 KiB worker, CE helpers and ordinary readers. This is a visibility
diagnostic, not a return repair or an additional speed claim. Its later console
result is recorded above. See the [marker map](smash-card-session-build.md#return-progress-interpretation)
for the new105→10A boundaries.

## c375 hardware result — 2026-11-05: incomplete improvement; native return unresolved

The owner tested Shining Force only: selection to the next Start Game / Resume
screen was about22 seconds rather than30. Returning from Shining Force to the
Smash Pack menu was broken, so the proposed multi-game sequence was not run.
This candidate fails acceptance: native return is broken, and selection
latency remains excessive. The owner said the preceding ZIP may also have
frozen on return; its first affected build is uncertain. Earlier working
switching is a historical baseline, not proof that858 was good. Do not attribute
the failure specifically to the new GIN/session path.
Do not treat the linked transport proofs as console
return acceptance or the8-second reduction as completion of the speed target.

The attachment `smash-genesis-saves(1).txt` identifies buildc3758c3f826a and lists
ROM SRAM eligibility. It is not the phase trace and cannot establish which
runtime attach path executed or where the22 seconds were spent. The requested
file is `KUI/apps/games/smash-native-phases.txt` from this run. If absent, report
generation itself needs investigation. The owner then clarified the return
failure: the current screen freezes and the SD activity light stops; there is
no reported visible error. This does not locate the exact failing transition.

The read-only return audit found no demonstrated CRT overwrite of the low
return gate. Original return-parser helpers produce the same valid result
from old synthesized and actual GIN Shining Force contexts. Return checks1–4
can park silently before their stop-renderer pointer is trusted; never reaching
the reset hook is also unexcluded. Existing linked transport tests model worker
retirement/quiescence and do not execute gameplay through the real button/reset
sequence. That audit did not diagnose the c375 return failure. The later 5ca candidate
changed the exact native button edge but still failed return, as recorded above.

The correct4096-byte `smash-native-phases(1).txt` has now arrived. It identifies
c3758c3f826a / Shining Force and proves the new route executed: full_admissions0,
attaches1, receipt valid / sequence2, all semantic filesystem counters0,
native_gin_route1 and boot2_calls0. All23 raw endpoints have consistent clocks;
the17.437-second nominal total agrees with17 RTC seconds. See
`evidence/smash-native-phases-c3758c3f826a.json` for exact endpoints and hashes.

The old "Filesystem ownership" label is4.963s: about0.278s precedes witness
replay, and4.685s is fresh replay/identity validation. The costly semantic
traversal was bypassed, but its replacement still costs seconds. Existing
vmu_prep_* counts exclude witness/sidecar direct I/O;515 checked sectors must
not be called total attach traffic. Witness record/run counts were not exported.
Original MDE/GIN is5.678s; capsule SD1.713s; prefix verification/stage entry1.708s;
actual SD/card initialization only0.011s; SDK/allocator proof1.263s. The measured
total excludes pre-callback time, report I/O and later game work; it does not
assign every second of the owner's22-second observation to VMU.

## Pre-c375 comparison baseline — 2026-11-05

Before c375, the owner observed **about 8 seconds with VMU Off versus 30 seconds
with VMU On** from selecting Phantasy Star II or Shining Force to the Start Game /
Resume screen. The credits screen remains visible during the wait. The previous
manual72 build did not resolve this delay. Host read-command reductions are not
accepted as elapsed console improvement. The extra approximately 22 seconds is
the performance target. The later c375 capture and 5ca observation above
supersede this as the latest result; neither met the loading or return target.

Virtua Cop 2 now boots and works on the owner's manual-copy baseline. Preserve
that path and the accepted virtual-VRAM helper. Sega Swirl works, but returning
to the collection menu still crashes; Virtua Cop 2 menu return is also unresolved.
Native menu switching preserved the VMU before the failedc375 candidate above. Other Genesis games' high-score
persistence has not been demonstrated. See `smash-genesis-save-scope.md`.

In that comparison VMU Off used the physical route, while VMU On selected the unified native-child
route. The difference includes GIN/capsule transfer, fresh native cold admission,
card/journal validation, BOOT2, MDE initialization and worker installation, then
subsequent game VMU traffic. Do not equate the difference with a proven BUP-only
bottleneck. A retained credits image does not locate execution within that path.

Build 09a delivered **SMASH_PHASE_DIAGNOSTIC=2**, an automatic TXT diagnostic that
continues into the original game. It times the first MDE payload callback through completion
of native worker installation. Initial wait before that first callback is outside
the measurement. It does not time subsequent SGA/BUP/options work.
It writes `KUI/apps/games/smash-native-phases.txt` after the measured interval.
Unavailable or inconsistent clocks are reported as NA. This is not a speed fix;
its purpose is to distinguish cold-entry overhead from later game VMU work.
See `smash-native-phase-text-test.md` for the one-run procedure and exact scope.

## Current design retained by the video-provenance follow-up: v2 allocation epoch

The owner authorized one collection-lived card admission. The c375 witness
candidate bypassed the semantic traversal but still spent4.685s replaying
metadata/identity. The current source replaces that per-child replay with a
version2 allocation epoch: initial outer entry performs complete filesystem
admission, then a96-byte live receipt carries that admitted allocation authority
through checked owner transitions. Children use `kui_vmu_persist_stage_rebind`;
they do not load or replay the witness sidecar. Direct adoption of the original
GIN-loaded MDE remains, avoiding duplicate native MDE/BOOT2 loading. See
`smash-collection-card-lifetime.md` for the exact boundaries and failure policy.

The normal worker already retains its admitted image/journal extents and current
block CRCs during gameplay. What is new is retaining allocation authority across
the collection's owners. Each owner still builds a fresh backend, checks current
CID, recovers the real journal, validates current save data, checkpoints and
checks final identity before a new durable handoff. No active backend, stale
save snapshot or continuously acquired SCI lease is carried across owners.

The earlier native A+B+X+Y+Start shortcut went directly to the outer-return
gate, bypassing the engine Save Game menu. This policy is superseded by the
original-options restoration above. Complete the RPG save and options menu
Save Game action, then explicitly Return to Menu. The worker must quiesce and retire
before outer reload. The 5ca test failed at the broad105 window; 9f then exposed the returned-outer
video refusal. The carried-VID1 d70 follow-up now has the owner's native-return
acceptance reported above.

All four module roles carry the new configuration; legacy all-absent modules
retain the old path and mixed cohorts are refused. Accepted72KiB worker geometry,
canonical CE helpers and current Main2b4b8c673b7c updater code are preservation
requirements. The 9f test reported about18 seconds to Start Game / Resume and
failed return; d70's later result supersedes that native-return failure.
The owner reports retained speed improvements without a new exact timing.
CE menu return and other Genesis high-score persistence remain unresolved on
the last console-tested build. The new CE controller is a separate follow-up,
with hardware acceptance still pending.
The requested deliverable is a manual-copy ZIP with both identical GUI aliases,
both checked ROOT selectors and the four matched stages/two preserved helpers;
no generated session, save or game data belongs in that ZIP.

The updated TXT distinguishes prefix verification5→10, SD initialization10→11
and allocation-epoch validation12→13. A successful native rebind reports
THIS_OWNER full_admissions0, attaches1, allocation_epoch1, witness sectors/runs0,
native_gin_route1 and boot2_calls0. Receipt sequence advances across valid native
returns. SD/CPU timing remains NA when no SD callback timing was collected;
zero witness traffic is not a measured zero-duration I/O result.

## First automatic hardware timing capture — 2026-11-05

The owner returned the complete 4096-byte `smash-native-phases.txt` from build
`09a098074029`, selecting Shining Force. Worker installation completed. All 24
raw endpoints have consistent PMCR/FRQCR, monotonic cycle/RTC values and valid
clock flags. Nominal total 21.576 seconds agrees with the 22-second RTC span.
Evidence: `evidence/smash-native-phase-hardware-09a098074029.json`.

Largest measured costs: original MDE first payload callback to post-GIN 6.896s;
capsule load 2.091s plus validation 0.669s; filesystem ownership 5.667s;
MDE restore/load 1.377s; SDK/allocator proof 1.289s; base relay 1.125s.
The two journal/image-validation intervals total 0.427s. The original allocator
and CRT interval is 0.776s, and worker allocation/relocation/arm total 0.106s.

The real ownership traversal has 396503 chain steps/FAT entries and 2469 directory
sectors, unlike the tiny earlier fixture. Overall preparation used 2329 single
commands, 341 runs and 8048 CRC-checked sectors. Do not use the historical
1096-to29 fixture result as a representation of this card or elapsed proof.

Initial pre-callback wait, subsequent SGA/BUP/options work and report I/O remain
outside these timings. The 21.576s includes original-game work also present with
VMU Off; it is not a measurement of 22 seconds of VMU-only traffic. Fix the
measured setup costs while retaining original complete ownership/hash/CRC checks.

## 858 startup candidate — marginal hardware improvement, unresolved

The owner reports the858 package is at most marginally faster. The primary
internal-selection delay remains unresolved. No updated phase capture was
provided with that observation; the attached858 file is the Genesis save report.
Do not claim the startup fixes passed hardware acceptance.

The follow-up preserves the measured09 worker and addresses concrete work:
compact aligned outer copying within its existing guard; reuse of verified live
FAT windows without reducing the256-sector metadata cache; a strictly guarded
cached whole-executable CRC with bounded private-stack publication; and removal
of the two informational30-frame holds from normal native startup globally.
All ownership, complete executable CRC, per-block SD CRC and fresh image
validation epochs remain. None of this establishes elapsed console savings yet.
See `smash-measured-startup-next-test.md`. Keep the automatic phase report enabled
for the next single native selection; do not repeat the Off baseline or settled
VC2 compatibility matrix for these temporary-stage changes.

## Why retain collection allocation authority

The GUI selects one backing card/profile and patches it into native, Virtua Cop2
and Sega Swirl children. The858 path rebuilt filesystem ownership for each
child and reloaded MDE/BOOT2 for native selections. The c375 path retained a
metadata witness and GIN continuation, but fresh witness replay remained costly.
Neither candidate met the hardware performance goal.

The current v2 candidate retains admitted allocations through the authenticated
RAM receipt and explicitly rebinds each owner's adapter after quiescence. It
does not retain a mounted filesystem or backend. Do not copy active structs or
reuse the first sealed handoff after saves:
objects contain owner pointers, commits update block CRCs and invalidate the
initial seal. Retain all CRC/durability and identity checks. Do not enlarge the
72KiB worker or steal any stack reservation without an explicit resource design.

See `smash-collection-card-lifetime.md` for the source audit and implementation
boundaries. The historical858 package did not contain this architecture; its
hardware result is not evidence for or against the new v2 path.

The858 Genesis report now covers the actual ten ROMs: Phantasy StarII and Shining
Force each declare8192 SRAM bytes; the other eight declare0 through the original
engine's cartridge-save path. Controller settings remain separate. Evidence:
`evidence/smash-genesis-save-capabilities-858ca7ee3db1.json`. No additional header
extraction is required to answer that eligibility question.

## Source, worker and deployment preservation

Current Main was checked at `2b4b8c673b7c71a58c41e8a79252313940ea944e`.
All 14 production updater files in this test source match that Main byte for byte.
The test branch descends from the recovered 433 updater adoption and 338/e134
Smash integration; the prior 72 source commit itself is not recovered. Its cache
and save-report changes were reconstructed and checked against the accepted 72
behavior. Do not represent that reconstruction as an exact recovered source tree.

The linked native worker and low resident must reproduce accepted 72 code/data
apart from their actual twelve-byte source build label. Native VMU reservation
remains **73728 bytes**. Background and its 192KiB cache are separate existing
components; this test does not replace Standard, Background, disc or CDDA readers.
CE helpers retain their exact canonical SHA256 and actual `ab1b145b33b4` component
label. That unchanged helper is not an older replacement VMU worker.

Historically the owner requested a **manual ZIP** for this test; the standing
ZIP rule above now applies beyond that individual request. That historical
package required identical GUI bytes at `KUI/runtime.kui` and
`KUI/boot.kui`, BOTH valid ROOT activation slots, four matching Smash modules,
and the two exact accepted prepared CE helpers. Keep banks and all user data.
The GUI must embed those same four modules: an older embedded bundle can take
precedence over newer physical files. Validate actual packaged module bytes
through the production GUI admission path before delivery.

The GUI preserves the 338 removal of the separate pre-splash status painting and
shared mutable session/settings files, and uses current Main's engine 3 updater.
No new updater, worker-geometry, universal Background support or CE menu-return
fix is claimed by this diagnostic.

## Historical notes — superseded where contradicted above

The sections below record earlier work and failed candidates. They do not select
the current source, hardware acceptance result, updater engine or delivery recipe.

## Historical updater-only integration and preserved baseline

The source baseline is published main
`0045dd96937ee7485ecd4fe0432b28babea8646a`. This integration ports the updater
without merging the recovered ab1 loader/VMU/Smash development. The owner's
2026-11-04 instruction explicitly limits this merge to updater code.

| Area | Included change | Preservation boundary |
| --- | --- | --- |
| Installed versions | Checked banks, selection records, restart and rollback | Existing root readers and their absence remain shared |
| Package admission | Bounded namespace, sparse inheritance, old26/old34 compatibility | No exact-count gate and no new optional modules |
| Test selection | Folder browsing and one embedded .kup per ZIP | Legacy manual-copy ZIPs require conversion |
| GUI restart | Fully verify/reload selected GUI directly | Updates action120; restart action126 |
| Module paths | Three bank-aware existence checks in the existing launcher | No title-specific routing or new backend selection |
| Reader admission | Exact verified Standard/CDDA identities in the GUI | No reader code, build flags, memory geometry or binary changes |
| Root migration | Preserve system/optional boot override, then copy runtime | No timing-sensitive button required; all user files retained |

`docs/evidence/updater-preserved-main-source.json` records main's protected
source blobs and the four deliberately reviewed GUI glue paths. All other
protected sources and reader recipes must match main byte for byte. The four
binding files under resources/updater-bindings retain exact admission for the
already installed 233,964-byte Standard reader and native CDDA aliases.
These manifests are not permission to replace readers or infer an allowlist
from arbitrary SD files.

The owner confirmed that the earlier root repair GUI06cbd036bf0d booted and
resolved the reported cohort error. That binary remains their working repair;
this source-only main integration is a separate narrow port. No replacement
reader or new console test matrix is required. The owner reported a longer
than desired installed-version selection screen; this merge does not claim
to resolve its latency. A completed console CDDA-package round trip and
universal in-game return are not established by the root-boot confirmation.

The failed full-cohort updater substituted a wrong Standard reader and added
presence-sensitive modules. Its release/build recipes are not included here.
GUI-only packages and the manual root repair contain no KUI/apps files.
Readers, VMUs, journals, game metadata and settings are left in place.

The accepted compact 72-KiB VMU and combined284-KiB/cache192-KiB installations
remain distinct from VMU-only operation. This updater does not change any
service reservation, promote session-controls variants or add a universal
cacheless profile. Native/disc/CDDA/WinCE support remains route-specific.

## Current Smash test branch

The latest tested candidate failed hardware acceptance on 2026-11-05
(the running build ID was not provided): collection startup improved to 8 seconds, but Phantasy Star II
took 29 seconds and Shining Force 30 seconds to reach Start Game. Virtua Cop 2
loading and collection-menu return both failed. No unified four-game success,
native selection speedup, VC2 transition fix or CE menu return is accepted.
Host packaging, CRC and execution-model checks do not supersede these results.
See the hardware result at the top of `shared-launch-next-test.md` before using
the historical candidate description below.

Main remains758f62c43d76; the following is test-branch work, not a claim that
these game changes have been merged or accepted on the console. The owner
reported15-second collection startup,15–20-second native selection delays,
VC2 stopping and Swirl parking on return with the136 GUI-only delivery.
That delivery inherited root modules without establishing the actual cohort.

The next Main26 GUI update contains four compressed same-commit Smash stages;
each CE stage contains its matched raw helper. Root Standard/Background/disc
readers and raw helper files remain unchanged. Actual linked bundle references,
module/helper bodies and GUI routing must be checked, not just package headers.
The old26-role root dispatcher must still cold-boot the new GUI receipt.

Retain the confirmed10ef virtual-VRAM halfword-copy helper. Its ab1 runtime
body differs only in its build label. Normal CE children restore that direct
E0 terminal context and omit the later unqualified low return observer. CE
collection-menu return remains unimplemented; VC2 cold entry remains pending
console confirmation. Do not claim either was fixed by host admission tests.

Native cold transitions can reuse an original CRC-checked MDE read through
temporary1,848,288-byte scratch, followed by fresh complete source SHA admission.
Persistent72-KiB worker geometry is unchanged. Hot GUI mapping deferral requires
the new stage's complete-source-owner contract; old/missing/ambiguous proofs
retain fresh preflight. Capsule I/O now uses32KiB windows with4KiB fallback.
Refer to docs/shared-launch-next-test.md for the test scope and evidence limits.

## Robust updater v2 follow-up

The next updater-only change fixes the contract rather than adding another
catalog exception. The source remains the published-main updater; no reader,
stage, memory geometry or reader recipe is rebuilt or merged here.

Partial packages materialize a checked snapshot of the actual running ROOT or
BANK plus intended changes. FULL packages are independent of the prior bank,
can replace corrupt prior files/receipts, and preserve absence for omitted
software. Component builds are independent; configuration/content determines
package and snapshot identities. Raw helpers, official audio/assets and data
catalogues are supported. The current C consumer preflights every generated
KUP before delivery; default test/release producer paths create v2.

Root engine2 is a one-time setup requirement. Its startup floor skips older
GUI banks instead of reinstalling their decoder. Normal tests then install a
standalone KUP and restart directly. The current136 GUI adoption preserves
all its game/UI code and startup reporting, ports only Main updater code,
and uses the exact26 original module/helper binaries without rebuilding them.
That adoption is a test deliverable, not a merge of its game code into Main.

## Startup latency follow-up

The owner reported about five seconds at the pre-splash version-selection
screen. There is no fixed delay in that function. Current code could reread
one refused multi-MiB bank GUI for both activation slots, rescan the EMPTY
slot after validation, and remount an already pinned boot device for discovery.
The updater-only follow-up deduplicates refused GUI sources after each slot's
handoff attempt, reuses the checked slot offset, uses the existing equivalent
fast CRC only in updater paths, and opens the pinned transport directly.
KUI/updater-startup.txt records phase timings so another video is unnecessary.
Cold selection still reads and verifies a distinct bank GUI once; no console
timing improvement is asserted from host read-budget or integrity tests.

## The stand-alone New reader with SCI3, runs and the call rule, 8ba142e721b5, 2026-12-22

The owner made the call rule the default for Background loading New with Virtual VMU Off and CD music Off
("Yes, go for it", 22 December; [record](bgcall-delivered.md)). Console: Dead or Alive 2 passed the owner's
frame gate ([result](bgcall-result.md): longest call 6.89 ms, intro smooth, 42% less time inside calls a sector,
reads 6% slower, counted by the owner with one CRC and one token retry); Star Wars Demolition and Vigilante 8:
Second Offense held every call under 8 ms ([result](bgcall-games-result.md); no baseline with CD music Off).
**`retail-native-standalone.kui` build `8ba142e721b5` (sha256
`0ea34d21fde40699c65683293d38d3f5da9267dcb8ae565603aa5972b7db93f0`, 76,232 bytes, payload CRC32 `BD31B1E7`) is
the distributed stand-alone New reader**, the exact bytes the console ran, read timer included. Its parent
`0b657f02…` is what `tools/build_vga_sd.py` still makes for this role; `tools/build_standalone_runs.py
--revision ab14b1b1` rebuilds this one. `reader_inputs_sha256` becomes
`a3f1f65251ac119b712fa120137ad4959e4022ad42707a39c4539ce237b799f4`
([proof](evidence/bgcall-delivered/proof.txt)). Commit `ab14b1b1` must stay reachable: merge with a merge
commit. Not run: other games, long sessions, saves. CD music On, Virtual VMU On, Legacy and Plain readers are
unchanged and have no runs.

## SCI4 in the distributed Standard reader without the virtual VMU, 9209cc9e1e42, 2026-12-20

The owner chose to exchange only the SD driver of the distributed `retail-physical.kui` for SCI4
([spec](sci4-off-delivered-spec.md)). Built by `tools/build_sci4_physical.py` from the reader's recorded
source with Main's VGA stage: the three other residents are the parent's bytes and every other word is
accounted for ([build record](evidence/sci4-off-delivered-build/README.md)). Console, 20 December
evening, Background loading Off, Virtual VMU Off, CD music Off
([record](evidence/sci4-off-delivered-test/console-2026-12-20.md)): Dead or Alive 2 on the same card
COST16 1,020 with the release's reader and 936 with the new module (8.2% less time per sector, 3.56 to
4.15 sectors per step); Skies of Arcadia's opening FMV played to its end. The owner: "I think if DOA2 and
Skies pass, we're probably good", then accepted it. **`retail-physical.kui` build `9209cc9e1e42` (sha256
`3110e06f0b1ea7f6993bec50a52c8bf7126d52b1a49cbd1840a2421b94c7fc18`, 100,284 bytes, payload CRC32
`08A51045`) is the distributed Virtual VMU Off Standard reader**; its stage and its SCIF, IDE and SCIA
residents keep `f8807cb16561`. Its parent `fa0ef218…` is what `tools/build_vga_sd.py` still makes for
this role.

The reader inputs gain exactly `tools/build_sci4_physical.py`, `Makefile.retail-physical-sci4-test` and
`src/experimental/sci3/sci3.c`; no existing input changed, so no other reader's inputs moved.
`reader_inputs_sha256` becomes `d26297d3bdd66cf57a4da26f8aceadd69afd2fcdbca2d748ce2e9d9151b50634`. From a
clean worktree, six SD readers rebuild to their distributed bytes with `tools/build_vga_sd.py --revision
5032d31d211d`, and this one with `tools/build_sci4_physical.py --revision 9209cc9e1e42`
([proof](evidence/sci4-off-delivered-accept/proof.txt)). That rebuild reads commit `9209cc9e` and must
stay reachable: merge its pull request with a merge commit, or tag that commit. Not run on the console:
launches through the module's IDE, SCIF and SCIA residents (the parent's bytes), other games, long
sessions.

- 21-22 December 2026 (CST): CD music on SCI3, built and delivered for stage C1, not console-tested. The standard
  CD music reader with SCI3 in its New low resident: build `0c3dccf39d6a`, SHA-256 `37159ab1…3b50d`, payload
  CRC-32 `C38D0BB1`. Control: the delivered `78b9fec622e6`. Host checks only; accepted readers keep their
  delivered bytes. Record: [cdda-sci3-c1-delivery.md](cdda-sci3-c1-delivery.md).

## CD music readers with SCI3 and runs, 24 December 2026

**Accepted by the owner on 24 December 2026** (chose "Accept them" on the question "Accept the run readers as your CD
music readers?"). They are manual-copy only, as the CD music readers before them. On K-UI `55e8593d95a2`:

| Reader | Games | Build |
|---|---|---|
| standard | every CD music game without a reader of its own | `5feb45896865` |
| cart | CART, Super Speed Racing | `3f236a39e576` |
| exp | Expendable, Millennium Soldier | `64aaf27f67c3` |
| f | Vanishing Point | `5f4ca741dcf0` |
| g | Cool Boarders Burrrn | `7fafa36ce7f1` |
| h | Vigilante 8 Second Battle | `da3eaa4922b6` |
| i | Disney's Magical Racing Tour | `e9718a3d2e29` |
| c | Lake Masters Pro | `41f8a3f1c956` |
| l | Redline Racer | `b8f5f7ae4986` |
| v | Viva Rock Vegas (PAL) | `8a2a75445dff` |
| j | Airforce Delta, Deadly Skies | `4c43369e3437` |

Console: seven games on the standard reader and ten on the others, one launch each, no fault page. 331,890 card blocks
came by runs; four runs ended on a failed check, all in UEFA Dream Soccer, and those blocks were read again. The owner found
Re-Volt "playable now, input lag is mostly gone" and Expendable "a LOT more playable". Records:
[cdda-run-build.md](cdda-run-build.md), [cdda-run-readers.md](cdda-run-readers.md).

- **The baseline for later builds** is [reader-builds-runs.txt](evidence/cdda-run-readers/reader-builds-runs.txt): when the
  reader-inputs hash moves, run `check-runs-readers.sh` beside it. The readers before them (`reader-builds-c3.txt`) stay
  valid as fallback; K-UI takes both files at each path. Kit I stays not accepted for Centipede (US).
- Known and open: input lag in Vanishing Point and Vigilante 8 Second Battle ([shelved.md](shelved.md)); Disney's music
  underruns, there before runs and not heard by the owner; Lake Masters Pro asked for no CD music in the time played, on either
  reader, so CD music in it is not shown.
- Not accepted, not run: the runs build of S (`3064c5959abc`, Looney Tunes Space Race EU). D and M have none.
- Not checked: long sessions, saves, the other regions of these games. The run code was read independently after acceptance,
  the same day ([cdda-run-review.md](cdda-run-review.md)): three rare faults, none seen in the 17 games, fixed in the
  readers of the next entry.

## CD music readers with the runs' three fixes, 24 December 2026

The eleven readers above, rebuilt with `KUI_CDDA_RUN_FIX=1` after the independent reads, take their place. K-UI `9697e21d4a05`. The owner, with
the files of the round: "Okay yeah if these look good, merge the new run reader with main". Record: [cdda-run-fix.md](cdda-run-fix.md).

- Readers: standard `1897440c59f4`, cart `39128c094353`, exp `8bcc660ce96e`, f `43846b92db87`, g `85afe0144d57`, h `74331c5ed4bb`,
  i `e2ee7a3bd001`, c `0c291a75ec0c`, l `398ae0c8307d`, v `c957e13a1490`, j `c8cc4d6aa6c2`.
- Console: UEFA Dream Soccer, Airforce Delta, Expendable and CART, one launch each; no bad run, no CRC error, no underrun, no fault page.
  The other seven carry the same run code and were not launched.
- **The baseline for later builds** is now [reader-builds-run-fix.txt](evidence/cdda-run-fix/reader-builds-run-fix.txt), with
  `check-run-fix-readers.sh` beside it. The readers above stay valid as fallback.
- Not accepted, not run: the fixed build of S (`5708ddc599b8`, Looney Tunes Space Race EU).
- The whole line goes to Main with this entry (pull request 45). CD music readers stay manual-copy only.

## Delivered, not accepted: CD music readers of 24 and 25 December 2026

Sent to the owner in one ZIP with K-UI `e842d183f6c4`. **None has run on a console.** Record:
[cdda-fixes-delivery.md](cdda-fixes-delivery.md).

- Readers: rows `4f931ddd3515`, sm `1b8a1fb3dd39`, m `9279b5b7d51b`, w `f82e93563063`, t `2d1c156bc592`, r `1a35e65b2b25`,
  vr `597176e37754`, pd202 `2109d2a0ef78`; and from the ZIPs before it b1 `9b45e89e94cc`, y `091554d03891`, s `5708ddc599b8`.
- **When the reader-inputs hash moves,** these are rebuilt and compared too, beside the accepted ones:
  [accepted-readers.txt](evidence/cdda-fixes-delivery/results/accepted-readers.txt) and
  [new-readers.txt](evidence/cdda-fixes-delivery/results/new-readers.txt) name each folder and SHA-256. The newest full list, 47
  files: [other-readers.txt](evidence/cdda-b2-build/results/other-readers.txt).
- The accepted readers above keep their bytes: 32 of 32 rebuilt the same, and 24 of 24 Windows CE recipes.
- File `m` replaces `914a28b493c2`, on which the Star Gladiator 2 trial played on 19 December. That build stays the way
  back for the trial.
- **File `m` again, `38a776620a43` with K-UI `91586fca9239`: console-run on 26 December.** Star Gladiator 2 (J, `3235BBF6`)
  and Plasma Sword (US `0B9BD71C`, Europe `F28415D1`) run past the Capcom logo with CD music; the owner: "The Star
  Gladiator fix worked" ([result](cdda-sg2-logo-memory.md#console-result-26-december-2026)). Keep this file for them; `9279b5b7d51b` freezes there.
- **The shared file of nine discs, `1d2c1d1df3ee` with K-UI `8a5fbcc53b51`:** delivered on 26 December in place of
  `4f931ddd3515`, for Speed Devils (Europe). **Console-run the same day:** the owner, "Speed Devils Europe is fixed"; the saved
  report has 43 seconds of music and no dropouts ([record](evidence/cdda-rows-early-shutdown/README.md)). Keep this file.
- **The B1 file, `f4515fbd0d9d` with K-UI `a4a604100142`:** delivered on 26 December in place of `9b45e89e94cc`, for Fire Pro
  Wrestling D (Japan)'s silent music. **Console-run the same day:** the music plays, with gaps: its buffer ran dry 61 times in
  69 s ([result](cdda-fire-pro-wrestling-d.md#console-result-26-december-2026)). The other five discs have not run on it;
  `9b45e89e94cc` stays their accepted build.
- **Fire Pro Wrestling D's own file, `9f98ffd68fd3` with K-UI `51b1fc82c79d`: console-run on 26 December.** 162 seconds of music
  and no gap ([result](cdda-fire-pro-wrestling-d.md)). Keep this file for it; `f4515fbd0d9d` has gaps there.
- **Roadsters (Europe, US), `e3ad7bb55cfe` with K-UI `8e4523f98fcf`: console-run on 26 December.** Both versions play, 107 and 95
  seconds of music and no gap ([result](cdda-roadsters-reboot.md#result-26-december-2026)). The same reader without its crash
  page, `e4f2d9876aca`, took its place and is accepted on 27 December on the owner's word (no report). Keep `e4f2d9876aca`.
- **The B2 file, `ff76b427d4c2` with K-UI `34d0631a92ed`: console-run on 27 December.** Reel Fishing Wild (US) and Virtual-On (US, Japan)
  are accepted; their reports show no dropouts. Keep this file for the three. South Park Rally (US) stopped at its first controller transfer
  ([result](cdda-b2-build.md#console-result-27-december-2026)).
- **The file `mk`, `8ad13adec18f` with K-UI `bb1e4616e537`: console-run on 27 December.** South Park Rally (US) is accepted on the owner's
  word, "worked fine". Mortal Kombat Gold (US, V1.006) plays with music and short dropouts, because the game takes the music's two sound channels.
  V1.001 did not start: K-UI had too little free memory for its check ([result](cdda-mk-gold-study.md)). Keep this file for the three.
  Its successor `dfd2c53fd015` with K-UI `5ea69e1572cb` has the fix for both and is accepted: both US versions play, no channel taken, no
  dry buffer. It takes the place of `8ad13adec18f`; keep it for the three.
- **The file `ggx`, `264290f1b7ce` with K-UI `c720c8237f47`: console-run on 27 December and accepted.** Guilty Gear X (Japan) plays with music in
  its fights: no start again, no dry buffer, no read error ([result](evidence/cdda-ggx-clock-build/README.md#the-console-round-27-december-2026)).
  It takes the place of `a0cc89187fe1`; keep it for this disc.
- **The file `mke`, `174f6ed7ddbc` with K-UI `9c5b7a5da889`: console-run on 27 December and accepted.** Mortal Kombat Gold (Europe) plays with
  music: 201 s, no dry buffer, no channel taken ([result](evidence/cdda-mk-gold-europe-build/README.md#the-console-round-27-december-2026)). Keep it for this disc.
- **The file `ggs`, `ed9fb52cc180` with K-UI `486945561b22`: console-run on 27 December.** The sample disc of Guilty Gear X (Japan) starts and plays with music, with nine
  short gaps in 205 s; the full game's file has none ([result](evidence/cdda-ggs-guard-build/README.md#the-console-round-27-december-2026)). `c7ca9d80b2e7` stops at the start.
  [Its successor](evidence/cdda-ggs-timer-build/README.md#result-27-december-2026) `419e4b7611b9` with K-UI `280b03a9201e` is accepted the same day: 230 s, no gap. It takes the place of both; keep it for this disc.
- **The file `spe`, `f3c4b9c57ef5` with K-UI `512ec5825ea2`: console-run on 27 December, not accepted.** South Park Rally (Europe) starts and shows its own
  "cannot play" page, for a US console on a TV cable ([record](evidence/cdda-south-park-europe-build/README.md)). Its successor `d94198d6b3f1` with K-UI `38f4a2f549a3` has the fix
  and is console-run the same day: it plays, no gap in 171 s ([result](evidence/cdda-deep-fighter-build/README.md#the-console-round-27-december-2026)). Keep `d94198d6b3f1` for this disc.
- **The file `df`, `1b6534f3ce23` with K-UI `38f4a2f549a3`: console-run on 27 December, counted as done by the owner the same day.** Keep it for these discs. Deep Fighter, disc 1: all four versions start; little
  music comes, which [is the game's own doing](cdda-deep-fighter-music.md) as far as the program shows ([result](evidence/cdda-deep-fighter-build/README.md#the-console-round-27-december-2026)).
- **The file `few`, `cd09ed622edc` with K-UI `f66f592f2d16`: built on 27 December for Fisheyes Wild (Japan), console-run the same day:** it plays, no gap in 96 s ([result](evidence/cdda-fisheyes-wild-build/README.md#the-console-round-27-december-2026)). Keep it for this disc.
- **The file `sdo`, `3e028b33f6ed` with K-UI `fdcf8065eec0`: built on 27 December for Speed Devils Online (Europe), console-run and accepted the same day:** no gap in 194 s; the owner notes input lag, cause not known ([result](evidence/cdda-speed-devils-online-europe-build/README.md#the-console-round-27-december-2026)). Keep it for this disc.
- **The file `sdu`, `46dd1d7d0211` with K-UI `9c99ac4544a2`: built on 27 December for Speed Devils Online (US), console-run and accepted the same day:** no gap in 89 s; the owner notes input lag, cause not known ([result](evidence/cdda-speed-devils-online-us-build/README.md#the-console-round-27-december-2026)). Keep it for this disc.
- **The file `us`, `81bc89e6b7a3` with K-UI `1b6339077629`: built on 27 December for Looney Tunes Space Race (US) and Razor Freestyle Scooter (US), console-run and accepted by the owner the same day** ([record](evidence/cdda-us-twins-build/README.md#the-console-round-27-december-2026)).
- **K-UI `d245d546e405`: built on 27 December, not run on a console yet.** The 177 discs whose CD music plays start with it On, and the virtual VMU works only in the 21 games tested with it ([rules](game-defaults.md), [record](evidence/cdda-default-on/README.md)). No reader changed.
- **K-UI 3.0 RC2, `a41ab75b56b9`: [public as a prerelease](https://github.com/TacitusVox/K-UI-NeXT/releases/tag/v3.0.0-rc.2) since 27 December, on the owner's word. Console-run the same day: CD music in three games, and Power Stone 2 with the virtual VMU On and Background loading Off; [with both On, K-UI refuses Power Stone 2](evidence/kui-3.0-rc2/README.md), left so for now.** The 35 accepted CD music readers are in the release for the first time ([list](distribution-maintenance.md#cd-music-readers-of-regular-games)). SHA-256: `kui-3.0.0-rc.2-full.kup` `f9938d3ebfd7191b84f1cd968d460cc40369c588656da4a4a7a23159a943dddd`; `kui-3.0.0-rc.2-sd.zip` `d7bb7aa0ae5e1d485406ddffa1849372a188cbb22a3462e7489f3e52adabe1b4`. The published files are pinned in `config/release-acceptance/v3.0.0-rc.2.json`.

## The fix for a read that never ends, 39945c20773a, 1 January 2027

After a CRC error on a card that then answers late, a Toy Commander movie read on the standard CD music reader `1897440c59f4` can repeat for ever. This is shown on the host only; no console run is known to have hit it. The fix is a switch, off by default, so no accepted reader changes. The reader with it, `39945c20773a`, ran Toy Commander (US) on the console on 1 January; the owner: "as good as before. I'm happy with it." On the owner's word it takes the place of `1897440c59f4` in the distribution ([record](late-reread-fix.md)). That evening four more US discs played their CD music on it with no dropout, on K-UI `a70a9d79a899`: Sega GT, Soul Fighter, Xtreme Sports and Kao the Kangaroo ([runs](evidence/cdda-default-on/console-2027-01-01/README.md)). The owner noted a small lag in Sega GT; its cause is not known.

## CD music reader sm2, 9f5c2a7d1a29: on the console and accepted, 1 January 2027

Built for six programs that no reader starts, with K-UI `e6383b4df9b7`: NFL Blitz 2000 (US V2.000 and V1.002, Europe V1.006), NFL Blitz 2001 (US), Arabian Nights (US) and Record of Lodoss War (Japan V1.001). The first five load their sounds straight into sound memory, as Hydro Thunder does, and get the same fix. Arabian Nights and Lodoss War also ask for less memory. Every other CD music reader keeps its bytes. The same K-UI starts Mr. Driller (Japan) with Background loading and CD music Off. Why: [the diagnosis](cdda-few-tracks-failures.md); what was built and checked: [the record](evidence/cdda-sound-memory-2-build/README.md).

**Console-run the same evening and accepted by the owner:** "I just did the NFL Blitz games, POP, and Lodoss and all games worked well". NFL Blitz 2000 (V1.002), NFL Blitz 2001 and Arabian Nights played their CD track with no dropout, 2, 18 and 204 seconds by the time of each report. Lodoss War works too, but never asks for its CD track ([results](evidence/cdda-sound-memory-2-build/README.md#the-console-round-1-january-2027)). NFL Blitz 2000 V2.000 and the European version were not run. Keep this file for the six.

## CD music reader sm3, 23d4e4e0b050: on the console and accepted, 1 January 2027

Built for NBA Showtime (US V1.003 and Europe V1.001, the same program), with K-UI `cd5c23ea5103`. No earlier reader starts it: the game loads its sounds straight into sound memory, and its start-up moves the pointer to its controller library's lock. `sm3` is `sm2` with both changes for this game and nothing else; every other CD music reader keeps its bytes ([story](cdda-nba-showtime.md), [record](evidence/cdda-nba-showtime-build/README.md)).

**Console-run the same evening and accepted by the owner:** "NBA seems to work just fine". The US disc asked for its CD track 35 times, 49 seconds in all, with no dropout, no piece cut off and no read error ([results](evidence/cdda-nba-showtime-build/README.md#the-console-run-1-january-2027)). The track is the announcer's by all signs. The European disc was not run. Keep this file for the two.
