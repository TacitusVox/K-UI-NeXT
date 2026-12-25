#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Leave the tool's two trees on disk, for a look at their objects (host only).

usage: replay_tree.py REPO TREE parent|exchanged [REVISION]

tools/build_sci4_physical.py removes its temporary tree when it ends. This
makes the same tree with the tool's own functions and keeps it: the reader's
recorded source with Main's VGA stage change, built (parent), and then with
the revision's driver, recipe and gate, built by the recipe as the tool
builds it (exchanged). TREE is a git worktree of REPO; remove it with
`git worktree remove --force TREE`. Run with the SH toolchain on PATH and
KOS's environ.sh sourced. The parent's module must have the pinned hash.
"""
from pathlib import Path
import subprocess
import sys

repo, tree, mode = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve(), sys.argv[3]
sys.path.insert(0, str(repo / "tools"))
import build_sci4_physical as tool  # noqa: E402
from build_sci4_physical import vga  # noqa: E402

assert mode in ("parent", "exchanged"), mode
revision = vga.git("rev-parse", "--verify", (sys.argv[4] if len(sys.argv) > 4 else "HEAD") + "^{commit}").decode().strip()
baseline, label, role = tool.role_group()
logs = tree.parent / (tree.name + "-logs")
logs.mkdir()
vga.git("worktree", "add", "-q", "--detach", str(tree), baseline)
(tree / ".deps").symlink_to((repo / ".deps").resolve(), target_is_directory=True)
vga.compile_roles(tree, (role,), label, 4, logs / "original.log")
vga.source_update(tree, tool.VGA_REVISION, True)
payload, memory, _ = vga.compile_roles(tree, (role,), label, 4, logs / "vga.log")[tool.ROLE]
parent = tool.envelope(payload, memory, tool.VGA_REVISION[:12])
assert vga.sha(parent) == tool.PARENT_SHA256, "the parent is not reproduced"
if mode == "exchanged":
    tool.exchange(tree, revision, logs / "exchange.log")
    with (logs / "sci4.log").open("wb") as f:
        subprocess.run(["make", "-j4", "-f", tool.RECIPE, "BUILD_ID=" + label, "KUI_SCI3=1", "KUI_SCI4=1",
                        "KUI_SCI_BUILD_ID=" + revision[:12], tool.ROLE],
                       cwd=tree, stdout=f, stderr=subprocess.STDOUT, check=True)
print("%s tree at %s: parent %s reproduced" % (mode, tree, tool.PARENT_SHA256[:12]))
