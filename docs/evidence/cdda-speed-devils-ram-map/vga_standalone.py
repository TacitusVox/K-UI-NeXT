#!/usr/bin/env python3
"""vga_standalone.py BUILD: tools/check_native_test_vga.py's three checks on a
standalone build, whose package is retail-native-standalone.kui: the relay
references the VGA handoff, the linked stage has the handoff, candidate and
catalog, and the packaged stage blob is the linked stage.bin."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tools"))
import check_native_test_vga as tool
from retail_package import STAGE_BLOB_OFFSET
from runtime_package import verify
build = Path(sys.argv[1])
if ("U", "_kui_native_vga_handoff") not in tool.symbols("-u", build / "stage_asm.o"):
    raise SystemExit("relay lacks the VGA handoff")
need = {("T", "_kui_native_vga_handoff"), ("b", "_native_vga_profile"), ("r", "_kui_game_vga_profiles")}
if not need.issubset(tool.symbols("--defined-only", build / "stage.elf")):
    raise SystemExit("linked stage lacks the VGA handoff, candidate or catalog")
package = (build / "retail-native-standalone.kui").read_bytes()
verify(package)
if package[64 + STAGE_BLOB_OFFSET:] != (build / "stage.bin").read_bytes():
    raise SystemExit("packaged stage differs from the linked VGA boot stage")
print("PASS standalone VGA handoff, catalog and packaged boot stage:", build)
