<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Native CD music integration notes · private A–L handoff

These are twelve independent candidates. No combined binary has been built or qualified. Source comparisons use the E1b receipt at `e47ba8ed`. The original Re-Volt control is `d485bb93f67b` (GUI CRC32 `19F784EE`, reader `74721B53`).

## Delivered pins and capability assignments

A single pin covers both components. Split pins list GUI first. Numbers in the third column are zero-based bits in `KUIXRL01` at payload offset `0x150` unless otherwise indicated.

| Kit | Source | Added capability |
|---|---|---|
| A | `592990d24355` | 20 Viva, 19 DIRECT32 suffix |
| B | `24cd3c22df29` | 18 Exit J root, 10 family 22 |
| C | `03257f9f6577` | 14 Lake Masters, 13 inputs |
| D | `1926a68fb9b8` | Separate `KUINMP01` v2, 224 slots |
| E | `d485bb93f67b` / `247d7006651a` | PAL Hydro reader only |
| F | `0ccfad3329b7` | 17 Vanishing Point |
| G | `b3ece7eaa825` | 15 Burrrn, 12 family 24 |
| H | `c4035efd4aab` / `b945d92b2d6a` | 13 family 25, V8J |
| I | `3a739b73687d` | 16 Disney and Centipede |
| J | `462a757c02f1` / `f9f17ea86b5e` | `KUIXRL02` bit 0, Airforce |
| K | `f87129fa4b17` | `KUIXRL02` bit 1, US Hydro |
| L | `273f0f6037af` | 11 Redline |

## Where the sources overlap

- A’s D11 and B’s R14 both assign layout selector **6**. F’s D10 occupies **7**. Give R14 a distinct value throughout discovery, diagnostics and replay. Keep A’s exact MH2 wrapper proof and D11 key separate.
- B, G and H each redefine the last exit family and masks. The exit-only union is `0x37FF`. Bit 11 belongs to L, so family 23 must still fail. Retain B’s root requirement, G’s restart-call requirement and DIRECT restart exclusion, and H’s GUI gate. Compose the split startup flags across A/C/F/I/L. The published words OR to `FFBFFFFF` from E1b’s `FFA003FF`. This is arithmetic only. Bit 22 stays clear.
- J and K each define the same extension header and publisher at payload `0x0F0`. One v1 record can carry both bits. E and K also define the same `kui_native_hydro_sound_route` function. Keep separate PAL and US identity and startup predicates before sharing sound-bank bounds and ring exclusions.
- Preserve cache kinds 7/8/9 for Viva/Lake/Vanishing Point and their canonical record checks. J’s computed layout v3 uses whole-image row keys. Keep the final GUI’s explicit UNSUPPORTED result for a failed row check. A’s six-byte suffix has a separate key and loads every byte. Keep H’s GUI tail recheck and I’s full clear bounds and Centipede-only stack check.
- D’s map at `0x160` reduces the passive span to `0x10D00`. Recheck linked margins with C’s 13-input stride and J’s computed layouts, F’s deferred clear, startup ownership and controller replay.

## Regression baseline and remaining scope

Across twelve independent 426-image runs, all 199 E1b READY records retained their digests and repeat outcomes (197 hits). Reader CRC contributes to cache keys. Retest old-key coexistence and cold/repeat paths after relinking. New READY entries that rebuilt on repeat were B 1370, F 1395/1396, I 131/1432/1433, K 573 and L 987.

The union reached READY for 220/426 images, including 134/183 with at least four audio tracks. READY measures launcher admission only. Among those 183, **49** remain outside the union.

- **16** E2 images without a proven SDK allocator startup, including Deep Fighter and TrickStyle.
- **10** placement failures, six overlaps and four undersized pools.
- **23** other unsupported images, including menu discs, 4 Wheel Thunder, Guilty Gear X, the original Marionette Handler and shelved Roadsters.

Looney Tunes and Rogue Spear already have READY launchers. Their secondary programs remain separate work outside the 49.
