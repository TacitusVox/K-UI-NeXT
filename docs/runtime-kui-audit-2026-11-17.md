<!-- SPDX-License-Identifier: GPL-3.0-only -->
# runtime.kui size audit, 17 November 2026

Status: **read-only audit, host measurements only, nothing changed.**

- Measured against the test-ZIP-2 GUI, build `5eece4b72a35`: 2,350,288 bytes,
  built without the embedded Smash bundle.
- K-UI builds made since (the installed `1ea24df141e9`, built with
  `tools/build_distribution_gui.sh --candidate`) carry the Smash bundle and
  400+ more commits. Re-measure on the build in question before acting on any
  number.

How it was made:
- Six finder lenses produced 57 claims.
- Eleven merged topics were then each checked by one adversarial verifier,
  who relinked the release objects in scratch.
- The -O2/-Os question, the unused icons, the floating-point `sscanf` and the
  KOS console output were checked by two verifiers each.
- The whole-GUI -Os figure (423,116 bytes, 18%) was measured by the main
  session and includes protected objects.

Read with: [the optimization handoff](optimization-fable-handoff.md).

---

# Is anything in boot.kui / runtime.kui superfluous?

Everything below was measured against the GUI you were given, build **5eece4b72a35**. runtime.kui is 2,350,288 B, and boot.kui is identical. Each verifier first relinked the release object list in a scratch folder and got a payload byte-identical to your release (sha aa4369c0f1cc9cef). Nothing in the repository was changed. Load times use your measured 545 KiB/s; reading the whole GUI takes about 4.21 s.

## Bottom line

| Tier | runtime.kui saving | Load time saved per boot | What you lose |
|---|---|---|---|
| **A. Free wins** (unprotected) | ~77 KB (3.3%) | ~0.14 s | Nothing visible |
| **B. Free, but in protected code** | ~40 KB more | ~0.07 s | Nothing visible, but needs your explicit scope approval |
| **C. Developer/diagnostic tools** (SCI probe, GUI bench copy, recovery probes, salvage trials) | ~125 KB | ~0.22 s | Tools you may or may not use |
| **D. Working features** (storage tests, compressed export, BBA/LAN, DS-ripper import, BMP) | ~100 KB | ~0.18 s | Real features |
| **E. -Os on unprotected, non-hot code** | ~200 KB (estimate) | ~0.36 s | CPU speed, not features |

- **Tier A** is what genuinely counts as superfluous. It is mostly KOS and newlib library code that can never run in the GUI.
- **Tier C** is your call. Each of these is a finished or unfinished research tool, not leftover AI code. The GUI bench is also an exact duplicate of the boot CD's bench.
- **Tier D** is not slop. These are reachable, documented features, so dropping them is only worth it if you never use them.
- **Tier E** is not removal. It trades speed for size: one verifier measured shell_draw.o at -Os making menu redraws 55-66% slower, so that object must stay -O2.

**Overlap:**
- Code you remove would otherwise also have shrunk under -Os. If you take both C and E, E shrinks by roughly 15-25 KB (estimate).
- Tiers A and B are almost all prebuilt KOS/newlib code, which -Os does not touch, so they add to E at nearly full value.
- Taking everything: about 520 KB (~22%), roughly 0.9 s of the ~4.2 s read.
- Taking only what is truly free: about 77 KB, 0.14 s.

**Why file numbers jump around:** the KOS linker script pads the end of .text up to an 8 KiB boundary. In this build that gap is 4,828 B. As a result:
- A single cut's file saving moves in 8 KiB steps.
- "Content" bytes are the stable figure.
- Combined cuts must be measured together, not added up. Removing the padding (item A6) makes later savings byte-exact.

## Ranked table

