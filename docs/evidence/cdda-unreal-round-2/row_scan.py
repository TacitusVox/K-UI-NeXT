# The stage's row choice (native_restart_bind, through tests/native_heap_restart/harness.c) for
# every .BIN of every corpus folder. A row's own checks run only once a row is chosen, so with the
# zeroed record here a chosen row stops with 0x957 (or reports selected); an unchosen one returns 0.
# usage: row_scan.py <harness.so> <corpus> [extra .BIN ...]
import ctypes, hashlib, pathlib, sys
lib = ctypes.CDLL(sys.argv[1])
U32 = ctypes.c_uint32
heap, e, window = (U32 * 18)(), (U32 * 20)(), (ctypes.c_uint16 * 6)()
files = [f for g in sorted(pathlib.Path(sys.argv[2]).iterdir()) for f in sorted(g.rglob('*'))
         if f.is_file() and f.suffix.upper() == '.BIN'] + [pathlib.Path(p) for p in sys.argv[3:]]
chosen = 0
for f in files:
    data = f.read_bytes()
    selected = U32()
    result = lib.harness_stage(len(data), hashlib.sha256(data).digest(), heap, 0, window, e,
                               0, 0, ctypes.byref(selected))
    if selected.value or result:
        chosen += 1
        print('row', f.parent.name if f.parent.name else '', f.name, len(data), hashlib.sha256(data).hexdigest()[:16],
              'stage result', hex(result))
print('files scanned', len(files), 'rows chosen', chosen)
