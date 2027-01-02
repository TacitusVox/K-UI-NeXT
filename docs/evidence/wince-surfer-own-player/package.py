#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the console check of docs/wince-surfer-own-player.md as a manual-copy ZIP: KUI/ holds the new reader,
2-BACK/ the owner's last one. No K-UI.
usage: package.py OUTDIR   (the new reader lies beside this script)"""
import datetime, hashlib, json, pathlib, sys, zipfile, zlib, zoneinfo
E = pathlib.Path(__file__).resolve().parent
CARD = "KUI/apps/games/ce-cdda-28ed98cbb3b9.kui"
sha = lambda d: hashlib.sha256(d).hexdigest()
new, old = next(E.glob("ce-cdda-28ed98cbb3b9-*.kui")).read_bytes(), (E / "../wince-sofdec-window/ce-cdda-28ed98cbb3b9-0148eafcadc1.kui").read_bytes()
build = lambda d: d[40:52].decode("ascii")
assert build(old) == "0148eafcadc1" and sha(old) == "1274de9debca2b4531d3b4ac03be5d35560324aeb55fe4465fbdf54a22ef2872"
assert new[864:870].hex() == "28ed98cbb3b9" and build(new) != build(old)
for d in (new, old):
    assert d[:8] == b"KUIRUN1\0" and int.from_bytes(d[32:36], "little") == zlib.crc32(d[64:]) and int.from_bytes(d[60:64], "little") == zlib.crc32(d[:60])
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Surfer-Own-Player-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, build(new))
files = [(CARD, new), ("2-BACK/" + CARD, old)]
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Championship Surfer (US) with its own movie player, against reader 0148eafcadc1 (docs/wince-surfer-own-player.md)",
    "gui": {"replaced": False, "checked_with": ["fd3df5a0f801", "a41ab75b56b9", "3a1d5ff7043f"]},
    "needs": {"KUI/apps/games/ce-boot.kui": "27923cdf4ae7"},
    "files": [dict(path=p, card_path=CARD, build=build(d), bytes=len(d), payload_crc32="%08X" % zlib.crc32(d[64:]), sha256=sha(d)) for p, d in files],
    "excluded": "K-UI, KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = (E / "README.template.txt").read_text()
for k, v in {"@NEW@": build(new), "@BYTES@": format(len(new), ","), "@WHEN@": now.strftime("%-d %B %Y, %H:%M ") + zone}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii"))] + files
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
out = pathlib.Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True); zp = out / name
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): (E / ("package-" + p)).write_bytes(d)
z = zp.read_bytes(); print(name, len(z), sha(z))
