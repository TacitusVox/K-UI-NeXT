<!-- SPDX-License-Identifier: GPL-3.0-only -->
# Rush 2049 beta scratch writer

Keep this directory beside `replay`. The same build inputs, toolchain and limitations apply. Supply the private 1026 inputs only.

```sh
python3 -I probe.py /path/to/B /private/games /path/to/B/build/original-B
python3 -I probe.py /path/to/B /private/games /path/to/B/build/fix-65376f42d237
```

The ordinary replay reaches the first read under European TV settings with both versions. With US TV settings the game requests an exit before this point on the original reader. With US VGA the original reader reaches an alternate path that also requests a read, so the isolated loop runs on that image as well. The revised reader gets to the first read in all three configurations, and each is checked separately here. This additional isolated test then redirects execution to the title's own call at 8C039740. It runs the game's unmodified scratch initialization loop and stops before the next nested call at 8C0412BC. The model compares all 16 KiB of the low reader window before and after the isolated loop. No sectors are read or synthesized in this test. It does not simulate the intervening gameplay or prove console behavior.

| Linked reader | Stores | First and last touched addresses | Changed bytes in low reader |
|---|---:|---|---:|
| Original, European TV and US VGA | 16 | 8C006000 through 8C00613B | 27 |
| Revised, all three setups | 16 | 8C212000 through 8C21213B | 0 |

The original range includes resident code. The revised addresses fall in the game's enlarged, cleared BSS below the relocated SDK heap. The private executable on disk remains untouched.
