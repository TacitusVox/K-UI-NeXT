#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble fix S2's K-UI-only manual-copy archive (docs/cdda-s2-prefix-sha-delivery.md): the new K-UI (boot.kui and
runtime.kui, identical, from this folder's gui.sh, kept here), a blank report file, and CONTROL/: K-UI 24e67e824a4c, on
the owner's card today with the CD music reader 75805fbde542 (docs/evidence/cdda-f1-later-round-3), the baseline of the
timed runs (spec section 9, Part A) and the way back. Round 3's package.py for a K-UI-only round. No reader: the CD
music reader 75805fbde542 and the CART lease reader be05b52800ec stay on the card. Nothing is rebuilt here.
usage: C1_COMMIT=... C2_COMMIT=... C3_COMMIT=... package.py OUTDIR STREAM_ID GUI_BUILD   (from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id, GUI = sys.argv[1:4]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
CGUI, CGUI_SHA = "24e67e824a4c", "ffe0156e23ed46071faa026ac479e44abe54872b6e3db1e8329437703f19b18c"
GEN, GEN_SHA = "75805fbde542", "b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
c1, c2, c3 = (os.environ.get("C%d_COMMIT" % i, "") for i in (1, 2, 3))
# K-UI carries the build ID of the commit it was built at: C3, the merge of the coordinator's line that
# check_gui_lines.py named (AGENTS.md and a docs record only) over commit 2 (the reader-inputs record).
assert min(len(c1), len(c2), len(c3)) >= 8 and c3.startswith(GUI)
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-S2-prefixsha-%s-%s.zip" % (stamp, GUI)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
cgui_path = os.path.join(EV, "cdda-f1-later-round-3/kui-runtime-%s.kui" % CGUI)
cboot_path = os.path.join(EV, "cdda-f1-later-round-3/kui-boot-%s.kui" % CGUI)
gen_path = os.path.join(EV, "cdda-disc-check-a1/retail-native-cdda-%s.kui" % GEN)
cart_path = os.path.join(EV, "cdda-early-sdk-cart-lease/retail-native-cdda-cart-%s.kui" % CART)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, boot, cgui, cboot, stream = read(gui_path), read(boot_path), read(cgui_path), read(cboot_path), read(stream_path)
assert gui == boot and cgui == cboot and gui != cgui and sha(cgui) == CGUI_SHA
assert sha(read(gen_path)) == GEN_SHA and sha(read(cart_path)) == CART_SHA
# K-UI: its build; the CART title route kept; the earlier rounds' lines, the zero-tail line among them.
assert GUI.encode() in gui and CGUI.encode() in cgui
for text in (b"retail-native-cdda-cart.kui", b"CART lease route 1", b"CART lease reader", b"controller pd 1.07",
             b"reviewed zero tail; executable", b"reviewed second heap start", b"second heap call",
             b"controller start-up, second form", b"late serial route"):
    assert text in gui and text in cgui, text
rg, rcg = runtime(gui_path), runtime(cgui_path)
assert rg["build"] == GUI and rcg["build"] == CGUI
gui_recipe = ("build %s (source %s): docs/gui-lines.md, Building the owner's K-UI: tools/build_distribution_gui.sh "
              "--candidate, then tools/runtime_package.py build --build-id %s, in a clean worktree at that commit "
              "(docs/evidence/cdda-s2-prefix-sha/gui.sh); Makefile.dc's GUI_ZERO_TAIL_MARKS defaults to 1" % (GUI, c3, GUI))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: fix S2, K-UI takes a zero-tail row's prefix SHA-256 from its whole-file pass's 64 KiB "
             "states: the time before the reader of Dave Mirra Freestyle BMX, Star Wars Demolition and Vigilante 8: "
             "Second Offense, timed against the K-UI on the card (docs/cdda-s2-prefix-sha-spec.md; "
             "docs/cdda-s2-prefix-sha-delivery.md)",
    "source_commit": c3,
    "source_commits": "%s (S2: start_row_extent takes the marks, the one call passes them, switch "
                      "KUI_NATIVE_ZERO_TAIL_MARKS / GUI_ZERO_TAIL_MARKS, with host tests), %s (the reader-inputs "
                      "record), %s (the merge of the coordinator's line, AGENTS.md and a docs record); on remote Main "
                      "12bda8fa merged into the accepted line (browser export-path and theme fixes; no launch-path "
                      "change)" % (c1[:8], c2[:8], c3[:8]),
    "packaged_at": commit,
    "decisions": "the owner asked for S2 to be built now, beside round 2b and S1, as its own K-UI candidate on the "
                 "accepted pair (K-UI 24e67e824a4c, reader 75805fbde542); round 2b, S1 and group E are not included; "
                 "one launch per game (the owner's standing request of 15 December)",
    "gui": {"build": GUI, "replaced": True, "recipe": gui_recipe,
            "lines": "python3 tools/check_gui_lines.py: PASS at %s (outputs/gui/check-gui-lines.log)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced in Part B: K-UI %s, identical to KUI/runtime.kui. Against %s: a zero-tail row's prefix "
                   "SHA-256 resumes from the whole-file pass's nearest 64 KiB state (the same answer, cut, record "
                   "and log lines); remote Main 12bda8fa's browser and theme fixes; the code crosses 8C21E000, so "
                   "the read-only sections start at 8C220000" % (GUI, CGUI)},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced in Part B: K-UI %s, identical to KUI/boot.kui" % GUI},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced in Part A: a new blank report file of this round, 100 slots, ID %s; a report file, "
                   "not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui", "bytes": len(cboot), "sha256": sha(cboot), "runtime": rcg,
         "status": "copied in Part A (the baseline runs A1 to A3) and to go back: K-UI %s, on the card today, "
                   "identical to CONTROL/KUI/runtime.kui" % CGUI},
        {"path": "CONTROL/KUI/runtime.kui", "bytes": len(cgui), "sha256": sha(cgui), "runtime": rcg,
         "status": "copied in Part A and to go back: K-UI %s" % CGUI},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda.kui": "the CD music reader %s (SHA-256 %s), on the card since fix A1; not "
            "in this archive and not touched" % (GEN, GEN_SHA),
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s (SHA-256 %s); not in this "
            "archive and not touched. The new K-UI keeps its title route, and its production admission ran on "
            "these exact bytes (outputs/gui/route-packaged.log)" % (CART, CART_SHA),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "readers, updater packages, activation records, banks, settings, every other module and helper, "
                "game data and user data",
    "owner_checks": "before each part, the first line of Diagnostics after the cold boot: Part A Running K-UI 3.0 RC1 "
                    "SD runtime build %s; Part B build %s" % (CGUI, GUI),
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
    "runs": "Part A on CONTROL K-UI %s: A1 Dave Mirra Freestyle BMX (PAL, T8120D-50, 94735121); A2 Star Wars "
            "Demolition (PAL, T13010D-05, ED2B99ED); A3 Vigilante 8: Second Offense (PAL, T13002D, 8B124A00); "
            "Part B on K-UI %s: B1 to B3 the same; one launch each; marks M0 and M1 on video" % (CGUI, GUI),
    "controls": "C1 F1 Racing Championship (PAL, 17706D-50, 69A8D955), once, on the new K-UI; its reason is in "
                "README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@CGUI@": CGUI, "@CGUIBYTES@": format(len(cgui), ","), "@CGUICRC@": rcg["crc32"].upper(),
                   "@GEN@": GEN, "@CART@": CART, "@STREAMBYTES@": format(len(stream), ","),
                   "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
assert "repeat" not in text.lower()
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui), ("KUI/SURVEY/STREAM.TXT", stream),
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
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
