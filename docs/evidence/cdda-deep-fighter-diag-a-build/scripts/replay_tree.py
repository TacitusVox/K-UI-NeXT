# Trials (spec 4.4): a persistent replay tree, spec 6 steps 1-3, with the fix A tool's own functions.
# usage: python3 replay_tree.py REPO TREE   (REPO holds tools/build_standalone_disc_header.py)
import sys, hashlib, subprocess
from pathlib import Path
sys.path.insert(0, sys.argv[1] + "/tools")
import build_standalone_disc_header as t
tree = Path(sys.argv[2])
t.git("worktree", "add", "-q", "--detach", str(tree), t.BASELINE)
(tree / ".deps").symlink_to((t.ROOT / ".deps").resolve(), target_is_directory=True)
t.source_update(tree, t.VGA, False)
patch = t.git("diff", t.FIX + "^", t.FIX, "--", *t.FILES)
subprocess.run(["git", "apply", "-"], input=patch, cwd=tree, check=True)
# Commit the replay state in the detached tree so trial diffs can be reset to it.
subprocess.run(["git", "-c", "user.name=replay", "-c", "user.email=replay@localhost", "commit", "-q", "-a",
                "-m", "replay: base + VGA lines 5032d31d + fix A b3321ec9 (scratch only)"], cwd=tree, check=True)
print("replay tree", tree, t.git("rev-parse", "HEAD", cwd=tree).decode().strip())
