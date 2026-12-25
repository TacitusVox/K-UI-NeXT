# Yamazaki and Rogue Spear, CD music Off refusal: host evidence

For [../../cdda-yamazaki-roguespear-off-refusal.md](../../cdda-yamazaki-roguespear-off-refusal.md).
Host checks only. No game bytes here.

- `capacity.c`: K-UI's map-capacity read (`native_map_capacity.h`,
  `KUI_GUI_LONG_MAP=1`) over a module file. Built with
  `cc -std=c11 -I include -DKUI_GUI_LONG_MAP=1 capacity.c`.
  `capacity.txt`: its result for the f8807cb cohort's New and standalone
  modules and kit D's trial reader.
- `check.py`: reads each game's track sheet and program in place
  (`python3 -I check.py <corpus>/games 64`), checks size and CRC-32, and
  prints the refusal text for the lowest and highest data-piece counts.
  `check.txt`: its output.
- `kui-diff.txt`: the route's files are identical between `91be66b0` and
  `0bc8f83d`.
