#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the sound-memory read's manual-copy archive (docs/cdda-sound-memory-read-delivery.md,
docs/cdda-sound-memory-read-spec.md 8): the new CD music reader (from build.sh new, kept here), round 2b's delivered
K-UI fdec3387be2a as an exact copy (KUI/boot.kui and KUI/runtime.kui taken byte for byte from round 2b's delivered
archive, and equal to the copies in round 2b's evidence; the owner's card runs S5's K-UI 5e555cf70a86, which does not
admit Roadsters), a blank report file, and CONTROL/: round 2b's CD music reader 9d30e9155a1e, the reader of round 2b's
console run of 14 December and the way back. S5's package.py with this round's files. Nothing is rebuilt here. S5's
reader and K-UI are not in the archive. The CART lease title reader (be05b52800ec) is retained on the card.
usage: C1_COMMIT=... C2_COMMIT=... package.py OUTDIR STREAM_ID READER_BUILD R2B_ZIP   (from the repository root)"""
import codecs, hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id, GEN, r2bzip = sys.argv[1:5]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, GUI_SHA = "fdec3387be2a", "ed78eb952c79a7cdd67d7a49748c835731e8aeb1c32a31812da79a4b6fdd1a00"
S5_GUI, S5_GEN = "5e555cf70a86", "713ffc33dbcf"
S5ZIP_NAME = "KUI-CD-Music-s5bind-14DEC2026-2223-CST-5e555cf70a86-713ffc33dbcf.zip"
CGEN, CGEN_SHA = "9d30e9155a1e", "ed8915b1954d012e26e1003fe5c951d4ffa85807d25a37059283088e8e30d03c"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
R2BZIP_NAME = "KUI-CD-Music-f1later2b-14DEC2026-2035-CST-fdec3387be2a-9d30e9155a1e.zip"
c1, c2 = (os.environ.get("C%d_COMMIT" % i, "") for i in (1, 2))
# The reader carries the label of the last commit that changed its sources: commit 1.
assert min(len(c1), len(c2)) >= 8 and c1.startswith(GEN) and os.path.basename(r2bzip) == R2BZIP_NAME
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-soundread-%s-%s-%s.zip" % (stamp, GUI, GEN)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gen_path = os.path.join(E, "retail-native-cdda-%s.kui" % GEN)
cgen_path = os.path.join(EV, "cdda-f1-later-round-2b/retail-native-cdda-%s.kui" % CGEN)
cart_path = os.path.join(EV, "cdda-early-sdk-cart-lease/retail-native-cdda-cart-%s.kui" % CART)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gen, cgen, cart, stream = read(gen_path), read(cgen_path), read(cart_path), read(stream_path)
r2bzip_bytes = read(r2bzip)
with zipfile.ZipFile(r2bzip) as z:
    boot, gui = z.read("KUI/boot.kui"), z.read("KUI/runtime.kui")
    r2b_gen = z.read("KUI/apps/games/retail-native-cdda.kui")
# Round 2b's K-UI, byte for byte: both files identical, the recorded SHA-256, build fdec3387be2a; the same bytes as
# the copies kept in round 2b's evidence. The control reader is the one round 2b's archive delivered.
assert boot == gui and sha(gui) == GUI_SHA
for f in ("kui-runtime", "kui-boot"):
    assert gui == read(os.path.join(EV, "cdda-f1-later-round-2b/%s-%s.kui" % (f, GUI)))
assert r2b_gen == cgen
gui_path = os.path.join(out, "runtime.kui"); open(gui_path, "wb").write(gui)
rg = runtime(gui_path); os.remove(gui_path)
assert rg["build"] == GUI and rg["crc32"] == "61cf2061"
assert ("\nBUILD " + GEN).encode() in gen and sha(cgen) == CGEN_SHA and ("\nBUILD " + CGEN).encode() in cgen
assert sha(cart) == CART_SHA and gen != cgen
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
# The new reader: the 0x47000 lease, no title flag, the published word unchanged from 9d30e9155a1e's (K-UI admits it
# as before, check 5); the sound map's descriptor KSM1 is in the new reader only.
assert words(gen, b"KDR1DUAL")[6:] == (0x47000, 0) and words(gen, b"KUIVMT01")[5] == 0x47000
assert words(gen, b"KUIXRL01")[3] == 0xffc003ff and words(cgen, b"KUIXRL01")[3] == 0xffc003ff
for text in (b"SDK SCI ROUTE WAITS / LEVEL 0", b"CD RL ST", b"VERIFIED ZERO TAIL", b"HEAP RESTARTS", b"CD HR N"):
    assert text in gen and text in cgen, text
assert b"KSM1" in gen and b"KSM1" not in cgen
rq, rcq = runtime(gen_path), runtime(cgen_path)
assert rq["build"] == GEN and rcq["build"] == CGEN and rq["crc32"] == "1ed8feb3"
gen_recipe = ("label %s (commit 1, %s, its last source commit), built at that commit by "
              "docs/evidence/cdda-sound-memory-read/build.sh new: round 2b's recipe (fix A1's: the stream-ports "
              "recipe with TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 "
              "TOY_ZERO_TAIL=1 TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1 TOY_DISC_CHECK_PASS=1, plus "
              "TOY_HEAP_DIRECT=1) with TOY_GD_SOUND_READ=1; without TOY_GD_SOUND_READ the same tree gives "
              "%s's bytes (check 1)" % (GEN, c1, CGEN))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: the sound-memory read: Roadsters (PAL T22901D-50, US T22901N), whose start-up sends a GD "
             "REQUEST (command 17, DMA) into sound memory, which round 2b's reader refused (the 0x100 page of 14 "
             "December) (docs/cdda-sound-memory-read-spec.md; docs/cdda-sound-memory-read-delivery.md)",
    "source_commit": c2,
    "source_commits": "%s (the low resident's guest() lets the map decide a non-RAM VALIDATE, the start rebase, "
                      "write_out's source argument, the worker's sound map with its G2 writes and SM stop, the "
                      "stage's KSM1 bind, the two counter trades T1 and T2, the recipe flag TOY_GD_SOUND_READ, with "
                      "host, mutation and linked tests), %s (the reader-inputs record); on 2dd753c0 (the spec; remote "
                      "Main 12bda8fa contained)" % (c1[:8], c2[:8]),
    "packaged_at": commit,
    "decisions": "the owner: \"Build Roadsters fix\" (15 December): the sound-memory read as "
                 "docs/cdda-sound-memory-read-spec.md writes it, on round 2b's reader 9d30e9155a1e with round 2b's "
                 "K-UI fdec3387be2a; one control (Suzuki Alstare US); one launch per game; no videos",
    "gui": {"build": GUI, "replaced": True,
            "status": "restored: round 2b's delivered K-UI %s, copied byte for byte from %s (not rebuilt); it "
                      "replaces S5's K-UI %s on the card, which does not admit Roadsters" % (GUI, R2BZIP_NAME, S5_GUI),
            "requires": "python3 tools/check_gui_lines.py --installed-has 9d30e915: FAIL against the installed K-UI "
                        "%s, which lacks 9d30e9155a1e; %s contains it (9d30e915 is an ancestor of fdec3387), so this "
                        "archive brings it (outputs/check10-*.log)" % (S5_GUI, GUI)},
    "changed": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(gen), "sha256": sha(gen), "runtime": rq,
         "status": "replaced: the CD music reader %s: round 2b's reader %s with the sound-memory read only: a GD "
                   "read whose destination is sound memory clear of the CD music ring's spans is written there "
                   "through the G2 bus by the worker's sound map; every other destination is refused as before; "
                   "main-RAM reads are handed to the resident's map unchanged; the published word 0xFFC003FF "
                   "unchanged. Replaces S5's reader %s on the card" % (GEN, CGEN, S5_GEN),
         "recipe": gen_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software"
                   % stream_id},
    ],
    "retained_exact_copies": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "an exact copy of round 2b's delivered KUI/boot.kui (%s), K-UI %s; identical to KUI/runtime.kui; "
                   "it puts round 2b's K-UI back over S5's %s" % (R2BZIP_NAME, GUI, S5_GUI),
         "source_archive_sha256": sha(r2bzip_bytes)},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "an exact copy of round 2b's delivered KUI/runtime.kui (%s), K-UI %s; identical to KUI/boot.kui"
                   % (R2BZIP_NAME, GUI),
         "source_archive_sha256": sha(r2bzip_bytes)},
    ],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(cgen), "sha256": sha(cgen), "runtime": rcq,
         "status": "only to run a disc on the old reader: the CD music reader %s, round 2b, the reader of round 2b's "
                   "console run of 14 December with K-UI %s" % (CGEN, GUI)},
    ],
    "retained": {
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s (%d bytes, SHA-256 %s), on the card "
            "since the CART lease round; not in this archive and not touched; K-UI %s's production admission ran on "
            "these exact bytes (outputs/check5-route-packaged.log)" % (CART, len(cart), CART_SHA, GUI),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "S5's reader %s and K-UI %s (the way back to S5 is their own archive, %s), updater packages, "
                "activation records, banks, settings, every other reader module and helper, game data and user data"
                % (S5_GEN, S5_GUI, S5ZIP_NAME),
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
    "baseline": "round 2b's console run of 14 December (docs/evidence/cdda-f1-later-round-2b/console-2026-12-14/"
                "README.md): K-UI %s, reader %s (= CONTROL), the same settings: both Roadsters stopped on the 0x100 "
                "page at start-up; Suzuki Alstare US played with CD music" % (GUI, CGEN),
    "runs": "on %s, one launch each, cold boot before each, no repeats, no videos: R1 Roadsters (PAL, T22901D 50, "
            "702D56A6); R2 Roadsters (US, T22901N, F918AAE8), if at hand; C1 Suzuki Alstare Extreme Racing (US, "
            "T17703N, 3F0D3574), the control; the owner says what happened per game and sends KUI/SURVEY/STREAM.TXT; "
            "a photograph of both pages on a stop page" % GEN,
    "controls": "C1 Suzuki Alstare US, the one control; its reason is in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GEN@": GEN, "@GENCRC@": rq["crc32"].upper(), "@GENBYTES@": format(len(gen), ","),
                   "@CGEN@": CGEN, "@CGENBYTES@": format(len(cgen), ","), "@CGENCRC@": rcq["crc32"].upper(),
                   "@GUIBYTES@": format(len(gui), ","), "@GUICRC@": rg["crc32"].upper(),
                   "@S5GUI@": S5_GUI, "@S5GEN@": S5_GEN, "@S5ZIP@": S5ZIP_NAME,
                   "@CART@": CART, "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
# Assistant and model names may not appear in the archive's text (kept here in rot13 so this file holds none).
NAMES = [codecs.decode(w, "rot13") for w in ("pynhqr", "bchf", "fbaarg", "unvxh", "snoyr")] + ["model name"]
for word in NAMES:
    assert word not in text.lower(), word
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
for word in NAMES:
    assert word.encode() not in inv.lower(), word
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
