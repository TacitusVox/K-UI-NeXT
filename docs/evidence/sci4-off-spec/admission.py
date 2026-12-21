#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K-UI's own admission of a Virtual VMU Off Standard module, on the host.

usage: admission.py REPO GUI_COMMIT REFERENCE.kui MODULE.kui...

With Virtual VMU Off K-UI admits `retail-physical.kui` by two checks
(src/apps/games_retail.c): the package layout (`layout_codec`) and the
capability record (`kui_native_standard_module_find`, header-inline). Both
are taken verbatim from GUI_COMMIT: the function bodies are cut out of that
commit's games_retail.c and compiled with that commit's headers. Each MODULE
must pass both and give the REFERENCE's answers. Host only: no card and no
launch. The envelope (64 bytes, CRC32) is read by tools/runtime_package.py
of REPO, as tests/test_startup_fixes_admission.py does."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

repo = Path(sys.argv[1]).resolve()
sys.path.insert(0, str(repo / 'tools'))
from runtime_package import verify  # noqa: E402

HEADS = ('static uint32_t le32(', 'static bool layout_codec(')
HARNESS = r'''
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/runtime.h"
#include "kui/retail_loader_layout.h"
#include "kui/retail_image.h"
#include "kui/mdk2_cdda_map.h"
#include "kui/zso.h"
#include "kui/native_standard_route.h"
@INCLUDES@
@FUNCTIONS@
int main(int argc,char **argv) {
    if(argc!=3)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    static uint8_t file[0x200000];size_t n=fread(file,1,sizeof(file),f);fclose(f);
    if(n<=64u||n==sizeof(file))return 2;
    struct kui_runtime_image image={0};
    image.info.payload_bytes=(uint32_t)(n-64u);image.info.memory_bytes=(uint32_t)strtoul(argv[2],NULL,0);
    image.data=file+64;
    printf("layout %d\n",layout_codec(&image,false,false,KUI_ZSO_LZ4));
    printf("layout_ce %d\n",layout_codec(&image,true,false,KUI_ZSO_LZ4));
    printf("layout_zso %d\n",layout_codec(&image,false,true,KUI_ZSO_LZ4));
    printf("standard %d\n",(int)kui_native_standard_module_find(image.data,image.info.payload_bytes));
    printf("foreground %d\n",kui_native_foreground_descriptor_find(image.data,image.info.payload_bytes,NULL));
    printf("physical %d\n",kui_native_physical_descriptor_find(image.data,image.info.payload_bytes,NULL));
    return 0;
}
'''


def function(text, head):
    assert text.count('\n' + head) == 1, head + ' is not defined once'
    start = text.index('\n' + head) + 1
    return text[start:text.index('\n}\n', start) + 3]


def answers(program, path):
    info = verify(Path(path).read_bytes())
    ran = subprocess.run([str(program), str(path), str(info['memory_bytes'])],
                         check=True, capture_output=True, text=True).stdout
    return info, dict(line.split(' ', 1) for line in ran.strip().splitlines())


gui = sys.argv[2]
with tempfile.TemporaryDirectory(prefix='kui-admission-') as tmp:
    tree = Path(tmp) / 'gui'
    tree.mkdir()
    archive = subprocess.run(['git', '-C', str(repo), 'archive', gui, 'include', 'src/apps/games_retail.c'],
                             check=True, capture_output=True).stdout
    subprocess.run(['tar', '-x', '-C', str(tree)], input=archive, check=True)
    text = (tree / 'src/apps/games_retail.c').read_text()
    includes = [line for line in text.splitlines() if re.match(r'#include "kui/', line)]
    source = Path(tmp) / 'admission.c'
    source.write_text(HARNESS.replace('@INCLUDES@', '\n'.join(dict.fromkeys(includes)))
                      .replace('@FUNCTIONS@', '\n'.join(function(text, head) for head in HEADS)))
    program = Path(tmp) / 'admission'
    built = subprocess.run(['cc', '-std=gnu11', '-O1', '-Wall', '-Wno-unused-function', '-I', str(tree / 'include'),
                            '-I', str(repo / '.deps/fatfs/source'), str(source), '-o', str(program)],
                           capture_output=True, text=True)
    assert built.returncode == 0, built.stderr[-4000:]
    commit = subprocess.run(['git', '-C', str(repo), 'rev-parse', gui], check=True, capture_output=True, text=True).stdout.strip()
    reference_info, reference = answers(program, sys.argv[3])
    assert reference['layout'] == '1' and reference['standard'] == '1', reference
    print('K-UI source %s' % commit)
    print('  reference %s (build %s, CRC32 %s, payload %d): %s' % (
        sys.argv[3], reference_info['build'], reference_info['crc32'], reference_info['payload_bytes'],
        ' '.join('%s=%s' % item for item in sorted(reference.items()))))
    for name in sys.argv[4:]:
        info, got = answers(program, name)
        assert got['layout'] == '1' and got['standard'] == '1', (name, got)
        assert got == reference, (name, got, reference)
        print('  PASS %s (build %s, CRC32 %s, payload %d): layout and capability admit it; every answer as the reference'
              % (name, info['build'], info['crc32'], info['payload_bytes']))
