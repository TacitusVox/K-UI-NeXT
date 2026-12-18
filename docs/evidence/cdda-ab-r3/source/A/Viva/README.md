# Viva Rock Vegas remains on hold

The original report was a reset on entering a race, with music playing in the menus. The private startup material contains the startup program and driver but lacks VOLUME.FGS. Neither the title screen nor the race transition was reproduced. This game has no R3 trial slot.

An isolated host experiment used the original game routines for track 12 playback, drive status and an eight-sector data read at LBA 500138. It links the R3 A source for the GD command service and music player. The header, directories, data reply, audio state, timer, selected callbacks, arithmetic and wait behavior are modeled. It exercises a controlled pickup transition within startup. It cannot show whether the console saw an I/O error.

The same results held with the simulated reader allocation present or absent, with playback or silence, and with composite or VGA inputs. These 32 cases are recorded in results.txt.

| Induced condition | Game read result | Word consumed |
|---|---:|---|
| Immediate completion | 0 | New data |
| Two deferred polls, 15,625,000 ticks | 0 | New data |
| Twelve deferred polls, 15,625,001 ticks | -21 | Old buffer |
| Injected read error | -28 | Old buffer |

The returned error alone does not determine the word consumed. With two deferred polls and 15,625,001 ticks, a preliminary probe returned -21 but the next simulated status call let the pending transfer complete before the copy. The longer delay in the matrix keeps it pending through the copy. The buffer is initially filled with 0x5A, and the synthetic first sector with 0x01. The game continues reading from that window after an error. No reset was demonstrated. The experiment supports collecting evidence at the race transition before changing read retries, memory sizing or music policy.

To repeat with a fresh private scratch directory and the original startup ZIP containing entry 457, use the following commands from this folder.

```sh
python3 -B prepare.py "$CD_AUDIO_03" "$PRIVATE_VIVA"
bash check.sh "$A" "$PRIVATE_VIVA" > repeat.txt
cmp repeat.txt results.txt
```
