# Evidence: the RAM-map reader with the LOW row (Speed Devils, option 2)

Spec: [docs/cdda-speed-devils-ram-map.md](../../cdda-speed-devils-ram-map.md).
Delivery: [docs/cdda-speed-devils-ram-map-delivery.md](../../cdda-speed-devils-ram-map-delivery.md).

| File | What it is |
|---|---|
| `build.sh` | Every build and check, in clean worktrees before (`f8988c28`) and after (`51494846`) the code commit |
| `build-output.txt` | Its output, 7 December 2026 |
| `vga_standalone.py` | `tools/check_native_test_vga.py`'s three checks on a standalone build |
| `admission.py`, `admission.txt` | The installed K-UI `945f4e0a836c`'s own admission functions on the map file and the installed standalone |
| `gui-lines.txt` | `tools/check_gui_lines.py --installed-has 618a538c` |
| `package.py`, `README.template.txt` | The archive's assembly and its README |
| `package-README.txt`, `package-INVENTORY.json`, `package-SHA256SUMS.txt` | What the archive holds |
| `retail-native-standalone-51494846b661.kui` | The delivered map build (K-UI software; no game data) |

Host and linked checks only. Not run on a console.
