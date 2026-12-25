#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the GUI and its matching media assets as a partial testing update."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

from make_update import make_update
from stage_distribution import GUIDE_DIR, PREVIEW, ROOT, SOFTWARE, checked_inventory, verify_linked_gui


def package(runtime, output):
    # Do not stage a local card or directory. The only inherited roles we
    # replace are the GUI, its decoder and the listed official guides.
    owned = checked_inventory()
    with tempfile.TemporaryDirectory(prefix="kui-media-") as tmp:
        stage = Path(tmp) / "KUI"
        stage.mkdir()
        gui = stage / "runtime.kui"
        shutil.copyfile(runtime, gui)
        verify_linked_gui(gui, ROOT / SOFTWARE)
        for name, data in owned.items():
            if name == PREVIEW or name.startswith(GUIDE_DIR):
                path = stage / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
        return make_update(stage, output, channel="testing")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runtime", type=Path, help="Packaged distribution GUI")
    parser.add_argument("output", type=Path, help="A .kup or a ZIP containing one .kup")
    args = parser.parse_args()
    try:
        report = package(args.runtime, args.output)
        print(f"Verified {len(report['members'])} members in {args.output}")
        print("Consumer SHA-256", report["consumer"]["source_sha256"])
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        parser.exit(1, f"{exc}\n")
