#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-cleopatra-study.md 4.3, commit 3: the lock gate of the pd 2.02 driver.

usage: test_native_pd202_lock_gate.py [--worker native-worker.elf] [--program 1ST_READ.BIN]

- The stage's window, wrapper and install and the worker's own look at the call literal, compiled from the source
  as written, on an authored image: installed once, and every changed word refused with nothing written.
- --worker: the linked gate, run at P2 with separate cached and RAM copies of the lock, with the lock clear, held
  and dirty; its nine refusals; and the state at the resume against the driver's own six instructions.
- --program: the same shapes on the game's own file, read in place (private; nothing of it is printed)."""
import argparse
import os
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
from test_native_cold_discovery import function  # noqa: E402

LOAD = 0x8c010000
WINDOW = (0x4f22, 0x7fec, 0x1f44, 0x1f53, 0x1f62, 0x1f71)

PREFIX = r'''
#define _GNU_SOURCE
#include "kui/vmu_native_passive.h"
#include "kui/vmu_native_patch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#define KUI_RETAIL_EXEC_ADDRESS UINT32_C(0x8c010000)
#define NATIVE_LOW_HEAP_HOOK UINT32_C(0x8c004200)
#define P2 UINT32_C(0x20000000)
#define DEST UINT32_C(0xacd00000)
#define BYTES UINT32_C(0x4000)
static uint32_t exec_bytes,publishes,wrapper,initializer,manager,cell,lock,slot_at;
static struct kui_vmu_native_discovery native_driver;
static struct kui_vmu_native_layout passive_layout;
static struct kui_vmu_native_heap native_heap;
static struct kui_vmu_native_heap_call native_call;
static struct kui_vmu_native_exit native_exits;
static uint32_t native_word(uint32_t at) {return *(const uint32_t *)(uintptr_t)at;}
static bool passive_entry(uint32_t at,uint32_t dest,uint32_t bytes) {
    dest-=P2;return !(at&1u) && at>=dest+80u && at<dest+bytes;
}
static void kui_native_passive_publish(uint32_t begin,uint32_t end) {
    assert(begin==slot_at && end==begin+4u);
    memcpy((void *)(uintptr_t)(begin|P2),(void *)(uintptr_t)begin,4u);++publishes;
}
bool kui_vmu_native_early_p2_calls_valid(const void *image,size_t bytes,
    const struct kui_vmu_native_discovery *driver,uint32_t heap,uint32_t maple) {
    (void)image;(void)bytes;(void)driver;(void)heap;(void)maple;return false;
}
#include "../src/loader/vmu_native_sdk_coherence_stage.inc"
/* The worker's part, on the same image. */
static struct kui_vmu_native_passive_config config;
const uint32_t kui_vmu_native_trace_exports[10]={UINT32_C(0x4b545231),2u,40u,0x8cd00100u,0x8cd00200u,0x8cd00300u,
    0x8cd00400u,0xacd00500u,0xacd00600u,DEST+BYTES};
static uint32_t witness_at,witness_value,witnesses;
static uint32_t physical(uint32_t a) {return a&UINT32_C(0x1fffffff);}
static bool ram(uint32_t a,uint32_t bytes,unsigned alignment) {
    return !(a&(alignment-1u)) && physical(a)>=0x0c000000u && physical(a)+bytes<=0x0d000000u;
}
static bool read_value(void *context,uint32_t at,unsigned bytes,uint32_t *out) {
    (void)context;*out=bytes==2u?*(const uint16_t *)(uintptr_t)at:native_word(at);return true;
}
static bool hook_word(uint32_t at,uint32_t value,uint32_t mask) {
    assert(mask==UINT32_MAX);witness_at=at;witness_value=value;++witnesses;return true;
}
'''

