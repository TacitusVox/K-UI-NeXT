#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble F-1 later kinds round 3's manual-copy archive (docs/cdda-f1-later-round-3-delivery.md): the new K-UI
(boot.kui and runtime.kui, identical, from this folder's gui.sh, kept here), the new CD music reader (from build.sh
new, kept here), a blank report file, and CONTROL/: round 1b's K-UI 8eec1e9b3db7 and CD music reader ccc4bb8af0f3, on
the owner's card today (docs/evidence/cdda-f1-later-round-1b). Round 1b's package.py. The CART lease title reader
retail-native-cdda-cart.kui (be05b52800ec) is retained on the card and is not in the archive. Nothing is rebuilt here.
usage: C1_COMMIT=... C2_COMMIT=... C3_COMMIT=... package.py OUTDIR STREAM_ID GUI_BUILD READER_BUILD   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id, GUI, GEN = sys.argv[1:5]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
CGUI, CGEN = "8eec1e9b3db7", "ccc4bb8af0f3"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
CGEN_SHA = "815e1f0dd32e8cf3cf03a38c2682c1455c7bc9f2cdb19f4ad927011768ac5267"
CGUI_SHA = "52ca41c5724d2ac09ba7fe2143361cd1b00cccafab85b3183350460c1c79038d"
c1, c2, c3 = (os.environ.get("C%d_COMMIT" % i, "") for i in (1, 2, 3))
# The reader carries the label of the last commit that changed its sources: commit 2 (K-UI's side; it also
# changes a header the reader's stage includes).
assert min(len(c1), len(c2), len(c3)) >= 8 and c2.startswith(GEN)
gui_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-f1late3-%s-%s-%s.zip" % (stamp, GUI, GEN)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
gen_path = os.path.join(E, "retail-native-cdda-%s.kui" % GEN)
cgui_path = os.path.join(EV, "cdda-f1-later-round-1b/kui-runtime-%s.kui" % CGUI)
cboot_path = os.path.join(EV, "cdda-f1-later-round-1b/kui-boot-%s.kui" % CGUI)
cgen_path = os.path.join(EV, "cdda-f1-later-round-1b/retail-native-cdda-%s.kui" % CGEN)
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
# The new reader: the 0x47000 lease, no title flag, the published word with bit 25 beside round 1b's 0xFD8003FF.
assert words(gen, b"KDR1DUAL")[6:] == (0x47000, 0) and words(gen, b"KUIVMT01")[5] == 0x47000
assert words(gen, b"KUIXRL01")[3] == 0xff8003ff and words(cgen, b"KUIXRL01")[3] == 0xfd8003ff
assert b"SDK SCI ROUTE WAITS / LEVEL 0" in gen and b"SDK SCI ROUTE WAITS / LEVEL 0" not in cgen
assert b"CD RL ST" in gen and b"CD RL ST" not in cgen
assert b"VERIFIED ZERO TAIL" in gen and b"VERIFIED ZERO TAIL" in cgen
# K-UI: its build; the CART title route kept; the earlier rounds' lines; the new line (not in the control).
assert GUI.encode() in gui
for text in (b"retail-native-cdda-cart.kui", b"CART lease route 1", b"CART lease reader", b"controller pd 1.07",
             b"ends 32 bytes past main RAM (1.01's last unit)", b"start-up call through a wrapper",
             b"reviewed zero tail; executable", b"reviewed second heap start", b"second heap call",
             b"through a second call; this reader does not follow it", b"controller start-up, second form",
             b"late serial route", b"the game sets its interrupt table up after its start"):
    assert text in gui, text
