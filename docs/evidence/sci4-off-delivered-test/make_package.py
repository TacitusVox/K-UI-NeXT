#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The module-only console test package of docs/sci4-off-delivered-spec.md 11.2.

    python3 docs/evidence/sci4-off-delivered-test/make_package.py <tree> <tool output> <out.zip> <YYYY-MM-DDTHH:MM, CST>

<tree> is a checkout of this branch; <tool output> is a folder that tools/build_sci4_physical.py wrote.
The new module must have the sha256 that the build record,
docs/evidence/sci4-off-delivered-build/qualification.json beside this folder, holds, and the control
must be the tree's resources/distribution/apps/games/retail-physical.kui with the sha256 that
config/distribution.json pins and the tool names as its parent. The ZIP holds this folder's
package-README.txt as README.txt, the new module, the control, an inventory and SHA256SUMS.txt, in a
fixed order with the given time on every entry. Prints the inventory. Host only."""
import datetime
import hashlib
import json
import sys
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
tree, output, out, when = (Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3]),
                           datetime.datetime.fromisoformat(sys.argv[4]))
sys.path.insert(0, str(tree / "tools"))
from runtime_package import verify  # noqa: E402

GAMES = "KUI/apps/games/retail-physical.kui"
record = json.loads((HERE.parent / "sci4-off-delivered-build/qualification.json").read_text())
pinned = json.loads((tree / "config/distribution.json").read_text())


def sha(data):
    return hashlib.sha256(data).hexdigest()


module = (output / "release/retail-physical.kui").read_bytes()
control = (tree / "resources/distribution/apps/games/retail-physical.kui").read_bytes()
if sha(module) != record["module"]["sha256"]:
    raise SystemExit("the tool's module is not the one the build record holds: " + sha(module))
if sha(control) != record["parent"]["sha256"] or sha(control) != pinned["files"]["apps/games/retail-physical.kui"]:
    raise SystemExit("the distribution's retail-physical.kui is not the pinned parent: " + sha(control))
FILES = (  # path in the ZIP, bytes, role
    (GAMES, module, "launches 2 and 3: the distributed Standard reader, Virtual VMU Off, with SCI4 in its SCI "
     "resident (tools/build_sci4_physical.py at %s)" % record["revision"][:12]),
    ("CONTROL/" + GAMES, control, "launch 1: the distributed Standard reader, Virtual VMU Off, as the release "
     "ships it (old driver)"),
)
entries, inventory = [("README.txt", (HERE / "package-README.txt").read_bytes())], {}
for path, data, role in FILES:
    info = verify(data)
    entries.append((path, data))
    inventory[path] = {"role": role, "bytes": len(data), "sha256": sha(data), "build": info["build"],
                       "payload_bytes": info["payload_bytes"], "payload_crc32": info["crc32"].upper()}
document = {
    "schema": "kui.manual-zip.inventory.v1",
    "package": "SCI4 in the distributed Standard reader, Virtual VMU Off: console test",
    "changed_on_card": [GAMES],
    "retained": "everything else on the card, K-UI included",
    "sources": {
        "module": "tools/build_sci4_physical.py --revision %s (build record "
                  "docs/evidence/sci4-off-delivered-build)" % record["revision"],
        "control": "resources/distribution/apps/games/retail-physical.kui, the release's copy, pinned in "
                   "config/distribution.json",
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