SUFFIX = r'''
static uint8_t *original;
static unsigned refusals;
static uint32_t literal(uint32_t at) {
    uint16_t op;memcpy(&op,original+at-KUI_RETAIL_EXEC_ADDRESS,2u);return ((at+4u)&~3u)+4u*(op&255u);
}
static uint32_t word(uint32_t at) {uint32_t v;memcpy(&v,original+at-KUI_RETAIL_EXEC_ADDRESS,4u);return v;}
static uint32_t *state(void) {return (void *)(uintptr_t)(DEST+BYTES);}
static uint32_t *table(void) {return (void *)(uintptr_t)(DEST+0x80u);}
static struct kui_vmu_native_passive_exports exports;
static void reset(void) {
    memcpy((void *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,original,exec_bytes);
    memcpy((void *)(uintptr_t)(KUI_RETAIL_EXEC_ADDRESS|P2),original,exec_bytes);
    memcpy(table(),kui_vmu_native_trace_exports,40u);
    const uint32_t s[12]={lock,cell,manager,initializer+12u,0u,0u,0u,UINT32_C(0x4e434f31),(lock+4u)|UINT32_C(0xa0000000),
        2u,initializer,0u};
    memcpy(state(),s,sizeof(s));publishes=0u;
    exports=(struct kui_vmu_native_passive_exports){.trace_exports=DEST+0x80u,.bss_begin=DEST+BYTES,
        .bss_end=DEST+BYTES+0x100u,.stack_bottom=DEST+0x1f000u};
}
static void refused(void) {
    uint32_t before=native_word(slot_at);
    assert(native_sdk_coherence_install(&exports,DEST,BYTES)==-1 && !publishes && native_word(slot_at)==before);
    ++refusals;
}
static void map_ram(uint32_t at,uint32_t bytes) {
    assert(mmap((void *)(uintptr_t)at,bytes,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0)==
        (void *)(uintptr_t)at);
}
int main(int argc,char **argv) {
    assert(argc==7);FILE *f=fopen(argv[1],"rb");assert(f);original=calloc(1u,0x100000u);
    exec_bytes=(uint32_t)fread(original,1u,0x100000u,f);assert(!fclose(f) && exec_bytes<0x100000u);
    wrapper=(uint32_t)strtoul(argv[2],NULL,0);initializer=(uint32_t)strtoul(argv[3],NULL,0);
    manager=(uint32_t)strtoul(argv[4],NULL,0);cell=(uint32_t)strtoul(argv[5],NULL,0);lock=(uint32_t)strtoul(argv[6],NULL,0);
    map_ram(KUI_RETAIL_EXEC_ADDRESS,0x100000u);map_ram(KUI_RETAIL_EXEC_ADDRESS|P2,0x100000u);map_ram(DEST,0x20000u);
    slot_at=literal(wrapper+0x32u);assert(word(slot_at)==initializer);
    native_driver=(struct kui_vmu_native_discovery){.version=KUI_VMU_NATIVE_DISCOVERY_VERSION,.bytes=sizeof(native_driver),
        .family=KUI_VMU_NATIVE_FAMILY_PD202_V1,.image_bytes=exec_bytes,.load_address=KUI_RETAIL_EXEC_ADDRESS,
        .submit=0x8c010002u,.initializer=initializer,.manager_cell=cell,.manager_initial=manager,.lock_cell=lock};
    passive_layout=(struct kui_vmu_native_layout){.version=KUI_VMU_NATIVE_LAYOUT_VERSION,.bytes=sizeof(passive_layout),
        .initializer=initializer,.initializer_wrapper=wrapper,.rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48,.inputs=1u,
        .input_array=0x8c0b0000u,.index_array=0x8c0b0004u,.tx_base=0x8c0c0000u,.gun_flag=0x8c0b0008u,
        .timer1_callback=0x8c0b000cu,.timer2_callback=0x8c0b0010u};
    config.driver=native_driver;config.layout=passive_layout;
    reset();assert(native_sdk_coherence_window_valid() && native_sdk_coherence_cached_admit());
    assert(prepare_sdk_coherence_hook() && witnesses==1u && witness_at==slot_at && witness_value==0xacd00600u);
    assert(native_sdk_coherence_install(&exports,DEST,BYTES)==1 && publishes==1u);
    assert(native_word(slot_at)==0xacd00600u && native_word(slot_at|P2)==0xacd00600u);
    /* After the install the wrapper holds the gate: not admitted twice. */
    publishes=0u;assert(native_sdk_coherence_install(&exports,DEST,BYTES)==-1 && !publishes);
    /* Every bit of the six instructions and of the wrapper's 104 bytes. */
    for(uint32_t bit=0u;bit<96u;bit++) {
        reset();*(uint8_t *)(uintptr_t)(initializer+bit/8u)^=(uint8_t)(1u<<(bit&7u));refused();
    }
    unsigned free_bits=0u;
    for(uint32_t bit=0u;bit<832u;bit++) {
        reset();*(uint8_t *)(uintptr_t)(wrapper+bit/8u)^=(uint8_t)(1u<<(bit&7u));
        /* The two BSR targets and the two loads that are not part of the
         * lock (+0x40, +0x44, +0x46) are not read. */
        uint32_t at=(bit/16u)*2u;
        bool unread=(at==0x26u || at==0x3au)?(bit&15u)<12u:at==0x40u || at==0x44u || at==0x46u;
        if(unread) {assert(native_sdk_coherence_install(&exports,DEST,BYTES)==1);publishes=0u;++free_bits;} else refused();
    }
    /* The literals of the window and of the wrapper. */
    const uint32_t values[]={literal(initializer+12u),literal(initializer+14u),initializer+0x8eu,initializer+0x90u,
        literal(wrapper+0x1cu),literal(wrapper+0x1eu),literal(wrapper+0x2au),literal(wrapper+0x32u),
        wrapper+0x14u+4u+2u*(*(uint16_t *)(original+wrapper-KUI_RETAIL_EXEC_ADDRESS+0x14u)&255u)};
    for(unsigned i=0u;i<sizeof(values)/sizeof(*values);i++) {reset();*(uint8_t *)(uintptr_t)values[i]^=1u;refused();}
    for(unsigned i=0u;i<10u;i++) {reset();table()[i]^=1u;refused();}
    for(unsigned i=0u;i<12u;i++) {reset();state()[i]^=1u;refused();}
    reset();state()[9]=0u;refused();reset();state()[9]=1u;refused();
    /* The other forms and families do not take this gate. */
    reset();passive_layout.rx_layout=KUI_VMU_NATIVE_RX_EXPLICIT48;refused();
    native_driver.family=1u;refused();config.layout.rx_layout=KUI_VMU_NATIVE_RX_EXPLICIT48;
    config.driver.family=1u;assert(!prepare_sdk_coherence_hook());config.driver.family=6u;assert(!prepare_sdk_coherence_hook());
    passive_layout.rx_layout=config.layout.rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;refused();
    config.driver.family=1u;assert(!prepare_sdk_coherence_hook());config.driver.family=native_driver.family=6u;
    /* The literal must lie outside every other retained word: the exit
     * window, the light gun's flag and the wrapper's last 52 bytes. */
    reset();native_exits.count=1u;native_exits.entries[0]=slot_at;refused();native_exits.count=0u;
    reset();passive_layout.gun_flag=slot_at;refused();passive_layout.gun_flag=0x8c0b0008u;
    for(unsigned at=0u;at<4u;at++) {
        const uint32_t load=wrapper+0x32u+2u*(at==3u?0u:at);reset();
        *(uint16_t *)(uintptr_t)load^=1u;assert(!prepare_sdk_coherence_hook());
    }
    reset();assert(prepare_sdk_coherence_hook() && witnesses==2u && native_sdk_coherence_install(&exports,DEST,BYTES)==1);
    printf("PASS the lock gate's shapes: installed; %u changes refused before any write; %u wrapper bits not read\n",
        refusals,free_bits);
    return 0;
}
'''


