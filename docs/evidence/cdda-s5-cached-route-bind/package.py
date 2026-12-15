#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble fix S5's manual-copy archive (docs/cdda-s5-cached-route-bind-delivery.md): the new CD music reader (from
build.sh new, kept here), S2's delivered K-UI 5e555cf70a86 as an exact copy (KUI/boot.kui and KUI/runtime.kui taken
byte for byte from S2's delivered archive; the owner's card runs round 2b's K-UI fdec3387be2a at packaging, and this
puts S2's back), a blank report file, and CONTROL/: S1's CD music reader 84b6a23bde6c (accepted 15 December with K-UI
5e555cf70a86), the baseline reader of the S2 console run of 14 December and the way back. S1's package.py with this
round's files. Nothing is rebuilt here. Round 2b's reader and K-UI are not in the archive. The CART lease title reader
(be05b52800ec) is retained on the card and is not in the archive.
usage: C1_COMMIT=... C2_COMMIT=... package.py OUTDIR STREAM_ID READER_BUILD S2_ZIP   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id, GEN, s2zip = sys.argv[1:5]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, GUI_SHA = "5e555cf70a86", "f1b41de771524c66cb91f1adf915ff41e617e3fedbcc5966cf66f7b8ad9717ad"
R2B_GUI, R2B_GEN = "fdec3387be2a", "9d30e9155a1e"
CGEN, CGEN_SHA = "84b6a23bde6c", "cd62a1706476f4d00b1b4a0eeea7f31491a69ec5c8e991b6bdbb25889219affc"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
S2ZIP_NAME = "KUI-S2-prefixsha-14DEC2026-2022-CST-5e555cf70a86.zip"
c1, c2 = (os.environ.get("C%d_COMMIT" % i, "") for i in (1, 2))
# The reader carries the label of the last commit that changed its sources: commit 1.
assert min(len(c1), len(c2)) >= 8 and c1.startswith(GEN) and os.path.basename(s2zip) == S2ZIP_NAME
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-s5bind-%s-%s-%s.zip" % (stamp, GUI, GEN)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gen_path = os.path.join(E, "retail-native-cdda-%s.kui" % GEN)
cgen_path = os.path.join(EV, "cdda-s1-zero-tail-cache/retail-native-cdda-%s.kui" % CGEN)
cart_path = os.path.join(EV, "cdda-early-sdk-cart-lease/retail-native-cdda-cart-%s.kui" % CART)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gen, cgen, cart, stream = read(gen_path), read(cgen_path), read(cart_path), read(stream_path)
s2zip_bytes = read(s2zip)
with zipfile.ZipFile(s2zip) as z:
    boot, gui = z.read("KUI/boot.kui"), z.read("KUI/runtime.kui")
# S2's K-UI, byte for byte: both files identical, the recorded SHA-256, build 5e555cf70a86; and the same bytes as the
# copy kept in S2's evidence.
assert boot == gui and sha(gui) == GUI_SHA
assert gui == read(os.path.join(EV, "cdda-s2-prefix-sha/kui-runtime-%s.kui" % GUI))
gui_path = os.path.join(out, "runtime.kui"); open(gui_path, "wb").write(gui)
rg = runtime(gui_path); os.remove(gui_path)
assert rg["build"] == GUI and rg["crc32"] == "3a558ca4"
assert ("\nBUILD " + GEN).encode() in gen and sha(cgen) == CGEN_SHA and ("\nBUILD " + CGEN).encode() in cgen
assert sha(cart) == CART_SHA and gen != cgen
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
# The new reader: the 0x47000 lease, no title flag, the published word unchanged from S1's (spec 3.6); the CCR line
# is in the new reader only.
assert words(gen, b"KDR1DUAL")[6:] == (0x47000, 0) and words(gen, b"KUIVMT01")[5] == 0x47000
assert words(gen, b"KUIXRL01")[3] == 0xff8003ff and words(cgen, b"KUIXRL01")[3] == 0xff8003ff
for text in (b"SDK SCI ROUTE WAITS / LEVEL 0", b"CD RL ST", b"VERIFIED ZERO TAIL", b"COLD 40 SDK ROUTE BIND BEGIN"):
    assert text in gen and text in cgen, text
