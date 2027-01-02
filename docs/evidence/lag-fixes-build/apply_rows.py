#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The readers' own row code and table (include/kui/game_memory_fit.h) on the owner's programs: reader v8's switches for
three of them, reader ht's for Hydro Thunder. Each is found by its own disc header, whole size and CRC-32, every old
halfword is there, and only the listed ones change; with one byte of an old halfword wrong nothing is written.
usage: python3 -I apply_rows.py PROGRAMS OUT     PROGRAMS: ID-NAME/ folders with 1ST_READ.BIN and IP.BIN
OUT gets each changed program, for a run of the game's own routines; it is never kept."""
import glob
import os
import struct
import subprocess
import sys
import zlib

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../.."))
V8, HT = ["-DKUI_NATIVE_PAD_QUEUE=1", "-DKUI_NATIVE_QUICK_STEER=1"], ["-DKUI_NATIVE_SOUND_ROWS=1", "-DKUI_NATIVE_HYDRO_PICTURE=1"]
DISCS = {"587": (V8, {0x073F80: 0xC900, 0x074054: 0xC900, 0x0C530E: 0x73E0, 0x0C5348: 0x7320, 0x0C5394: 0xE720,
                 0x0C5396: 0xE740, 0x0C53CA: 0x4280}), "305": (V8, {0x07A060: 0xC900, 0x07A134: 0xC900, 0x0C290E: 0x73E0, 0x0C2948: 0x7320, 0x0C2994: 0xE720,
                 0x0C2996: 0xE740, 0x0C29CA: 0x4280}),
         "262": (V8, {0x03D760: 0xC900, 0x03D834: 0xC900}), "143": (HT, {0x1A649C: 0x0009})}
SOURCE = r'''
#include "kui/game_memory_fit.h"
#include <stdio.h>
#include <stdlib.h>
static uint8_t *load(const char *path,uint32_t *n) {
    FILE *f=fopen(path,"rb");if(!f)exit(3);fseek(f,0,SEEK_END);*n=(uint32_t)ftell(f);rewind(f);
    uint8_t *d=malloc(*n);if(!d || fread(d,1,*n,f)!=*n)exit(3);fclose(f);return d;
}
int main(int argc,char **argv) {       /* IP PROGRAM CRC OUT */
    (void)argc;uint32_t a,n;uint8_t *ip=load(argv[1],&a),*p=load(argv[2],&n);const uint32_t crc=(uint32_t)strtoul(argv[3],NULL,16);
    const struct kui_game_vga_profile *row=kui_game_memory_fit_candidate(ip,n,crc);
    if(!row)return 1;
    if(!kui_game_memory_fit_apply(row,p,n,crc))return 2;
    FILE *f=fopen(argv[4],"wb");if(!f || fwrite(p,1,n,f)!=n || fclose(f))return 3;
    return 0;
}
'''


def main():
    programs, out = sys.argv[1:]
    os.makedirs(out, exist_ok=True)
    for ident, (switches, new) in DISCS.items():
        [folder] = glob.glob(os.path.join(programs, ident + "-*"))
        ip, path = os.path.join(folder, "IP.BIN"), os.path.join(folder, "1ST_READ.BIN")
        code, binary = os.path.join(out, "apply.c"), os.path.join(out, "apply")
        with open(code, "w") as f:
            f.write(SOURCE)
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", os.path.join(ROOT, "include"), *switches, code, "-o", binary], check=True)
        with open(path, "rb") as f:
            data = f.read()
        crc, made = "%08x" % zlib.crc32(data), os.path.join(out, ident + ".bin")
        assert subprocess.run([binary, ip, path, crc, made]).returncode == 0, ident
        with open(made, "rb") as f:
            got = f.read()
        changed = {at: struct.unpack_from("<H", got, at)[0] for at in range(0, len(data) - 1, 2) if got[at:at + 2] != data[at:at + 2]}
        rows = {at: v for at, v in changed.items() if at in new}
        rest = sorted(set(changed) - set(new))
        assert len(got) == len(data) and rows == new, (ident, rows)
        assert not rest if ident != "143" else rest and 0x089126 <= rest[0] and rest[-1] <= 0x0891BE, (ident, rest)
        bad = bytearray(data)
        bad[min(new)] ^= 1
        broken = os.path.join(out, "broken.bin")
        with open(broken, "wb") as f:
            f.write(bad)
        assert subprocess.run([binary, ip, broken, crc, made + ".none"]).returncode == 2, ident
        print(f"{os.path.basename(folder)}: CRC-32 {crc.upper()}, {len(new)} new halfword(s) written"
              + (f", beside the {len(rest)} of reader sm's row that differ" if rest else ", nothing else changed") + "; one wrong old value: nothing written")


main()