| # | Item | File saving (runtime.kui; boot.kui same) | RAM saving | What you lose | Risk | Protected? | Verified by |
|---|---|---|---|---|---|---|---|
| 1 | Build unprotected, non-hot objects at -Os (keep shell_draw.o, decoders and the ~95-99 KB of protected objects at -O2) | ~200 KB est.<br>244,060 measured on an older build with shell_draw.o included | same as file | Slower code. With shell_draw.o at -Os, menu redraw takes about 10-13 ms more per frame | medium | partly. Protected objects must stay -O2 | 2 verifiers on the older build (one refuted it because of shell_draw.o speed). Whole-GUI -Os, measured by the main session, saves 423,116 B but includes protected objects. |
| 2 | SCI async probe (Storage tests row 9) | 59,396 | 172,000 | A developer read-test page and its JSON reports | low | no | 1 |
| 3 | Storage tests (Quick/Compare/Soak, History) | 39,492 | 340,352 | The in-GUI SD speed test you have used | low | no | 1 |
| 4 | BBA/LAN adapter support (includes #12) | 35,272 | 43,492 | Inspect adapter and Test network for BBA/LAN | low | no | 1 |
| 5 | KOS /vmu VFS stub (fs_vmu_init/shutdown no-ops) | 27,308 | 27,376 | Nothing | low | **yes**. It runs in KOS start-up and in arch_exec shutdown | 1 |
| 6 | CSO/ZSO/CHD compressed export | 27,272 | 405,984 | Compressed output on the console | medium | no | 1 |
| 7 | Recovery investigation probes (3 rows) | 25,252 | 25,312 | Report-only probes | low | no | 1 |
| 8 | Bundle of small free items (A6-A13 below) | 22,568 | 20,268 | Nothing | low | no | 1 (measured together) |
| 9 | GUI copy of Advanced benchmarks (bench.cfg) | 21,704 | 1,684,256 | Only the GUI shortcut. The same bench stays on the boot CD | low | no | 1 |
| 10 | Salvage trials (2 rows) | 21,192 | 21,184 | Unfinished recovery experiments | medium | no | 1 |
| 11 | DreamShell_NeXT rip.state import | 18,188 | 18,188 | Importing partial jobs from your old DS ripper | low | no | 1 |
| 12 | KOS IP stack (net_input stub) | 16,948 | 17,060 | Nothing | low | no | 1 |
| 13 | Float sscanf engine (capture_display.c) | 16,844 | 16,832 | Nothing | low | no | 3 |
| 14 | KOS printf/puts/putchar made no-ops | 16,436 | 17,484 | Nothing (the output is already discarded) | low | no | 2 |
| 15 | Integer-only snprintf engine | 8,192 alone; ~15 KB content on top of #13 and #14 | same | Nothing today. A future %f would print "f" | medium | **yes**. It changes the engine behind Games, updater and VMU snprintf | 2 |
| 16 | Two never-drawn Home icons (GD Play, Memory Test) | 4,244-4,247 | ~68-72 KB (heap) | Nothing | low | no | 2 |
| 17 | stb_image general BMP decoder | ~4,800 net | ~4,800 | Palettised, 16-bit and RLE BMPs in Files and box art | low | no | 1 |

RAM figures are reported separately, as you asked, but RAM was not a priority.

## A. Free wins: nothing visible is lost and nothing is protected

1. **KOS printf/puts/putchar** (#14). INIT_QUIET already discards all of this output. Fix: one GUI-only object with no-op definitions.
2. **Float sscanf** (#13). Fix: replace the two integer-only sscanf calls in capture_display.c with a strncmp+strtoull parser. Use the hand parser, not siscanf, so that B1 can also drop the integer scanf engine.
3. **KOS IPv4/IPv6/ARP/ICMP stack** (#12). It can never receive a frame in any K-UI route. Fix: a GUI-side net_input/net_input_set_target stub.
4. **Two unused Home icons** (#16). They were orphaned when Home went from 10 apps to 8. Fix: regenerate the art pack without them; home-icons.json must match. This saves the most RAM of the free items.
5. **Small items** (#8, measured together). The padding saving (A6) is build-dependent, anywhere from 0 to 8,188 B:

| # | Item | File saving |
|---|---|---|
| A6 | KOS .sub0-.sub9 linker padding | -4,828 |
| A7 | KOS banner/licence text plus unreachable framebuffer console | -5,040 |
| A8 | stb_image's private inflate replaced with tinfl | -3,756 |
| A9 | GCC CRC tables in cold code (recovery_crc, recovery_sector, clock) | -2,912 |
| A10 | 2,352-byte all-zero const array moved to .bss | -2,352 |
| A11 | minilzo decompressor dropped; ZSO export check uses kui_lzo1x_decode | -1,504 |
| A12 | kwlink's own CRC-32 table | -1,184 |
| A13 | Ogg page check using stb_vorbis's existing table | -928 |

   - A7: the delivered ZIP should then carry the KOS licence file.
   - A11: two verifiers disagree on this one. The other measured 0 B after alignment and preferred not to couple the export check to the reader decoder.

**B. Free, but you must approve the scope:**
- **B1 (#5).** The /vmu VFS stub's no-op functions run inside KOS start-up and inside arch_exec shutdown, which runs on game handoff, Restart K-UI and update.
- **B2 (#15).** The integer-only snprintf engine changes the formatting engine under Games, updater and VMU code. All 1,798 GUI format strings gave byte-identical output in a simulator. It needs a build check that rejects %f/%e/%g.

Each of these is its own commit, followed by a cold CD/root boot, the VMU manager, one game launch and Restart K-UI.

## Owner decisions (keep or drop)

**Developer and diagnostic tools:**
- **Diagnostics > R (Storage tests) > "SCI async probe / Experimental read test"**. 59.4 KB, about 106 ms per boot. HANDOFF.md calls it finished research. Can be put behind a build flag that defaults to off.
- **Diagnostics > R > "Advanced benchmarks / bench.cfg"**. 21.7 KB, 1.68 MB RAM. It duplicates **boot CD > Diagnostics > Run benchmark**, which uses the same objects. Only the GUI-thread UI-load figures differ. This is the easiest drop in this group.
- **Disc tools > Recover a damaged disc > Diagnostics**: "Saved read comparison", "Speed support test" and "Direct G1 probe". 25.3 KB. They are report-only, and their questions are already answered in docs/evidence. "Full saved progress check" must stay, because Continue uses it.
- **Same page**: "Recovery read comparison" and "Drive settings trial". 21.2 KB. These are unfinished experiments with no result recorded. Keep them while the damaged-disc work continues. Dropping them changes how ordinary recovery is compiled, so it would need a regression check.

**Working features (not slop):**
- Storage tests: Quick/Compare/Soak, History and Baseline. 39.5 KB.
- Ripper > Output format CSO/ZSO/CHD. 27.3 KB.
- Network > Inspect adapter and Test network for BBA/LAN. 18.3 KB beyond item 12.
- Repair > import of DreamShell_NeXT rip.state. 18.2 KB.
- General BMP support. About 4.8 KB.

Each menu removal is a menu change, which AGENTS.md leaves out of the current integration. Each needs your explicit go-ahead and its own GUI-only commit. None of them should be stacked on the pending f8807cb console baseline.

## Not worth it, or refuted

- **-Os on shell_draw.o.** Menu redraws get 55-66% slower.
- **-Os on the protected objects (~95-99 KB).** These are the Games launch, VMU admission, updater and SD reader objects. Native VMU program_extent was measured slower at -Os, and it already takes 4.7 s of an Evolution 2 launch.
- **RAM-only changes.** .bss is not in the file, so none of these saves file bytes, and they are all low value for you:
  - Halving the music callback buffers. A real 131 KB oversize, but 0 file bytes. Optional.
  - Moving the bench, storage-test or export buffers to the heap. This adds 40-60 B of file each.
  - Allocating the export codec state per export (406 KB RAM), or a union of its two encoder buffers (64 KB).
  - The picture-viewer buffer and the three storage-test snapshot copies. Both are needed.
  - The report buffer and capture_raw. Both are protected (startup report and physical-disc reads).
  - Storage probe buffers. These are shared with the protected boot CD program.
- **sci_video_quiet removal.** 0 file bytes, and it touches the splash UI loop and Games idle paths.
- **KUISALV1 salvage format.** 688 B. The receipt and KUIIPG1 checks it shares are safety checks.
- **Trimming the bench-only options keys.** About 3.2 KB, but it splits an object shared with the boot CD.
- **Compressing the DejaVu atlas.** About 7.5 KB (finder estimate, not relinked), but it is protected (startup/menu rendering) and costs about 5.7 KB more RAM.
- **Deduplicating stage CRC tables across Games objects (6,016 B) and the game_ram_patches CRC table (1,376 B).** Both protected.
- **-fno-optimize-crc on music_ogg.** Refuted: the Ogg page check on every song open would run about 8x slower. A13 is the safe alternative.
- **Integer scanf engine and the tinfl inflater.** Both are needed.
- **TDEFL_LESS_MEMORY.** It changes the compressed output.
- **A/B slot-file refactor (~1.1-5 KB) and tiny helper duplicates (~1.7 KB).** Real duplication, but the gain is too small for the effort. Both figures are finder or nm estimates, not relinked.

## How sure the numbers are

- **Two or more verifiers:**
  - sscanf (#13): 3.
  - printf no-op (#14): 2. The content figure of 18,056 B matched in both.
  - snprintf (#15): 2.
  - Home icons (#16): 2, measured on an earlier build. It is rodata-only, so the result does not depend on the build.
  - -Os: 2 verifiers on an earlier build. The 244 KB figure includes shell_draw.o. "~200 KB without shell_draw.o" is my estimate and needs a fresh measurement on 5eece4b7.
- **One verifier, relinked on 5eece4b7:** everything else in the table, including the combined small-item bundle.
- **Finder estimates only, not reproduced:** the A/B slot refactor, the tiny helpers and the DejaVu file saving.
- **Not measured:** the tier totals above are my sums of content bytes. Before any delivery, measure the chosen combination together in one relink, and run production admission on the packaged boot.kui/runtime.kui.

Scratch measurements are in `/tmp/claude-0/-home-user-K-UI-NeXT/081fa637-54b2-55d7-b53e-0c07a024f09d/scratchpad/audit2/`, one folder per topic.
