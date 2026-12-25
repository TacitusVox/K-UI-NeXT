# C–L batch 2: the console run of 19 December 2026 (rerun)

The owner's files from the card: `launch-timing.txt` (its last six
records name K-UI `0bc8f83d42a4`, each "prepared before handoff") and
`STREAM.TXT` (ID `B93C476D…`, this round's; 6 of 100 slots;
`stream-read.txt`). One launch each, Background New (X), CD music On,
RAM patches Off, Virtual VMU Off.

| Slot | Game | Reader | Report | The owner |
|---|---|---|---|---|
| 000 | Lake Masters Pro (J) T42401M | C `03257f9f6577` | saved | ran okay |
| 001 | Airforce Delta (J) T9502M | J `f9f17ea86b5e` | saved | ran okay |
| 002 | Airforce Delta (US) T9501N | J `f9f17ea86b5e` | saved | ran okay |
| 003 | Deadly Skies (EU) T9501N-50 | J `f9f17ea86b5e` | saved | ran okay; "the PAL issue - screen is shifted a third down" (the 50 Hz picture on the owner's TV) |
| 004 | Redline Racer (J) T15002M | L `273f0f6037af` | launch record only | blue stop page |
| 005 | Re-Volt (US) T-8109N, the control | standard `78b9fec622e6` | saved | ran okay |

K-UI preparation (`total.action_to_ready`): Lake Masters 6.3 s, Airforce
Delta J and US 8.4 s, Deadly Skies 8.9 s, Redline Racer 5.1 s, Re-Volt 7.8 s.

## Redline Racer's stop page (transcribed from the owner's photo)

    HYBRID
    BUILD 273F0F6037AF
    NATIVE
    AUTOMATIC NATIVE ALLOCATOR PROBE
    ONLY THE SURVEY FILE WAS WRITTEN
    PHASE 0000000A
    DETAIL 0000000D
    SDK SUBMIT 8C0A6C2A
    INITIALIZER 8C0D2E14
    INITIALIZER SLOT 8C098000
    ALLOCATE 8C0D2EC2
    ENTRY HEAP BEGIN 8C221FA0
    ENTRY HEAP BYTES 00DDE060
    ALLOCATED PAYLOAD 0C221FC0
    ORIGINAL RETURN 8C097F28
    PROBE REFUSED - PHOTO THEN POWER OFF
    DETAIL 0000000A
    LAUNCH STOPPED - PHOTOGRAPH THIS SCREEN
    POWER OFF AND ON TO RETURN

The page is kit L's reader refusing the game's first heap allocation at
its allocator probe. Not yet diagnosed.
