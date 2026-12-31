# WinCE reader research map

Start with the source and checks kit for the named stage. The short hexadecimal values below identify reader builds. Each kit describes its controls and assumptions. Flycast game runs generally used the emulator's GD drive. Separate replay and SH-4 tests exercised K-UI components. Only the Dreamcast trials included the physical SCI setup.

## Waits, frame production and scheduling

The Sno-Cross Waits and Frames kits lead into QVC, QWT and QSK. QVC1 found 121 short waits on the console but verified the video worker zero times and changed zero requests. QVC2 preserved WinCE timeouts and improved observation. QWT3 reproduced a one-second DirectDraw surface-lock wait in Flycast by deliberately withholding two graphics notifications. That experiment established a possible mechanism. The hardware trigger remains uncertain. QSK2 tested picture skipping while preserving MPEG reference chains. Read the QWT3 decision table before changing timeouts.

## Sno-Cross MPEG work

QVA1 began with two guarded arithmetic edits inside Quartz. For audio scheduling, compare QVA9 and QVA10. Earlier PCM handoffs reduced peak modeled audio work in a 33.3 ms window from 18.56 to 11.42 ms during steady playback, with essentially unchanged total decoder work. QVA12 (`54e8f2f7577a`) moved to 4,608-byte handoffs after initial buffering and optimized coefficient sign reads. In the normal-cost Flycast comparison it presented 2,361 of 2,362 pictures and reduced the longest hold from 99.52 to 86.32 ms versus QVA11. Some opening gaps increased. The console tester judged playback very good.

## Recognizing the player

QVU3 carried the QVA12 behavior to US and European Sno-Cross and US 4x4 Evo. QVU4 and QVU5 selected by kernel layout, player code and stream properties. The QVU5 matrix covers those external libraries, embedded players with a file copy in Taxi 2 and Giant Killers, and the embedded-only player in Fragrance Tale. Coverage is limited to the verified family. Generic reader `27923cdf4ae7` retained the 39 edits and removed WCEDATA instrumentation. Use this kit for the ordinary SCI path.

## Separate Sofdec path

Armada SFD1 (`8ca433cba768`) addressed a reference-picture stall near 29 seconds by selecting the sound clock and raising the ADX producer ceiling within existing buffer checks. The console tester reported smooth video and clean sound. The return screen verified installation. There was no WCEDATA timing capture. Verify the active decoder before reusing any edit.

## CD music and the remaining exceptions

CD-Quartz and CD256 cover music-enabled launches. CD256 (`cf9c7e21b842`) halved the fixed reservation to 256 KiB. Evo and Taxi 2 use stereo 16-bit PCM at 44.1 kHz through DirectSound, with a separate sound allocation. Virtual VMU space was modeled only. Both games and both Sno-Cross editions worked in the reported console trials. Use the Sno-Cross kit's family builder and lock file to share verified components while retaining separate kernel bindings.

Wave 2 added Midway's Greatest Arcade Hits Vol. 2, Railroad Tycoon II, Championship Surfer and Spirit of Speed 1937. The Intro kit (`f8aeff3c3a14`) added one tightly guarded SCI reset and checked reread for a failed hand-back. Injected transient faults recovered. Spirit's single subsequent clean console run leaves the rare crash unresolved.

Surfer uses Sofdec despite shipping Quartz. Surfer 2 moved reads to the existing worker. Surfer 3 added stereo ADX changes and shortfall counters. Surfer 4 regressed on the latest console comparison. Resume from the paired console evidence and keep Surfer 3 available for comparison.
