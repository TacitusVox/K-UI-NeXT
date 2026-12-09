#!/usr/bin/env python3
"""Assemble the Freestyle low-area keep round's manual-copy archive
(docs/freestyle-low-keep-spec.md): seven readers, their baseline files in
CONTROL/.
usage: package.py REPO TOOL_OUT CDDA_MODULE ROUND1_RELEASE OUTDIR BUILD
TOOL_OUT is the tools/build_startup_fixes.py output; CDDA_MODULE the E1
recipe's retail-toy-test-105.kui built with TOY_LOW_KEEP=1; ROUND1_RELEASE
the start-up fixes round 1's six delivered files."""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, tool, cdda, round1, out, BUILD = sys.argv[1:7]
GUI = "2ef39f4e2f3c"
D = "docs/evidence/freestyle-low-keep-2026-12-09"
R1 = "docs/evidence/startup-fixes-round-1"
CDDA_CONTROL = "docs/evidence/cdda-e1-round/retail-native-cdda-36d3b303a1cd.kui"
NAMES = ("retail-physical", "retail-native-standalone", "retail-native-dual", "retail-native-dual-a1",
         "zso-boot", "lzo-boot")
ROUTE = {"retail-physical": "Background loading Off, Virtual VMU Off",
         "retail-native-standalone": "New (X), Virtual VMU Off, CD music Off, when the combined module refuses the game",
         "retail-native-dual": "New (X), Virtual VMU On (and Virtual VMU Off when the combined module admits the game)",
         "retail-native-dual-a1": "the same, with the game's Virtual VMU card in A1",
         "zso-boot": ".zso images", "lzo-boot": ".lzo images",
         "retail-native-cdda": "New (X), CD music On"}
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", repo, "rev-parse", BUILD], text=True).strip()
assert src.startswith(BUILD) and len(BUILD) == 12
q = json.load(open(os.path.join(tool, "qualification.json")))
assert q["revision"] == src and q == json.load(open(os.path.join(repo, D, "qualification.json")))
r1sums = {l.split()[1]: l.split()[0] for l in open(os.path.join(repo, R1, "package-SHA256SUMS.txt"))}
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-Freestyle-Low-Keep-%s-%s.zip" % (stamp, BUILD)
def sha(b): return hashlib.sha256(b).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
LINE, REFUSED = b"LOW AREA KEPT: \0", b"LOW AREA KEPT: NOT APPLIED - \0"
changed, control, lines, files = [], [], [], []
def add(n, new_path, old_path, record):
    new, old = open(new_path, "rb").read(), open(old_path, "rb").read()
    rn, ro = runtime(new_path), runtime(old_path)
    assert rn["build"] == BUILD and new != old
    assert LINE in new and REFUSED in new and LINE not in old
    changed.append({"path": "KUI/apps/games/%s.kui" % n, "bytes": len(new), "sha256": sha(new), "runtime": rn,
                    "route": ROUTE[n], "replaces": {"sha256": sha(old), "bytes": len(old), **ro}, **record})
    control.append({"path": "CONTROL/KUI/apps/games/%s.kui" % n, "bytes": len(old), "sha256": sha(old), "runtime": ro,
                    "status": "to go back: the file this round replaces"})
    lines.append("KUI/apps/games/%s.kui   %s bytes, build %s, CRC %s" % (n, format(len(new), ","), BUILD, rn["crc32"].upper()))
    lines.append("  CONTROL: %s bytes, build %s, CRC %s" % (format(len(old), ","), ro["build"], ro["crc32"].upper()))
    files.append(("KUI/apps/games/%s.kui" % n, new))
    files.append(("CONTROL/KUI/apps/games/%s.kui" % n, old))
for n in NAMES:
    r = q["readers"][n]
    new_path, old_path = os.path.join(tool, "release", n + ".kui"), os.path.join(round1, n + ".kui")
    assert sha(open(new_path, "rb").read()) == r["sha256"]
    assert sha(open(old_path, "rb").read()) == r1sums["KUI/apps/games/%s.kui" % n]
    add(n, new_path, old_path, {
        "screen_build": r["label"], "recorded_source": r["source"], "stage_end": r["stage"]["stage_end"],
        "retained_game_time_files": r["retained"],
        "status": "replaced: the start-up fixes round 1 reader with the low-area keep list in the stage only; "
                  "residents, worker and relocation tables are its bytes",
        "recipe": "python3 tools/build_startup_fixes.py OUT --revision %s (tool at %s)" % (src, src)})
add("retail-native-cdda", cdda, os.path.join(repo, CDDA_CONTROL), {
    "status": "replaced: the E1 CD music reader 36d3b303a1cd with the low-area keep list in the stage; "
              "its play-time parts are its bytes apart from the build label (and the relocation header's "
              "hash of the worker that carries it)",
    "recipe": "docs/evidence/cdda-e1-round/build.sh's make line plus TOY_LOW_KEEP=1, BUILD_ID=%s, at %s" % (BUILD, src)})
assert sha(open(os.path.join(repo, CDDA_CONTROL), "rb").read()).startswith("d7defb965bc6")
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Freestyle Scooter (PAL): keep the readers' low area (docs/freestyle-low-keep-spec.md)",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has 2ef39f4e2f3c15a50a6e04d36e649d839ee41f9b: "
                     "PASS; K-UI 2ef39f4e2f3c's own admission functions admit each of the six as round 1's file "
                     "(tests/test_startup_fixes_admission.py); the CD music route check passes with the new reader"},
    "changed": changed, "control": control,
    "retained": "KUI/boot.kui and KUI/runtime.kui (K-UI 2ef39f4e2f3c), retail-boot.kui, every other reader, adapter "
                "and helper, banks and selection records, settings, STREAM.TXT, virtual VMU cards, saves and the games",
    "excluded": "K-UI, updater packages, activation records, banks, every other module, game data and user data",
    "owner_checks": "the Diagnostics page's first line after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console",
}
text = open(os.path.join(repo, D, "README.template.txt")).read()
for k, v in {"@BUILD@": BUILD, "@GUI@": GUI, "@FILES@": "\n".join(lines)}.items():
    assert k in text, k
    text = text.replace(k, v)
assert "@" not in text
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii"))] + files
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
dt = (now.year, now.month, now.day, now.hour, now.minute, 0)
os.makedirs(out, exist_ok=True)
zpath = os.path.join(out, name)
with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        info = zipfile.ZipInfo(p, dt); info.compress_type = zipfile.ZIP_DEFLATED; info.external_attr = 0o644 << 16
        z.writestr(info, d)
with zipfile.ZipFile(zpath) as z:
    assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in files[:2] + files[-1:]:
    open(os.path.join(repo, D, "package-" + p), "wb").write(d)
zb = open(zpath, "rb").read()
print(name, len(zb), sha(zb))
