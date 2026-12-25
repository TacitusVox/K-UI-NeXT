<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Spec: the early SDK leftovers: Shutokou Battle's twin start-up

Written 19 December 2026 (CST). It follows the form of the early-SDK round
specs ([pd 1.07 round 4](cdda-early-sdk-pd107-round-4-spec.md)). **Not
built. Not run on a console.** For a build at high effort, in the same ZIP
as group E's round 3 ([its spec](cdda-group-e-round-3-spec.md)) and kit L's
fix ([its diagnosis](cdda-kit-l-redline-diagnosis.md)). The evidence is in
[`evidence/cdda-early-sdk-leftovers/`](evidence/cdda-early-sdk-leftovers/README.md).

Tags: [code] this repository's source at `0bc8f83d42a4`; [program] read in
the owner's programs, in place; [count] a host count; [record]; [console];
[estimate]; [inference]; [design] a choice made here.

## Owner decisions

1. **Put this round in the combined ZIP?** It is one K-UI-only change for
   one trial disc, Shutokou Battle (J, 6107134). Every reader keeps its
   bytes. Expected yield: 0 or 1 disc. Recommended: yes.
2. **Star Gladiator 2 (J, two pressings) and Plasma Sword (E, U).** Four
   discs with 62 CD tracks each. Each needs a mechanism with no precedent
   (section 2.2). Choose: a study first (Opus at max; the strongest model
   only with your go-ahead, after Opus has tried), or shelve them.
3. **Hydro Thunder (U).** Its launch could be opened with accepted
   machinery, but the game would then need the shelved sound-memory read
   (section 2.3). Recommended: leave it shelved with that read.
4. **My Trackman (J)** has the same twin start-up but only one CD track.
   It is not in this round. Adding it would need its own reading of which
   copy runs. Recommended: leave it out.

Redline Racer (J) is kit L's topic, in its own diagnosis. It is not here.

## In short

- **Group F's soundtrack discs** (four or more CD tracks): 23. Sixteen
  play: thirteen before, and since 19 December Airforce Delta (J, US) and
  Deadly Skies on kit J [record: `accepted-progress.md`]. Seven do not
  [count: `group-f-base.txt`].
- **The roadmap's six unnamed** were Airforce Delta (J), Airforce Delta
  (US), Deadly Skies, Hydro Thunder (U), Redline Racer (J) and Shutokou
  Battle (J). The first three now play.
