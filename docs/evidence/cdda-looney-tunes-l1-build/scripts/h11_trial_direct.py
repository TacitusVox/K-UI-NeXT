# SPDX-License-Identifier: GPL-3.0-only
"""Looney Tunes L1 build, check H11 (docs/cdda-looney-tunes-l1-spec.md 4): the trial selector and the
direct start together, through the actual Games launcher (games_retail.c via
tests/test_games_native_cdda_route.c, as trial_route.py builds it with the production K-UI's defines),
CD music On, New (X), Virtual VMU Off, with trial reader S's real packaged file at its card path.
The disc is the test's direct-start fixture (an authored 4,096-byte launcher and a 6,001-byte GAME.BIN,
tests/test_games_native_cdda_route.py's make_direct_disc), its IP fields set to T15108D V1.001 E and
its direct.row rewritten for that IP. The production T15108D trial row is overridden (scratch tree
only, h11-override.patch) to the authored pair: the launcher's size, the game's CRC-32 and SHA-256.
The SDK check's answer is the harness's "ready" (B2DIAG_READY), as in trial_route.py's run B.
Cases: the reviewed pair; the launcher changed; the game changed; RAM patches On.
usage: python3 -I h11_trial_direct.py TREE MAKELOG OUT S_FILE"""
import hashlib, json, os, re, shlex, subprocess, sys, tempfile, zlib
from pathlib import Path
TREE = Path(sys.argv[1]).resolve(); MAKELOG = Path(sys.argv[2]).resolve(); OUT = Path(sys.argv[3]).resolve(); SFILE = Path(sys.argv[4]).resolve()
HERE = Path(__file__).resolve().parent
TRIAL = TREE / "docs/evidence/cdda-viva-stack-spec-2026-12-19/build-checks/trial"
sys.path.insert(0, str(TREE / "tests")); sys.path.insert(0, str(TREE / "tools"))
os.chdir(TREE)
import test_games_native_cdda_route as T
from games_fixture import raw_sector, RAW, DATA, SESSION

def production_defines():
    for line in MAKELOG.read_text().splitlines():
        if " src/apps/games_retail.c" in line and "-o build/dc/src/apps/games_retail.o" in line:
            return [d for d in shlex.split(line) if d.startswith("-D") and "BUILD_ID" not in d and "CDDA_MANIFEST" not in d
                    and "MINIZ" not in d and "LZO" not in d]
    raise SystemExit("games_retail.o line not found")

def build(work):
    plan = T.run(["make", "-n", "-B", "build/games-retail"]).stdout
    [cmd] = [shlex.split(l) for l in plan.splitlines() if "tests/games_retail.c" in l and " -o " in l]
    cmd[cmd.index("tests/games_retail.c")] = str(TRIAL / "b2diag_route.c")
    binary = work / "route-h11"
    cmd[cmd.index("-o") + 1] = str(binary)
    manifest = TREE / "resources/updater-bindings/native-cdda-manifest.h"
    defs = production_defines()
    assert "-DKUI_NATIVE_DIRECT_START=1" in defs, "the K-UI make log has no direct start"
    cmd = [c for c in cmd if c != "-Werror"]
    cmd += ["-Itests", "-Isrc/apps", "-fno-pie", "-no-pie", "-fno-sanitize-recover=all", "-w",
            "-DKUI_VMU_GAME_CARDS=1", "-DKUI_SMASH_LAUNCH_TIMING=1", "-DKUI_SMASH_PHASE_CLOCK_HOST_TEST=1",
            f'-DKUI_NATIVE_CDDA_MANIFEST="{manifest}"', "-DKUI_NATIVE_CACHE_BOOT_ALLOC=route_boot_alloc",
            "-Wl,--wrap=kui_vmu_native_resolution_cache_build_prefixed",
            "-Wl,--wrap=kui_native_direct_start_candidate", "-Wl,--wrap=kui_vmu_native_resolution_cache_build_heap",
            *defs, "-DB2DIAG_TRIAL_OVERRIDE=1"]
    cmd += [s for s in (*T.EXTRA_SOURCES, "src/core/native_scan_index.c") if s not in cmd]
    T.run(cmd)
    return binary, defs

def disc(folder, game, **options):
    made = T.make_direct_disc(folder, game, **options)
    track = folder / "track03.bin"; raw = track.read_bytes()
    logical = [bytearray(raw[a + 16:a + 16 + DATA]) for a in range(0, len(raw), RAW)]
    ip = logical[0]
    ip[64:74] = b"T15108D".ljust(10); ip[74:80] = b"V1.001".ljust(6); ip[48:56] = b"E".ljust(8)
    track.write_bytes(b"".join(raw_sector(SESSION + n, bytes(sec)) for n, sec in enumerate(logical)))
    if options.get("ip_change"): raise SystemExit("not used")
    ipcrc = zlib.crc32(b"".join(bytes(logical[n]) for n in range(16)))
    launcher = made["launcher"]
    (folder / "direct.row").write_text(
        f"T15108D V1.001 E {ipcrc:08x} {len(launcher)} {hashlib.sha256(launcher).hexdigest()} "
        f"{T.DIRECT_TARGET} {len(game)} {hashlib.sha256(game).hexdigest()}\n", encoding="ascii")
    return launcher

