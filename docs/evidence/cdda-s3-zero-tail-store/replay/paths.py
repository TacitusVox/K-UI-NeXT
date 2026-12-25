# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import os, sys, json, hashlib
ev=Path(sys.argv[1]).resolve()/'docs/evidence'
md={g['id']:g for g in json.loads((ev/'cd-audio-corpus-2026-11-20/games.json').read_text())}
root=Path(os.environ['B2_CORPUS']).resolve()
games={g['slug']:g for g in json.loads((root/'library.json').read_text())['games'] if g['status']=='bundled'}
assert len(md)==426 and md.keys()==games.keys()
reader=ev/'cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui'
assert hashlib.sha256(reader.read_bytes()).hexdigest()=='74aeedcafe33e88598fbf294e4dd2081b4194f4d17e3ae1764236f8f4a15f369'
for i,g in sorted(games.items()):
    path=root/'games'/i/g['boot_path']
    assert root in path.resolve().parents and path.stat().st_size==md[i]['program_bytes']
    assert hashlib.sha256(path.read_bytes()).hexdigest()==md[i]['program_sha256']
    print(i,path,sep='\t')