- **Still refused or stopping, and why** (K-UI `0bc8f83d42a4`, standard
  reader `78b9fec622e6`'s real payload):

  | Row | Disc | CD tracks | K-UI's answer | Why |
  |---|---|---|---|---|
  | 1230 | Star Gladiator 2 (J, 6107181 V1.000) | 62 | POOL_OVERLAP | The SDK pool starts inside the 9 MB program |
  | 1231 | Star Gladiator 2 (J, T1204M V1.002) | 62 | POOL_OVERLAP | The same |
  | 890 | Plasma Sword (E, T7005D-50 V1.001) | 62 | POOL_OVERLAP | The same |
  | 891 | Plasma Sword (U, T1207N V1.001) | 62 | POOL_OVERLAP | The same |
  | 573 | Hydro Thunder (U, T-9702N V1.002) | 33 | UNSUPPORTED | pd 1.09 layout: root in a later form; heap call not proved |
  | 1146 | Shutokou Battle (J, trial, 6107134 V1.002) | 13 | UNSUPPORTED | Two identical start-up copies: two heap slots, two driver calls |
  | 987 | Redline Racer (J, T15002M) | 7 | READER_TOO_OLD on the standard reader | Routed to kit L, which stops at its allocator probe (other topic) |

- **The round chosen:** Shutokou Battle alone. One K-UI change, a "twin
  start-up row": for this one listed program, K-UI keeps the start-up copy
  the game runs and passes over the copy it never calls. It reuses the
  reviewed second-heap-start checks (`kui_vmu_native_heap_reviewed_reinit`,
  F-1 later kinds round 2) and the pd 1.09 layout.
- **No mechanism without precedent** in this round. The two pool-overlap
  pairs need one; they are not in it.
- **The reader does not change.** Its stage replays K-UI's record and
  proves the call again only on the record's slot [code].
- **Host what-if:** with the two checks relaxed for this program, its
  launch check goes from UNSUPPORTED to READY, first and repeat. No other
  row of the 426 changes [count: `probe-426-compare.txt`].
- **Console:** one launch of Shutokou Battle. No control.
- **Cost:** one K-UI build in the combined ZIP; about +0.5 to 1 KB of
  K-UI [estimate]. Build at high effort.

## 1. Baseline and scope

- **Base** [record: `accepted-progress.md`, 19 December]:
  - K-UI `0bc8f83d42a4`: 4,034,708 bytes; SHA-256
    `ccd5deab163ea848ae7e1be97ff93f8e3a3ad7f6267597aed7ea70ea67fe8320`;
    payload CRC-32 `3FB25AAE`. Accepted for kits C and J.
  - Standard CD music reader `78b9fec622e6`: 380,096 bytes; SHA-256
    `3d55f24fea397bf61829ac41559373767ed1a0f2e7c14fe276e6440cfcf84ec4`;
    payload CRC-32 `CBA66E0A`; word `0xFFA407FF`.
  - Kept: Expendable `1ad3ccc4bb61`, CART `be05b52800ec`, kits C
    `03257f9f6577`, F `0ccfad3329b7`, G `b3ece7eaa825`, H `b945d92b2d6a`,
    I `3a739b73687d`, J `f9f17ea86b5e`. Kits D and L as the other two
    topics decide.
- **The combined head.** This round's two commits go on the same branch
  as group E's round 3 and kit L's fix. Each topic keeps its own commits.
- **Conditions before commit 1:**
  1. Verify remote Main's head and merge it if it moved. Run
     `python3 tools/check_gui_lines.py` from the clean checkout and merge
     any line it names.
  2. Rebuild K-UI `0bc8f83d42a4` and the standard reader by their recipes
     and confirm their bytes (check 1).
- **In scope:** K-UI's record builder for pd 1.09 programs (the heap
  start-up and the layout's root search), K-UI's repeat key and launch
  log, and their host tests.
- **Not in scope:** any reader; the pool-overlap programs; Hydro Thunder
  (U); My Trackman; menus, start-up, branding, the updater.
- **By the owner's standing request of 5 December:** the checks in
  section 5 and no more. One independent read.

## 2. Each refused disc

### 2.1 Shutokou Battle (J, trial, 6107134): this round

The program: `1ST_READ.BIN`, 1,089,504 bytes, CRC-32 `8001924A`, SHA-256
`e7d61e11a1e917c7652dce944e75338173ff0b829ca0eb04625f0b9bada7ea41`. Its
sound driver is MANATEE 1998.08.31; no game heard so far uses that build
[program].

**Why K-UI refuses it** [count: `probes.txt`; code]:
- The program holds two copies of the system start-up: copy A at
  `8C0101A0` and copy B at `8C010340`, `0x146` bytes each. They differ
  only in two `BSR` displacements, and each pair reaches the same routine,
  `8C0102E8` [count: `twin-start.txt`].
- So there are two initializer slots: A's at `8C010278` (its `JSR` at
  `8C0101E8`) and B's at `8C010418` (its `JSR` at `8C010388`). Both hold
  the DIRECT32 initializer `8C0A9784` (release `8C0A98E4`). Both calls
  are proved, with the same pool: `8C42CAA0` + `0xBD3560`.
- `kui_vmu_native_heap_discover()` (`src/core/vmu_native_heap.c:200`)
  returns AMBIGUOUS when more than one slot's call is proved (line 249).
- Each copy also calls the pd 1.09 driver's API with the same buffers: A
  at `8C01020A`, B at `8C0103AA`; RX `8C127748`, TX `8C133768`.
  `pd109_from_bound()` (`src/core/vmu_native_layout.c:1020`) takes
  "today's first root form only" and refuses a second call (line 1073).
- So `discover()` in `vmu_native_resolution_cache.c` fails, and the
  launch check logs "Native reader: SDK not recognized; the stage would
  stop": UNSUPPORTED.

**Which copy runs** [program: `twin-start.txt`]:
- The only words naming the copies are a selector's two literals:
  `8C01072C` (A) and `8C010730` (B). The selector is at `8C0106A0`.
