#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Surfer 3 kit's launch selection (launcher/routes.py) for the new module, on three K-UI builds: the two the kit
names, with its pinned inputs, and 3a1d5ff7043f of the pack games test, a clean checkout of that commit.
usage: selection.py KIT MODULES OUT GUI=fd3df5a0 RC=a41ab75b PACK=3a1d5ff7   (the last three are source folders)"""
import hashlib, json, pathlib, shutil, subprocess, sys, tempfile
kit, modules, out, gui, rc, pack = (pathlib.Path(a).resolve() for a in sys.argv[1:])
new = modules / "ce-cdda-28ed98cbb3b9.kui"
git = lambda *a: subprocess.check_output(["git", "-C", str(pack), *a], text=True).strip()
head = git("rev-parse", "HEAD")
assert head.startswith("3a1d5ff7043f") and not git("status", "--porcelain", "--untracked-files=no"), "pack K-UI source"
with tempfile.TemporaryDirectory() as t:
    k = pathlib.Path(t) / "launcher"; shutil.copytree(kit / "launcher", k)
    p = json.loads((k / "profiles.json").read_text())
    p["CHAMPIONSHIP_SURFER"]["sha256"] = hashlib.sha256(new.read_bytes()).hexdigest()
    (k / "profiles.json").write_text(json.dumps(p))
    c = (k / "routes.c").read_text(); assert c.count('"a743badcc034"') == 1  # the kit pins Surfer 3's build ID
    (k / "routes.c").write_text(c.replace("a743badcc034", new.read_bytes()[40:52].decode()))
    m = json.loads((k / "media/gui-verified.json").read_text()); m["commit"] = head
    for group in ("build_inputs", "test_inputs"):
        m[group] = {f: git("rev-parse", "HEAD:" + f) for f in m[group]}
    for source, label, pinned in ((gui, "gui", None), (rc, "rc", None), (pack, "gui", m)):
        if pinned: (k / "media/gui-verified.json").write_text(json.dumps(pinned))
        r = pathlib.Path(t) / "r"; r.mkdir(exist_ok=True)
        subprocess.run([sys.executable, "-B", str(k / "routes.py"), str(source), str(modules), str(r)], check=True)
        name = "pack" if pinned else label
        out.mkdir(exist_ok=True); shutil.copy(r / f"routes-{label}.json", out / f"routes-{name}.json")
        print(name, json.loads((out / f"routes-{name}.json").read_text())["CHAMPIONSHIP_SURFER"]["selected"])
