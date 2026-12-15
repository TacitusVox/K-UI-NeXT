#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble F-1 later kinds round 2b's manual-copy archive (docs/cdda-f1-later-round-2b-delivery.md): the new K-UI
(boot.kui and runtime.kui, identical, from this folder's gui.sh, kept here), the new CD music reader (from build.sh
new, kept here), a blank report file, and CONTROL/: the base pair, K-UI 24e67e824a4c (round 3) and fix A1's CD music
reader 75805fbde542 (docs/evidence/cdda-f1-later-round-3, docs/evidence/cdda-disc-check-a1). Round 3's package.py
with this round's pair. The CART lease title reader retail-native-cdda-cart.kui (be05b52800ec) is retained on the
card and is not in the archive. Nothing is rebuilt here.
usage: C1_COMMIT=... C2_COMMIT=... C3_COMMIT=... package.py OUTDIR STREAM_ID GUI_BUILD READER_BUILD   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id, GUI, GEN = sys.argv[1:5]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
CGUI, CGEN = "24e67e824a4c", "75805fbde542"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
CGEN_SHA = "b284a4a39e9e2c6f3b46c17cdb4f6b5815bf21f8cbc3e691d3838bbd361443dd"
CGUI_SHA = "ffe0156e23ed46071faa026ac479e44abe54872b6e3db1e8329437703f19b18c"
c1, c2, c3 = (os.environ.get("C%d_COMMIT" % i, "") for i in (1, 2, 3))
# The reader carries the label of the last commit that changed its sources: commit 2 (K-UI's side; it also changes
# headers the reader's stage includes). Commit 3 changes only the reader-inputs record.
assert min(len(c1), len(c2), len(c3)) >= 8 and c2.startswith(GEN) and c3.startswith(GUI)
gui_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-f1later2b-%s-%s-%s.zip" % (stamp, GUI, GEN)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gen_path = os.path.join(E, "retail-native-cdda-%s.kui" % GEN)
cgui_path = os.path.join(EV, "cdda-f1-later-round-3/kui-runtime-%s.kui" % CGUI)
cboot_path = os.path.join(EV, "cdda-f1-later-round-3/kui-boot-%s.kui" % CGUI)
cgen_path = os.path.join(EV, "cdda-disc-check-a1/retail-native-cdda-%s.kui" % CGEN)
cart_path = os.path.join(EV, "cdda-early-sdk-cart-lease/retail-native-cdda-cart-%s.kui" % CART)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, boot, gen, stream = read(gui_path), read(boot_path), read(gen_path), read(stream_path)
cgui, cboot, cgen, cart = read(cgui_path), read(cboot_path), read(cgen_path), read(cart_path)
assert gui == boot and cgui == cboot and gui != cgui and sha(cgui) == CGUI_SHA
assert ("\nBUILD " + GEN).encode() in gen and sha(cgen) == CGEN_SHA and ("\nBUILD " + CGEN).encode() in cgen
assert sha(cart) == CART_SHA
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
# The new reader: the 0x47000 lease, no title flag, the published word with bit 22 beside A1's 0xFF8003FF.
assert words(gen, b"KDR1DUAL")[6:] == (0x47000, 0) and words(gen, b"KUIVMT01")[5] == 0x47000
assert words(gen, b"KUIXRL01")[3] == 0xffc003ff and words(cgen, b"KUIXRL01")[3] == 0xff8003ff
assert b"CD HR N" in gen and b"CD HR N" not in cgen
for text in (b"SDK SCI ROUTE WAITS / LEVEL 0", b"CD RL ST", b"VERIFIED ZERO TAIL", b"HEAP RESTARTS"):
    assert text in gen and text in cgen, text
# K-UI: its build; the CART title route kept; the earlier rounds' lines; the two new lines (not in the control).
assert GUI.encode() in gui
NEW = (b"second heap start, DIRECT32", b"the game starts its DIRECT32 heap again; this reader does not follow it")
for text in (b"retail-native-cdda-cart.kui", b"CART lease route 1", b"CART lease reader", b"controller pd 1.07",
             b"ends 32 bytes past main RAM (1.01's last unit)", b"start-up call through a wrapper",
             b"reviewed zero tail; executable", b"reviewed second heap start", b"second heap call",
             b"through a second call; this reader does not follow it", b"controller start-up, second form",
             b"late serial route", b"the game sets its interrupt table up after its start") + NEW:
    assert text in gui, text
assert not any(text in cgui for text in NEW)
rg, rq, rcg, rcq = runtime(gui_path), runtime(gen_path), runtime(cgui_path), runtime(cgen_path)
assert rg["build"] == GUI and rq["build"] == GEN and rcg["build"] == CGUI and rcq["build"] == CGEN
gen_recipe = ("label %s (commit 2, %s, the reader's last source commit), built in a clean worktree at that commit by "
              "docs/evidence/cdda-f1-later-round-2b/build.sh new: A1's recipe (the stream-ports recipe with "
              "TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 "
              "TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1) with TOY_HEAP_DIRECT=1; "
              "rebuilt from the K-UI's commit %s by gui.sh to the same bytes" % (GEN, c2, gui_src))
