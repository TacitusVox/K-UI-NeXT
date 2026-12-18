# Menu music during SCI2 work

**17 December 2026 · Original Ogg comparison build**

See [menu audio results](sci2-adpcm.md#console-baseline-on-7423a8b9cc66)
for later console observations and the move to bundled ADPCM. The SCI
async probe below is available only in a comparison build.

Build `7423a8b9cc66` kept music playing during ordinary [shared storage
work](sci2-shared-storage.md). Only the active SD GUI changed. Game
preparation, game readers, CD music and the startup CD were unchanged.

## Console comparison

Keep copies of the two existing GUI files off-card. Merge the test ZIP's
KUI folder into your existing installation. Cold boot from CD and check
for `7423a8b9cc66` in Diagnostics. Menu Restart can choose a saved bank.
To roll back, restore both original files together and cold boot.

1. Play a bundled song such as After Hours. Use the same local card and
   disc as your previous measurements. A new Frogger 2 raw GDI capture
   with end readback enabled checks both phases. Pick a fresh destination.
   Check any explicit bench.cfg overrides. Record the average speed for
   each phase and the verification result.
2. Run Verify on that same rip with music playing. Open Music, press Y
   to stop playback, then repeat Verify. Keep the same hash, card and
   file layout. Volume zero still services the stream. To isolate capture
   throughput too, repeat the rip to a second fresh folder with music stopped.
   Compare full-phase averages. Compute percentage loss as
   `100 × (off − on) / off` for each phase.
3. Note any audible cut, visible freeze or storage error and its track or
   progress. Retain the matching `/KUI/probes/p####/diagnostics.txt`.
   Recent Verify can skip automatic reports to avoid a card write. Use Y
   in Diagnostics after the operation for a separate log if needed. If
   storage requests power-off, record the screen and power down before
   removing the card. Do not repeat an uncertain write.
4. Try folder browsing, an expendable file copy, inspecting a VMU backup,
   a BBA FTP copy and an internet scan. Cancel a scan and check playback.
   No game launch, save deletion or restore is needed.

Quick, Compare, Soak, the SCI async probe and SCI2 advanced benchmark
rows still pause menu music for repeatable measurements. A storage halt
can stop audio. Existing track selections, manual Stop, optical playback
and transitions out of the GUI retain their own behavior.

## Scheduling and diagnostics

Normal local sessions no longer own a music pause. A dedicated benchmark
entry point requests silence only for measured work. Scanning and FTP
keep their short G2-guarded receive windows. The large SCI2 reads used
for capture and verification still use 15-sector bursts and can overlap
CRC work. The GUI's audio thread and a wide disk read take turns via a
KOS semaphore. The audio thread acquires it before the audio mutex.
The reader releases it on success or error, before releasing the renderer.
The permit does not span writes, card programming waits or an entire job.
The AICA plays buffered sound throughout. Asynchronous AICA DMA can still
outlive a poll. Real hardware must establish the timing margin.

Capture, Resume, Verify and SCI2 Advanced CRC log the initial music state.
For an active stream the final line includes poll count, callback fills and
longest service gap in milliseconds. A gap alone cannot prove an audible
dropout. The SCI2 RX audio wait line counts microseconds spent acquiring
the permit, including synchronization overhead. Individual driver rates
exclude that wait. The end-to-end phase time includes it.

## Why this build keeps Ogg

Changing the codec would add a second variable. The current six mono
tracks are 22,050 Hz. They play from a RAM cache. The pinned KOS supports
Yamaha ADPCM streams through `snd_stream_start_adpcm`. Hardware decoding
could reduce the audio data sent to AICA from 44,100 to 11,025 bytes/s
and avoid SH-4 Vorbis decoding. KOS still polls the G2 play cursor.

| Cache for all six bundled songs | Bytes |
| --- | ---: |
| Ogg files | 717,978 |
| Ogg files plus the shared decoder arena and alignment | 1,111,209 |
| Raw four-bit ADPCM, rounded up per track, before padding | 1,830,017 |

A host experiment regenerated the original PCM and checked its hashes
against the music manifest. Repeating encoded Yamaha nibbles with the
decoder history retained gave different samples across loop boundaries
in two software models. The model using the KOS utility's decaying
history differed at the beginning of five tracks. Midnight Vector has
an odd sample count, so concatenating byte-padded loops can also add
an unwanted sample. These observations warrant a separate test of
predictor continuity, alignment and seamless looping on the AICA.
No track conversion or additional music files are required here.

## Host verification

* The SH-4 distribution candidate passed 1,556 admission checks. All
  70 retained distribution hashes and the reader input fingerprint
  match the previous delivery. The two GUI files are identical.
* The boot harness matched eight complete loads on FAT32 and exFAT
  including primary-file recovery, refused two double-corruption cases
  and left the cards unchanged.
* `bash tests/run_sci2_network_gate.sh` passed 207 storage cases and the
  Ogg continuity, timing wrap, user Stop and quarantine checks. A separate
  two-thread host experiment queued and released 256 polls using the
  shipped After Hours Ogg, producing 32 MiB of PCM without extra SD reads
  or stream restarts. This checks scheduling with simulated timing.
* The SCI2 ripper host suite passed all 16 format/filesystem handoffs.
  The scan and browser fixtures passed 64 media checks and seven groups
  covering browser and FTP. Music, shell and benchmark adapter tests passed.

| Delivery | Value |
| --- | --- |
| Source | `7423a8b9cc66550fe446c021897050169a23dd2b` |
| ZIP | `KUI-SCI2-Music-17DEC26-1210CST-7423a8b9cc66.zip` |
| ZIP SHA-256 | `3cabbacfe9a197ead2ebc79724cf8a910f018005e93226180e6fed1546862b44` |
| Each GUI SHA-256 | `df9564d4436e4738490e37c5956fce78bde766b81bf1a70ac6b2362fec59f554` |
| Payload CRC32 | `73bf00eb` |
| GUI memory image | 8,384,868 bytes within 8 MiB |
