#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The module-only console test package of docs/sci4-off-spec.md 11.2.

    python3 docs/evidence/sci4-off-test/make_package.py <tree> <out.zip> <YYYY-MM-DDTHH:MM, CST>

<tree> is a clean checkout of ed076f3b in which Makefile.retail-physical-sci4-test has built its three
modules at the commit's own label. Each module must have the sha256 that the build record,
docs/evidence/sci4-off-build/modules.txt beside this folder, holds. The ZIP holds this folder's package-README.txt as
README.txt, the three modules, the release's own retail-physical.kui as the restore copy, an
inventory and SHA256SUMS.txt, in a fixed order with the given time on every entry. Prints the
inventory. Host only."""
import datetime
import hashlib
import json
import sys
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
tree, out, when = Path(sys.argv[1]), Path(sys.argv[2]), datetime.datetime.fromisoformat(sys.argv[3])
sys.path.insert(0, str(tree / "tools"))
from runtime_package import verify  # noqa: E402

GAMES = "KUI/apps/games/retail-physical.kui"
FILES = (  # path in the ZIP, file in the tree, role, sha256 that must match
    ("1-CONTROL/" + GAMES, "build/retail-physical-control-test/retail-physical.kui",
     "launch 1: Standard reader, Virtual VMU Off, today's driver (KUI_SCI3=0)",
     "cf4cdcea2ab9d16bc23c974919669d57c25ced88af6ba79e5fb47bf00e0b5cb1"),
    ("2-SCI4/" + GAMES, "build/retail-physical-sci4-test/retail-physical.kui",
     "launch 2: Standard reader, Virtual VMU Off, SCI4 (KUI_SCI3=1 KUI_SCI4=1)",
     "906a8351ccb6c1806626b77e488adf4f70b0760afb3a7e8b154b275cd29176f3"),
    ("3-SCI3-ONLY-IF-ASKED/" + GAMES, "build/retail-physical-sci3-test/retail-physical.kui",
     "launch 3, only if launch 2 fails: Standard reader, Virtual VMU Off, SCI3 alone (KUI_SCI4=0)",
     "c198ebc35e878b87b080eaf1960cc24a00db1837e3cdf487d0c635e8d153831e"),
    ("RESTORE-IF-NO-BACKUP/" + GAMES, "resources/distribution/apps/games/retail-physical.kui",
     "restore only: the release's own retail-physical.kui, delivered bytes",
     "fa0ef2183584baba718a3910cb1a712fae907be8adc19dd7963f70a6e21d76f6"),
)
recorded = (HERE.parent / "sci4-off-build/modules.txt").read_text()  # the build record, beside this folder


def sha(data):
    return hashlib.sha256(data).hexdigest()


entries, inventory = [("README.txt", (HERE / "package-README.txt").read_bytes())], {}
for path, source, role, expected in FILES:
    data = (tree / source).read_bytes()
    if sha(data) != expected:
        raise SystemExit("%s is not the recorded module: %s" % (source, sha(data)))
    if not source.startswith("resources/") and "module sha256 %s " % expected not in recorded:
        raise SystemExit("%s is not in the build record" % source)
    info = verify(data)
    entries.append((path, data))
    inventory[path] = {"role": role, "bytes": len(data), "sha256": expected, "build": info["build"],
                       "payload_bytes": info["payload_bytes"], "payload_crc32": info["crc32"].upper()}
document = {
    "schema": "kui.manual-zip.inventory.v1",
    "package": "SCI4 console test, Virtual VMU Off",
    "changed_on_card": [GAMES],
    "retained": "everything else on the card, K-UI included",
    "sources": {
        "modules": "claude/project-thread-f3qmr9 at ed076f3b (clean), recipe Makefile.retail-physical-sci4-test",
        "restore": "resources/distribution/apps/games/retail-physical.kui at ed076f3b, the release's copy",
    },
    "excluded": "no K-UI, game data, saves, cards, banks, KUPs or settings",
    "files": inventory,
}
entries.append(("inventory.json", (json.dumps(document, indent=2) + "\n").encode()))
sums = "".join("%s  ./%s\n" % (sha(data), path) for path, data in sorted(entries))
entries.append(("SHA256SUMS.txt", sums.encode()))
stamp = when.timetuple()[:6]
with zipfile.ZipFile(out, "w") as archive:
    for path, data in entries:
        entry = zipfile.ZipInfo(path, stamp)
        entry.compress_type = zipfile.ZIP_DEFLATED
        entry.external_attr = 0o644 << 16
        archive.writestr(entry, data)
print(json.dumps(document, indent=2))
