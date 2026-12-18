# Marionette Handler 2 JP V1.004, Reader A

The two console reports both identify MANATEE 2.02.07. Both say no pair of stream ports was available, with zero channel starts and zero music bytes. R3 changes the requested stream count from zero to two during the Japanese game's initial sound setup. The other requests stay at eight MIDI voices and 32 one-shots. The two supplied ARM drivers assign their remaining channels to MIDI, giving 30 MIDI, 32 effects and two streams instead of 32 MIDI, 32 effects and no streams. The game initializer opened all 32 effect handles in the SH-4 model before and after the change.

The linked stage made one checked halfword change. It declined a damaged instruction, the wrong length, the wrong CRC and a missing profile. The original initializer and command packer ran in an SH-4 model, then the two sound driver versions each processed those packets in an ARM model. Their resulting sound RAM fed the host tests. The host builds use the reader's retail GD service, CD drive, card consumer and sound output under AddressSanitizer and UndefinedBehaviorSanitizer.

## Results

The table counts individual channel starts. A stereo start counts twice. Both supplied drivers gave the same results. Schedule 7 and 10 use the command counts, data reads ending a play, position projections, heartbeat totals, generation, final track and repeat setting from the two reports. The exact order, intermediate tracks and timing are synthetic because the reports provide totals.

| Schedule | Coverage | Original | R3 |
| --- | --- | ---: | ---: |
| 7 | 7 PLAY, 3 PLAY2, 10 pauses, 2 reads, 2,449 heartbeats, ends on track 9 | 0 | 20 |
| 10 | 14 PLAY, 4 PLAY2, 20 pauses, 5 reads, 3,484 heartbeats, ends on track 6 | 0 | 36 |
| 0 | All 13 high-density audio tracks, pause, release, immediate PLAY2, seek, reset and replay | 0 | 104 |
| 1 | Three-second repeated ranges on tracks 6 and 9, six laps total, deliberate four-visit gaps | 0 | 4 |

No output faults, underruns, clock faults, channel takes or restarts were observed in these schedules. The stock setup reproduced the reported lack of stream ports. R3 began sound output on channels 62 and 63 in modeled RAM and registers. The test also runs the separate two-minute steady playback model for each setup.

The model uses the supplied 17-track layout. Card bytes, delivery, hardware clocks, the register bus and GD call order are simulated. The ARM driver check covers initialization plus 882 subsequent timer interrupts. The host playback stage models its counter without running concurrent game audio. Later game-driven port reconfiguration, SD contention, audible music and sound quality still need console testing.

## Reproduce

Run `python3 -B commands.py SOURCE CD-audio-05.zip R3_BUILD` using the R3 reader source checkout, the owner's original startup extraction archive containing the JP V1.004 program, both drivers, boot header and startup metadata, and the matching reader build directory. Use the checkout's SH toolchain or put sh-elf-nm on PATH. Python 3 needs Unicorn 2.1.4 and Capstone 5.0.9. The host compiler needs ASan and UBSan. The test uses the source tree's host test flags and includes its two test harnesses up to known markers. No game or driver files are supplied.
