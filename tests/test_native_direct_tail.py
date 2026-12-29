#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-large-programs-study.md 6.2: the programs whose last six bytes
lie past the start of their pool (include/kui/native_direct_tail.h), without
and with KUI_NATIVE_LARGE_FIT.

usage: test_native_direct_tail.py [PROGRAM ...]
Without programs: which sizes have a row in each build, and that the stage's
six-byte check (kui_native_direct_tail_suffix) takes the authored tail and no
other. With programs (the owner's files, read in place and never committed):
the whole file's and the prefix's SHA-256, the six bytes, the heap start-up
routine's literal, the start-up call that loads it, and that one changed byte
in the tail or another length is refused."""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")
SOURCE = r"""
#include "kui/native_direct_tail.h"
#include "kui/hash.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#define BASE UINT32_C(0x8c010000)
static uint32_t word(const uint8_t *p) {return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24;}
static uint16_t half(const uint8_t *p) {return (uint16_t)(p[0]|p[1]<<8);}
static void digest(const uint8_t *p,size_t n,uint8_t out[32]) {
    struct kui_sha256 sha;kui_sha256_init(&sha);kui_sha256_update(&sha,p,n);kui_sha256_digest(&sha,out);
}
/* The sizes with a row: the first three always, the last two with the switch. */
static const struct {uint32_t bytes;bool large;const char *name;} study[]={
    {4932582u,false,"Expendable (J)"},{4936198u,false,"Millennium Soldier (E)"},{4936230u,false,"Expendable (U)"},
    {11448614u,true,"Incoming (E)"},{11454022u,true,"Incoming (U)"}};
int main(int argc,char **argv) {
    unsigned rows=0u;
    for(unsigned i=0;i<sizeof(study)/sizeof(study[0]);i++) {
        const struct kui_native_direct_tail *row=kui_native_direct_tail_size(study[i].bytes);
        assert((row!=NULL)==(!study[i].large || LARGE));
        assert(!kui_native_direct_tail_size(study[i].bytes-6u) && !kui_native_direct_tail_size(study[i].bytes+2u));
        if(!row)continue;
        ++rows;assert(row->bytes==study[i].bytes && row->load+12u<BASE+row->bytes);
        /* The authored tail: rts, then its delay slot and two no-ops. */
        uint8_t *x=calloc(1u,row->bytes);assert(x);
        const uint16_t tail[4]={0x000b,0x60f3,0x0009,0x0009};
        for(unsigned k=0;k<4u;k++) {
            x[row->bytes-8u+2u*k]=(uint8_t)tail[k];x[row->bytes-7u+2u*k]=(uint8_t)(tail[k]>>8);
        }
        assert(kui_native_direct_tail_suffix(row,x,row->bytes-6u));
        assert(!kui_native_direct_tail_suffix(row,x,row->bytes) && !kui_native_direct_tail_suffix(row,x,row->bytes-4u));
        for(unsigned k=0;k<8u;k++) {
            x[row->bytes-8u+k]^=1u;assert(!kui_native_direct_tail_suffix(row,x,row->bytes-6u));x[row->bytes-8u+k]^=1u;
        }
        uint8_t none[32]={0};
        assert(!kui_native_direct_tail_image(row->bytes,none) && kui_native_direct_tail_image(row->bytes,row->whole)==row);
        free(x);
    }
    printf("%u rows\n",rows);
    for(int a=1;a<argc;a++) {
        FILE *f=fopen(argv[a],"rb");assert(f);
        fseek(f,0,SEEK_END);const size_t n=(size_t)ftell(f);rewind(f);
        uint8_t *x=malloc(n),sha[32];assert(x && fread(x,1,n,f)==n);fclose(f);
        const struct kui_native_direct_tail *row=kui_native_direct_tail_size(n);
        if(!row) {printf("  %zu bytes: no row\n",n);free(x);continue;}
        digest(x,n,sha);assert(!memcmp(sha,row->whole,32u));
        digest(x,n-6u,sha);assert(!memcmp(sha,row->prefix,32u));
        assert(kui_native_direct_tail_suffix(row,x,n-6u));
        x[n-3u]^=1u;assert(!kui_native_direct_tail_suffix(row,x,n-6u));x[n-3u]^=1u;
        /* The literal names the routine; a PC-relative load in the sixteen
         * bytes from the call's first instruction reads it. */
        assert(word(x+(row->slot-BASE))==row->initializer);
        bool loaded=false;
        for(uint32_t at=row->load;at<row->load+16u;at+=2u) {
            const uint16_t op=half(x+(at-BASE));
            loaded=loaded || ((op>>12)==13u && (at&~3u)+4u+4u*(op&255u)==row->slot);
        }
        assert(loaded && (half(x+(row->load+12u-BASE))&0xf0ffu)==0x400bu);
        printf("  %zu bytes: both hashes, the six bytes, the literal at %08X and the call at %08X\n",n,
            (unsigned)row->slot,(unsigned)(row->load+12u));
        free(x);
    }
    return 0;
}
"""


def main():
    with tempfile.TemporaryDirectory() as tmp:
        source = os.path.join(tmp, "direct_tail.c")
        with open(source, "w") as f:
            f.write(SOURCE)
        for large in (0, 1):
            binary = os.path.join(tmp, "direct-tail")
            subprocess.run([CC, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror",
                            "-DKUI_NATIVE_EXIT_RULE_FORMS=1", "-DKUI_NATIVE_EXIT_RULES=1",
                            "-DLARGE=%d" % large] + (["-DKUI_NATIVE_LARGE_FIT=1"] if large else []) +
                           ["-I", os.path.join(ROOT, "include"), source, os.path.join(ROOT, "src/core/hash.c"),
                            os.path.join(ROOT, "src/core/data.c"), "-o", binary], check=True)
            print("KUI_NATIVE_LARGE_FIT=%d:" % large, end=" ", flush=True)
            if subprocess.run([binary] + sys.argv[1:]).returncode:
                sys.exit("FAIL: test_native_direct_tail")
    print("test_native_direct_tail: ok" + ("" if sys.argv[1:] else " (synthetic only)"))


if __name__ == "__main__":
    main()
