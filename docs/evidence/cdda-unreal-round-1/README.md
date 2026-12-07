# Evidence: Unreal Tournament, round 1

For [docs/cdda-unreal-round-1.md](../../cdda-unreal-round-1.md). Flags, addresses, counts and digests only; the
owner's programs are read in place and never copied here.

| File | What it is |
|---|---|
| `run.sh` | Builds K-UI's record path before (a checkout of `c782656b`) and after (this tree) and runs the two checks below |
| `reach.py`, `reach.txt` | All 426 programs of the 20 November corpus: the record before and after; 425 the same, PAL UT changed |
| `rec.c`, `records.txt` | The record K-UI builds for `UTDC.BIN` and the PAL program, with the proof bit: driver, heap, call and exit addresses; replay of each record |
| `utdc-record.txt` | Round 2's `r2_full` output for `UTDC.BIN` after the change (it is not in the corpus: the US disc boots the launcher) |
| `dr.py` | The disassembly reader used for section 1 (prints a range of an `objdump` listing with string literals named) |

The addresses in section 1 come from `sh-elf-objdump -D -EL -b binary -m sh4 --adjust-vma=0x8c010000` of each program,
read with `dr.py`.
| `prototype.diff` | The round 1 change as studied (K-UI only), to be applied as the build's source commit |
| `build.sh`, `readers.txt` | Every reader recipe before and after the code commit; the Windows CE comparison; A2 rebuilt |
| `gui.sh`, `gui.txt` | The K-UI from the clean worktree of `f6210a1b`: lines, reader inputs, build, package, verify, objects against A2 |
| `host-tests.txt` | The host tests' summary lines |
| `package.py`, `README.template.txt`, `package-*` | The manual-copy archive's assembly and its README, inventory and sums |
