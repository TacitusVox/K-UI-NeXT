#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble visit 1 of boot disc version 5 (docs/boot-disc-plan.md 2.14) as one manual-copy archive: 1-COPY/ holds
the disc program as KUI/recovery.kui, the tools program as KUI/tools.kui and the test takeover file; 2-BACK/ the
Card tools file of the version 4 boot disc.
usage: package.py OUTDIR   (after `make -f config/boot5.mk boot5`, from a clean checkout of the commit built)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
out, = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
sys.path.insert(0, os.path.join(REPO, "tools"))
import make_bootdisc_test
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(os.path.join(REPO, p), "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True).strip()
def runtime(d):
    """The header's own fields; the packing tool refuses the test file's size, so it is not asked."""
    import struct, zlib
    payload, memory, crc = struct.unpack_from("<I", d, 16)[0], struct.unpack_from("<I", d, 28)[0], struct.unpack_from("<I", d, 32)[0]
    assert d[:8] == b"KUIRUN1\0" and len(d) == 64 + payload and zlib.crc32(d[64:]) == crc and zlib.crc32(d[:60]) == struct.unpack_from("<I", d, 60)[0]
    return {"build": d[40:52].decode("ascii"), "payload_bytes": payload, "memory_bytes": memory, "payload_crc32": "%08x" % crc}
disc, tools, old = read("build/boot5/disc5/program.kui"), read("build/boot5/tools5/program.kui"), read("resources/distribution/tools.kui")
test, made_from, test_build = make_bootdisc_test.build(disc)
BUILD = runtime(disc)["build"]
assert runtime(tools)["build"] == BUILD == made_from == git("rev-parse", "--short=12", "HEAD")
assert not git("status", "--porcelain", "--", "src", "include", "config", "third_party", "Makefile", "Makefile.dc", "tools")
assert runtime(old)["build"] == "f846ecf18e03" and b"K-UI Bootloader v5" in disc and b"K-UI Bootloader v5" not in old
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Boot-Disc-5-Visit-1-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, BUILD)
def row(top, card, d, what): return dict(path=top + "/" + card, card_path=card, bytes=len(d), sha256=sha(d), what=what, runtime=runtime(d))
changed = [row("1-COPY", "KUI/recovery.kui", disc, "the disc program of boot disc 5, in the place of the spare K-UI for this visit"),
           row("1-COPY", "KUI/tools.kui", tools, "the tools program of boot disc 5 (Card tools)"),
           row("1-COPY", "KUI/bootdisc-test.kui", test, "the disc program padded to 4.2 MiB with header build " + test_build + " (tools/make_bootdisc_test.py)")]
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "boot disc version 5, step 1, console visit 1 (docs/boot-disc-plan.md 2.14)",
    "packaged_at": git("rev-parse", "HEAD"),
    "gui": {"replaced": False, "status": "no K-UI file; the K-UI on the card is started as it is (recorded as installed: e842d183f6c4)"},
    "changed": changed, "included_unchanged": [],
    "files_to_go_back": [row("2-BACK", "KUI/tools.kui", old, "Card tools of the version 4 boot disc")],
    "retained": {"everything else": "both K-UI files, every reader, banks, settings, cards, saves and games",
                 "KUI/recovery.kui": "an existing spare K-UI is renamed by the owner before the copy and put back after the visit"},
    "excluded": "K-UI, readers, KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@BUILD@": BUILD, "@DISC@": format(len(disc), ","), "@TOOLS@": format(len(tools), ","), "@TEST@": format(len(test), ",")}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii"))]
files += [(r["path"], d) for r, d in zip(changed, (disc, tools, test))] + [("2-BACK/KUI/tools.kui", old)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = open(zp, "rb").read(); print(name, len(z), sha(z))
