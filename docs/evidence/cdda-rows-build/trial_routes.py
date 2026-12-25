# SPDX-License-Identifier: GPL-3.0-only
"""The nine discs through the actual Games launcher with the packaged file, as ../cdda-cleopatra-build/trial_routes.py:
../cdda-cl-batch2-failure/trial_route.py with the changes below, applied to its text at run time. The rows of readers
rows, y, s, b1 and pd202; the everyday reader's file as the wrong file for ours and ours for the others; and run D, no
file at the path. The programs are authored ones of each row's size and CRC-32, so run A stops at the row's SHA-256;
run B replaces the row's two pins and answers the SDK check with an ordinary record. The real programs' answers are
launch_check.sh's. Then two discs without a route, Jet Coaster Dream and L.O.L.: the launcher takes the everyday file.
usage: python3 -I trial_routes.py TREE MAKELOG OUT ROWS.kui
  MAKELOG: make -n -B -f Makefile.dc BUILD_ID=000000000000 KUI_SMASH_LAUNCH_TIMING=1 build/dc/src/apps/games_retail.o
  TREE: a scratch tree at the routes commit with ../cdda-run-readers/scripts/trial-override.patch applied."""
import sys
from pathlib import Path
E = Path(__file__).resolve().parents[1]
HOME = E / 'cdda-cl-batch2-failure'
s = (HOME / 'trial_route.py').read_text()


def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)


files = {'rows': Path(sys.argv[4]).resolve(),
         'everyday': E / 'cdda-run-fix/retail-native-cdda-1897440c59f4.kui',
         'y': E / 'cdda-yamazaki-build/retail-native-cdda-y-091554d03891.kui',
         's': E / 'cdda-looney-tunes-l1-build/retail-native-cdda-s-08d46058a9ed.kui',
         'b1': E / 'cdda-b1-build/retail-native-cdda-b1-9b45e89e94cc.kui',
         'pd202': E / 'cdda-cleopatra-build/retail-native-cdda-pd202-2109d2a0ef78.kui'}
sub('HERE = Path(__file__).resolve().parent', f'HERE = Path({str(HOME)!r})')
sub(r"r'trial_(\w)=\{", r"r'trial_(\w+)=\{")
sub(r"\},&trial_(\w)\}', s):", r"\},&trial_(rows|y|s|b1|pd202)\}', s):")
sub('    kit_files = {}\n', '    kit_files = {%s}\n' % ', '.join(f'{k!r}: Path({str(v)!r})' for k, v in files.items()))
sub('    for d in KITDIRS:', '    for d in ():')
sub('wrong = kit_files["f" if kit.lower() == "d" else "d"]', 'wrong = kit_files["everyday" if kit == "rows" else "rows"]')
sub('            trial_line = [l', '            [e] = cards.launches(folder, "cdda-reader", "off", [], [("ready", "whole", T.CDDA | T.NEW_X)])\n'
    '            trial_line = [l')
sub('C_wrong_reader=wrong.name.split("-")[3], C_wrong_reader_refusal=c.refusal)',
    'C_wrong_reader=T.identity(wrong.read_bytes())[0], C_wrong_reader_refusal=c.refusal, C_staged=c.staged,\n'
    '                       D_no_file_refusal=e.refusal, D_staged=e.staged)')
sub('    (OUT / "trial-route.jsonl")', '''    # Discs without a route: the everyday file at its path, and the shared file beside it.
        for i, r in enumerate([("T40902M", "V1.001", "J", 1035136, 0x8075a988), ("T2106M", "V1.001", "J", 5502328, 0xb71e6d11)]):
            exe = T.forged_executable(r[3], r[4], 90 + i)
            folder = work / f"fy{i}"; T.make_disc(folder, executable=exe); set_ip(folder, *r[:3])
            installs = [("0:/KUI/apps/games/retail-native-cdda.kui", kit_files["everyday"]), (READERS["rows"][0], kit_files["rows"])]
            env = {**T.ENV, "B2DIAG_READY": "1"}
            [a] = ocards.launches(folder, "cdda-reader", "off", installs, [("ready", "whole", T.CDDA | T.NEW_X)], env=env)
            res = dict(kit="none", product=r[0], version=r[1], region=r[2], bytes=r[3], refusal=a.refusal, prepared=a.prepared,
                       staged=a.staged and dict(build=a.staged["build"], crc32="%08X" % a.staged["crc32"], payload=a.staged["payload"]),
                       package=a.report and a.report.get("package"), trial_line=[l for l in a.log if "C-L trial" in l] or None)
            results.append(res); print(json.dumps(res))
    (OUT / "trial-route.jsonl")''')
sub('    results = []\n', '    results = []; READERS = {r["kit"]: r["reader"] for r in rows}\n')
# Incoming's program is longer than the test's ordinary record allows for: its pool starts above the program there.
c = (HOME / 'b2diag_route.c').read_text()
old = 'record.call.entry_begin=0x8c800000u;record.call.entry_bytes=0x400000u;'
assert c.count(old) == 1
c = c.replace(old, old + 'if(load+n>record.call.entry_begin){record.call.entry_begin=0x8cb00000u;record.call.entry_bytes=0x200000u;}')
sub('str(HERE / "b2diag_route.c")', 'str(OUT / "b2diag_route.c")')
Path(sys.argv[3]).mkdir(parents=True, exist_ok=True); (Path(sys.argv[3]).resolve() / 'b2diag_route.c').write_text(c)
sys.argv = [sys.argv[0], *sys.argv[1:4]]
exec(compile(s, str(HOME / 'trial_route.py'), 'exec'))
