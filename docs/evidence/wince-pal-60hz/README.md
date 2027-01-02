# Scripts behind docs/wince-pal-60hz.md

They hold no game data, and their paths are those of the machine they ran on. The games' files
they read are private and not in the repository.

- `mkdisc.py`: a sparse disc from a startup folder (the disc's own programs, all other files
  read as zeros), with byte changes if wanted. `rawpatch.py`: the same changes on a whole disc.
- `go.sh`: one disc in Flycast under Xvfb, with the console's region, TV standard and cable
  set, and a picture every few seconds. `sweep.sh`: all European Windows CE programs, each on a
  US and on a European console. `keys.py`: controller input. `ram.py`: the console's memory.
- `cc.py`: where a program asks for the console's country. `pe.py`: disassembly with imports.
- `pat.py`, `pat2.py`: the code each place is found by, and how often it occurs in all programs.
- `real.py`, `real.c`: the K-UI stage's search and the controller's change over the real discs'
  file lists and programs, compared with the program tried in the emulator.
- `tvbuild.py`: the test readers. `readers-sha256.txt`: what it built.
