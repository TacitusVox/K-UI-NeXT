#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble early SDK pd 1.07 round 2's manual-copy archive (docs/cdda-early-sdk-pd107-round-2-delivery.md): the new
K-UI (boot.kui and runtime.kui, identical, from this folder's gui.sh), the new CD music reader (from build.sh new,
kept here), a blank report file, and CONTROL/: the K-UI and CD music reader on the owner's card today (K-UI
d72ce8cbc8c1 from docs/evidence/cdda-early-sdk-cart-lease, reader 2e92c839c1aa from docs/evidence/cdda-early-sdk-round-1).
The CART lease title reader retail-native-cdda-cart.kui (be05b52800ec) is retained on the card and is not in the
archive. Nothing is rebuilt here.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, GEN = "3ec361b0fabb", "372697beaff9"
CGUI, CGEN = "d72ce8cbc8c1", "2e92c839c1aa"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
CGEN_SHA = "2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865"
gui_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
gen_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", GEN], text=True).strip()
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-pd107-%s-%s-%s.zip" % (stamp, GUI, GEN)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gen_path = os.path.join(E, "retail-native-cdda-%s.kui" % GEN)
cgui_path = os.path.join(EV, "cdda-early-sdk-cart-lease/kui-runtime-%s.kui" % CGUI)
cboot_path = os.path.join(EV, "cdda-early-sdk-cart-lease/kui-boot-%s.kui" % CGUI)
cgen_path = os.path.join(EV, "cdda-early-sdk-round-1/retail-native-cdda-%s.kui" % CGEN)
cart_path = os.path.join(EV, "cdda-early-sdk-cart-lease/retail-native-cdda-cart-%s.kui" % CART)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, boot, gen, stream = read(gui_path), read(boot_path), read(gen_path), read(stream_path)
cgui, cboot, cgen, cart = read(cgui_path), read(cboot_path), read(cgen_path), read(cart_path)
assert gui == boot and cgui == cboot and gui != cgui
assert ("\nBUILD " + GEN).encode() in gen and sha(cgen) == CGEN_SHA and ("\nBUILD " + CGEN).encode() in cgen
assert sha(cart) == CART_SHA
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
# The new reader: the 0x47000 lease, no title flag, the published word with bit 28 and exit rule bit 9.
assert words(gen, b"KDR1DUAL")[6:] == (0x47000, 0) and words(gen, b"KUIVMT01")[5] == 0x47000
assert words(gen, b"KUIXRL01")[3] == 0xf00003ff and words(cgen, b"KUIXRL01")[3] & 0x10000200 == 0
# K-UI: its build; the CART title route kept; the pd 1.07 line.
assert GUI.encode() in gui
for text in (b"retail-native-cdda-cart.kui", b"CART lease route 1", b"CART lease reader", b"controller pd 1.07"):
    assert text in gui, text
assert b"controller pd 1.07" not in cgui
rg, rq, rcg, rcq = runtime(gui_path), runtime(gen_path), runtime(cgui_path), runtime(cgen_path)
assert rg["build"] == GUI and rq["build"] == GEN and rcg["build"] == CGUI and rcq["build"] == CGEN
gen_recipe = ("label %s (source %s, the reader's side), built in a clean worktree at %s by "
              "docs/evidence/cdda-early-sdk-pd107-round-2/build.sh new: the CART round's recipe (the stream-ports "
              "recipe with TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1) with TOY_PD107=1" % (GEN, gen_src, gui_src))
gui_recipe = ("build %s (source %s): docs/gui-lines.md, Building the owner's K-UI: tools/build_distribution_gui.sh "
              "--candidate, then tools/runtime_package.py build --build-id %s, in a clean worktree at that commit "
              "(docs/evidence/cdda-early-sdk-pd107-round-2/gui.sh)" % (GUI, gui_src, GUI))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: early SDK pd 1.07 round 2, the three PenPen TriIcelon discs "
             "(docs/cdda-early-sdk-pd107-spec.md; docs/cdda-early-sdk-pd107-round-2-delivery.md)",
    "source_commit": gui_src,
    "source_commits": "372697be (the reader's side: families 5, 7 and 21 in the reader; the unrolled table, under "
                      "TOY_PD107), 75155542 (K-UI's side: family 5's discovery and layout, syMalloc 1.01, rule 21), "
                      "3ec361b0 (the reader-inputs record)",
    "packaged_at": commit,
    "decisions": "the owner accepted the CART lease round and asked for this round with the PenPen memory check first (13 December 2026)",
    "gui": {"build": GUI, "replaced": True, "recipe": gui_recipe,
            "lines": "python3 tools/check_gui_lines.py: PASS at %s (outputs/gui/check-gui-lines.log)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/runtime.kui. Against %s: K-UI admits pd 1.07 programs "
                   "(driver family 5, syMalloc 1.01, exit rule 21) from a reader that publishes bit 28, with CD music "
                   "On, Background loading New and Virtual VMU Off; every other route unchanged, the CART title "
                   "route included" % (GUI, CGUI)},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/boot.kui" % GUI},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(gen), "sha256": sha(gen), "runtime": rq,
         "status": "replaced: the CD music reader %s: the CART fix's reader 8f3c7caca525 with pd 1.07 (bit 28): "
                   "the pd 1.07 window through family 4's tail, syInt 1.02/1.03's unrolled table and install "
                   "routine, syMalloc 1.01's pool and release, syBt 1.01's exit pair. Replaces %s on the card" % (GEN, CGEN),
         "recipe": gen_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui", "bytes": len(cboot), "sha256": sha(cboot), "runtime": rcg,
         "status": "not copied unless going back: K-UI %s, on the card today, identical to CONTROL/KUI/runtime.kui" % CGUI},
        {"path": "CONTROL/KUI/runtime.kui", "bytes": len(cgui), "sha256": sha(cgui), "runtime": rcg,
         "status": "not copied unless going back: K-UI %s" % CGUI},
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(cgen), "sha256": sha(cgen), "runtime": rcq,
         "status": "not copied unless going back: the CD music reader %s, on the card today" % CGEN},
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