- The selector keeps R4 in R12 (`6C43` at `8C0106A6`). It loads copy B
  only where R12 is 1 (`8801 8B30` at `8C0106EC`); otherwise copy A.
- No word names the selector. Its one caller is a `BSR` at `8C0104A4` in
  the main routine. R13 is set to 0 just before (`ED00`), and the delay
  slot moves R13 to R4 (`64D3`). So R4 is 0, and the selector runs copy A.
- In this study's start-up model run, the game reached copy A's call (PR
  `8C0101EC`) with the live image equal to the file [count; that run's
  output was not kept].
- So copy B is never called [inference: a static reading; no model run
  reached a later point, and no console run has].
  *Corrected 25 December 2026:* copy B runs in ordinary play, each time the
  game starts its hardware again ([study](cdda-shutokou-trial-study.md)).

**The what-if** [count: `probe-scratch.patch`, `probes.txt`,
`probe-426-compare.txt`]. Two host-only lines pass over copy B's slot and
copy B's API call. Then:
- the layout: family 4, submit `8C048E5A`, root call `8C01020A`, RX
  `8C127748`, TX `8C133768`;
- the heap: family DIRECT32, initializer `8C0A9784`, slot `8C010278`;
  the call at `8C0101E8`, pool `8C42CAA0` + `0xBD3560`;
- the exits: the guarded scan, family 7;
- the launch check: READY first and repeat, "Native reader: controller
  pd 1.09", record `ff52c72de4577640f193c1822038a169a21490a09f68a4b8dff4eb713ec0c827`;
- over the 426, only row 1146 changes.

The patch names the program by size alone. The spec's change (section 3)
pins it by size and SHA-256 and checks every value.

### 2.2 Star Gladiator 2 (two) and Plasma Sword (two): a new mechanism

[count: `probes.txt` for 1230; `group-f-base.txt` for all four]
- Each program is about 9.07 MiB (1230 ends at `8C922B58`).
- The driver (pd 1.09), the heap and the exits are all found. 1230: heap
  slot `8C862DD8`, call `8C862D48`, initializer `8C8C5BC4`, pool
  `8C804EC0` + `0x7FB140` (to `8D000000`).
- The pool starts inside the program. About 1.1 MB of non-zero program
  bytes lie past the pool's start, the start-up call and the initializer
  among them. K-UI refuses with POOL_OVERLAP: "the SDK pool overlaps the
  live executable".
- On a console, K-UI has about 7.87 MB free for a program. It reads a
  larger one in pieces and looks for the controller's code by its words.
  Those words are pd 1.50's; pd 1.09's are not looked for. So on a
  console the answer would be "can't recognize this game's system
  library" [inference: from the large-program path's code; not run].
- **What it would need** (no precedent):
  - a K-UI check of a program it cannot hold whole;
  - a reader lease that is not at the pool's bottom, or a proof that the
    program's bytes there are dead once the game runs.
- Not in this round. Owner decision 2.

### 2.3 Hydro Thunder (U, T-9702N V1.002)

[count: `probes.txt`; record: `cdda-cl-batch2-review.md`, `shelved.md`]
- pd 1.09's layout refuses: the driver is found, but its root call is in
  a later form than the first.
- The heap is found (slot `8C0A89E0`, initializer `8C1D9E04`), but no call
  is proved. Hydro Thunder (PAL) has a start-up row for this.
- Both could be opened with accepted machinery (a layout form and a start
  row).
- But the US game reads `WRAP.KAT` into sound memory at `00830040`.
  That needs the sound-memory read, which is shelved. Hydro Thunder (PAL)
  fails even with CD music Off, and Roadsters' reboot with that read is
  not diagnosed.
- So opening its launch would only move its stop. Owner decision 3.
  *Corrected 25 December 2026:* true then. With the new fix for the sound
  files it is worth opening, in two places of K-UI alone
  ([study](cdda-sound-memory-games-study.md)).

### 2.4 Redline Racer (J)

