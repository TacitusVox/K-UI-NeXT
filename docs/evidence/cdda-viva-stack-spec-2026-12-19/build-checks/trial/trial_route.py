# SPDX-License-Identifier: GPL-3.0-only
"""C-L batch 2 failure diagnosis (as docs/evidence/cdda-sg2-round-1/trial/, with trial_v's
build-dependent pins read for the build's own switch; docs/cdda-viva-stack-spec.md 5): each trial row through the actual Games launcher
(games_retail.c via tests/test_games_native_cdda_route.c), CD music On, New (X),
Virtual VMU Off, with the real packaged trial reader file at its card path.
The executable is authored (exact size and CRC-32 of the row; never game bytes);
the SDK check's answer is the harness's "ready" (an ordinary pool), so the native
admission of the real program is not covered here (step 0 covers it).
Run A: the production trial table. Expected stop: the whole-program SHA-256 pin.
Run B: the table's CRC/SHA replaced by the authored program's (harness hook):
the launch must prepare and stage the kit reader.
Run C: the row's product with a wrong reader file at its path: the pin refusal.
usage: python3 -I trial_route.py TREE MAKELOG OUT KITDIR..."""
import hashlib, json, os, re, shlex, struct, subprocess, sys, tempfile, zlib
from pathlib import Path
TREE = Path(sys.argv[1]).resolve(); MAKELOG = Path(sys.argv[2]).resolve(); OUT = Path(sys.argv[3]).resolve(); KITDIRS = [Path(p).resolve() for p in sys.argv[4:]]
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(TREE / "tests")); sys.path.insert(0, str(TREE / "tools"))
os.chdir(TREE)
import test_games_native_cdda_route as T
from games_fixture import raw_sector, RAW, DATA, SESSION

def production_defines():
    for line in MAKELOG.read_text().splitlines():
        if " src/apps/games_retail.c" in line and " -c " in line or (" src/apps/games_retail.c" in line and "-o build/dc/src/apps/games_retail.o" in line):
            return [d for d in shlex.split(line) if d.startswith("-D") and "BUILD_ID" not in d and "CDDA_MANIFEST" not in d
                    and "MINIZ" not in d and "LZO" not in d]
    raise SystemExit("games_retail.o line not found")

def build(work, override):
    plan = T.run(["make", "-n", "-B", "build/games-retail"]).stdout
    [cmd] = [shlex.split(l) for l in plan.splitlines() if "tests/games_retail.c" in l and " -o " in l]
    cmd[cmd.index("tests/games_retail.c")] = str(HERE / "b2diag_route.c")
    binary = work / ("route-override" if override else "route-production")
    cmd[cmd.index("-o") + 1] = str(binary)
    manifest = TREE / "resources/updater-bindings/native-cdda-manifest.h"
    defs = production_defines()
    cmd = [c for c in cmd if c != "-Werror"]
    cmd += ["-Itests", "-Isrc/apps", "-fno-pie", "-no-pie", "-fno-sanitize-recover=all", "-w",
            "-DKUI_VMU_GAME_CARDS=1", "-DKUI_SMASH_LAUNCH_TIMING=1", "-DKUI_SMASH_PHASE_CLOCK_HOST_TEST=1",
            f'-DKUI_NATIVE_CDDA_MANIFEST="{manifest}"', "-DKUI_NATIVE_CACHE_BOOT_ALLOC=route_boot_alloc",
            "-Wl,--wrap=kui_vmu_native_resolution_cache_build_prefixed",
            "-Wl,--wrap=kui_native_direct_start_candidate", "-Wl,--wrap=kui_vmu_native_resolution_cache_build_heap", *defs]
    if override: cmd.append("-DB2DIAG_TRIAL_OVERRIDE=1")
    cmd += [s for s in (*T.EXTRA_SOURCES, "src/core/native_scan_index.c") if s not in cmd]
    T.run(cmd)
    return binary, defs

def trial_rows():
    """The production trial table, parsed from the tree's source."""
    s = (TREE / "src/apps/games_cdda_trials.inc").read_text()
    # The Viva stack build: trial_v has a pin pair under KUI_NATIVE_VIVA_STACK.
    # Keep the branch the production games_retail.o compiles (its make-log defines).
    on = "-DKUI_NATIVE_VIVA_STACK=1" in production_defines()
    s = re.sub(r'#if defined\(KUI_NATIVE_VIVA_STACK\) && KUI_NATIVE_VIVA_STACK\n(.*?)#else\n(.*?)#endif\n',
               lambda m: m[1] if on else m[2], s, flags=re.S)
    readers = {m[0]: (m[1], m[2], int(m[3]), int(m[4], 16)) for m in re.findall(
        r'trial_(\w)=\{\s*"([^"]+)","(\w+)",(\d+)u,0x([0-9a-f]+)u\}', s)}
    rows = []
    for m in re.finditer(r'\{"([^"]+)","([^"]+)","([^"]+)",(\d+)u,0x([0-9a-f]+)u,\s*\{([^}]*)\},&trial_(\w)\}', s):
        sha = bytes(int(x, 16) for x in re.findall(r"0x([0-9a-f]{2})", m[6]))
        rows.append(dict(product=m[1], version=m[2], region=m[3], bytes=int(m[4]), crc=int(m[5], 16),
                         sha=sha.hex(), kit=m[7], reader=readers[m[7]]))
    return rows

