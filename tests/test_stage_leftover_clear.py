#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Execute the linked leftover-clear leaf and check the stage's arithmetic.

docs/cdda-leftover-memory-clear.md. A small native C interpreter executes
every instruction of the linked leaf from the built stage over a model of
main RAM, for an empty range, one block, a few blocks and Kanon's whole
range: every word in the range becomes zero, the words just outside it and
every register but R2, R4 and T keep their values, and nothing outside the
closed instruction subset runs. Caches and bus timing are not modelled.

The C side's arithmetic (include/kui/stage_leftover_clear.h) is compiled on
the host and run for programs of 1, 31, 32 and 33 bytes and the maximum:
the head bytes reach the first 32-byte boundary, the chunks cover the rest
exactly once and each is at most 256 KiB.

usage: test_stage_leftover_clear.py STAGE_ELF [--cc CC]"""
import argparse
import ctypes
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from check_vmu_native_worker_gateway import read_elf

SYMBOL = '_kui_stage_leftover_clear'
MARKER = '__kui_stage_leftover_clear'
# mov #0,r2; cmp/hs r5,r4; bt done; eight mov.l r2 stores at r4+0..28;
# add #32,r4; cmp/hs r5,r4; bf loop; rts; nop.
BODY = (0xe200, 0x3452, 0x890a, 0x2422, 0x1421, 0x1422, 0x1423, 0x1424,
        0x1425, 0x1426, 0x1427, 0x7420, 0x3452, 0x8bf4, 0x000b, 0x0009)


def require(condition, message):
    if not condition:
        raise AssertionError(message)


NATIVE = r'''
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
struct result { uint32_t error, steps, stores, first, last, cleared, outside_ok, preserved; };
struct cpu { uint32_t r[16], pr, sr, gbr, vbr, mach, macl, fpul, fpscr, fr[32]; };
static uint16_t u16(const uint8_t *p) { return p[0] | ((uint16_t)p[1] << 8); }
int execute(const uint8_t *code, uint32_t size, uint32_t base, uint32_t begin, uint32_t end,
            struct result *out) {
    enum { RAM_BYTES=0x1000000 };
    uint8_t *ram=malloc(RAM_BYTES);
    if(!ram)return -1;
    memset(out,0,sizeof(*out));memset(ram,0xa5,RAM_BYTES);
    struct cpu c;uint32_t *all=(uint32_t *)&c;
    for(unsigned i=0;i<sizeof(c)/4u;++i)all[i]=0x81234567u+i*0x1020304u;
    c.r[4]=begin;c.r[5]=end;c.pr=0xac00a5a0u;c.sr=0x500080f0u;
    struct cpu before=c;uint32_t pc=base;
    for(unsigned limit=0;limit<0x1000100u;++limit) {
        if(pc==c.pr)break;
        if(pc<base || pc+2u>base+size) {out->error=1;break;}
        uint16_t op=u16(code+pc-base);uint32_t next=pc+2u;++out->steps;
        if(op==0xe200u)c.r[2]=0;
        else if(op==0x2422u || (op>=0x1421u && op<=0x1427u)) {
            uint32_t a=c.r[4]+(op==0x2422u?0u:(op&15u)*4u);
            if(a<0xac000000u || a>=0xad000000u || (a&3u) || a<begin || a>=end) {out->error=3;break;}
            if(!out->stores)out->first=a;
            out->last=a;++out->stores;memcpy(ram+(a-0xac000000u),&c.r[2],4u);
        } else if(op==0x7420u)c.r[4]+=32u;
        else if(op==0x3452u)c.sr=(c.sr&~1u)|(c.r[4]>=c.r[5]);
        else if((op&0xff00u)==0x8b00u) {if(!(c.sr&1u))next=pc+4u+(int8_t)(op&255u)*2;}
        else if((op&0xff00u)==0x8900u) {if(c.sr&1u)next=pc+4u+(int8_t)(op&255u)*2;}
        else if(op==0x000bu) {
            if(pc+4u>base+size || u16(code+pc+2u-base)!=0x0009u) {out->error=4;break;}
            ++out->steps;next=c.pr;
        } else {out->error=5;break;}
        pc=next;
    }
    if(pc!=c.pr && !out->error)out->error=6;
    out->cleared=out->outside_ok=1;
    for(uint32_t a=begin;a<end;++a)if(ram[a-0xac000000u])out->cleared=0;
    for(uint32_t i=0;i<RAM_BYTES;++i) {
        uint32_t a=0xac000000u+i;
        if((a<begin || a>=end) && ram[i]!=0xa5)out->outside_ok=0;
    }
    c.r[2]=before.r[2];c.r[4]=before.r[4];
    out->preserved=!memcmp(c.r,before.r,sizeof(c.r)) && c.pr==before.pr &&
        (c.sr&~1u)==(before.sr&~1u) &&
        !memcmp(&c.gbr,&before.gbr,sizeof(c)-((uint8_t *)&c.gbr-(uint8_t *)&c));
    free(ram);return 0;
}
'''

ARITHMETIC = r'''
#include <stdio.h>
#include "kui/stage_leftover_clear.h"
int main(void) {
    const uint32_t sizes[]={1u,31u,32u,33u,838372u,0xc00000u};
    const uint32_t exec=0x8c010000u,end=0x8ce00000u;
    for(unsigned i=0;i<sizeof(sizes)/sizeof(*sizes);i++) {
        uint32_t begin=exec+sizes[i],body=kui_stage_leftover_body(begin);
        if(body<begin || body-begin>31u || (body&31u) || (body>begin && (begin&31u)==0))return 1;
        uint32_t at=body,chunks=0;
        while(at<end) {
            uint32_t stop=kui_stage_leftover_chunk_end(at,end);
            if(stop<=at || stop>end || stop-at>KUI_STAGE_LEFTOVER_CHUNK || (stop&31u))return 2;
            at=stop;++chunks;
        }
        if(at!=end || kui_stage_leftover_p2(begin)!=(begin&0x1fffffffu)+0xa0000000u)return 3;
        printf("%u %u %u\n",sizes[i],body-begin,chunks);
    }
    return 0;
}
'''


class Result(ctypes.Structure):
    _fields_ = [(n, ctypes.c_uint32) for n in
                ('error', 'steps', 'stores', 'first', 'last', 'cleared', 'outside_ok', 'preserved')]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('elf', type=Path)
    parser.add_argument('--cc', default='cc')
    args = parser.parse_args()
    image = read_elf(args.elf)
    require(SYMBOL in image[4], 'missing ' + SYMBOL)
    require(image[4].get(MARKER, (0,))[0] == 1, 'missing ' + MARKER)
    address = image[4][SYMBOL][0]
    require(0x8ce00000 <= address < 0x8cf00000, 'the leaf is not in the stage')
    segment = [p for p in image[2] if p[0] == 1 and p[2] <= address and address + 32 <= p[2] + p[4]]
    require(len(segment) == 1, 'the leaf is not in one loaded segment')
    p = segment[0]
    blob = image[0][p[1] + address - p[2]:p[1] + address - p[2] + 32]
    require(struct.unpack('<16H', blob) == BODY, 'the leaf body differs from the reviewed one')
    with tempfile.TemporaryDirectory(prefix='kui-leftover-') as tmp:
        library = Path(tmp) / 'model.so'
        built = subprocess.run([args.cc, '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror', '-shared',
                                '-fPIC', '-x', 'c', '-', '-o', str(library)],
                               input=NATIVE, text=True, capture_output=True)
        require(built.returncode == 0, built.stderr)
        model = ctypes.CDLL(str(library)).execute
        model.argtypes = [ctypes.POINTER(ctypes.c_uint8), ctypes.c_uint32, ctypes.c_uint32,
                          ctypes.c_uint32, ctypes.c_uint32, ctypes.POINTER(Result)]
        code = (ctypes.c_uint8 * 32).from_buffer_copy(blob)
        cases = [(0xac0dcb00, 0xac0dcb00), (0xac0dcb00, 0xac0dcb20), (0xac0dcb00, 0xac0dcc00),
                 (0xac0dcb00, 0xace00000)]
        for begin, end in cases:
            r = Result()
            require(model(code, 32, address, begin, end, ctypes.byref(r)) == 0, 'executor failed')
            words = (end - begin) // 4
            require(not r.error and r.cleared and r.outside_ok and r.preserved,
                    'leaf %08X-%08X: %r' % (begin, end, {n: getattr(r, n) for n, _ in Result._fields_}))
            require(r.stores == words and (not words or (r.first == begin and r.last == end - 4)),
                    'leaf %08X-%08X did not store every word once' % (begin, end))
            require(r.steps == (5 if not words else 3 + 11 * (words // 8) + 2),
                    'leaf %08X-%08X instruction count %d' % (begin, end, r.steps))
            print('PASS leaf %08X-%08X: %d stores, %d instructions' % (begin, end, r.stores, r.steps))
        program = Path(tmp) / 'arithmetic'
        built = subprocess.run([args.cc, '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror',
                                '-I', str(ROOT / 'include'), '-x', 'c', '-', '-o', str(program)],
                               input=ARITHMETIC, text=True, capture_output=True)
        require(built.returncode == 0, built.stderr)
        ran = subprocess.run([str(program)], text=True, capture_output=True)
        require(ran.returncode == 0, 'arithmetic check failed: %d' % ran.returncode)
        for line in ran.stdout.split('\n')[:-1]:
            size, head, chunks = line.split()
            print('PASS arithmetic: program %s bytes, %s head bytes, %s chunks' % (size, head, chunks))


if __name__ == '__main__':
    main()