Routed to kit L, which stops at its allocator probe. That is
[kit L's diagnosis](cdda-kit-l-redline-diagnosis.md), not this spec.

### 2.5 My Trackman (J, T37001M): same shape, not a soundtrack disc

[count: `probes.txt`] Its heap is ambiguous the same way: slots
`8C010714` and `8C010874`, both proved, pool `8CB6D3E0` + `0x492C20`. Its
layout passes. It has one CD track. Not in this round (owner decision 4).

## 3. The change

### 3.1 The switch

`KUI_NATIVE_TWIN_START`, default 0. Set only for K-UI's own objects in
`Makefile.dc`, never in a reader's recipe [design]. With it off, every
object compiles as today.

Guards, at the top of `vmu_native_heap.c`, `vmu_native_layout.c` and
`vmu_native_resolution_cache.c`:

```c
#ifndef KUI_NATIVE_TWIN_START
#define KUI_NATIVE_TWIN_START 0
#endif
```

and in `vmu_native_heap.c`:

```c
#if KUI_NATIVE_TWIN_START && !(KUI_VMU_NATIVE_HEAP_REVIEWED && \
    defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL)
#error "twin start-up rows use the reviewed call-row checks"
#endif
```

and in `vmu_native_resolution_cache.c`:

```c
#if KUI_NATIVE_TWIN_START && !KUI_NATIVE_EARLY_SDK_DISCOVERY
#error "twin start-up rows are pd 1.09 records: K-UI's record builder only"
#endif
```

K-UI's objects already have both [count: `switches.txt`:
`vmu_native_heap.o` has `KUI_NATIVE_HEAP_RESTART_CALL=1`;
`vmu_native_resolution_cache.o` and `vmu_native_layout.o` have
`KUI_NATIVE_EARLY_SDK_DISCOVERY=1`].

### 3.2 The row (`src/core/vmu_native_heap.c`, `include/kui/vmu_native_heap.h`)

In the header, under the switch:

```c
#if defined(KUI_NATIVE_TWIN_START) && KUI_NATIVE_TWIN_START
/* docs/cdda-early-sdk-leftovers-spec.md 3.2: a program with two identical
 * system start-up copies, of which it calls only the first. */
struct kui_vmu_native_twin_start {
    uint32_t bytes;uint8_t sha256[32];
    uint32_t slot,call,twin_slot,twin_call,pool,pool_bytes,api_call,twin_api_call;
};
const struct kui_vmu_native_twin_start *kui_vmu_native_twin_start_row(
    const uint8_t sha256[32],uint32_t image_bytes);
bool kui_vmu_native_heap_twin_start(const void *image,size_t n,uint32_t base,
    const uint8_t sha256[32],struct kui_vmu_native_heap *out);
#endif
```

In `vmu_native_heap.c`, after `kui_vmu_native_heap_reviewed_reinit()`:

