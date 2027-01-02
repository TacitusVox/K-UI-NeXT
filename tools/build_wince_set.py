#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the everyday Windows CE readers, all from one commit (docs/wince-everyday-set.md).

config/wince-readers.json names every file, its kernel and its options. config/distribution.json ships them, but those marked not_shipped.
The Makefiles' own defaults stay those of the 24 readers shipped before, which tools/rebuild_distribution_wince.py still rebuilds.
A file with a build ID and checksum of its own there is one a console run accepted: it is built with that ID and must be those bytes.

usage: build_wince_set.py OUT [--revision REV] [--workers N] [--only FILE ...] [--build-id ID]
Source .deps/kos/environ.sh first. OUT is a new folder outside the checkout: the files, a log each, and build.json."""
import argparse, hashlib, json, os, queue, re, subprocess as sp, sys, threading, time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from retail_package import inspect_retail
from runtime_package import envelope, flatten_elf

ENV = {k: v for k, v in os.environ.items() if not k.startswith(("KUI_", "TOY_", "ARMADA_", "GIT_")) and k not in
       ("BUILD_ID", "MAKEFLAGS", "MFLAGS", "GNUMAKEFLAGS", "MAKEOVERRIDES", "SD_PROFILE")} | {"PYTHONDONTWRITEBYTECODE": "1"}
git = lambda *a, cwd=ROOT: sp.check_output(["git", *a], cwd=cwd, text=True).strip()


def table(text):
    """Every file with its Makefile and the whole list of its options."""
    data = json.loads(text)
    rows = {}
    for r in data["files"]:
        group = r.get("group")
        options = [*data["options"][r["recipe"]], *data["every_reader"], *r.get("options", [])]
        if r.get("kernel"):
            options.append("KUI_WINCE_CDDA_%s_KERNEL=%s" % (group.upper(), r["kernel"]))
        if r["file"] in rows:
            raise ValueError("listed twice: " + r["file"])
        rows[r["file"]] = dict(r, makefile="Makefile.%s-stream" % group if group else "Makefile.dc", make=options)
    return rows


def kernel_file(source, group, kernel):
    """ce-cdda-<first 12 hex digits of the kernel's SHA-256>.kui, from the group's header."""
    text = (source / ("include/kui/wince_cdda_%s_kernels.h" % group)).read_text()
    g = group.upper()
    at = text.index("== KUI_WINCE_CDDA_%s_KERNEL_%s\n" % (g, kernel))
    return "ce-cdda-%s.kui" % "".join(re.findall(r"0x(\w\w)\b", text[text.index("SHA256_BYTES", at):])[:6])


def build(tree, row, build_id, log):
    make = ["make", "-f", row["makefile"], "BUILD_ID=" + build_id, *row["make"]]
    folder = "build/retail-ce"
    if row.get("group"):
        rules = sp.run([*make, "-pn", "no-such-goal"], cwd=tree, env=ENV, stdout=sp.PIPE, stderr=sp.DEVNULL, text=True).stdout
        folder = re.search(r"^(?:override )?ARMADA_AUDIO_DIR :?= (\S+)$", rules, re.M)[1]
    with log.open("w") as out:
        print(*make, folder, file=out, flush=True)
        if sp.run([*make, "-B", "-j1", folder + "/entry.elf"], cwd=tree, env=ENV, stdout=out, stderr=sp.STDOUT).returncode:
            raise RuntimeError("see " + str(log))
    data = envelope(*flatten_elf((tree / folder / "entry.elf").read_bytes()), build_id)
    inspect_retail(data, ce=True)
    return data


def run(out, commit, rows, build_id=None, workers=4):
    """Build ROWS from COMMIT, WORKERS at a time, each in its own worktree. Returns the results and the failures."""
    tasks, results, failed, lock = queue.Queue(), {}, [], threading.Lock()
    for name in sorted(rows):
        tasks.put(name)

    def worker(number):
        tree = out / ("tree-%d" % number)
        with lock:
            git("worktree", "add", "--quiet", "--no-checkout", "--detach", str(tree), commit)
        try:
            git("checkout", "HEAD", "--", ".", ":!docs", ":!resources/distribution", cwd=tree)
            (tree / ".deps").symlink_to((ROOT / ".deps").resolve(), target_is_directory=True)
            while True:
                try:
                    name = tasks.get_nowait()
                except queue.Empty:
                    return
                row, start = rows[name], time.time()
                try:
                    if row.get("kernel") and kernel_file(tree, row["group"], row["kernel"]) != name:
                        raise ValueError("the header names another kernel")
                    used = build_id or row.get("build") or commit[:12]
                    data = build(tree, row, used, out / (name + ".log"))
                    digest = hashlib.sha256(data).hexdigest()
                    if not build_id and row.get("sha256") not in (None, digest):
                        raise ValueError("not the accepted bytes: " + digest)
                    (out / name).write_bytes(data)
                    with lock:
                        results[name] = dict(build=used, bytes=len(data), sha256=digest, game=row["game"], recipe=row["recipe"],
                                             makefile=row["makefile"], make=row["make"])
                        print("%s %s %s %7d %s %.0fs" % (name, used, row["recipe"], len(data), digest[:16], time.time() - start), flush=True)
                except Exception as error:
                    with lock:
                        failed.append(name)
                        print("FAILED %s: %s" % (name, error), flush=True)
        finally:
            with lock:
                git("worktree", "remove", "--force", str(tree))

    threads = [threading.Thread(target=worker, args=(n,)) for n in range(workers)]
    [t.start() for t in threads]
    [t.join() for t in threads]
    return results, failed


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("output", type=Path)
    p.add_argument("--revision", default="HEAD")
    p.add_argument("--workers", type=int, default=4)
    p.add_argument("--only", action="append")
    p.add_argument("--build-id", help="for a comparison with an older build: this ID in every file, and no accepted bytes asked")
    a = p.parse_args()
    out = a.output.resolve()
    if out.exists() or out.is_relative_to(ROOT) or not os.environ.get("KOS_BASE"):
        p.error("source KallistiOS's environ.sh, and name a new folder outside the checkout")
    commit = git("rev-parse", "--verify", a.revision + "^{commit}")
    rows = table(git("show", commit + ":config/wince-readers.json"))
    if a.only:
        rows = {n: rows[n] for n in a.only}
    out.mkdir(parents=True)
    results, failed = run(out, commit, rows, a.build_id, a.workers)
    (out / "build.json").write_text(json.dumps(dict(source=commit, files=results), indent=1, sort_keys=True) + "\n")
    print("%d of %d built from %s" % (len(results), len(rows), commit))
    return bool(failed)


if __name__ == "__main__":
    sys.exit(main())
