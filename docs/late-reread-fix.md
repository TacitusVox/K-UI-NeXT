# A read that never ends after a CRC error

1 January 2027. Host-checked. No console has run the fix, and no console run is known to have hit the fault.

## The fault

The SD driver's stream remembers in `arrived` that block N waits to be taken. When N fails its check,
`kui_sci_stream_take` throws the block away but leaves `arrived` as it was. The scheduler (`deliver_work` in
`src/loader/retail_async.c`) then believes N still waits and asks for block N+1 first, and only after that for N
again.

Where one visit may wait for the card without a limit that matters, this costs a little time. Where the wait is cut
into slices of 64 bytes, a card that answers later than one slice uses up the visit's wait on N+1. The request for N
then stops that command and has no wait left. The next visit does the same. The read neither ends nor fails.

It takes three things at once: waits in slices, a CRC error, and a card that answers the next requests late.

## Who can hit it

| Reader | Can it happen? | How this is known |
| --- | --- | --- |
| Standard CD music reader (`retail-native-cdda.kui`, `1897440c59f4`), Toy Commander's movies | Yes | Shown on the host with its scheduler, services and driver |
| The same reader, other games | No: waits are cut only in Toy Commander's movie files | By reading |
| The CD music readers for named games | No: they do not serve Toy Commander | By reading |
| Stand-alone New reader, with and without runs | No: 392 damaged reads per form, all ended | Host test |
| Background New dual reader | No: its waits are not cut | By reading |
| Windows CE readers in RC2 (old driver) | Yes | Host test of the CE line; the generic reader's driver |
| Windows CE readers with SCI3 (`claude/project-thread-eulyl2`) | Fixed there by `aa40ef99` | That line's own record |

## The fix

`KUI_LATE_REREAD_FIX=1`: a block that failed its check no longer counts as waiting. It is in `sci3.c` and in the old
driver `sci_stream.c`, and it is off by default, so the accepted readers keep their bytes. The recipe switch is
`KUI_LATE_REREAD=1` in `Makefile.vmu-native-toy-suite-sci3-test`; it reaches the New reader's driver alone. No recipe
turns it on for the old driver.

When the CE line merges: `#if CE_FORM` (from `aa40ef99`) and `#if KUI_LATE_REREAD_FIX` stand at the same place in
`sci3.c` and do the same thing. Make them one condition.

## Checks, all on the host

- `tests/run_late_reread.sh` (`make test-late-reread`), 2,304 reads in the CD music reader's form, for each driver:
  without the fix 1,602 end and 702 do not; with it all end ([output](evidence/cdda-late-reread/results/host-tests.txt)).
- `tests/run_sci3.sh` and `tests/run_sci3_cdda.sh` pass with the switch off and on.
- The fix off: the 12 CD music readers of 24 December and the stand-alone reader rebuild to their delivered bytes, with
  the version text they were built with ([list](evidence/cdda-late-reread/results/accepted-readers.txt)). On Main as it
  stands they differ by that text (`rc.1`, now `rc.2`) and the checksums over it. The distributed Standard reader
  (`9209cc9e1e42`) rebuilds to the same bytes but for its build ID and checksums.
- The CD music readers for single games built since were not rebuilt. With the switch off both drivers' code is the
  old text line for line (`tests/test_toy_test_switches.py` and the pinned source tests hold the old driver to it).
- The fix on: the standard reader builds and passes its gates
  ([recipe](evidence/cdda-late-reread/build.sh)). Given the same build ID, only the New reader differs from the accepted
  one. It is 8 bytes longer and keeps 1,536 bytes free below its stack (1,568 before). Build `39945c20773a`, SHA-256
  `3690f71fe1cfa19c70135717451a95ae07221b2483d6d3e40a122db7015832ac`. Delivered for a test on 31 December, below.

## What a console run must show

Only the standard CD music reader needs one, with Toy Commander: that its movies, game and music are as good as on
`1897440c59f4`. The fault itself cannot be called up on a console at will, so such a run shows that the fix does no harm,
not that it cures the fault.

## The console check, delivered 31 December 2026, not run yet

`KUI-Toy-Commander-Read-Fix-31DEC2026-2302-CST-39945c20773a.zip`, 462,410 bytes, SHA-256 `c4e8bb07c658e64e7450b949e1704958fa4eb73b184b4bdb529cc2c80c54ba4d`: the fixed reader, the accepted one to go back, a blank report file and
[the README](evidence/cdda-late-reread/package-README.txt). No K-UI. `tests/test_toy_reader_package.c` admits both readers.

One launch: Toy Commander (US, MK-57020, `CDC493B3`) with the virtual VMU Off; with it On the game keeps its own adapter and
the reader is not used. The comparison is its launch of 24 December on `5feb45896865`: 1,519 of 1,521 intro frames on time
([record](cdda-run-build.md#the-console-result-24-december-2026-console)). It shares no file with the pack disc test
(`3a1d5ff7043f`); run Toy Commander first.
