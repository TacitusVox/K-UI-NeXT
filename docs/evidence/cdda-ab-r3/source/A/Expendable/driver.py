# SPDX-License-Identifier: GPL-3.0-only
"""Usage: python3 -B driver.py CHECKOUT US_MANATEE.DRV EU_MANATEE.DRV. Uses Unicorn and Capstone. No materialized sound data."""
from pathlib import Path
import os,sys,hashlib,subprocess,tempfile,json
assert __debug__
root=Path(sys.argv[1]).resolve()
files=[Path(x).resolve() for x in sys.argv[2:]]
assert len(files)==2 and all(x.is_file() for x in files)
digest="906e3b8a1336be01c2ea0affeda9124b9637bd0d83af25084102beccfe2a10e4"
for p in files:
    assert hashlib.sha256(p.read_bytes()).hexdigest()==digest
    assert p.read_bytes()[:8]==b'SDRV\x01\x01\x3b\0'
    assert int.from_bytes(p.read_bytes()[8:12],"little")==p.stat().st_size
stub="""
#include <stdint.h>
#include <stdlib.h>
uint32_t kui_vmu_native_passive_image_word(void) { return IMAGE_WORD; }
uint32_t kui_toy_cdda_output_test_game_read(uint32_t a, unsigned n) {
    (void)a; (void)n; abort();
}
void kui_toy_cdda_output_test_game_write(uint32_t a, uint32_t v, unsigned n) {
    (void)a; (void)v; (void)n; abort();
}
"""
# The disc-supplied driver is identical, but the player receives a different
# word from the direct-executable digest for each edition.
for name,file,pin in zip(('424','742'), files, ('0x4cd19167u','0xc384a55du')):
    print('Driver model',name,'image word',pin)
    with tempfile.TemporaryDirectory() as directory:
        work=Path(directory).resolve()
        macros='OUTPUT VOLUME ADPCM SPARE AUDIO64 RETURN LEND RESERVE OUTPUT_HOST_TEST'.split()
        flags=['cc','-DIMAGE_WORD='+pin,'-std=c11','-O1','-g','-Wall','-Wextra','-Werror','-Wpedantic',
                 '-fno-pie','-no-pie','-fsanitize=address,undefined','-fno-sanitize-recover=all',
                 '-Iinclude','-Isrc/loader']
        subprocess.run(flags + ['-DKUI_TOY_CDDA_'+name+'=1' for name in macros] +
                       ['tests/test_toy_cdda_output_drivers.c','src/loader/toy_cdda_output.c',
                        '-x','c','-','-o',work/'output'], cwd=root, input=stub.encode(),check=True)
        (work/digest).symlink_to(file)
        inventory=work/'drivers.json'
        inventory.write_text(json.dumps([dict(sha256=digest,family="MANATEE",image_offset=32)]))
        subprocess.run([sys.executable,'-B',root/'tests/test_toy_cdda_output_drivers.py',work/'output',inventory,work],
                        env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
