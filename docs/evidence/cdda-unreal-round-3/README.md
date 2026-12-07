# Evidence: Unreal Tournament, round 3 (build)

For [docs/cdda-unreal-round-3.md](../../cdda-unreal-round-3.md) and its
[delivery](../../cdda-unreal-round-3-delivery.md). This folder holds flags,
addresses, counts and digests only; the owner's programs were read in place
and are not copied here.

## Inputs

| Input | Size | SHA-256 | Use |
|---|---|---|---|
| PAL `1ST_READ.BIN` (T-15113D-50) | 2,611,836 | `101b81464233019e37b4e6c4c7dd5b9323c7aecfd42089a4544d06cc323e4da1` | `test_native_heap_restart.py`: UT's own allocate, release, initializer and second start |
| US `UTDC.BIN` (T15125N) | 2,609,020 | `7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3` | The same |
| CD music reader `859afe7b367c` (round 2, delivered) | 359,832 | `b73f7dd9e2ba7c4c4ee1ee0f0fa85afdec4428b3b7e7e91a402ead3252f8ad87` | CONTROL; rebuilt before the change, the same bytes |

## Files

| File | What |
|---|---|
| `build.sh` | Every build and check in clean worktrees, before (`5c76e5dd`) and after. Usage: `build.sh 1d6ac3d0 <PAL 1ST_READ.BIN> <UTDC.BIN>` |
| `readers.txt` | Reader bytes before and after, and the worker's code, data start and fill |
| `ce.txt` | The 24 Windows CE recipes before and after |
| `objects.txt` | `objcmp` of round 2 rebuilt against the new module |
| `stack.txt` | `../cdda-unreal-round-2/stack_depth.py` on both |
| `lease-valid-linked.txt` | The linked `lease_valid` |
| `tests.txt` | The test logs' results on the clean build |
| `package.py`, `README.template.txt`, `package-*` | The archive and its README, inventory and sums |
| `retail-native-cdda-1d6ac3d0ead4.kui` | The delivered reader |

## The room gate (not committed)

Two attempts were built in the working tree and reverted; neither is in the
source:
- one store of a single RESULT before the free check's stop: the code grows
  12 bytes and links;
- the grouped five codes of the spec's fallback 1: the code grows 60 bytes
  (`.text` `0xBE0C` → `0xBE48`), the data starts at `AC10C960` and ends at
  `AC11073C`, and the link refuses ("Native persistent state overlaps its
  owned stack").

So the delivery has no codes, as the owner chose.
