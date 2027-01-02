# SPDX-License-Identifier: GPL-3.0-only
"""Pack the parked console test. Usage: package.py BUILD_DIR EVIDENCE_DIR ZIP_DIR"""
import hashlib, json, shutil, sys, zipfile
from datetime import datetime
from pathlib import Path
from zoneinfo import ZoneInfo
ROOT = Path(__file__).resolve().parents[2]; sys.path.insert(0, str(ROOT / "tools"))
from runtime_package import verify
build, evidence, out = (Path(a).resolve() for a in sys.argv[1:4])
record = json.loads((build / "build.json").read_text()); checks = json.loads((build / "check.json").read_text())
sha = lambda b: hashlib.sha256(b).hexdigest()
test = (build / "retail-physical.kui").read_bytes()
delivered = (ROOT / "resources/distribution/apps/games/retail-physical.kui").read_bytes()
assert sha(test) == record["test_sha256"] and sha(delivered) == record["delivered_sha256"] and checks["cases"]
now = datetime.now(ZoneInfo("America/Chicago")); tag = record["test_build"]
stamp = now.strftime("%d%b%Y").upper() + now.strftime("-%H%M-CST")
README = f"""TINY VIRTUAL VMU: THE WATCH TEST
PARKED. RUN THIS AFTER K-UI 3.0, NOT NOW.
Test reader {tag}. Prepared {now.day} {now:%B %Y, %H:%M} CST.
Not run on a console yet; PC checks only.

WHAT THIS IS
A Standard reader that watches how a game talks to the controller
port and counts. It shows whether K-UI can later answer for a
memory card in any game with a much smaller virtual VMU.
It is not a virtual VMU, it has no saves, and it writes nothing
to the SD card.

BEFORE YOU START
It was made from the Standard reader of 3.0 RC2
(retail-physical.kui, 9209cc9e1e42, {len(delivered):,} bytes). Ask for a check
first: if 3.0 brought a newer one, this ZIP must be made again.
It has no K-UI in it and needs no change to K-UI.

COPY
 1. Save the card's own KUI/apps/games/retail-physical.kui on your
    PC.
 2. Copy the KUI folder inside 1-TEST onto the card and let it
    merge. It replaces that one file, now {len(test):,} bytes.
 3. Start the console cold.

SETTINGS, FOR ALL THREE GAMES
   Games, Options, Background loading: Off - Standard
   Games, Options, CD music: Off
   Games, Options, RAM patches: Off
   VMU tools, "Use virtual VMU": Off
One controller in port A. NO memory card in it, no rumble pack,
and nothing in ports B, C and D.

THE GAMES, ONE LAUNCH EACH
 1. NFL Blitz 2000 (US), T-9703N, CRC 8781A65E or 3209E0DF
    The control: K-UI knows how this game reads the controller.
 2. Shenmue disc 1 (US), MK-51059, CRC 9A677FA4 or F637B35D
    The one that matters most: K-UI does not know its way.
 3. Sonic Adventure 2 (US), MK-51117. Its CRC is on the page.
    It may copy the console's ROM over the place the small VMU
    would use. Leave this one out if time is short.

THE RUN
 1. The launch screen should say VMU WATCH TEST - NO SAVES and
    WATCH INSTALLED.
    If it says WATCH NOT USED, take a photo of that screen. It
    stays for 30 seconds and the game then starts normally. That
    is the whole result for that game. Sonic Adventure 2 may do
    this.
 2. Play for three minutes, with a menu and some movement. Do not
    save. The game may show a memory card for two seconds, twice.
    That is part of the test.
 3. Hold A, B, X, Y and Start. Take a photo of the page; it stays
    for 60 seconds. The BUILD line should say
    {tag.upper()}.
 4. Wait. LEFT BY WATCH should appear at the bottom, and ten
    seconds later the console restarts.

WHAT TO LOOK FOR
 - picture, sound and controls as usual
 - LEFT BY WATCH came up, and the console came back
 - a freeze or a restart during play: say when it happened

BRING BACK
 1. One photo for each game.
 2. One line for each game: how it played, and how it ended.

AFTERWARDS
Put back the file you saved in step 1 of COPY. The folder
2-PUT-BACK has the 3.0 RC2 one if you need it. Do this before
normal play: the test reader shows its page for a minute every
time you leave a game.
"""
assert max(len(l) for l in README.splitlines()) <= 72
files = {"README.txt": README.replace("\n", "\r\n").encode(),
         "1-TEST/KUI/apps/games/retail-physical.kui": test,
         "2-PUT-BACK/KUI/apps/games/retail-physical.kui": delivered}
inventory = {"status": "parked: run after K-UI 3.0", "prepared": now.isoformat(timespec="minutes"), "test_build": tag,
             "changed_on_card": ["KUI/apps/games/retail-physical.kui"], "retained": "everything else on the card",
             "not_included": "K-UI, KUP, game data, saves, settings, banks",
             "files": {n: {"bytes": len(d), "sha256": sha(d), **({"module": verify(d)} if n.endswith(".kui") else {})} for n, d in files.items()}}
files["INVENTORY.json"] = (json.dumps(inventory, indent=1) + "\n").encode()
files["SHA256SUMS.txt"] = "".join(f"{sha(d)}  {n}\n" for n, d in files.items()).encode()
out.mkdir(parents=True, exist_ok=True); evidence.mkdir(parents=True, exist_ok=True)
name = f"KUI-VMU-Watch-Test-RUN-AFTER-3.0-{stamp}-{tag}.zip"
with zipfile.ZipFile(out / name, "w", zipfile.ZIP_DEFLATED) as z:
    for n, d in files.items(): z.writestr(zipfile.ZipInfo(n, now.timetuple()[:6]), d, zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(out / name) as z:
    assert z.testzip() is None and {i: sha(z.read(i)) for i in z.namelist()} == {n: sha(d) for n, d in files.items()}
for n in ("README.txt", "INVENTORY.json", "SHA256SUMS.txt"): (evidence / ("package-" + n)).write_bytes(files[n].replace(b"\r\n", b"\n"))
for n in ("build.json", "check.json"): shutil.copyfile(build / n, evidence / n)
print(name, (out / name).stat().st_size, sha((out / name).read_bytes()))
