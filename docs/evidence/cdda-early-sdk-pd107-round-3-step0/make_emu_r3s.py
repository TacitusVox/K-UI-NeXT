#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Write emu_r3s.c: the round 3 spec's model (make_emu_r3.py) for step 0 of the round 3 build.

usage: python3 -I make_emu_r3s.py <make_emu_r3.py> <make_emu_pd107.py> <make_emu_sound.py> <emu.c> <out.c>

Three changes, no new option:
- EMU_FS's directory table holds 4096 names instead of 256 (Incoming's disc has 1,252 files, Seventh
  Cross's 2,772; with 256, a file past the 256th line reads as "not on the disc").
- EMU_SKIP takes up to 8 addresses instead of 4 (the file system's asynchronous read and its status call
  are skipped with fixed answers in the programs that use them). Only the first four counts are printed.
- EMU_ALLOCLOG keeps 65,536 entries instead of 64 (the deeper runs reach thousands).
And one opt-in option:
- EMU_FSFLAG=offset (hex): EMU_FS's handle record sets its open flag at +offset instead of +0x48 (the
  Puyo Puyo 4 pressings' file system keeps it at +0x4C; the bytes at +12 and the sectors at +16 are the
  same there).
With fewer than 257 names in the sizes file, at most four skips, at most 64 allocator entries and no
EMU_FSFLAG, the output is make_emu_r3.py's model's output.
"""
import importlib.util, sys

def load(name, path, argv):
    saved = sys.argv; sys.argv = argv
    spec = importlib.util.spec_from_file_location(name, path); m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m); sys.argv = saved; return m

r3 = load('make_emu_r3', sys.argv[1], [sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], '/dev/null'])
TABLE = [("static char fs_name[256][40];static uint32_t fs_bytes[256];", "static char fs_name[4096][40];static uint32_t fs_bytes[4096];"),
         ("while(fs_n<256&&fscanf(", "while(fs_n<4096&&fscanf("),
         ("static uint32_t skip_at[4],skip_r0[4];static unsigned skip_n;static uint64_t skip_hits[4];",
          "static uint32_t skip_at[8],skip_r0[8];static unsigned skip_n;static uint64_t skip_hits[8];"),
         ("while(*e&&skip_n<4){skip_at[skip_n]", "while(*e&&skip_n<8){skip_at[skip_n]"),
         ("static uint32_t fs_open,fs_read;", "static uint32_t fs_open,fs_read,fs_flag=0x48u;"),
         ("alog[64];", "alog[65536];"), ("if(alog_n<=64u)alog[", "if(alog_n<=65536u)alog["),
         ("if(alog_n<64u){alog[alog_n].kind", "if(alog_n<65536u){alog[alog_n].kind"), ("i<alog_n&&i<64u;", "i<alog_n&&i<65536u;"),
         ("ram[0x1848u]=1;", "ram[0x1800u+fs_flag]=1;"),
         ("    if(getenv(\"EMU_FS\")){", "    if(getenv(\"EMU_FSFLAG\"))fs_flag=(uint32_t)strtoul(getenv(\"EMU_FSFLAG\"),0,16)&0x7fu;\n    if(getenv(\"EMU_FS\")){")]

def main():
    src = open(sys.argv[4]).read()
    for old, new in r3.mes.PATCHES + r3.mep.EXTRA + r3.TOP:
        if src.count(old) != 1:
            sys.exit('patch anchor not found once: %r' % old[:70])
        src = src.replace(old, new)
    for old, new in TABLE:
        if src.count(old) != 1:
            sys.exit('table anchor not found once: %r' % old[:70])
        src = src.replace(old, new)
    open(sys.argv[5], 'w').write(src)

if __name__ == '__main__':
    main()
