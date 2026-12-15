#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble fix A1's module-only manual-copy archive (docs/cdda-disc-check-a1-delivery.md): the new CD music reader
(from build.sh new, kept here), a blank report file, and CONTROL/: round 3's CD music reader 40a75f064390, on the
owner's card today with K-UI 24e67e824a4c (docs/evidence/cdda-f1-later-round-3). Round 3's package.py without the
K-UI files: K-UI is not replaced. The CART lease title reader retail-native-cdda-cart.kui (be05b52800ec) is retained
on the card and is not in the archive. Nothing is rebuilt here.
usage: C1_COMMIT=... C2_COMMIT=... package.py OUTDIR STREAM_ID READER_BUILD   (from the repository root)"""
import hashlib, json, os, struct, subprocess, sys, zipfile, datetime, zoneinfo
out, stream_id, GEN = sys.argv[1:4]
E = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI = "24e67e824a4c"
CGEN, CGEN_SHA = "40a75f064390", "9d66064f1f34c638d8ec2215ef8a804803a9e92fb7c302be9594b5576ea0316a"
CART, CART_SHA = "be05b52800ec", "7806f089a52463c7f5b97143196e2f6e9313c66e1c817aa34827def790c397f5"
c1, c2 = (os.environ.get("C%d_COMMIT" % i, "") for i in (1, 2))
# The reader carries the label of the last commit that changed its sources: commit 1.
assert min(len(c1), len(c2)) >= 8 and c1.startswith(GEN)
commit = subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-CD-Music-a1disc-%s-%s-%s.zip" % (stamp, GUI, GEN)
os.makedirs(out, exist_ok=True)
def sha(data): return hashlib.sha256(data).hexdigest()
def read(path): return open(path, "rb").read()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", path], text=True))
    return {"format": r["format"], "build": r["build"], "payload_bytes": r["payload_bytes"], "memory_bytes": r["memory_bytes"], "crc32": r["crc32"]}
gen_path = os.path.join(E, "retail-native-cdda-%s.kui" % GEN)
cgen_path = os.path.join(EV, "cdda-f1-later-round-3/retail-native-cdda-%s.kui" % CGEN)
cart_path = os.path.join(EV, "cdda-early-sdk-cart-lease/retail-native-cdda-cart-%s.kui" % CART)
stream_path = os.path.join(out, "STREAM.TXT")
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", stream_path, "--slots", "100", "--id", stream_id])
gen, cgen, cart, stream = read(gen_path), read(cgen_path), read(cart_path), read(stream_path)
assert ("\nBUILD " + GEN).encode() in gen and sha(cgen) == CGEN_SHA and ("\nBUILD " + CGEN).encode() in cgen
assert sha(cart) == CART_SHA and gen != cgen
def words(module, tag):
    at = module.index(tag)
    assert module.find(tag, at + 1) < 0, tag
    return struct.unpack_from("<8I", module, at)
# The new reader: the 0x47000 lease, no title flag, the published word unchanged from round 3's (spec 3.6).
assert words(gen, b"KDR1DUAL")[6:] == (0x47000, 0) and words(gen, b"KUIVMT01")[5] == 0x47000
assert words(gen, b"KUIXRL01")[3] == 0xff8003ff and words(cgen, b"KUIXRL01")[3] == 0xff8003ff
for text in (b"SDK SCI ROUTE WAITS / LEVEL 0", b"CD RL ST", b"VERIFIED ZERO TAIL"):
    assert text in gen and text in cgen, text
rq, rcq = runtime(gen_path), runtime(cgen_path)
assert rq["build"] == GEN and rcq["build"] == CGEN
gen_recipe = ("label %s (commit 1, %s, its last source commit), built in a clean worktree at that commit by "
              "docs/evidence/cdda-disc-check-a1/build.sh new: round 3's recipe (the stream-ports recipe with "
              "TOY_CDDA_SHARE=1 TOY_PORT_SPLIT=1 TOY_EARLY_SDK=1 TOY_PD107=1 TOY_PD107_RAM_END=1 TOY_ZERO_TAIL=1 "
              "TOY_HEAP_CALL=1 TOY_EARLY_P2_FORM2=1 TOY_LATE_ROUTE=1) with TOY_DISC_CHECK_PASS=1; rebuilt at commit 2 "
              "(%s) to the same bytes" % (GEN, c1, c2))
inventory = {
    "schema": "kui.manual-copy-inventory.v1",
    "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "CD music: fix A1, the disc check left to the CD music reader's resident: Dave Mirra Freestyle BMX "
             "(PAL T8120D-50, US T-8120N), which stopped on the 0x100 page at its start in round 3 "
             "(docs/cdda-disc-check-a1-spec.md; docs/cdda-disc-check-a1-delivery.md)",
    "source_commit": c2,
    "source_commits": "%s (A1: the predicate, the stage's exit loop, the worker's exit witnesses, the recipe flag "
                      "TOY_DISC_CHECK_PASS, with host tests), %s (the reader-inputs record)" % (c1[:8], c2[:8]),
    "packaged_at": commit,
    "decisions": "the owner approved this round's build as docs/cdda-disc-check-a1-spec.md writes it, on round 3's "
                 "pair (K-UI 24e67e824a4c, reader 40a75f064390): \"Accept and build A1\"",
    "gui": {"build": GUI, "replaced": False,
            "requires": "python3 tools/check_gui_lines.py --installed-has 40a75f06: PASS (the installed K-UI %s "
                        "contains 40a75f064390)" % GUI},
    "changed": [
        {"path": "KUI/apps/games/retail-native-cdda.kui", "bytes": len(gen), "sha256": sha(gen), "runtime": rq,
         "status": "replaced: the CD music reader %s: round 3's reader %s with fix A1 only: the stage patches no "
                   "exit pair's disc check (entries[1]) and no early pair's eight-byte head, and the worker "
                   "witnesses no word of those windows; the published word 0xFF8003FF unchanged. Replaces %s on "
                   "the card" % (GEN, CGEN, CGEN),
         "recipe": gen_recipe},
        {"path": "KUI/SURVEY/STREAM.TXT", "bytes": len(stream), "sha256": sha(stream),
         "status": "replaced: a new blank report file of this round, 100 slots, ID %s; a report file, not software" % stream_id},
    ],
    "control": [
        {"path": "CONTROL/KUI/apps/games/retail-native-cdda.kui", "bytes": len(cgen), "sha256": sha(cgen), "runtime": rcq,
         "status": "not copied unless going back: the CD music reader %s, round 3, on the card today" % CGEN},
    ],
    "retained": {
        "KUI/boot.kui, KUI/runtime.kui": "K-UI %s, on the card since round 3; not in this archive and not touched" % GUI,
        "KUI/apps/games/retail-native-cdda-cart.kui": "the CART lease title reader %s (%d bytes, SHA-256 %s), on the card "
            "since the CART lease round; not in this archive and not touched" % (CART, len(cart), CART_SHA),
        "everything else": "every other reader, adapter and helper under KUI/apps, the Windows CE and Smash Pack modules, "
                           "banks and their selection records, settings, virtual VMU cards, saves and the games",
    },
    "excluded": "K-UI, updater packages, activation records, banks, settings, every other reader module and helper, "
                "game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "report_file": {"id": stream_id, "slots": 100},
    "console": "not run on a console",
    "controls": "C1 Suzuki Alstare Extreme Racing (PAL, T17703D-50), C2 F1 Racing Championship (PAL, 17706D-50); "
                "their reasons are in README.txt",
}
text = read(os.path.join(E, "README.template.txt")).decode("ascii")
for key, value in {"@GUI@": GUI, "@GEN@": GEN, "@GENCRC@": rq["crc32"].upper(), "@GENBYTES@": format(len(gen), ","),
                   "@CGEN@": CGEN, "@CGENBYTES@": format(len(cgen), ","), "@CGENCRC@": rcq["crc32"].upper(),
                   "@CART@": CART, "@STREAMBYTES@": format(len(stream), ","), "@STREAMID@": stream_id}.items():
    assert key in text, key
    text = text.replace(key, value)
assert "@" not in text
assert all(len(l) <= 72 for l in text.splitlines()), [l for l in text.splitlines() if len(l) > 72]
for word in ("Claude", "Opus", "Sonnet", "Haiku", "Fable", "model name"):
    assert word not in text, word
readme = text.encode("ascii")
inv = (json.dumps(inventory, indent=2) + "\n").encode("ascii")
files = [("README.txt", readme), ("INVENTORY.json", inv),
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
                  "control_reader": {"bytes": len(cgen), "sha256": sha(cgen), **rcq},
                  "stream": {"bytes": len(stream), "sha256": sha(stream), "id": stream_id}}, indent=1))