assert b"COLD 40 CCR" in gen and b"COLD 40 CCR" not in cgen
rq, rcq = runtime(gen_path), runtime(cgen_path)
assert rq["build"] == GEN and rcq["build"] == CGEN
gen_recipe = ("label %s (commit 1, %s, its last source commit), built at that commit by "
              "docs/evidence/cdda-s5-cached-route-bind/build.sh new: S1's recipe (fix A1's: the stream-ports recipe "
              "with TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 "
              "TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1, plus "
              "TOY_ZERO_TAIL_CACHED=1) with TOY_ROUTE_BIND_CACHED=1; rebuilt at commit 2 (%s) to the same bytes"
              % (GEN, c1, c2))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: fix S5, the heap call's route searches in a guarded cached scope: COLD 40 on Dave Mirra "
             "Freestyle BMX, F1 Racing Championship and Suzuki Alstare Extreme Racing, timed against the S2 console "
             "run of 14 December (docs/cdda-s5-cached-route-bind-spec.md; docs/cdda-s5-cached-route-bind-delivery.md)",
    "source_commit": c2,
    "source_commits": "%s (S5: the two heap-call scope entries, the leaf, the bind's and the wait's calls, the "
                      "COLD 40 CCR line, the recipe flag TOY_ROUTE_BIND_CACHED, with host tests), %s (the "
                      "reader-inputs record); on 177618d0 (S1 and S2 accepted; remote Main 12bda8fa contained)"
                      % (c1[:8], c2[:8]),
    "packaged_at": commit,
    "decisions": "the owner: \"Accept S2 and build S5 with Suzuki\" (15 December): S5 as "
                 "docs/cdda-s5-cached-route-bind-spec.md writes it, with Suzuki Alstare PAL added as a target run; "
                 "the baseline is the S2 console run of 14 December (K-UI 5e555cf70a86, reader 84b6a23bde6c, the "
                 "same settings); one control (Vigilante 8 PAL); one launch per game. The owner installed round 2b's "
                 "archive before this one, so S2's K-UI is carried as an exact copy to restore it",
    "gui": {"build": GUI, "replaced": True,
            "status": "restored: S2's delivered K-UI %s, copied byte for byte from %s (not rebuilt); it replaces "
                      "round 2b's K-UI %s on the card" % (GUI, S2ZIP_NAME, R2B_GUI),
            "requires": "python3 tools/check_gui_lines.py --installed-has 40a75f06: PASS (the installed K-UI %s "
                        "contains 40a75f064390)" % GUI},
    "changed": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(gen), "sha256": sha(gen), "runtime": rq,
         "status": "replaced: the CD music reader %s: S1's reader %s with fix S5 only: at the heap call the route "
                   "bind's discovery and the waiting route's finder run in guarded copies of the standalone's SDK "
                   "cache scope, entered only when CCR reads 0; the same searches, arguments and answers; one screen "
                   "line COLD 40 CCR; the published word 0xFF8003FF unchanged. Replaces round 2b's reader %s on the "
                   "card" % (GEN, CGEN, R2B_GEN),
         "recipe": gen_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software"
                   % stream_id},
    ],
    "retained_exact_copies": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "an exact copy of S2's delivered KUI/boot.kui (%s), K-UI %s, accepted 15 December; identical to "
                   "KUI/runtime.kui; it puts S2's K-UI back over round 2b's %s" % (S2ZIP_NAME, GUI, R2B_GUI),
         "source_archive_sha256": sha(s2zip_bytes)},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "an exact copy of S2's delivered KUI/runtime.kui (%s), K-UI %s; identical to KUI/boot.kui"
                   % (S2ZIP_NAME, GUI),
         "source_archive_sha256": sha(s2zip_bytes)},
    ],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(cgen), "sha256": sha(cgen), "runtime": rcq,
         "status": "to go back: the CD music reader %s, fix S1, accepted 15 December with K-UI %s; the reader of the "
                   "S2 console run of 14 December (this round's baseline)" % (CGEN, GUI)},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s (%d bytes, SHA-256 %s), on the card "
            "since the CART lease round; not in this archive and not touched" % (CART, len(cart), CART_SHA),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "round 2b's reader %s and K-UI %s, updater packages, activation records, banks, settings, every "
                "other reader module and helper, game data and user data" % (R2B_GEN, R2B_GUI),
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
    "baseline": "the S2 console run of 14 December (docs/evidence/cdda-s2-prefix-sha/console-2026-12-14/README.md): "
                "K-UI %s, reader %s (= CONTROL), the same settings: Dave Mirra PAL COLD 40 28 to 46 s, F1 Racing "
                "Championship PAL 16 to 21 s, Vigilante 8 PAL COLD 40 at 36 s (under 1 s); S1 Part B is the older "
                "reference. Suzuki Alstare PAL has never been timed on COLD 40" % (GUI, CGEN),
    "runs": "on %s, one launch each, no repeats: B1 Dave Mirra Freestyle BMX (PAL, T8120D-50, 94735121); B2 F1 Racing "
            "Championship (PAL, 17706D-50, 69A8D955); B3 Vigilante 8: Second Offense (PAL, T13002D, 8B124A00), the "
            "control; B4 Suzuki Alstare Extreme Racing (PAL, T17703D-50, 5EF8662C); marks M0, M1, C40, the CCR value, "
            "C41, black and M4 on video" % GEN,
    "controls": "B3 Vigilante 8 PAL, the one control; its reason is in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GEN@": GEN, "@GENCRC@": rq["crc32"].upper(), "@GENBYTES@": format(len(gen), ","),
                   "@CGEN@": CGEN, "@CGENBYTES@": format(len(cgen), ","), "@CGENCRC@": rcq["crc32"].upper(),
                   "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@R2BGUI@": R2B_GUI, "@R2BGEN@": R2B_GEN,
                   "@CART@": CART, "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
for word in ("Claude", "Opus", "Sonnet", "Haiku", "Fable", "model name"):
    assert word not in text, word
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
for word in (b"Claude", b"Opus", b"Sonnet", b"Haiku", b"Fable"):
    assert word not in inv, word
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui),
         ("KUI/apps/games/retail-native-cdda.kui", gen), ("KUI/SURVEY/STREAM.TXT", stream),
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
print(json.dumps({"cd_music_reader": {"bytes": len(gen), "sha256": sha(gen), **rq},
                  "kui": {"bytes": len(gui), "sha256": sha(gui), **rg},
                  "control_reader": {"bytes": len(cgen), "sha256": sha(cgen), **rcq},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
