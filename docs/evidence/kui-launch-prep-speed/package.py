#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the K-UI launch-preparation speed-up's manual-copy archive (docs/kui-launch-prep-speed-delivery.md): the
new K-UI (boot.kui and runtime.kui, identical, rebuilt by rebuild.sh after the merge of the line, kept here), CONTROL/:
K-UI 4a668b1a8459 (commit 1, the timing file, alone, with the same line merged; the baseline of Part A and the way
back), and
the installed CD music reader 713ffc33dbcf as an exact copy of fix S5's delivered file, so that the archive is
self-contained. S2's package.py with this round's files; no report file (the timing file is the round's record).
Nothing is rebuilt here.
usage: C1_COMMIT=... C2_COMMIT=... C3_COMMIT=... C4_COMMIT=... MERGE_COMMIT=... CONTROL_COMMIT=...
       package.py OUTDIR GUI_BUILD CONTROL_BUILD
(from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
out, GUI, CGUI = sys.argv[1:4]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
BASE = "5e555cf70a86"
GEN, GEN_SHA = "713ffc33dbcf", "74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
c1, c2, c3, c4 = (os.environ.get("C%d_COMMIT" % i, "") for i in (1, 2, 3, 4))
cm, cc = os.environ.get("MERGE_COMMIT", ""), os.environ.get("CONTROL_COMMIT", "")
assert min(len(c1), len(c2), len(c3), len(c4)) >= 8 and cm.startswith(GUI) and cc.startswith(CGUI)
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-launchprep-%s-%s-control-%s.zip" % (stamp, GUI, CGUI)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path, boot_path = (os.path.join(E, "kui-%s-%s.kui" % (k, GUI)) for k in ("runtime", "boot"))
cgui_path, cboot_path = (os.path.join(E, "kui-%s-%s.kui" % (k, CGUI)) for k in ("runtime", "boot"))
gen_path = os.path.join(EV, "cdda-s5-cached-route-bind/retail-native-cdda-%s.kui" % GEN)
gui, boot, cgui, cboot, gen = read(gui_path), read(boot_path), read(cgui_path), read(cboot_path), read(gen_path)
assert gui == boot and cgui == cboot and gui != cgui and sha(gen) == GEN_SHA
# K-UI: its build; the earlier rounds' lines and the CART title route kept; both write the timing file's new metric
# names (commit 1); the CONTROL K-UI has no scan index or listing code.
assert GUI.encode() in gui and CGUI.encode() in cgui
for text in (b"retail-native-cdda-cart.kui", b"CART lease route 1", b"CART lease reader", b"controller pd 1.07",
             b"reviewed zero tail; executable", b"reviewed second heap start", b"second heap call",
             b"controller start-up, second form", b"late serial route", b"scan_index_entries", b"gmcache_skipped",
             b"launch-timing.txt"):
    assert text in gui and text in cgui, text
assert b"0:/KUI/GMCACHE" in gui
rg, rcg, rgen = runtime(gui_path), runtime(cgui_path), runtime(gen_path)
assert rg["build"] == GUI and rcg["build"] == CGUI and rgen["build"] == GEN
gui_recipe = ("build %s (source %s): docs/gui-lines.md, Building the owner's K-UI: tools/build_distribution_gui.sh "
              "--candidate, then tools/runtime_package.py build --build-id %s, in a clean worktree at that commit with a "
              "clean build/ (docs/evidence/kui-launch-prep-speed/rebuild.sh); Makefile.dc's GUI_SCAN_INDEX and "
              "GUI_GMCACHE_LIST default to 1" % (GUI, cm, GUI))
cgui_recipe = ("build %s (source %s, commit 1 %s with the same line merged): the same recipe in a clean worktree at "
               "that commit (the switches do not exist there)" % (CGUI, cc, c1[:8]))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "K-UI launch preparation speed-up: one scan index for K-UI's whole-image scans, one GMCACHE listing, "
             "one timing file for every launch (docs/kui-launch-prep-speed-spec.md; "
             "docs/kui-launch-prep-speed-delivery.md)",
    "source_commit": cm,
    "source_commits": "%s (the timing file appends each launch's block), %s (the scan index, switch "
                      "KUI_NATIVE_SCAN_INDEX / GUI_SCAN_INDEX), %s (the GMCACHE listing, switch "
                      "KUI_NATIVE_GMCACHE_LIST / GUI_GMCACHE_LIST), %s (the reader-inputs record), %s (the merge of "
                      "claude/hopeful-franklin-iw92h9 at 66da9a51, which check_gui_lines.py named: the shelved "
                      "sound-memory read; no K-UI object changes but the build label); CONTROL %s (%s with the same "
                      "merge)" % (c1[:8], c2[:8], c3[:8], c4[:8], cm[:8], cc[:8], c1[:8]),
    "packaged_at": commit,
    "decisions": "the owner asked for one K-UI build with the index and K2, without item 2 (hashing while reading); "
                 "Dave Mirra with Virtual VMU On, ending at its refusal page, is the launch without CD music; the "
                 "archive holds the new K-UI in KUI/ and CONTROL (the same base with commit 1 alone) in CONTROL/KUI/, with the "
                 "installed CD music reader so that the card matches; the owner accepted the K-UI's second 8 KiB "
                 "step (15 December 2026); one launch per game; no videos",
    "gui": {"build": GUI, "replaced": True, "recipe": gui_recipe,
            "lines": "python3 tools/check_gui_lines.py: PASS at %s after the merge it asked for "
                     "(outputs/merge/check-gui-lines.log)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced in Part B: K-UI %s, identical to KUI/runtime.kui. Against %s: the scan index and the "
                   "GMCACHE listing (both have the timing file, each launch's block appended); the same answers; the code "
                   "crosses 8C220000, so the read-only sections start at 8C222000 (one more 8 KiB step, accepted "
                   "by the owner)" % (GUI, CGUI)},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced in Part B: K-UI %s, identical to KUI/boot.kui" % GUI},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui", "bytes": len(cboot), "sha256": sha(cboot), "runtime": rcg, "recipe": cgui_recipe,
         "status": "copied in Part A and to go back: K-UI %s, the owner's K-UI %s with round 2b's K-UI line "
                   "(fdec3387be2a) merged, as the spec's base, and the timing file added (and the same merged line); identical to CONTROL/KUI/runtime.kui" % (CGUI, BASE)},
        {"path": "CONTROL/KUI/runtime.kui", "bytes": len(cgui), "sha256": sha(cgui), "runtime": rcg,
         "status": "copied in Part A and to go back: K-UI %s" % CGUI},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda.kui": {"bytes": len(gen), "sha256": sha(gen), "runtime": rgen,
            "status": "in this archive as an exact copy of fix S5's delivered file (the CD music reader %s, on the "
                      "card since S5); copied in Part A so that the card matches; not rebuilt. Both K-UIs' "
                      "production admission ran on these exact bytes (outputs/merge/route-new.log, "
                      "outputs/merge/route-control.log)" % GEN},
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s (SHA-256 %s); not in this "
            "archive and not touched; both K-UIs' production admission ran on its exact bytes" % (CART, CART_SHA),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack "
                           "modules, banks and their selection records, settings, virtual VMU cards, saves, the "
                           "timing file and the games",
    },
    "excluded": "every other reader, updater packages, activation records, banks, settings, every other module and "
                "helper, game data and user data",
    "owner_checks": "before each part, the first line of Diagnostics after the cold boot: Part A Running K-UI 3.0 RC1 "
                    "SD runtime build %s; Part B build %s (no photo)" % (CGUI, GUI),
    "record": "KUI/apps/games/launch-timing.txt, copied once at the end; one block per launch",
    "console": "not run on a console",
    "runs": "Part A on CONTROL K-UI %s: A1 Vigilante 8: Second Offense (PAL, 1399) and A2 Star Wars Demolition "
            "(PAL, 1232), CD music On, Background loading New, Virtual VMU Off; A3 Dave Mirra Freestyle BMX (PAL, "
            "206), CD music Off, Standard, Virtual VMU On (the refusal page). Part B on K-UI %s: B1 to B3 the same; "
            "one launch each; no videos" % (CGUI, GUI),
    "controls": "C1 Suzuki Alstare Extreme Racing (PAL, 1284), once, on the new K-UI; its reason is in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@CGUI@": CGUI, "@CGUIBYTES@": format(len(cgui), ","), "@CGUICRC@": rcg["crc32"].upper(),
                   "@GEN@": GEN, "@GENBYTES@": format(len(gen), ","), "@GENCRC@": rgen["crc32"].upper(),
                   "@CART@": CART, "@BASE@": BASE}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
assert "repeat" not in text.lower() and "video of" not in text.lower()
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui), ("KUI/apps/games/retail-native-cdda.kui", gen),
         ("CONTROL/KUI/boot.kui", cboot), ("CONTROL/KUI/runtime.kui", cgui)]
sums = "".join("%s  %s\n" % (sha(data), path) for path, data in files).encode("ascii")
files.append(("SHA256SUMS.txt", sums))
date_time = (now.year, now.month, now.day, now.hour, now.minute, 0)
zpath = os.path.join(out, name)
with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for path, data in files:
        info = zipfile.ZipInfo(path, date_time)
        info.compress_type = zipfile.ZIP_DEFLATED
        info.external_attr = 0o644 << 16
        z.writestr(info, data)
with zipfile.ZipFile(zpath) as z:
    assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for path, data in files[:2] + files[-1:]:
    open(os.path.join(E, "package-" + path), "wb").write(data)
z = read(zpath)
print(name, len(z), sha(z))
print(json.dumps({"gui": {"bytes": len(gui), "sha256": sha(gui), **rg},
                  "control_gui": {"bytes": len(cgui), "sha256": sha(cgui), **rcg},
                  "reader": {"bytes": len(gen), "sha256": sha(gen), **rgen}}, indent=1))