assert b"late serial route" not in cgui
rg, rq, rcg, rcq = runtime(gui_path), runtime(gen_path), runtime(cgui_path), runtime(cgen_path)
assert rg["build"] == GUI and rq["build"] == GEN and rcg["build"] == CGUI and rcq["build"] == CGEN
gen_recipe = ("label %s (the reader's side %s, its last source commit), built in a clean worktree at that commit by "
              "docs/evidence/cdda-f1-later-round-3/build.sh new: round 1b's recipe (the stream-ports recipe with "
              "TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 "
              "TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1) with TOY_LATE_ROUTE=1; rebuilt from the K-UI's commit %s by gui.sh to the same "
              "bytes" % (GEN, c2, gui_src))
gui_recipe = ("build %s (source %s): docs/gui-lines.md, Building the owner's K-UI: tools/build_distribution_gui.sh "
              "--candidate, then tools/runtime_package.py build --build-id %s, in a clean worktree at that commit "
              "(docs/evidence/cdda-f1-later-round-3/gui.sh)" % (GUI, gui_src, GUI))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: F-1 later kinds round 3, the late route bind: F1 Racing Championship (PAL 17706D-50), "
             "Suzuki Alstare Extreme Racing (PAL T17703D-50, US T17703N) and Dave Mirra Freestyle BMX (PAL T8120D-50, "
             "US T-8120N), whose programs set their interrupt table up after their start "
             "(docs/cdda-f1-later-round-3-spec.md; docs/cdda-f1-later-round-3-delivery.md)",
    "source_commit": gui_src,
    "source_commits": "%s (the reader's side: the late table, the stage's waiting route, the front page's late "
                      "rule, the report row CD RL ST, bit 25 and the entry's word, under KUI_NATIVE_LATE_ROUTE / "
                      "TOY_LATE_ROUTE), %s (K-UI's side: the four start rows, the launch check with its withdraw "
                      "value, the log lines), %s (the reader-inputs record)" % (c1[:8], c2[:8], c3[:8]),
    "packaged_at": commit,
    "decisions": "the owner approved this round's build as docs/cdda-f1-later-round-3-spec.md writes it, on round "
                 "1b's pair (K-UI 8eec1e9b3db7, reader ccc4bb8af0f3), accepted 14 December; the owner's decision of 14 "
                 "December: F1 Racing Championship's lock check measured at its driver set-up's return",
    "gui": {"build": GUI, "replaced": True, "recipe": gui_recipe,
            "lines": "python3 tools/check_gui_lines.py: PASS at %s (outputs/gui/check-gui-lines.log)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/runtime.kui. Against %s: K-UI gives Suzuki Alstare "
                   "(PAL, US) and Dave Mirra (PAL, US) start rows and records, and admits them and F1 Racing "
                   "Championship only from a reader that publishes bit 25 (the late serial route), with CD music "
                   "On, Background loading New and Virtual VMU Off; every other route unchanged, the CART title "
                   "route included" % (GUI, CGUI)},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/boot.kui" % GUI},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(gen), "sha256": sha(gen), "runtime": rq,
         "status": "replaced: the CD music reader %s: round 1b's reader %s with the late route bind (bit 25): "
                   "for the five listed programs the stage leaves a waiting record instead of page 0xA detail 7, "
                   "and the front page binds the serial route at a stream's take-over once the live table passes "
                   "the late rule; the report row CD RL ST. Replaces %s on the card" % (GEN, CGEN, CGEN),
         "recipe": gen_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/boot.kui", "bytes": len(cboot), "sha256": sha(cboot), "runtime": rcg,
         "status": "not copied unless going back: K-UI %s, round 1b, on the card today, identical to "
                   "CONTROL/KUI/runtime.kui" % CGUI},
        {"path": "CONTROL/KUI/runtime.kui", "bytes": len(cgui), "sha256": sha(cgui), "runtime": rcg,
         "status": "not copied unless going back: K-UI %s" % CGUI},
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(cgen), "sha256": sha(cgen), "runtime": rcq,
         "status": "not copied unless going back: the CD music reader %s, round 1b, on the card today" % CGEN},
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
    "controls": "C1 Monaco Grand Prix (US, 17701N), C2 POD SpeedZone (US); their reasons are in README.txt",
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