def authored():
    """An image with the driver's shapes and invented addresses."""
    image = bytearray(0x4000)
    wrapper, init, manager, cell, lock = LOAD + 0x104, LOAD + 0x800, LOAD + 0x90000, LOAD + 0x910fc, LOAD + 0x3018

    def half(at, *words):
        struct.pack_into(f'<{len(words)}H', image, at - LOAD, *words)

    def long(at, value):
        struct.pack_into('<I', image, at - LOAD, value)

    half(init, *WINDOW)
    pool = init + 0x94
    half(init + 12, 0xd300 | (pool - ((init + 16) & ~3)) // 4, 0xd200 | (pool + 4 - ((init + 18) & ~3)) // 4)
    long(pool, manager)
    long(pool + 4, cell)
    half(init + 0x8e, 0x0fc4, 0x0fc8)
    words = [0x4f22, 0x7ff0, 0x1f43, 0x1f52, 2, 0x4009, 0x4009, 0xc90f, 0x2f02, 2, 0, 0x2039, 0xcbf0, 0x400e, 0, 0,
             0x6132, 0x212b, 0x2312, 0xb123, 9, 0, 0x56f3, 0, 0x54f2, 0, 0x430b, 9, 0x1f01, 0xb234, 9, 0xe201, 0, 0x2322,
             0, 0, 0x6022, 0x201b, 0x2202, 0x60f2, 0xc90f, 0x4008, 0x4008, 0x0202, 0, 0x2239, 0x202b, 0x400e, 0x50f1,
             0x7f10, 0x4f26, 0x000b]
    pool, values = (wrapper + 0x78) & ~3, [lock, 0xa0000000, 0xc000, init, 0x8c090000, 0xa05f6920]
    for at, reg, value in ((0x1c, 3, 0), (0x1e, 2, 1), (0x2a, 7, 2), (0x2e, 5, 2), (0x32, 3, 3), (0x40, 3, 4), (0x44, 2, 5)):
        words[at // 2] = 0xd000 | reg << 8 | (pool + 4 * value - ((wrapper + at + 4) & ~3)) // 4
    for i, value in enumerate(values):
        long(pool + 4 * i, value)
    for at, reg, value in ((0x14, 3, 0), (0x58, 3, 0), (0x46, 1, 1)):
        words[at // 2] = 0x9000 | reg << 8 | (wrapper + 0x72 + 2 * value - (wrapper + at + 4)) // 2
    half(wrapper + 0x72, 0xff0f, 0x3000)
    half(wrapper, *words)
    return bytes(image), (wrapper, init, manager, cell, lock)


def shapes(image, places, name):
    worker = (ROOT / 'src/loader/vmu_native_passive.c').read_text()
    source = PREFIX + function(worker, 'prepare_sdk_coherence_hook') + SUFFIX
    source = source.replace('../src/loader', str(ROOT / 'src/loader'))
    flags = ['-DKUI_NATIVE_EARLY_SDK=1', '-DKUI_NATIVE_HEAP_V201=1', '-DKUI_NATIVE_EXIT_RULE_FORMS=1',
             '-DKUI_NATIVE_PD107=1', '-DKUI_NATIVE_PD202=1', '-DKUI_VMU_NATIVE_PERSISTENT_PROBE=1',
             '-DKUI_VMU_NATIVE_READONLY_PROBE=1', '-DKUI_VMU_NATIVE_CACHED_CODE=1']
    with tempfile.TemporaryDirectory(prefix='kui-pd202-gate-') as directory:
        d = Path(directory)
        (d / 't.c').write_text(source)
        (d / 'image').write_bytes(image)
        subprocess.run([os.environ.get('HOST_CC', 'cc'), '-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                        '-fno-pie', '-no-pie', '-I' + str(ROOT / 'include'), '-I' + str(ROOT / 'src/loader'), *flags,
                        str(d / 't.c'), '-o', str(d / 't')], check=True)
        out = subprocess.run([str(d / 't'), str(d / 'image'), *map(hex, places)], check=True, capture_output=True, text=True)
    print(f'{name}: {out.stdout.strip()}')


def linked(path, places):
    import check_vmu_native_sdk_coherence as gate
    from check_vmu_native_stage_stack import Machine
    from check_vmu_native_worker_gateway import read_elf, symbol_bytes
    image = read_elf(Path(path))
    names = image[4]
    assert gate.GATE_VARIABLE not in names, 'the variable gate is still in the pd 2.02 worker'
    _, table, _ = symbol_bytes(image, '_kui_vmu_native_trace_exports', 1)
    words = struct.unpack('<10I', table)
    assert words[:3] == (0x4b545231, 2, 40) and words[7] == names[gate.GATE_UNIFORM][0] + 0x20000000 and \
        words[8] == names[gate.GATE_PD202][0] + 0x20000000 and words[9] == names[gate.STATE][0], 'the export table'
    runs = refused = 0
    _, _, manager, cell, _ = places
    init = places[1]
    base, body, _ = symbol_bytes(image, gate.GATE_PD202, 2)
    window = struct.pack('<6H', *WINDOW)

    def every(body=None, compact=False):
        nonlocal runs, refused
        # The lock pointer and its flag on one cache line and on two.
        for lock in (LOAD + 0x3018, LOAD + 0x301c):
            meta = (lock, cell, manager, init)
            for seed in range(2 if compact else 8):
                for stack in (0x8c2ff000,) if compact else (0x0c2ff000, 0x8c2ff000, 0xac2ff000):
                    g = gate.Gate(image, 2, seed, 15, stack=stack, body=body, metadata=meta).check()
                    # The driver's own instructions from the same state.
                    own = Machine(image, gate.GATE_PD202, seed, 15, stack)
                    own.base, own.blob, own.pc, own.stop_pc = init, window, init, init + 12
                    own.r, own.pr, own.sr = g.initial[0].copy(), g.initial[1], g.initial[5]
                    own.run()
                    dead = (0, 2, 3)   # set before use at the resume
                    assert all(own.r[i] == g.r[i] for i in range(16) if i not in dead), 'registers at the resume'
                    assert own.r[2:4] == g.r[2:4] and (own.pr, own.sr) == (g.pr, g.sr)
                    assert own.mem == {gate.canonical(a): v for a, v in g.owner_writes}, 'stack at the resume'
                    runs += 1
                for outcome in ('ready', 'kind', 'dma', 'p2held', 'p1held', 'pointer', 'postpointer', 'postflag'):
                    gate.Gate(image, 2, seed, 15, outcome, body=body, metadata=meta).check()
                    refused += 1
            for mask in range(15):
                gate.Gate(image, 2, 3, mask, body=body, metadata=meta).check()
                refused += 1

    every()
    counts = runs, refused
    # Each instruction of the gate matters: a NOP in its place is seen.
    seen = set()
    for lock in (LOAD + 0x3018, LOAD + 0x301c):
        for outcome in ('ok', 'ready', 'kind', 'dma', 'p2held', 'p1held', 'pointer', 'postpointer', 'postflag'):
            seen |= gate.Gate(image, 2, 1, 15, outcome, metadata=(lock, cell, manager, init)).check().executed
        seen |= gate.Gate(image, 2, 1, 3, metadata=(lock, cell, manager, init)).check().executed
    changed = 0
    for pc in sorted(p - 0x20000000 for p in seen):
        at = pc - base
        if not 0 <= at < len(body) or body[at:at + 2] == b'\x09\x00':
            continue
        try:
            every(body[:at] + b'\x09\x00' + body[at + 2:], True)
        except (AssertionError, ValueError, KeyError, struct.error):
            changed += 1
        else:
            raise AssertionError(f'a NOP at +{at:#x} of the gate is not seen')
    print(f'PASS the linked lock gate ({len(body)} bytes): {counts[0]} runs equal the driver\'s own six instructions, '
          f'dirty lock lines written back before the first use; {counts[1]} refusals of nine kinds; {changed} removed '
          'instructions seen')


def main():
    a = argparse.ArgumentParser()
    a.add_argument('--worker')
    a.add_argument('--program')
    a = a.parse_args()
    image, places = authored()
    shapes(image, places, 'authored image')
    if a.program:
        # Cleopatra Fortune's places (docs/cdda-cleopatra-study.md 1.1).
        shapes(Path(a.program).read_bytes(), (0x8c01b05c, 0x8c029834, 0x8c0a3ffc, 0x8c0a50f8, 0x8c02c458), 'program 156')
    if a.worker:
        linked(a.worker, places)


if __name__ == '__main__':
    main()
