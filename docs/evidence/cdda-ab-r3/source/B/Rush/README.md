# Rush 2049 EU beta · linked five-track startup

This extra check covers the supplied European beta 9D-0800-50 V1.000 with the revision 2 Reader B. It follows the game's startup to its first request for an unavailable asset, then tests two isolated scratch-buffer operations. This is an SH-4 host model. It cannot confirm a title screen, race, audible music, hardware timing, later memory use or an actual video signal.

## Observations

| Simulated console | Cable | SDK selection | Video timing register SPG_LOAD |
|---|---|---:|---|
| US or Japan | Composite or RGB | 56 | 020C0359 |
| Europe | Composite or RGB | 122 | 0270035F |
| US, Japan or Europe | VGA | 49 | 020C0359 |

The model observes the game's own writes to video registers. The timing settings correspond to 525 lines on NTSC TV and VGA, 625 on PAL TV. VGA uses a separate framebuffer clock setting. The startup archive contains one high-density audio track. The archive does not establish which scenes should play it.

The check looks for 307 scratch pointers in the original program, with 364 possible PC-relative loads. That count describes instruction encodings, not a claim that all the loads run. The linked stage's full program output matches its expected memory changes. The test starts with nonzero data in the enlarged BSS. The original program clears the extension up to its new boundary, leaving the following 32 bytes unchanged before the heap starts. A separate 16 KiB clear then uses the relocated scratch buffer. The SH-4 startup passes the new heap base 8C214020 to its allocator.

All nine cases reached eight accepted transfer requests in 37 calls, including both ten-sector reads of AUDIO64.DRV, then the four-sector request for TEXTF.LZS at LBA 546875. The program made four scratch reads and 36 writes to the relocated area. The model recorded no game access to the low reader during this startup and no game stores to the worker header or payload after installation.

A separate probe after the missing request gives the original indexed store eight synthetic indices, 0 to 7. It checks the computed byte at offset 0x374 and stride 0x3CC in the first half. Another short operation checks offsets 1, 0x51, 0xA1 and 0xF1 in the second half. The 12 writes land in scratch. These are isolated checks. Other computed addresses during a race remain untested.

## Reproduction

Use the original B revision 2 source and checks archive. Set D to that archive's unpacked root. Set B to the reader checkout with the matching unstripped build. ZIP is the private startup archive PAL-startup-21.zip or its 1026 member. The harness uses Python 3.10 or later, Bash, Git, a host C compiler and sh-elf-nm. It verifies the underlying replay script, input digests, geometry, linked stage and resident. A separate checkout of the same reader tree can be used with a new build directory if the stage keeps the same interfaces and memory layout.

```sh
export SH_NM="$B/.deps/sh-elf/bin/sh-elf-nm"
python3 -I deep.py "$B" "$D/B/replay" "$D/B/region" "$ZIP" "$B/build/fix-65376f42d237" > repeat.log
diff -u results.log repeat.log
```

This extends the previous linked replay by invoking the linked preclear preparation, allocator hashing and preclear arming in order with the existing startup functions. It uses the actual five track boundaries, a synthetic contiguous card extent per track, synthesized ISO indexes based on the supplied inventory and the supplied sound driver. Each transfer goes through the game's actual request and linked reader admission. At dispatch return, the harness supplies matching sectors and the functional state fields of immediate GD completion. It therefore skips the serial transport and its hardware interrupts. The read of TEXTF.LZS is left pending at the stop point. Peripheral input remains approximate, including the same emulated firmware, timing callbacks and display assumptions as the two underlying tests. The harness never changes the supplied startup archive.

## Port A control

An additional run initializes PCTRA to 0x000A4000 and PDTRA to 0x0080 before sampling the cable. This combines the PA8 and PA9 input settings in the KOS video code with the PA7 output and idle chip select of the SCI card driver. The harness checks that these bits remain unchanged through the linked preparation. Its output matched the nine-case log exactly. To repeat this variant on a disposable script copy, apply the supplied patch as follows, then substitute pins.py for deep.py in the command above.

```sh
patch -o pins.py deep.py < pins.patch
```
