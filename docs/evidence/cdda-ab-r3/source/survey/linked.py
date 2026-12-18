# SPDX-License-Identifier: GPL-3.0-only
"""Usage: python3 linked.py ZIP BLANK A_BUILD_DIR B_BUILD_DIR EXP_BUILD_DIR"""
import sys
from pathlib import Path
from zipfile import ZipFile
import subprocess

def symbols(path):
    table = subprocess.check_output(['readelf', '-Ws', str(path)], text=True)
    return {row.split()[-1] for row in table.splitlines() if len(row.split()) >= 8}

archive, blank, a, b, exp = map(Path, sys.argv[1:])
with ZipFile(archive) as z:
    assert z.read('Desktop/Optional/STREAM.TXT') == blank.read_bytes()
    assert all(not item.lower().startswith('kui/survey/') for item in z.namelist())
    print('PASS optional blank matches tested file, no KUI/SURVEY in installation tree.')
    for label, tag, build in [('a', b'1523735084fd', a), ('b', b'65376f42d237', b), ('exp', b'1ad3ccc4bb61', exp)]:
        module = z.read(f'KUI/apps/games/retail-native-cdda-{label}3.kui')
        assert module == (build / 'retail-toy-test-105.kui').read_bytes()
        assert module[40:52] == tag
        stage, worker = [(build / n).read_bytes() for n in ('stage.bin', 'native-worker.bin')]
        assert module.count(stage) == module.count(worker) == 1
        assert tag in stage and b'SURVEY ON / REPORT SAVES TO SLOT' in stage
        assert {'__kui_toy_survey_stage', '__kui_stage_leftover_clear', '_kui_toy_survey_claim_find',
                '_kui_toy_survey_launch_sector', '_kui_toy_survey_seed_build'} <= symbols(build/'stage.elf')
        assert b'K-UI TOY COMMANDER REPORT\nTEST ' in worker and b'\nEND REPORT\n' in worker
        assert b'REPORT SAVED TO SD' in worker and b'REPORT NOT SAVED / FILM EVERY PAGE' in worker
        assert {'_held_report_gesture','_report'} <= symbols(build/'native-worker.elf')
        print('PASS', label, tag.decode(), 'matches local module, includes linked stage and worker; survey symbols and report markers present.')
