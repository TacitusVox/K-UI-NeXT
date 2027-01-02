#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The settings that K-UI offers for a disc nobody has chosen settings for, from its own inspection of a card image.

usage: inspect_defaults.py TREE      (TREE has .deps; nothing of a game is used: the discs are authored, with these
                                      product numbers, versions and program sizes, and a program of zeros)
Prints, for each disc, Background loading and CD music as K-UI's kui_games_inspect() answers them on a card in the SCI slot."""
import shlex
import subprocess
import sys
import tempfile
from pathlib import Path

TREE = Path(sys.argv[1]).resolve()
sys.path[:0] = [str(TREE / 'tests'), str(TREE / 'tools')]
import os  # noqa: E402
os.chdir(TREE)
import test_games_native_cdda_route as T  # noqa: E402

DISCS = [('Mr. Driller (Japan)', 'T1402M', 'V1.002', 'J', 936608, (0, 0)),
         ('Mr. Driller (US)', 'T1402N', 'V1.001', 'U', 939488, (1, 1)),
         ('NFL Blitz 2000 (US)', 'T-9703N', 'V2.000', 'U', 2510532, (1, 0)),
         ('Mr. Driller (Japan), another version', 'T1402M', 'V1.003', 'J', 936608, (1, 0))]
MAIN = r'''
#define main games_image_main
#include "tests/games_image.c"
#undef main
static void copy(const char *from,const char *to) {
    static uint8_t data[1u<<20];FILE *in=fopen(from,"rb");assert(in);FIL out;UINT n;
    assert(f_open(&out,to,FA_WRITE|FA_CREATE_ALWAYS)==FR_OK);
    for(size_t got;(got=fread(data,1,sizeof(data),in));)assert(f_write(&out,data,(UINT)got,&n)==FR_OK && n==got);
    assert(!ferror(in) && !fclose(in) && f_close(&out)==FR_OK);
}
int main(int argc,char **argv) {
    assert(argc>3);(void)games_image_main;
    struct stat st;assert(!lstat(argv[1],&st));test.image=fopen(argv[1],"r+b");assert(test.image);
    test.blocks=(uint64_t)st.st_size/512;test.fault="inspect-zso-sci"; /* kui_storage_active() then says the SCI slot */
    kui_media_set(&media);assert(kui_mount(&fs,log_line));
    assert(f_mkdir("0:/Games")==FR_OK && f_mkdir("0:/Games/Disc")==FR_OK && f_mkdir("0:/KUI")==FR_OK &&
        f_mkdir("0:/KUI/apps")==FR_OK && f_mkdir("0:/KUI/apps/games")==FR_OK);
    for(int i=3;i<argc;++i) {
        char from[1024],to[128];snprintf(from,sizeof(from),"%s/%s",argv[2],argv[i]);
        snprintf(to,sizeof(to),"0:/Games/Disc/%s",argv[i]);copy(from,to);
    }
    write_file("0:/KUI/apps/games/retail-native-cdda.kui","x",1);
    assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);
    struct kui_games_detail d;assert(kui_games_inspect("/Games/Disc/disc.gdi",&d,log_line,cancel) && d.valid);
    printf("RESULT %s %lu %u %u\n",d.product,(unsigned long)d.boot_bytes,(unsigned)d.background_default,(unsigned)d.cdda_default);
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix='kui-inspect-') as folder:
        work = Path(folder)
        (work / 'main.c').write_text(MAIN)
        plan = subprocess.run(['make', '-n', '-B', 'build/games-image'], capture_output=True, text=True, check=True).stdout
        [line] = [shlex.split(x) for x in plan.splitlines() if 'tests/games_image.c' in x and ' -o ' in x]
        line[line.index('tests/games_image.c')] = str(work / 'main.c')
        line[line.index('-o') + 1] = str(work / 'inspect')
        subprocess.run([c for c in line if c != '-Werror'] + ['-I.', '-w'], check=True)
        for name, product, version, region, size, want in DISCS:
            disc, card = work / product, T.large_card(work, 'fat32', 300)
            T.make_disc(disc, executable=bytes(size), pressing=(product, version, region))
            out = subprocess.run([work / 'inspect', card, disc, *sorted(f.name for f in disc.iterdir())], capture_output=True, text=True,
                                 env=dict(os.environ, ASAN_OPTIONS='detect_leaks=0'))
            assert out.returncode == 0, out.stderr[-2000:]
            [answer] = [x.split()[1:] for x in out.stdout.splitlines() if x.startswith('RESULT ')]
            got = tuple(int(x) for x in answer[-2:])
            assert answer[0] == product and int(answer[1]) == size and got == want, (name, answer, want)
            print(f"{name}, {product} {version}: Background loading {'On' if got[0] else 'Off'}, CD music {'On' if got[1] else 'Off'}")
            for f in disc.iterdir():
                f.unlink()
            disc.rmdir()
    print('PASS')


if __name__ == '__main__':
    main()
