# MagForce Racing US V1.001, Reader A

R2 only set the last two one-shot flags if the controller heartbeat saw the twelve loops established and all twenty one-shots unused. A single early sound could permanently miss this condition until the game reset its sound table. When a one-shot ends naturally the game can keep its used flag set.

R3 removes that worker change. The two checked edits in the US handoff ask the game's own allocator to try never-used slots 12–29 first and to consider idle, completed or unused slots in the second pass, including 30 and 31. The game still has all twenty one-shots. Slots 30 and 31 can still take channels 62 and 63 when all eighteen lower slots are busy.

## Checks

The linked stage from the Reader A file performed the two expected halfword changes. Missing, mismatched and damaged inputs were left untouched, including a forced US profile on the European program. The linked worker made no slot table changes. See results.txt for the tested reader hash.

For fifty successive one-shots modeled as complete before the next request, we counted game requests on channels 62 and 63. R2 avoided both requests only if the heartbeat came before the first effect. R3 avoided both for all eight schedules including no heartbeat. The test repeats the game's initialization five times, varies occupancy from one to twenty, checks the twenty-first request, tries all flag bytes with idle and active positions, and interleaves natural and explicit stops over 2,048 requests. Every one of the 138 requests using the high pair in that last run needed it.

The US initializer and allocator run on the SH-4 instruction model. The test supplies time, sound API responses, sample metadata and positions. It exercises the linked worker with no CD track active. A collision in the results means a request for a shared channel, not a measured dropout. The US AUDIO64 sound driver, in-game scene timing and audible playback on a console remain untested.

## Reproduce

Run `bash run.sh SOURCE PRIVATE BASELINE R2 R3` using the R3 source checkout, owner-supplied program files 697.bin, 698.bin and 715.bin, boot headers 698.ip and 715.ip, and three reader build directories. The source checkout needs its SH toolchain or an equivalent one on PATH, Python 3, a C compiler and patch. The script applies the test-only literal pool correction to a temporary copy of the stage test when necessary. No private program or driver files are supplied. The source difference from R2 is included separately in magforce.patch.
