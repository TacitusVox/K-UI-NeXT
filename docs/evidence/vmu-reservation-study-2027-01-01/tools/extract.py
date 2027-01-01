# SPDX-License-Identifier: GPL-3.0-only
# Extract boot program + IP.BIN + startup-info.json from the private startup bundles
# into scratch (never into the repository). Usage: extract.py OUTDIR ZIP...
import sys, zipfile, io, os, json, hashlib
out = sys.argv[1]
rows = []
for zp in sys.argv[2:]:
    z = zipfile.ZipFile(zp)
    tag = os.path.basename(zp).rsplit('.', 1)[0]
    for name in z.namelist():
        if not (name.startswith('games/') and name.endswith('.zip')):
            continue
        slug = os.path.basename(name)[:-4]
        try:
            inner = zipfile.ZipFile(io.BytesIO(z.read(name)))
        except Exception as e:
            rows.append({'bundle': tag, 'slug': slug, 'error': str(e)}); continue
        info = {}
        names = inner.namelist()
        for n in names:
            if n.endswith('startup-info.json'):
                try: info = json.loads(inner.read(n))
                except Exception: info = {}
        d = os.path.join(out, tag + '__' + slug)
        os.makedirs(d, exist_ok=True)
        boot = info.get('boot_path') or info.get('boot_filename')
        kept = []
        for n in names:
            base = os.path.basename(n)
            if n == boot or base.upper() in ('IP.BIN', '1ST_READ.BIN', '0WINCEOS.BIN') or base.upper().endswith('.BIN') and n == boot:
                data = inner.read(n)
                safe = n.replace('/', '__')
                with open(os.path.join(d, safe), 'wb') as f: f.write(data)
                kept.append({'name': n, 'bytes': len(data), 'sha256': hashlib.sha256(data).hexdigest()})
        meta = {k: info.get(k) for k in ('title', 'product', 'version', 'region', 'windows_ce', 'boot_path', 'boot_filename')}
        meta.update({'bundle': tag, 'slug': slug, 'files': kept, 'members': [ (i.filename, i.file_size) for i in inner.infolist() ]})
        with open(os.path.join(d, 'meta.json'), 'w') as f: json.dump(meta, f)
        rows.append(meta)
json.dump(rows, open(os.path.join(out, 'index.json'), 'w'))
print(len(rows), 'games;', sum(1 for r in rows if r.get('windows_ce')), 'windows_ce;', sum(1 for r in rows if 'error' in r), 'errors')
