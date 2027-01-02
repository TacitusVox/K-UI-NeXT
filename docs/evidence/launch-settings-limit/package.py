#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Pack the launch settings test K-UI as a manual-copy ZIP.

package.py NEW.kui INSTALLED.kui SOURCE-COMMIT OUTPUT-FOLDER
"""
import datetime
import hashlib
import json
from pathlib import Path
import sys
import zipfile
import zoneinfo

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "tools"))
import runtime_package  # noqa: E402

INSTALLED = "3a1d5ff7043f"
INSTALLED_SHA = "989e6f7144724ebdbcd52a769763f50c403da022c26cbc8082b5d2022a5ad94a"


def main():
    new, old, source, out = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], Path(sys.argv[4])
    data, back = new.read_bytes(), old.read_bytes()
    build = source[:12]
    if len(source) != 40 or hashlib.sha256(back).hexdigest() != INSTALLED_SHA:
        raise SystemExit("Expected a full commit and the delivered 3a1d5ff7043f")
    info = runtime_package.verify(data)
    if info["build"] != build:
        raise SystemExit(f"The K-UI says {info['build']}, not {build}")
    now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
    zone = now.tzname()
    name = f"KUI-Settings-Limit-{now:%d%b%Y-%H%M}-{zone}-{build}.zip".replace(f"{now:%b}", f"{now:%b}".upper())
    files = {"1-COPY/KUI/boot.kui": data, "1-COPY/KUI/runtime.kui": data,
             "2-BACK/KUI/boot.kui": back, "2-BACK/KUI/runtime.kui": back}
    readme = (HERE / "README.template.txt").read_text(encoding="ascii")
    for key, value in {"@BUILD@": build, "@DATE@": f"{now.day} {now:%B %Y, %H:%M} {zone}",
                       "@BEFORE@": f"{len(back):,}", "@AFTER@": f"{len(data):,}",
                       "@DELTA@": f"{len(data) - len(back):+,}"}.items():
        readme = readme.replace(key, value)
    if "@" in readme:
        raise SystemExit("README placeholder left")

    def row(path):
        return {"path": path, "card_path": path.split("/", 1)[1], "bytes": len(files[path]),
                "sha256": hashlib.sha256(files[path]).hexdigest()}
    inventory = {
        "schema": "kui.manual-copy-inventory.v1", "package": name,
        "round": "Launch settings for more than 128 games (docs/launch-settings-limit.md)",
        "gui": {"build": build, "source": source, "base": INSTALLED,
                "status": "K-UI 3a1d5ff7043f with the launch settings change and nothing else"},
        "changed": [row(path) for path in files if path.startswith("1-")],
        "files_to_go_back": [row(path) for path in files if path.startswith("2-")],
        "retained": {"everything else": "every other file on the card is left as it is"},
        "excluded": "readers, KUPs, activation records, banks, settings, game and user data",
        "console": "not run on a console; host checks only"}
    members = {"README.txt": readme.encode("ascii"),
               "INVENTORY.json": (json.dumps(inventory, indent=2) + "\n").encode("ascii"), **files}
    members["SHA256SUMS.txt"] = "".join(
        f"{hashlib.sha256(body).hexdigest()}  {path}\n" for path, body in members.items()).encode("ascii")
    out.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(out / name, "x", zipfile.ZIP_DEFLATED) as archive:
        for path, body in members.items():
            archive.writestr(zipfile.ZipInfo(path, now.timetuple()[:6]), body, zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(out / name) as archive:
        if archive.testzip() or any(archive.read(path) != body for path, body in members.items()):
            raise SystemExit("ZIP reread failed")
    print(out / name)


if __name__ == "__main__":
    main()