def set_ip(folder, product, version, region):
    track = folder / "track03.bin"; raw = track.read_bytes()
    logical = [bytearray(raw[a + 16:a + 16 + DATA]) for a in range(0, len(raw), RAW)]
    ip = logical[0]
    ip[64:74] = product.encode().ljust(10); ip[74:80] = version.encode().ljust(6); ip[48:56] = region.encode().ljust(8)
    track.write_bytes(b"".join(raw_sector(SESSION + n, bytes(sec)) for n, sec in enumerate(logical)))

def staged_changes(installed, launch):
    """Byte ranges where the staged payload differs from the file's payload, outside the map page
    (0x1000-0x2000), the mode word and the seed (tests/test_games_native_cdda_route.py's payload_accounting)."""
    if not launch.payload: return None
    original = bytearray(installed[64:]); staged = launch.payload
    assert len(staged) == len(original)
    [(mode_at, _)] = launch.modes; seed_at, _ = launch.seed
    for begin, end in ((0x1000, 0x2000), (mode_at + 16, mode_at + 20), (seed_at, seed_at + 1120)):
        original[begin:end] = staged[begin:end]
    return [hex(i) for i in range(len(staged)) if staged[i] != original[i]][:8]

def main():
    OUT.mkdir(parents=True, exist_ok=True)
    rows = trial_rows()
    kit_files = {}
    for d in KITDIRS:
        for f in d.glob("retail-native-cdda-?-*.kui"):
            kit_files[f.name.split("-")[3]] = f
    results = []
    with tempfile.TemporaryDirectory(prefix="b2diag-") as tmp:
        work = Path(tmp)
        prod, defs = build(work, False)
        over, _ = build(work, True)
        from test_games_library_images import private_formatter
        from test_loader_probe_images import partition_image
        formatter = private_formatter(work)
        volume, clean = work / "fat32.volume", work / "fat32.clean"
        T.run([formatter, "fat32", volume]); partition_image(volume, clean, "fat32")
        cards = T.Cards(prod, work, "p", clean); ocards = T.Cards(over, work, "o", clean)
        for i, r in enumerate(rows):
            kit = r["kit"]; f = kit_files[kit.lower()] if kit.lower() in kit_files else None
            path, build_id, payload, crc = r["reader"]
            exe = T.forged_executable(r["bytes"], r["crc"], 7 + i)
            folder = work / f"fx{i}"; T.make_disc(folder, executable=exe); set_ip(folder, r["product"], r["version"], r["region"])
            data = f.read_bytes(); bid, mcrc, mbytes = T.identity(data)
            pins = dict(build=bid == build_id, payload=mbytes == payload, crc=mcrc == crc)
            installs = [(path, f)]
            [a] = cards.launches(folder, "cdda-reader", "off", installs, [("ready", "whole", T.CDDA | T.NEW_X)])
            env = {**T.ENV, "B2DIAG_READY": "1", "B2DIAG_CRC": "%08X" % zlib.crc32(exe), "B2DIAG_SHA": hashlib.sha256(exe).hexdigest()}
            [b] = ocards.launches(folder, "cdda-reader", "off", installs, [("ready", "whole", T.CDDA | T.NEW_X)], env=env)
            wrong = kit_files["f" if kit.lower() == "d" else "d"]
            [c] = cards.launches(folder, "cdda-reader", "off", [(path, wrong)], [("ready", "whole", T.CDDA | T.NEW_X)])
            trial_line = [l for l in a.log if l.startswith("CD music C-L trial:")]
            res = dict(kit=kit, product=r["product"], version=r["version"], region=r["region"], bytes=r["bytes"],
                       reader_path=path, reader_file_pins=pins, trial_line=trial_line[0] if trial_line else None,
                       A_production_refusal=a.refusal, A_prepared=a.prepared,
                       B_override_prepared=b.prepared, B_refusal=b.refusal,
                       B_staged=b.staged and dict(build=b.staged["build"], crc32="%08X" % b.staged["crc32"], payload=b.staged["payload"]),
                       B_seed=b.seed, B_mode=b.modes, B_map_reader=b.map and b.map.get("reader"),
                       B_report=b.report and {k: b.report.get(k) for k in ("package", "source module build", "source module crc32", "source module payload bytes", "reader")},
                       B_staged_changes=staged_changes(data, b),
                       C_wrong_reader=wrong.name.split("-")[3], C_wrong_reader_refusal=c.refusal)
            results.append(res)
            (OUT / f"log-{kit}-{r['product'].replace(' ','_')}-A.txt").write_text('\n'.join(a.log)+'\n')
            (OUT / f"log-{kit}-{r['product'].replace(' ','_')}-B.txt").write_text('\n'.join(b.log)+'\n')
            print(json.dumps(res))
    (OUT / "trial-route.jsonl").write_text("".join(json.dumps(r) + "\n" for r in results))
    (OUT / "trial-route-defines.txt").write_text(" ".join(defs) + "\n")

main()
