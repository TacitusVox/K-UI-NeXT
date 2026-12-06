#!/usr/bin/env python3
"""Assemble round 1 of the start-up fixes' manual-copy archive
(docs/startup-fixes-every-reader.md): six readers, Main's VGA builds in CONTROL/.
usage: package.py REPO BUILT OUTDIR BUILD
BUILT is the tools/build_startup_fixes.py output."""
import hashlib, json, os, subprocess, sys, zipfile, datetime, zoneinfo
repo, built, out, BUILD = sys.argv[1:5]
GUI, CDDA = "f178e0bc09d5", "b3fd7835b486"
D = "docs/evidence/startup-fixes-round-1"
NAMES = ("retail-native-dual", "retail-native-dual-a1", "retail-physical", "retail-native-standalone",
         "zso-boot", "lzo-boot")
ROUTE = {"retail-native-dual": "Background loading On - New (X), Virtual VMU On (and Virtual VMU Off when the combined module admits the game)",
         "retail-native-dual-a1": "the same, with the game's Virtual VMU card in A1",
         "retail-physical": "Background loading Off, Virtual VMU Off",
         "retail-native-standalone": "New (X), Virtual VMU Off, when the combined module refuses the game",
         "zso-boot": ".zso images", "lzo-boot": ".lzo images"}
commit = subprocess.check_output(["git", "-C", repo, "rev-parse", "HEAD"], text=True).strip()
src = subprocess.check_output(["git", "-C", repo, "rev-parse", BUILD], text=True).strip()
assert src.startswith(BUILD) and len(BUILD) == 12
q = json.load(open(os.path.join(built, "qualification.json")))
assert q["revision"] == src and q == json.load(open(os.path.join(repo, D, "qualification.json")))
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago"))
zone = now.tzname()
stamp = now.strftime("%d%b%Y-%H%M").upper() + "-" + zone
name = "KUI-Startup-Fixes-%s-%s.zip" % (stamp, BUILD)
def sha(b): return hashlib.sha256(b).hexdigest()
def runtime(path):
    r = json.loads(subprocess.check_output([sys.executable, os.path.join(repo, "tools/runtime_package.py"), "verify", path], text=True))
    return {"build": r["build"], "payload_bytes": r["payload_bytes"], "crc32": r["crc32"]}
changed, control, lines, files = [], [], [], []
for n in NAMES:
    new_path = os.path.join(built, "release", n + ".kui")
    old_path = os.path.join(repo, "resources/distribution/apps/games", n + ".kui")
    new, old = open(new_path, "rb").read(), open(old_path, "rb").read()
    r, ro = q["readers"][n], runtime(old_path)
    rn = runtime(new_path)
    assert sha(new) == r["sha256"] and sha(old) == r["parent_sha256"] and new != old
    assert rn["build"] == BUILD and ro["build"] == "5032d31d211d"
    assert b"LEFTOVER CLEARED BEGIN END VB" in new and b"PAL 60 HZ ON TV: " in new
    assert b"LEFTOVER CLEARED" not in old and b"PAL 60 HZ ON TV" not in old
    assert ("BUILD " + r["label"]).encode() in new and ("BUILD " + r["label"]).encode() in old
    recipe = ("python3 tools/build_startup_fixes.py OUT --revision %s (tool at %s): the recorded source %s, Main's VGA "
              "change from 5032d31d211d, then the fixes' files and stage lines from %s" % (src, commit, r["source"], src))
    changed.append({"path": "KUI/apps/games/%s.kui" % n, "bytes": len(new), "sha256": sha(new), "runtime": rn,
                    "route": ROUTE[n], "screen_build": r["label"], "parent": {"sha256": sha(old), **ro},
                    "recorded_source": r["source"], "stage_end": r["stage"]["stage_end"],
                    "retained_game_time_files": r["retained"],
                    "status": "replaced: Main's VGA build with the leftover clear and the TV 60 Hz catalog in the "
                              "stage only; the residents, worker and relocation tables are its bytes",
                    "recipe": recipe})
    control.append({"path": "CONTROL/KUI/apps/games/%s.kui" % n, "bytes": len(old), "sha256": sha(old), "runtime": ro,
                    "status": "to go back: Main's VGA build (resources/distribution at %s), the same reader "
                              "without the two fixes" % commit[:12]})
    lines.append("KUI/apps/games/%s.kui   %s bytes, build %s, CRC %s" % (n, format(len(new), ","), BUILD, rn["crc32"].upper()))
    lines.append("  CONTROL: %s bytes, build %s, CRC %s" % (format(len(old), ","), ro["build"], ro["crc32"].upper()))
    files.append(("KUI/apps/games/%s.kui" % n, new))
    files.append(("CONTROL/KUI/apps/games/%s.kui" % n, old))
inventory = {
    "schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Start-up fixes round 1: the leftover clear and the TV 60 Hz catalog in six SD readers "
             "(docs/startup-fixes-every-reader.md)",
    "source_commit": src, "packaged_at": commit,
    "gui": {"build": GUI, "replaced": False,
            "needs": "python3 tools/check_gui_lines.py --installed-has 5032d31d211d56389ed2c845f7a8663cf79aae63: "
                     "PASS (installed K-UI f178e0bc09d5); K-UI's own admission functions of f178e0bc09d5 admit "
                     "each file as they admit its parent (tests/test_startup_fixes_admission.py)"},
    "changed": changed, "control": control,
    "retained": "KUI/boot.kui and KUI/runtime.kui (K-UI f178e0bc09d5), retail-native-cdda.kui (%s), retail-boot.kui, "
                "every other reader, adapter and helper, banks and selection records, settings, virtual VMU cards, "
                "saves and the games" % CDDA,
    "excluded": "K-UI, updater packages, activation records, banks, every other module, game data and user data",
    "owner_checks": "the first line of Diagnostics after the cold boot: Running K-UI 3.0 RC1 SD runtime build %s" % GUI,
    "console": "not run on a console",
}
text = open(os.path.join(repo, D, "README.template.txt")).read()
for k, v in {"@BUILD@": BUILD, "@GUI@": GUI, "@CDDA@": CDDA, "@FILES@": "\n".join(lines)}.items():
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