```c
#if KUI_NATIVE_TWIN_START
static const struct kui_vmu_native_twin_start twin_start_rows[]={
    /* Shutokou Battle (J, trial, 6107134 V1.002) */
    {1089504u,{0xe7,0xd6,0x1e,0x11,0xa1,0xe9,0x17,0xc7,0x65,0x2d,0xce,0x94,0x4e,0x75,0x33,0x81,
               0x73,0xff,0x0b,0x82,0x9c,0xa0,0xeb,0x04,0x62,0x5f,0x0b,0x9b,0xad,0xa7,0xea,0x41},
     UINT32_C(0x8c010278),UINT32_C(0x8c0101e8),UINT32_C(0x8c010418),UINT32_C(0x8c010388),
     UINT32_C(0x8c42caa0),UINT32_C(0x00bd3560),UINT32_C(0x8c01020a),UINT32_C(0x8c0103aa)},
};
const struct kui_vmu_native_twin_start *kui_vmu_native_twin_start_row(
    const uint8_t sha256[32],uint32_t image_bytes) {
    for(size_t i=0;sha256 && i<sizeof(twin_start_rows)/sizeof(twin_start_rows[0]);i++)
        if(twin_start_rows[i].bytes==image_bytes && !memcmp(twin_start_rows[i].sha256,sha256,32u))
            return &twin_start_rows[i];
    return NULL;
}
bool kui_vmu_native_heap_twin_start(const void *image,size_t n,uint32_t base,
    const uint8_t sha256[32],struct kui_vmu_native_heap *out) {
    if(!image || !sha256 || !out || n>UINT32_MAX ||
       overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out))) return false;
    const struct kui_vmu_native_twin_start *row=kui_vmu_native_twin_start_row(sha256,(uint32_t)n);
    struct kui_vmu_native_heap ordinary;
    if(!row || kui_vmu_native_heap_discover(image,n,base,&ordinary)!=KUI_VMU_NATIVE_HEAP_AMBIGUOUS)
        return false;
    /* The one allocator, found as the discovery finds it: DIRECT32. */
    const uint8_t *p=image;struct kui_vmu_native_heap found={0};unsigned count=0;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=0x1d0u,2u,KUI_SCAN_2FE6|KUI_SCAN_741F,p,n,
        h16(p+at)==0x2fe6u || h16(p+at)==0x741fu) {
        uint16_t op=h16(p+at);
        bool dispatch=op==0x2fe6u && h16(p+at+2u)==0x6e53u;
        if(!dispatch && op!=0x741fu) continue;
        struct kui_vmu_native_heap h={0};
        if(dispatch?!candidate(p,n,base,at,&h):!direct_candidate(p,n,base,at,&h)) continue;
        if(++count>1u) return false;
        found=h;
    }
    if(count!=1u || found.family!=KUI_VMU_NATIVE_HEAP_DIRECT32) return false;
    /* Exactly the row's two pointer copies. */
    unsigned references=0u;
    KUI_SCAN_FOR(size_t,at,0,at<n && n-at>=4u,4u,KUI_SCAN_WORD,p,n,span(h32(p+at),2u)) {
        uint32_t value=h32(p+at),address=base+(uint32_t)at;
        if(!span(value,2u) || phys(value)!=phys(found.initializer)) continue;
        if(address!=row->slot && address!=row->twin_slot) return false;
        ++references;
    }
    /* Both calls proved, each at the row's address, each with the row's pool. */
    struct kui_vmu_native_heap kept,twin;struct kui_vmu_native_heap_call a,b;
    if(references!=2u ||
       !reviewed_slot(p,n,base,&found,row->slot,0u,0u,&kept) ||
       !reviewed_slot(p,n,base,&found,row->twin_slot,0u,0u,&twin) ||
       call_discover(image,n,&kept,&a REVIEWED_SKIP(0u))!=1 ||
       call_discover(image,n,&twin,&b REVIEWED_SKIP(0u))!=1 ||
       a.call!=row->call || b.call!=row->twin_call ||
       a.entry_begin!=row->pool || a.entry_bytes!=row->pool_bytes ||
       b.entry_begin!=row->pool || b.entry_bytes!=row->pool_bytes) return false;
    *out=kept;return true;
}
#endif
```

- It returns only the heap with the kept slot. The call proof in
  `discover()` then runs on that slot as on any program's [design]. So
  the record is the what-if's record.
- `reviewed_slot()` with data 0 is the call-row form of F-1 later kinds
  round 2 [code: `vmu_native_heap.c:1330`].
- The row is not in `reviewed_reinits[]` or `direct_restart_rows[]`.
  Those mean "the game starts its heap again", and K-UI asks a reader
  with bit 24 or bit 22 for them [code: `games_native_cache.inc` ~995 to
  1040]. Here the second copy never runs (2.1), so no reader bit is asked
  [design].

### 3.3 The record builder (`src/core/vmu_native_resolution_cache.c`)

In `discover()`, after `reviewed` is set (line ~600), under the switch:

```c
#if KUI_NATIVE_TWIN_START
    /* A twin start-up row (docs/cdda-early-sdk-leftovers-spec.md 3.3): a
     * pd 1.09 record only, only where the reviewed second start did not
     * take it. The kept slot alone: the call proof below runs on it. */
    if(heap==KUI_VMU_NATIVE_HEAP_AMBIGUOUS && early_sdk && kui_vmu_native_pd109(r->driver.family) &&
       kui_vmu_native_heap_twin_start(image,n,load,r->driver.image_sha256,&r->heap))
        heap=KUI_VMU_NATIVE_HEAP_FOUND;
#endif
```

`reviewed` stays false, so the ordinary call proof, release window and
exit scans run as for every program [code: lines 655 to 710].

