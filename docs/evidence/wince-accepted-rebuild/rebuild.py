#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build Windows CE readers again and compare each complete file with the delivered one.

usage: rebuild.py OUT shipped COMMIT [COMMIT ...]   the 24 files of config/distribution.json, from each commit's source;
                                                    COMMIT+labels: with the fault page's old labels (see LABELS)
       rebuild.py OUT handoff KITS                  the readers of the 31 December handoff, each from its own snapshot

Run from a K-UI checkout that has codex/wince-reader-handoff, with KallistiOS's environ.sh sourced and .deps prepared.
OUT is a new folder outside the checkout. KITS holds the unpacked console ZIPs of docs/wince-handoff/console, one folder each.

The 24 shipped files were built when K-UI called itself 2.0.0, and each carries that text in its launch line
(docs/evidence/sci2-reader-comparison-2026-12-17/version-replay.md). So that one line of include/kui/version.h is set back
in the private copies, and nothing else. The handoff's readers are built with the version text their source has.
Every build is from clean objects (make -B) in a private worktree; four run side by side, each in its own."""
import csv, hashlib, json, os, queue, re, subprocess as sp, sys, threading, time
from pathlib import Path

JOBS = int(os.environ.get("REBUILD_WORKERS", "4"))
ROOT = Path.cwd().resolve()
OUT, MODE, ARGS = Path(sys.argv[1]).resolve(), sys.argv[2], sys.argv[3:]
assert __debug__ and os.environ.get("KOS_BASE") and not OUT.exists() and not OUT.is_relative_to(ROOT)
ENV = {k: v for k, v in os.environ.items() if not k.startswith(("KUI_", "TOY_", "ARMADA_", "GIT_")) and k not in
       ("BUILD_ID", "MAKEFLAGS", "MFLAGS", "GNUMAKEFLAGS", "MAKEOVERRIDES", "SD_PROFILE")} | {"PYTHONDONTWRITEBYTECODE": "1"}
sys.dont_write_bytecode = True
sys.path.insert(0, str(ROOT / "tools"))
import rebuild_distribution_wince as ce
import runtime_package as package

CD256 = ("KUI_CE_SCI3=1", "KUI_CE_CDDA_RUNS=1", "KUI_CE_CDDA_VRAM_DMA=1", "KUI_CE_CDDA_VRAM_READ=1",
         "KUI_CE_REPORT_SAVE=1", "KUI_CE_CDDA_QUARTZ=1", "KUI_CE_CDDA_COMPACT=1")          # the kits' BUILD.sh / build.sh
QUARTZ = ("KUI_RETAIL_CE_ASYNC_SLOTS=96", "KUI_RETAIL_CE_MAP_RECORD=1", "KUI_CE_READER_FIXES=1", "KUI_CE_VRAM_DMA=1",
          "KUI_CE_VRAM_READ=1", "KUI_CE_SLOW_WINDOW=16", "KUI_CE_SLOW_ADAPT=2", "KUI_WCE_PROBE=0", "KUI_CE_READAHEAD=0",
          "KUI_CE_POOL_KIB=64", "KUI_CE_SCI3=1", "KUI_CE_FAST_CHECK=1", "KUI_CE_QUARTZ=1")   # the Quartz kit's BUILD.sh
HANDOFF = [  # snapshot, build ID, console kit, file, kernel
    ("a1f58754", "27923cdf4ae7", "KUI-WinCE-Quartz-31DEC2026-0015-CST-27923cdf4ae7", "ce-boot.kui", None),
    ("40ba6fe7", "cf9c7e21b842", "KUI-WinCE-CD256-31DEC2026-0933-CST-cf9c7e21b842", "ce-cdda-76e49e9f4cb7.kui", "FOUR_BY_FOUR_EVOLUTION"),
    ("40ba6fe7", "cf9c7e21b842", "KUI-WinCE-CD256-31DEC2026-0933-CST-cf9c7e21b842", "ce-cdda-1b480b32bcb3.kui", "TAXI_2_FRANCE"),
    ("40ba6fe7", "cf9c7e21b842", "KUI-WinCE-CD256-SnoCross-31DEC2026-1012-CST-cf9c7e21b842", "ce-cdda-b68a732a30ce.kui", "SNO_CROSS"),
    ("40ba6fe7", "cf9c7e21b842", "KUI-WinCE-CD256-SnoCross-31DEC2026-1012-CST-cf9c7e21b842", "ce-cdda-93db3411b4c0.kui", "SNO_CROSS_PAL"),
    ("40ba6fe7", "cf9c7e21b842", "KUI-WinCE-CD256-Wave2-31DEC2026-1053-CST-cf9c7e21b842", "ce-cdda-1e092410c41e.kui", "ARCADE_HITS_2"),
    ("40ba6fe7", "cf9c7e21b842", "KUI-WinCE-CD256-Wave2-31DEC2026-1053-CST-cf9c7e21b842", "ce-cdda-0974f36c0dfe.kui", "RAILROAD_TYCOON_II"),
    ("c1637d4a", "f8aeff3c3a14", "KUI-WinCE-CD256-Intro-31DEC2026-1221-CST-f8aeff3c3a14", "ce-cdda-c625a8811ab2.kui", "SPIRIT_OF_SPEED_1937"),
]
# f8aeff3c3a14 changed two label rows of the fault page in src/loader/retail_resident.c for every Windows CE reader.
# "+labels" takes that one file from the snapshot before it, to show that nothing else moves the shipped files.
LABELS = ("40ba6fe7", "src/loader/retail_resident.c")
git = lambda *a, cwd=ROOT: sp.check_output(["git", *a], cwd=cwd, text=True).strip()
sha = lambda data: hashlib.sha256(data).hexdigest()
OUT.mkdir(parents=True)


def tree(source, tag, old_version):
    commit, _, labels = source.partition("+")
    path = OUT / "trees" / tag
    git("worktree", "add", "--quiet", "--no-checkout", "--detach", str(path), commit)
    # Everything but the records; the two kernel lists the recipes read are records too.
    git("checkout", "HEAD", "--", ".", ":!docs", cwd=path)
    git("checkout", "HEAD", "--", *ce.GROUP_RECORDS.values(), cwd=path)
    (path / ".deps").symlink_to((ROOT / ".deps").resolve(), target_is_directory=True)
    if old_version:
        header = path / "include/kui/version.h"
        text, n = re.subn(r'(#define KUI_VERSION )"[^"]+"', r'\1"2.0.0"', header.read_text())
        assert n == 1
        header.write_text(text)
    if labels:
        git("checkout", LABELS[0], "--", LABELS[1], cwd=path)
    return path


tasks = queue.Queue()
if MODE == "shipped":
    pins = json.loads((ROOT / "config/distribution.json").read_text())["files"]
    names = {n.rsplit("/", 1)[-1] for n in pins if re.fullmatch(r"apps/games/ce-(boot|armada-all-on|cdda-.+)\.kui", n)}
    for commit in ARGS:
        probe = tree(commit, commit + "-0", True)
        roles = ce.recipes(probe)
        assert set(roles) == names and len(names) == 24
        for name in sorted(roles, key=lambda n: (n != "ce-armada-all-on.kui", n)):
            delivered = (ROOT / "resources/distribution/apps/games" / name).read_bytes()
            assert sha(delivered) == pins["apps/games/" + name]
            tasks.put((commit, True, roles[name], package.verify(delivered)["build"], delivered))
elif MODE == "handoff":
    for commit, build, kit, name, kernel in HANDOFF:
        delivered = (Path(ARGS[0]) / kit / "KUI/apps/games" / name).read_bytes()
        assert package.verify(delivered)["build"] == build
        folder = kernel and "build/wwp-ce-stream-%s-sci3-runs-report-quartz-256" % kernel.lower().replace("_", "-")
        recipe = ce.Recipe(name, "Makefile.wwp-stream", folder + "/entry.elf", ("KUI_WINCE_CDDA_WWP_KERNEL=" + kernel, *CD256)) \
            if kernel else ce.Recipe(name, "Makefile.dc", "build/retail-ce/entry.elf", QUARTZ)
        tasks.put((commit, False, recipe, build, delivered))
else:
    sys.exit(__doc__)
rows, lock, made = [], threading.Lock(), {}


def worker(number):
    while True:
        try:
            commit, old_version, recipe, build, delivered = tasks.get_nowait()
        except queue.Empty:
            return
        key = "%s-%d" % (commit, number)
        with lock:
            path = OUT / "trees" / key
            if not path.exists():
                tree(commit, key, old_version)
        folder = OUT / commit
        folder.mkdir(exist_ok=True)
        start, error, built = time.time(), "", b""
        try:
            with (folder / (recipe.name + ".log")).open("w") as log:
                sp.run(["make", "-B", "-j1", "-f", recipe.makefile, recipe.target, "BUILD_ID=" + build, *recipe.options],
                       cwd=path, env=ENV, stdout=log, stderr=sp.STDOUT, check=True)
            built = package.envelope(*package.flatten_elf((path / recipe.target).read_bytes()), build)
            (folder / recipe.name).write_bytes(built)
        except Exception as e:  # reported as a row, never as a pass
            error = type(e).__name__
        row = dict(source=commit, name=recipe.name, build=build, delivered_bytes=len(delivered), rebuilt_bytes=len(built),
                   delivered_sha256=sha(delivered), rebuilt_sha256=sha(built) if built else error,
                   identical=bool(built) and built == delivered)
        with lock:
            rows.append(row)
            print("%-9s %-15s %s %s %.0fs" % ("IDENTICAL" if row["identical"] else error or "DIFFERS", row["source"], recipe.name,
                                           build, time.time() - start), flush=True)


threads = [threading.Thread(target=worker, args=(n,)) for n in range(JOBS)]
[t.start() for t in threads]
[t.join() for t in threads]
rows.sort(key=lambda r: (r["source"], r["name"]))
with (OUT / "result.csv").open("w") as f:
    w = csv.DictWriter(f, rows[0], lineterminator="\n")
    w.writeheader()
    w.writerows(rows)
print("%d of %d identical to the delivered files" % (sum(r["identical"] for r in rows), len(rows)))
sys.exit(any(not r["identical"] for r in rows))
