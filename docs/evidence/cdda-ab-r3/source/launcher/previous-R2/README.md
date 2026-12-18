# Previous A and B R2 launch and changeover review

## Result

One simulated FAT32 card and one simulated exFAT card each held all six original startup programs at the same time. The menu launcher was compiled from the corresponding private GUI checkout. Host card files began with a 4C and then a 4D R2 overlay. We applied the older A and B kits and then repeatedly switched between both R2 kits. All boot/runtime aliases, regular and compact readers were read back and compared after each transfer.

A complete ZIP copy selected the right reader on both filesystems, even with old mapping records and A’s extra file still present. Truncated foreign cache records remained untouched and the SDK was checked again. A damaged record with an intact owner key was rebuilt and reused. We checked the entire staged payload allowing just the map, mode and SDK seed updates. The launcher opened only launch reports and mapping cache files for writing. Sentinel VMU, survey and other data files retained their bytes. The modeled 4D R2 overlay left the private reader files in place because its ZIP contains only the two GUI aliases under KUI. Restoring a GUI alone does not restore a previous reader.

The R2 menus admitted valid but unintended regular readers in partial copies. Both accepted their older regular module for the corresponding targets. A's menu also accepted B's regular module for Marionette Handler 2 and MagForce. The compact reader remained separate and pinned. B's menu rejected A's regular reader on UEFA and Rush. The mixed cases are diagnostic observations, not successful compatibility outcomes.

| Per filesystem | Prepared | Refused with no changed card bytes |
|---|---:|---:|
| Correct kits including previous controls and repeat checks | 42 | 0 |
| Cache damage and recovery | 20 | 0 |
| Virtual VMU, allocation failure and unreadable modules | 0 | 24 |
| Partial copies with the wrong regular module | 6 wrong regular, 4 correct compact | 2 |

The pressure tests called the launcher’s session-card entry point with one selected disc and an empty card selection. They counted live malloc and calloc requests in that host invocation. A 7,704,576-byte budget admitted all six R2 game programs. Both compact titles requested a contiguous 4,937,728-byte input buffer. They were refused without writes at 4,730,880 and 5,200,000 bytes, then proceeded at 5,400,000 despite an optional index allocation failing. These synthetic budgets include the reader payload and host structures. They do not reproduce Dreamcast heap fragmentation, actual availability, or in-game memory. The earlier menu memory figures come from docs/cdda-groups-c-d-study.md. The US and EU compact programs had two reads of each executable sector. The other targets had one.

Tests stop before transfer to the Dreamcast. The fixtures put original IP and program contents on generated four-track GDIs and use synthetic hardware and data. Host tests exercise preparation and multiple file replacements. They cannot validate gameplay, flashing, device timing, the boot disc, controller sampling or actual saves. The archive excludes game content and user data.

## Repeat

Use a host with Bash, C compiler, Python 3.11 or newer and the pinned K-UI build prerequisites. Supply three menu source checkouts at 2addc58517a9 (old A), 2fd30f6c7e29 (A R2) and 654c339fd1c2 (both B revisions). Use the original 424, 742, 715 and 698 program and IP pairs for A and 1370 and 1026 for B in separate folders as ID.bin and ID.ip. Put the old 4B A and B test ZIPs in one folder, R2 A and B in a second and the 4C and 4D R2 menus in a third. Exact archives and hashes appear at the start of the logs. Use absolute paths.

```sh
bash replay.sh "$A0" "$A" "$B" "$A_PROGRAMS" "$B_PROGRAMS" "$OLD" "$R2" "$MENUS"
```

The real SDK routines run on the original inputs. The SDK wrapper in the stock fixture still supports authored tests, which are outside this experiment. Host sanitizer checks are enabled with leak detection off. The hardware-dependent SD stack and recent-file bookkeeping outside the preparation call are outside this test.