### 3.4 The layout (`src/core/vmu_native_layout.c`)

In `pd109_from_bound()`, before the root search (line ~1066):

```c
#if KUI_NATIVE_TWIN_START
    const struct kui_vmu_native_twin_start *twin=
        kui_vmu_native_twin_start_row(d->image_sha256,d->image_bytes);
#endif
```

and in the root loop, after `uniform_root()` passes and before the
values are taken:

```c
#if KUI_NATIVE_TWIN_START
        /* The twin copy's call (spec 3.4): the row's address, after the
         * kept call, with the kept call's buffers. Any other second call
         * still refuses. */
        if(twin && found==1u && base+(uint32_t)s==twin->twin_api_call &&
           r.initializer_call==twin->api_call && raw_rx==rx && raw_tx==tx) continue;
#endif
```

- The scan goes upward, so A's call (`8C01020A`) is found first [count].
- `d->image_sha256` and `d->image_bytes` are set by pd 1.09's discovery
  before the layout runs [code: `vmu_native_discovery_pd109.c:216-224`].
- `vmu_native_layout.o` links against `vmu_native_heap.o` for the row
  lookup; both are K-UI objects.

### 3.5 The repeat key and the log (`src/apps/games_native_repeat.inc`, `games_native_cache.inc`)

In `native_repeat_key_text()`, after the pd 1.09 text:

```c
#if defined(KUI_NATIVE_TWIN_START) && KUI_NATIVE_TWIN_START
    /* A twin start-up row's record (docs/cdda-early-sdk-leftovers-spec.md
     * 3.5): its own key. The number is the table's version: a stored
     * record is replayed without these checks, so a change to a listed
     * row's values raises it. */
    static const char twin_text[]="twin start-up row 1";
    if(early_sdk && kui_vmu_native_twin_start_row(image_hash,map->boot_bytes))
        kui_sha256_update(&hash,twin_text,sizeof(twin_text));
#endif
```

In the launch check, where the record is admitted (beside "Native
reader: second heap call", ~line 1000), for fresh and stored records:

```c
#if defined(KUI_NATIVE_TWIN_START) && KUI_NATIVE_TWIN_START
    if(log && kui_vmu_native_twin_start_row(work->resolution.driver.image_sha256,
        work->resolution.driver.image_bytes))
        log("Native reader: twin start-up, first copy");
#endif
```

### 3.6 The reader: no change

[code: `replay_sdk_roles()`, `vmu_native_resolution_cache.c:831`]
- The stage decodes the record, checks its pin and the image's SHA-256,
  and replays the SDK roles.
- For a DIRECT32 record it proves the call again on the record's slot
  only (where the tail form applies) and compares it. It does not run the
  heap scan or the layout's root search again. So it never sees copy B.
- No reader recipe sets `KUI_NATIVE_TWIN_START`. Every reader keeps its
  bytes (check 2).

### 3.7 If copy B ever ran

[code; record: F-1 later kinds round 2 spec, 3.5]
- The stage points the kept slot at its low heap hook and patches the
  initializer's entry to the low terminal.
- Copy B would enter the initializer through its own slot. Any other
  entry to the initializer stops the game with the 0x100 page.
- So a wrong reading of 2.1 shows as a 0x100 page, not as silent damage
  [inference].

### 3.8 The lease and the pool

[count: `probes.txt`] The pool is `8C42CAA0` + `0xBD3560` (12.4 MB). The
reader's lease (0x47000, 284 KiB) comes from its bottom. Whether the game
fills its pool late is not known (section 8). If it hangs with no page,
read [lease-starves-pool.md](lease-starves-pool.md) first.

### 3.9 Room

K-UI: about +0.5 to 1 KB (one 60-byte row, one function, two short
branches, two strings). Readers: 0 [estimate].

## 4. Commits

One behaviour change per source commit; docs and evidence apart.

1. **Code behind the switch, off.** Sections 3.1 to 3.5, and the host
   test below. No `Makefile.dc` line. K-UI's bytes equal the base build's
   for the same build label [design; check 3].
2. **Turn it on for K-UI** (the behaviour change). In `Makefile.dc`,
   after the pd 1.09 block (~line 437):

   ```make
   # Twin start-up rows (docs/cdda-early-sdk-leftovers-spec.md 3): K-UI's
   # record builder, repeat key and launch check only. Never in a reader's
   # recipe.
   GUI_TWIN_START_OBJECTS := build/dc/src/core/vmu_native_heap.o \
       build/dc/src/core/vmu_native_layout.o build/dc/src/core/vmu_native_resolution_cache.o \
       build/dc/src/apps/games_retail.o
   $(GUI_TWIN_START_OBJECTS): CPPFLAGS += -DKUI_NATIVE_TWIN_START=1
   $(GUI_TWIN_START_OBJECTS): Makefile.dc
   ```
3. **Docs and evidence** (separate): the build record and its evidence.

**The host test** (commit 1, run with the switch on):
`tests/test_vmu_native_twin_start.c`, target `test-native-twin-start`.
- Authored: a program with two copies of an authored DIRECT32 start-up
  and two API calls with the same buffers, under an authored row. It
  passes, with the kept slot and the call's values.
- One refusal for each line of 3.2: not listed; ordinary discovery not
  AMBIGUOUS; a second allocator; a third pointer copy; a moved slot; a
  call at another address; another pool.
- For 3.4: the twin call at another address refuses; other buffers
  refuse; a third call refuses.
- Original-backed, where `KUI_TEST_TWIN_1146` names the owner's
  `1ST_READ.BIN`: the row passes, and the layout and record equal 2.1's.

## 5. Checks for the build

These and no more. The originals are read in place.

1. **The base.** K-UI `0bc8f83d42a4` and the standard reader rebuilt by
   their recipes have their recorded bytes (section 1).
2. **Every reader unchanged.** At each commit, every reader in the
   package rebuilds to its delivered bytes: the standard reader, Expendable,
   CART, and kits C, F, G, H, I and J (and D and L as their topics
   decide). If `config/distribution.json`'s reader-inputs hash moves (this
   round edits reader source files), this check is what shows it is
   harmless. Beside it, `vmu_native_heap.c`, `vmu_native_layout.c` and
   `vmu_native_resolution_cache.c`, preprocessed with the standard
   reader's switches, equal the base's.