def main():
    OUT.mkdir(parents=True, exist_ok=True)
    data = SFILE.read_bytes(); bid, mcrc, mbytes = T.identity(data)
    path = "0:/KUI/apps/games/retail-native-cdda-s.kui"
    game = bytes((n * 89 + (n >> 9) * 7 + 31) & 255 for n in range(6001))
    results = []
    with tempfile.TemporaryDirectory(prefix="h11-") as tmp:
        work = Path(tmp)
        binary, defs = build(work)
        from test_games_library_images import private_formatter
        from test_loader_probe_images import partition_image
        formatter = private_formatter(work)
        volume, clean = work / "fat32.volume", work / "fat32.clean"
        T.run([formatter, "fat32", volume]); partition_image(volume, clean, "fat32")
        cards = T.Cards(binary, work, "h", clean)
        for name, options, extra in (("reviewed pair", {}, {}), ("launcher changed", dict(launcher_change=True), {}),
                                     ("game changed", dict(game_change=True), {}),
                                     ("RAM patches On", {}, {"CDDA_ROUTE_RAM_PATCH": "1"})):
            folder = work / ("fx-" + name.replace(" ", "-"))
            launcher = disc(folder, game, **options)
            env = {**T.ENV, "B2DIAG_READY": "1", "B2DIAG_BYTES": str(len(launcher)),
                   "B2DIAG_CRC": "%08X" % zlib.crc32(game), "B2DIAG_SHA": hashlib.sha256(game).hexdigest(), **extra}
            [r] = cards.launches(folder, "cdda-reader", "off", [(path, SFILE)], [("ready", "whole", T.CDDA | T.NEW_X)], env=env)
            res = dict(case=name, row_override=dict(bytes=len(launcher), crc32="%08X" % zlib.crc32(game),
                                                    sha256=hashlib.sha256(game).hexdigest()),
                       prepared=r.prepared, refusal=r.refusal,
                       trial_line=next((l for l in r.log if l.startswith("CD music C-L trial:")), None),
                       direct_line=T.DIRECT_LINE in r.log, not_reviewed_line=T.DIRECT_NOT_REVIEWED in r.log,
                       ram_patches_line=T.RAM_PATCHES_CDDA in r.log,
                       staged=r.staged and dict(build=r.staged["build"], crc32="%08X" % r.staged["crc32"], payload=r.staged["payload"]),
                       map_boot_bytes=r.map and r.map.get("boot_bytes"),
                       report_bootfile=r.report and r.report.get("bootfile"))
            results.append(res)
            (OUT / ("log-" + name.replace(" ", "-") + ".txt")).write_text("\n".join(r.log) + "\n")
            print(json.dumps(res))
    (OUT / "h11.jsonl").write_text("".join(json.dumps(r) + "\n" for r in results))
    R = {r["case"]: r for r in results}
    S = dict(build=bid, crc32="%08X" % mcrc, payload=mbytes)
    checks = [
        ("reviewed pair: prepared, S named and staged, direct start line, GAME.BIN the boot program",
         R["reviewed pair"]["prepared"] and R["reviewed pair"]["trial_line"] == "CD music C-L trial: T15108D " + bid
         and R["reviewed pair"]["direct_line"] and R["reviewed pair"]["staged"] == S
         and R["reviewed pair"]["report_bootfile"] == T.DIRECT_TARGET and R["reviewed pair"]["map_boot_bytes"] == len(game)),
        ("launcher changed: not reviewed, the trial refuses at the checksum",
         not R["launcher changed"]["prepared"] and R["launcher changed"]["not_reviewed_line"]
         and R["launcher changed"]["refusal"] == "C-L trial game checksum mismatch. Check the original disc revision."),
        ("game changed: the direct start's refusal (text B)",
         not R["game changed"]["prepared"] and R["game changed"]["refusal"] == T.DIRECT_B),
        ("RAM patches On: refused before the disc is read (today's earlier rule)",
         not R["RAM patches On"]["prepared"] and R["RAM patches On"]["ram_patches_line"]),
    ]
    for text, ok in checks: print(("PASS " if ok else "FAIL ") + text)
    print("H11: " + ("PASS" if all(ok for _, ok in checks) else "FAIL"))

main()
