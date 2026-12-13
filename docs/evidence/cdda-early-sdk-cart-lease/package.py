#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the CART lease round's manual-copy archive (docs/cdda-early-sdk-cart-lease-delivery.md): K-UI GUI (boot.kui
and runtime.kui, identical, from this folder's gui.sh), the CART lease reader be05b52800ec at its own path (from
build.sh lease, kept here), the accepted CD music reader 2e92c839c1aa re-supplied as its exact delivered bytes
(docs/evidence/cdda-early-sdk-round-1), and a blank report file. Nothing is rebuilt here.
usage: package.py OUTDIR STREAM_ID   (from the repository root)"""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI = "d72ce8cbc8c1"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
GEN, GEN_SHA = "2e92c839c1aa", "2fa4d805807f88316d35b7fa9492612622e71b3c95e0d31545d1eb309a702865"
gui_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", GUI], text=True).strip()
cart_src = subprocess.check_output(["git", "-C", REPO, "rev-parse", CART], text=True).strip()
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-CART-Lease-%s-%s-%s.zip" % (stamp, GUI, CART)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gui_path = os.path.join(E, "kui-runtime-%s.kui" % GUI)
boot_path = os.path.join(E, "kui-boot-%s.kui" % GUI)
cart_path = os.path.join(E, "retail-native-cdda-cart-%s.kui" % CART)
gen_path = os.path.join(REPO, "docs/evidence/cdda-early-sdk-round-1/retail-native-cdda-%s.kui" % GEN)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gui, boot, cart, gen, stream = read(gui_path), read(boot_path), read(cart_path), read(gen_path), read(stream_path)
assert gui == boot
assert sha(cart) == CART_SHA and len(cart) == 367660 and ("\nBUILD " + CART).encode() in cart
assert sha(gen) == GEN_SHA and ("\nBUILD " + GEN).encode() in gen and gen != cart
# The title module carries the 0x37000 lease and the title flag; the CD music reader the 0x47000 lease and none.
import struct
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
assert words(cart, b"KDR1DUAL")[6:] == (0x37000, 1) and words(cart, b"KUIVMT01")[5] == 0x37000
assert words(gen, b"KDR1DUAL")[6:] == (0x47000, 0) and words(gen, b"KUIVMT01")[5] == 0x47000
# Only the title module has its refusal page; both keep the stop page's rows' neighbours.
for line in (b"CD MUSIC READER FOR CART AND SPEED RACING", b"CART LEASE READER REFUSED THE PROGRAM"):
    assert line in cart and line not in gen, line
for line in (b"WHICH FN CMD RESULT ERROR", b"HOOK STACK FROM SP"):
    assert line in cart and line not in gen, line
# K-UI: its build, the title route's path and texts.
assert GUI.encode() in gui
for text in (b"retail-native-cdda-cart.kui", b"CART lease route 1", b"CART lease reader"):
    assert text in gui, text
rg, rc, rq = runtime(gui_path), runtime(cart_path), runtime(gen_path)
assert rg["build"] == GUI and rc["build"] == CART and rq["build"] == GEN
assert rc["crc32"] == "248e4a31" and rq["crc32"] == "0afe03d3"
cart_recipe = ("label %s (source %s), built in a clean worktree at that commit by "
               "docs/evidence/cdda-early-sdk-cart-lease/build.sh lease: the CART round's recipe (the stream-ports recipe "
               "with TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1) with TOY_GD_STOP_PAGE=1 and TOY_CART_LEASE=1; "
               "packaged as retail-native-cdda-cart.kui" % (CART, cart_src))
gui_recipe = ("build %s (source %s): docs/gui-lines.md, Building the owner's K-UI: tools/build_distribution_gui.sh "
              "--candidate, then tools/runtime_package.py build --build-id %s, in a clean worktree at that commit "
              "(docs/evidence/cdda-early-sdk-cart-lease/gui.sh)" % (GUI, gui_src, GUI))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: a 0x37000 lease for CART Flag to Flag (U) and Super Speed Racing "
             "(docs/cdda-early-sdk-cart-sound-buffer-study.md, Spec; docs/cdda-early-sdk-cart-lease-delivery.md)",
    "source_commit": gui_src,
    "source_commits": "be05b528 (the reader's title switch TOY_CART_LEASE, off by default), 520be5bf (K-UI's title "
                      "route), d72ce8cb (the reader-inputs record)",
    "packaged_at": commit,
    "decisions": "the owner: 'Alright, build F1 then for CART and Super Speed Racing only.' and "
                 "'I don't like shrinking the read-ahead. It risks slower gameplay and lag in games we have perfected.'",
    "gui": {"build": GUI, "replaced": True, "recipe": gui_recipe,
            "lines": "python3 tools/check_gui_lines.py: PASS at %s (docs/evidence/cdda-early-sdk-cart-lease/outputs/"
                     "check8-gui-lines.txt)" % GUI},
    "changed": [
        {"path": "KUI/boot.kui", "bytes": len(boot), "sha256": sha(boot), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/runtime.kui. Against daa1ec0316e1: the title route only "
                   "(CD music On, Background New (X), Virtual VMU Off, the two programs by size then CRC32 take "
                   "retail-native-cdda-cart.kui); every other route unchanged" % GUI},
        {"path": "KUI/runtime.kui", "bytes": len(gui), "sha256": sha(gui), "runtime": rg,
         "status": "replaced: K-UI %s, identical to KUI/boot.kui" % GUI},
        {"path": "KUI/apps/games/retail-native-cdda-cart.kui", "bytes": len(cart), "sha256": sha(cart), "runtime": rc,
         "status": "new: the CART lease reader %s. The CD music reader with the stop page, built with a 0x37000 "
                   "lease (data 0x1A000-0x37000, 34 read-ahead slots, request limit 32, the 32 KiB ring unchanged), "
                   "its descriptor's title flag, and a stage that refuses any program but CART Flag to Flag (U) and "
                   "Super Speed Racing. Manual copy only, no updater catalog entry" % CART,
         "recipe": cart_recipe},
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(gen), "sha256": sha(gen), "runtime": rq,
         "status": "re-supplied: the accepted CD music reader %s, its exact delivered bytes "
                   "(docs/evidence/cdda-early-sdk-round-1), for every other CD music game" % GEN},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "retained": {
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
                   "@CART@": CART, "@CARTCRC@": rc["crc32"].upper(), "@CARTBYTES@": format(len(cart), ","),
                   "@GEN@": GEN, "@GENCRC@": rq["crc32"].upper(), "@GENBYTES@": format(len(gen), ","),
                   "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
         ("KUI/boot.kui", boot), ("KUI/runtime.kui", gui),
         ("KUI/apps/games/retail-native-cdda-cart.kui", cart), ("KUI/apps/games/retail-native-cdda.kui", gen),
         ("KUI/SURVEY/STREAM.TXT", stream)]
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
                  "cart_reader": {"bytes": len(cart), "sha256": sha(cart), **rc},
                  "cd_music_reader": {"bytes": len(gen), "sha256": sha(gen), **rq},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