3. **K-UI unchanged at commit 1.** Same build label, same bytes as the
   base.
4. **Step 0 over the 426** (original-backed;
   `evidence/cdda-cl-batch2-failure/real_route_prod.sh` with the build's
   make log and the packaged reader's bytes; this folder's `compare.py`),
   base against the combined head:
   - this round's commit 2: only 1146 moves, UNSUPPORTED to READY, first
     and repeat, with "twin start-up, first copy";
   - its families as 2.1 (driver 4, heap DIRECT32, exits 7), its call and
     pool as the row; its record digest equals the what-if's
     (`ff52c72d…`). Only the stored key differs, by the new text;
   - at the combined head: the rows that move are exactly the union of
     the three specs' targets. Every other row is equal, result and record.
5. **The stage's replay.** Shutokou's record, written by the build's
   launch check, is accepted by `kui_vmu_native_resolution_cache_replay()`
   compiled from the same tree with the standard reader's stage switches
   (the pd 1.07 round 4 spec's `stage_replay.sh`, pointed at this row).
6. **The real launcher path.** The production admission over the actual
   packaged module bytes: `make verify-gui` and `make
   test-shared-game-launch`, and K-UI's launch check on the packaged
   standard reader's payload (check 4 uses it).
7. **VGA.** `make test-game-vga` at the combined head. No reader is
   rebuilt for this round, so its handoff is check 2's bytes.
8. **GUI lines.** `python3 tools/check_gui_lines.py` passes at the
   combined head before the K-UI is built for delivery.
9. **Room** within 3.9's estimate; stop and ask if K-UI grows more than
   2 KB from this round.

One independent read of the two source commits.

## 6. Delivery

In the combined manual-copy ZIP with the other two topics. This round
adds only K-UI changes: the ZIP's identical `KUI/boot.kui` and
`KUI/runtime.kui`. No reader file changes for this round. The way back is
K-UI `0bc8f83d42a4`.

## 7. The console round

Background loading New (X), CD music On, Virtual VMU Off. A cold CD boot
from the copied root. Confirm the Diagnostics line names the new K-UI.
Bring back `KUI/SURVEY/STREAM.TXT`.

| Run | Disc | Before | Look for |
|---|---|---|---|
| 1 | Shutokou Battle (J, trial, 6107134 V1.002), CRC-32 `8001924A` | Refused: "SDK not recognized" | The game starts and the pad works. Music for a few minutes, through a race if the trial has one |

- **One launch.** AGENTS.md, 15 December.
- **No control** [design]. AGENTS.md (13 December): a change that
  reaches only named programs needs no control when host checks show
  every other program's route, record and reader bytes unchanged. Checks
  2 and 4 show that. The other two topics bring their own controls.

**The decision it answers:** does a pd 1.09 program with a twin start-up,
admitted through its first copy, play with the CD music reader beside it?

**Expected** [inference]: it starts and the pad works. The music depends
on MANATEE 1998.08.31, which no heard game uses.

| Result | Meaning | Next |
|---|---|---|
| "SDK not recognized" | The row did not match | Check the Diagnostics line; then the host trace of 3.2 and 3.4 |
| The 0x100 page | Copy B ran after all (3.7) | Note the page's GAME PR. The reading of 2.1 was wrong: a diagnosis |
| A stop page before the game | The hook's guard or the stage's replay | The page's code names the check |
| A hang with no page | A lease that starves the pool, or the game's own | [lease-starves-pool.md](lease-starves-pool.md) first; then Background loading Off |
| Plays, music silent or broken | The sound driver build | Note it; a study if the owner wants |

## 8. Not established

- That copy B never runs: a static reading. No model or console run
  reached past the start-up.
- The lease's effect on the game's pool in play.
- CD music Off, repeat launches, Virtual VMU On.
- Older MANATEE builds and their ports: not read.
- Whether the full retail Shutokou Battle shares this shape: it is not in
  the corpus.
  *Corrected 25 December 2026:* it is among the owner's programs
  (`T30801M`), and it does not have this shape
  ([study](cdda-shutokou-trial-study.md)).
- Star Gladiator 2 and Plasma Sword on a console: the large-program
  answer in 2.2 is read from code, not run.

## 9. Model and effort

- **Build** (commits 1 and 2, checks): Opus, high. It reuses the reviewed
  call-row checks and the pd 1.09 layout.
- **Independent read:** Opus, high.
- **Packaging and records:** medium.
- **A console stop:** medium where the page names the check; max only for
  a stop whose cause the page does not show. The strongest model only
  with the owner's go-ahead.
- **A study of 2.2** (owner decision 2): Opus at max, as a mechanism with
  no precedent. Ultracode off.

## Correction after the independent read (19 December 2026)

- **Section 2.1's premise is wrong** [count]. The game reaches the
  start-up selector at 8C0104A4 three ways, not one. Two `bra 8C0104A4`
  back-edges (at 8C01058C and 8C01065C) enter it with R13 = R12 = 1
  (`mov #1,r12` at 8C0105CA, `mov r12,r13` at 8C01057C and in the delay
  slot at 8C010658). The selector then calls copy B, which runs the
  initializer and the pd 1.09 API call again.
- **What starts those paths** [inference]: the first looks like the soft
  reset (button mask 0x0606, then Start). The second runs when bit 4 of
  a game flag is set, with no button press. Both call the shutdown
  routine 8C0A953E first, so they are start-up restarts.
  *Corrected 25 December 2026:* the flag is mask 4 (bit 2), not bit 4. It is
  set at `8C01A1AE` when a race ends
  ([study](cdda-shutokou-trial-study.md)).
- **Effect:** with the twin row, the game would stop on the 0x100 page
  at such a restart. K-UI already refuses second starts before launch.
- **Decision (owner, 19 December):** pull Shutokou out of the round.
  `f38348df` reverts `2f90c2cf`; the code from `b4100b68` stays in,
  switched off. K-UI refuses Shutokou again.
- **A later fix** would treat it as a restart program: a reader that
  publishes the restart bits and copes with the second pd 1.09 API
  call. That needs its own spec.
  *Corrected 25 December 2026:* that fix is specified now, with a reader
  file of its own ([study](cdda-shutokou-trial-study.md)).