gui_recipe = ("build %s (source %s): docs/gui-lines.md, Building the owner's K-UI: tools/build_distribution_gui.sh "
              "--candidate, then tools/runtime_package.py build --build-id %s, in a clean worktree at that commit "
              "(docs/evidence/cdda-f1-later-round-2b/gui.sh)" % (GUI, gui_src, GUI))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: F-1 later kinds round 2b, the DIRECT32 heap restart: Roadsters (PAL T22901D-50, US "
             "T22901N) and Cool Boarders Burrrn (J 6107174), whose programs start their DIRECT32 heap a second "
             "time (docs/cdda-f1-later-round-2b-spec.md; docs/cdda-f1-later-round-2b-delivery.md)",
    "source_commit": gui_src,
    "source_commits": "%s (the reader's side: the DIRECT32 replay behind the block's family word, the 48-byte "
                      "block, the Roadsters direct-row proof 0x5D, the fourth call row, step 2's family check, the "
                      "report row CD HR N, bit 22 and the entry's word, under KUI_NATIVE_HEAP_RESTART_DIRECT / "
                      "TOY_HEAP_DIRECT), %s (K-UI's side: the three restart rows, Roadsters' routine proof, the "
                      "launch check with its withdraw value, the log lines), %s (the reader-inputs record); on the "
                      "merge 92923eef of remote Main 12bda8fa into fix A1's source" % (c1[:8], c2[:8], c3[:8]),
    "packaged_at": commit,
    "decisions": "the owner approved this round's build as docs/cdda-f1-later-round-2b-spec.md writes it, section 0 "
                 "amended for the base pair K-UI 24e67e824a4c and fix A1's reader 75805fbde542 "
                 "(docs/evidence/cdda-f1-later-round-2b-amend); built from that base on its own, without fix S1",
    "gui": {"build": GUI, "replaced": True, "recipe": gui_recipe,
            "lines": "python3 tools/check_gui_lines.py: PASS on the merge 92923eef before commit 1; at %s it FAILS "
                     "on fix S1 only (the S1 reader's commits 84b6a23b and 7da1cf88, merged into this "
                     "thread's GUI line during the build), which this round leaves out as the owner's "
                     "brief says (outputs/gui/check-gui-lines.log)" % GUI,
            "layout": "the crossed layout of the merge: .init at 8C220000, .text to 8C21E7A0 (outputs/check9-room.txt); "
                      "the first K-UI with this layout to run on a console"},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/runtime.kui. Against %s: K-UI gives Roadsters (PAL, US) "
                   "and Cool Boarders Burrrn (J) DIRECT32 restart rows and records, and admits them only from a "
                   "reader that publishes bit 22, with CD music On, Background loading New and Virtual VMU Off; "
                   "remote Main's browser and theme fixes (12bda8fa); every other route unchanged, the CART title "
                   "route included" % (GUI, CGUI)},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/boot.kui" % GUI},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(gen), "sha256": sha(gen), "runtime": rq,
         "status": "replaced: the CD music reader %s: fix A1's reader %s with the DIRECT32 heap restart (bit 22): "
                   "the heap restart handler replays a DIRECT32 initializer behind the block's family word and "
                   "puts the reader's lease back at each second start; the report row CD HR N. Replaces the card's "
                   "CD music reader" % (GEN, CGEN),
         "recipe": gen_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui", "bytes": len(cboot), "sha256": sha(cboot), "runtime": rcg,
         "status": "not copied unless going back: K-UI %s, round 3, identical to CONTROL/KUI/runtime.kui" % CGUI},
        {"path": "CONTROL/KUI/runtime.kui", "bytes": len(cgui), "sha256": sha(cgui), "runtime": rcg,
         "status": "not copied unless going back: K-UI %s" % CGUI},
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(cgen), "sha256": sha(cgen), "runtime": rcq,
         "status": "not copied unless going back: the CD music reader %s, fix A1" % CGEN},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s (%d bytes, SHA-256 %s), on the card "
            "since the CART lease round; not in this archive and not touched. The new K-UI keeps its title route, "
            "and its production admission ran on these exact bytes (outputs/gui/route-packaged.log)" % (CART, len(cart), CART_SHA),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "updater packages, activation records, banks, settings, every other reader module and helper, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
    "controls": "C1 Rippin' Riders (US, MK-51010), C2 Suzuki Alstare Extreme Racing (PAL, T17703D-50); their reasons are in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@GEN@": GEN, "@GENCRC@": rq["crc32"].upper(), "@GENBYTES@": format(len(gen), ","),
                   "@CGUI@": CGUI, "@CGUIBYTES@": format(len(cgui), ","), "@CGUICRC@": rcg["crc32"].upper(),
                   "@CGEN@": CGEN, "@CGENBYTES@": format(len(cgen), ","), "@CGENCRC@": rcq["crc32"].upper(),
                   "@CART@": CART, "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
for t in (text, json.dumps(inventory)):
    assert not any(m in t.lower() for m in ("claude", "opus", "sonnet", "haiku", "fable", "gpt")), "model name"
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui),
         ("KUI/apps/games/retail-native-cdda.kui", gen), ("KUI/SURVEY/STREAM.TXT", stream),
         ("CONTROL/KUI/boot.kui", cboot), ("CONTROL/KUI/runtime.kui", cgui),
         ("CONTROL/KUI/apps/games/retail-native-cdda.kui", cgen)]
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
                  "cd_music_reader": {"bytes": len(gen), "sha256": sha(gen), **rq},
                  "control_gui": {"bytes": len(cgui), "sha256": sha(cgui), **rcg},
                  "control_reader": {"bytes": len(cgen), "sha256": sha(cgen), **rcq},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
