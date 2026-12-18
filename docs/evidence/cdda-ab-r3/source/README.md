# K-UI · Dreamcast CD music A and B · R3

17 December 2026, Central time. Technical notes for the combined R3 test. The install ZIP is separate. Nothing in this archive belongs on the SD card.

## Decision

Use one temporary menu on the existing 4B card, after finishing the independent SCI2 work. This revision changes the private launcher and the A audio reader. It keeps the verified B and compact R2 payloads byte for byte. The base is main at 58a04960e5a9cbd572cd660c7f8ce1cb54d1a6c0, with SCI2 in the 4B menu and SCI in the games. A later SCI2 menu copied over these two menu aliases takes precedence. Preserve the user's original pair for rollback.

| Role | Build | Payload CRC32 | Scope |
|---|---|---|---|
| Menu, both aliases | 07f863a119b8 | B305EF90 | Temporary A+B selection |
| A | 1523735084fd | FAF01299 | Marionette Handler 2 Japan, MagForce Racing US |
| B | 65376f42d237 | 7DE5171C | UEFA Dream Soccer Europe, Rush 2049 EU beta |
| A compact | 1ad3ccc4bb61 | 87521BD2 | Expendable US, Millennium Soldier Europe |

Use the last-launch report's source module build and CRC for reader identification. A listing of standard module headers can show an older regular reader. The new menu leaves it in place. The ZIP contains a separate optional blank report file outside the five SD paths. The old update selection is unchanged. Power on from the usual CD for this test. Restart K-UI can select a different menu.

## What changed and what remains uncertain

- **Partial installation.** An R2 menu could accept an older valid reader in the regular path. R3 assigns three private paths and checks each build, size and payload CRC. Product, region and version shortlist a reader. The program length, CRC32 and SHA-256 and a complete SDK check must agree before launch. This identifies exact test builds and pressings. No cryptographic authenticity guarantee is implied. Other titles keep the normal routes.
- **Marionette Handler 2.** The original configuration reproduced silent music on both supplied drivers. The A fix requests two stream ports. Schedules modeled on runs 7 and 10 changed from zero channel starts to 20 and 36. See A/Marionette.
- **MagForce Racing.** R2 could miss its setup if even one sound played before the controller poll. R3 uses two checked edits in the loaded US program. It prefers eighteen lower slots and can still reach both shared slots under heavy load. Eight light-load schedules avoided requests on the music channels. Actual driver position latency and effect bursts need listening tests. See A/MagForce.
- **Expendable.** The dedicated compact allocation leaves roughly 10 KiB after the largest modeled level request. A further 12 KiB failed. In an interrupted stream with deliberate stalls, compact needed two extra reads. The strict one-start check failed. All 81,920 bytes arrived in order. The separate retry check and original failure are preserved in A/Expendable. The menu now reuses the complete SDK read for identity, removing the second program pass.
- **UEFA.** The first B replay counted 77,050 game stores into the reader plus 17 into its header. With the game arena separated, the extended B replay reached the request for CD/DATA.BNR on PAL TV, US TV and US VGA. No monitored writes entered the reader. The asset was absent. See B/replay and relay.
- **Rush.** Original beta startup could exit on US hardware settings and use the reader's memory on PAL. The B changes keep scratch storage separate and select appropriate startup behavior for the modeled console and cable. Nine cases reached both AUDIO64 driver reads, then the missing TEXTF.LZS. See B/Rush and B/region.
- **Viva Rock Vegas.** Hold. A separate probe demonstrates stale data after a modeled read failure. The missing race assets and incomplete startup model leave the console reset unresolved. See A/Viva.

## Evidence boundaries

The checks use the supplied original startup programs and private driver inputs where available. The folder relay explains the modeled boot transition. None of these checks ran the games on a Dreamcast. They cannot certify audible playback, real frame pacing, in-game loading or stability. The compact and MagForce timing risks remain open. No private game, save, survey record, card image or downloaded asset is included.

| Folder | Check |
|---|---|
| root | 24 simulated physical-root menu and module reads, FAT32 and exFAT, both aliases, with and without R2 readers. A selector fixture and survey sentinel are present. No writes during boot reads. |
| launcher/combined | 150 targeted preparations, 12 regular controls, 12 R2 cache warm-ups, 180 expected unchanged refusals on the exact ZIP. Includes raw and 2048-byte data tests. |
| launcher/previous-R2 | Earlier menu mixing and allocation behavior |
| relay | Six original-program runs to the first sector request and three extended UEFA cases. Clean rebuild logs reproduced exactly. |
| survey | 48 synthetic launches over eight layouts, omitted and interrupted saves, report parsing, linked file checks |
| build | Tested build recipes and byte comparisons. Original game and driver inputs stay local. |

Two older host disassembly checks could interpret literal data as code and exclude valid instructions. The A/MagForce and A/Expendable folders include test-only fixes and explanations. The payloads were built from the recorded commits, without those test adjustments.

## How to inspect the source

Begin with [CDDA-AB.md](../../../../CDDA-AB.md) at the repository root.
The [five patches](../patches) each apply to 4B independently. The
[verification script](../verify-source.sh) checks their resulting Git
trees against the source used for the test. The [Git bundle](KUI-CDDA-R3.bundle)
preserves the [six original refs](refs.txt). Follow the [import instructions](../../../../CDDA-AB.md#restore-the-original-commits)
to restore the original build revisions. Some checks also require disc
inputs, sound drivers, kit ZIPs or SDK records supplied separately.

The [original test order](../TEST-ORDER.txt) applies to the separate
console kit. Compare the build and CRC of the selected reader with
[zip.json](zip.json) before interpreting a result.
