# Evidence: fix S (build)

For [docs/cdda-d1-spec-s-h1.md](../../cdda-d1-spec-s-h1.md) section 2 and
its [delivery](../../cdda-d1-s-delivery.md). This folder holds flags,
addresses, counts and digests only; the owner's programs were read in place
and are not copied here. The input inventory, with full hashes, is in the
delivery record.

## Files

| File | What |
|---|---|
| `build.sh` | Every build and check in clean worktrees, before (`8ff3a3f7`) and after (`8e900dc4`), then the linked model from the branch head. Usage: `build.sh 8e900dc4 <UT PAL 1ST_READ.BIN> <UTDC.BIN> <Speed Devils US> <E> <J>` (the script's scratch paths are the session's) |
| `readers.txt` | Reader bytes before and after, and the worker's code, data start and fill |
| `ce.txt` | The 24 Windows CE recipes before and after |
| `objects.txt` | `objcmp` of `1d6ac3d0ead4` rebuilt against the new module |
| `stack.txt` | `../cdda-unreal-round-2/stack_depth.py` on both |
| `linked.txt` | The host model (both builds) and the linked model on Speed Devils, with E and J compared |
| `tests.txt` | The other test logs' results on the clean build |
| `package.py`, `README.template.txt`, `package-*` | The archive and its README, inventory and sums |
| `retail-native-cdda-8e900dc4b1a8.kui` | The delivered reader |
