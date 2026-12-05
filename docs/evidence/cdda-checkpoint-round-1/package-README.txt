K-UI CD music: CHECKPOINT - round 1, K-UI and CD music reader f178e0bc09d5

NOTHING TO SEND BACK
Keep this ZIP. It is the way back to round 1's CD music reader at any
time, whatever later test files you copy.

WHAT IT HOLDS
Round 1's exact files, the same bytes you ran on 5 December 2026:
  KUI/apps/games/retail-native-cdda.kui   the CD music reader f178e0bc09d5
  KUI/boot.kui and KUI/runtime.kui        K-UI f178e0bc09d5 (the same file twice)
Nothing else: no report file, banks, settings or saves.

HOW TO GO BACK
1. Cold boot, open Diagnostics on the Home screen and press UP until the
   top line. If it reads
     Running K-UI 3.0 RC1 SD runtime build f178e0bc09d5
   copy only KUI/apps/games/retail-native-cdda.kui over the one on your
   card.
2. If it names another build, ask me before copying the K-UI files: a
   newer K-UI may carry other work, such as the Windows CE line's. To
   go all the way back anyway, copy all three files; boot.kui and
   runtime.kui always go together.
3. Cold boot from the K-UI CD.
Leave KUI/SURVEY/STREAM.TXT as it is. It is the test report file, not
part of the reader.

FILES
KUI/apps/games/retail-native-cdda.kui   353,464 bytes, build f178e0bc09d5, CRC ABE8FA2E
KUI/boot.kui, KUI/runtime.kui           3,847,860 bytes each, build f178e0bc09d5, CRC ADDF6248
INVENTORY.json lists the files and their hashes; SHA256SUMS.txt has
every file's hash. The project keeps the same files, their source and
how to rebuild them in docs/cdda-checkpoint-round-1.md.
