# S0.2: the replay (spec 6 steps 1-3) alone, with the tool's own functions.
import sys, tempfile, hashlib, json
from pathlib import Path
sys.path.insert(0, sys.argv[1] + "/tools")
import build_standalone_disc_header as t
dest = Path(sys.argv[2]); dest.mkdir(parents=True)
installed = t.git("show", "HEAD:" + t.INSTALLED)
with tempfile.TemporaryDirectory(prefix="s02-") as folder:
    tree = Path(folder) / "source"
    t.git("worktree", "add", "-q", "--detach", str(tree), t.BASELINE)
    try:
        (tree / ".deps").symlink_to((t.ROOT / ".deps").resolve(), target_is_directory=True)
        t.source_update(tree, t.VGA, False)
        payload, mem = t.compile_once(tree, t.BASE_LABEL, False, 4, dest / "replay.log", dest / "replay")
        blob = t.envelope(payload, mem, t.VGA[:12])
        (dest / "replay.kui").write_bytes(blob)
    finally:
        t.git("worktree", "remove", "--force", str(tree))
print("installed", hashlib.sha256(installed).hexdigest(), t.verify(installed))
print("replay   ", hashlib.sha256(blob).hexdigest(), t.verify(blob))
print("S0.2", "PASS equal bytes" if blob == installed else "FAIL differ")
