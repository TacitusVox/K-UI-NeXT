# SPDX-License-Identifier: GPL-3.0-only
"""Every row of K-UI's table of named readers through the actual Games launcher: ../cdda-sg2-round-1/trial/trial_route.py
with the changes below, applied to its text at run time (as the build folders' trial_routes.py, but one run for all rows).
Per row: A the right file with the row's own pins (the authored program stops at the SHA-256), B the same with the
authored program's pins (the reader must be staged), C wrong files at the path (the everyday reader, and the files that
look most alike), D no file at the path. Then three discs without a row: the everyday file at its own path, with and
without the other files beside it.
usage: python3 -I all_trial_routes.py EVIDENCE TREE MAKELOG OUT PART PARTS"""
import sys
from pathlib import Path
E = Path(sys.argv[1]).resolve(); PART, PARTS = int(sys.argv[5]), int(sys.argv[6])
HOME = E / 'cdda-sg2-round-1/trial'
s = (HOME / 'trial_route.py').read_text()


def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)


F = E / 'cdda-run-fix'
one = lambda folder, name: next((E / folder).glob(f'retail-native-cdda-{name}-*.kui'))
files = {k: one('cdda-run-fix', k) for k in 'cfghijlsv'}
files |= {'m': one('cdda-nine-mb-build', 'm'), 'rows': one('cdda-rows-build', 'rows'), 'sm': one('cdda-sound-memory-build', 'sm'),
          'w': one('cdda-hidden-start-build', 'w'), 't': one('cdda-shutokou-trial-build', 't'), 'r': one('cdda-rogue-spear-build', 'r'),
          'vr': one('cdda-v-rally-build', 'vr'), 'b1': one('cdda-b1-build', 'b1'), 'pd202': one('cdda-cleopatra-build', 'pd202'),
          'y': one('cdda-yamazaki-build', 'y'), 'everyday': F / 'retail-native-cdda-1897440c59f4.kui',
          'oldm': one('cdda-all-tests-19dec', 'm'), 'oldd': one('cdda-cl-batch1-port', 'd')}
alike = {'m': ['oldm', 'rows'], 'rows': ['m'], 'r': ['b1', 'vr', 'oldd'], 'vr': ['b1', 'r'], 'b1': ['vr'], 'sm': ['i'], 'i': ['sm'], 'w': ['t'], 't': ['w']}
files = {k: str(v) for k, v in files.items()}
sub('HERE = Path(__file__).resolve().parent', f'HERE = Path({str(HOME)!r})')
sub(r"r'trial_(\w)=\{", r"r'trial_(\w+)=\{")
sub(r"\},&trial_(\w)\}', s):", r"\},&trial_(\w+)\}', s):")
if 'short_start' not in s:
    sub('"-Wl,--wrap=kui_native_direct_start_candidate",', '"-Wl,--wrap=kui_native_direct_start_candidate", "-Wl,--wrap=kui_native_short_start_candidate",')
sub('    rows = trial_rows()\n', f'    rows = trial_rows(); print("rows in the table", len(rows)); rows = rows[{PART}::{PARTS}]\n')
sub('    kit_files = {}\n', f'    kit_files = {{k: Path(v) for k, v in {files!r}.items()}}; alike = {alike!r}\n')
sub('    for d in KITDIRS:', '    for d in ():')
sub('            wrong = kit_files["f" if kit.lower() == "d" else "d"]\n', '            wrongs = []\n'
    '            for w in ["everyday"] + alike.get(kit, []):\n'
    '                [c] = cards.launches(folder, "cdda-reader", "off", [(path, kit_files[w])], [("ready", "whole", T.CDDA | T.NEW_X)])\n'
    '                wrongs.append(dict(file=w, refusal=c.refusal, staged=c.staged))\n'
    '            [e] = cards.launches(folder, "cdda-reader", "off", [("0:/KUI/apps/games/retail-native-cdda.kui", kit_files["everyday"])],'
    ' [("ready", "whole", T.CDDA | T.NEW_X)])\n')
sub('            [c] = cards.launches(folder, "cdda-reader", "off", [(path, wrong)], [("ready", "whole", T.CDDA | T.NEW_X)])\n', '')
RUNS = {m[0]: m[1:] for m in __import__('re').findall(r'\{&trial_(\w+),\{"(\w+)",(\d+)u,0x([0-9a-f]+)u\}\}', (Path(sys.argv[2]) / 'src/apps/games_cdda_trials.inc').read_text())}
sub('            pins = dict(build=bid == build_id, payload=mbytes == payload, crc=mcrc == crc)\n',
    '            pins = "own build" if (bid, mbytes, mcrc) == (build_id, payload, crc) else "runs build" if RUNS.get(kit) == (bid, str(mbytes), f"{mcrc:08x}") else "NOT IN THE TABLE"\n')
sub('C_wrong_reader=wrong.name.split("-")[3], C_wrong_reader_refusal=c.refusal)',
    'C_wrong=wrongs, D_no_file_refusal=e.refusal, D_staged=e.staged,\n'
    '                       route_line=[l for l in b.log if l.startswith("CD music: this program takes")])')
sub('    (OUT / "trial-route.jsonl")', f"""        if {PART} == 0:
            for i, r in enumerate([("T40902M", "V1.001", "J", 1035136, 0x8075a988), ("T2106M", "V1.001", "J", 5502328, 0xb71e6d11), ("T17713D 50", "V1.003", "E", 1500000, 0x12345678)]):
                exe = T.forged_executable(r[3], r[4], 90 + i)
                folder = work / f"fy{{i}}"; T.make_disc(folder, executable=exe); set_ip(folder, *r[:3])
                beside = [(q["reader"][0], kit_files[q["kit"]]) for q in {{q["kit"]: q for q in trial_rows()}}.values()]
                for more in ([], beside):
                    [a] = ocards.launches(folder, "cdda-reader", "off", [("0:/KUI/apps/games/retail-native-cdda.kui", kit_files["everyday"])] + more, [("ready", "whole", T.CDDA | T.NEW_X)], env={{**T.ENV, "B2DIAG_READY": "1"}})
                    res = dict(kit="none", product=r[0], version=r[1], region=r[2], bytes=r[3], files_beside=len(more), refusal=a.refusal, prepared=a.prepared, build=a.staged and a.staged["build"], trial_line=[l for l in a.log if "C-L trial" in l])
                    results.append(res); print(json.dumps(res))
    (OUT / "trial-route.jsonl")""")
c = (HOME / 'b2diag_route.c').read_text()
old = 'record.call.entry_begin=begin;record.call.entry_bytes=0x400000u;'
assert c.count(old) == 1
c = c.replace(old, 'record.call.entry_begin=begin;record.call.entry_bytes=begin>0x8ca00000u?0x200000u:0x400000u;')
sub('str(HERE / "b2diag_route.c")', 'str(OUT / "b2diag_route.c")')
out = Path(sys.argv[4]).resolve(); out.mkdir(parents=True, exist_ok=True); (out / 'b2diag_route.c').write_text(c)
sys.argv = [sys.argv[0], sys.argv[2], sys.argv[3], str(out)]
exec(compile(s, str(HOME / 'trial_route.py'), 'exec'))
