#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check CE completion ownership against the real reader/core and old source.

Only the established byte-level SCI/card and CPU/interrupt fixtures are
modeled. The test does not execute a CE kernel or establish console acceptance.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tests'))
from toy_test_switches import code_tokens
BASELINE='91fa7cc6922b1e5274ac0e622fc9e9980763499c'
BASELINE_SHA256='475de755ce2c8540dc271c6a5d1edaa2fcff67a7099795966c767a6cc2e50839'
SOURCES=('src/loader/retail_async.c','src/loader/sci_stream.c',
         'src/core/retail_cursor.c','src/core/retail_image.c')
TEST='tests/test_ce_gd_completion_lifecycle.c'
FLAGS=('-std=c11','-O1','-g','-Wall','-Wextra','-Werror','-Wpedantic',
       '-Wno-unused-function','-fsanitize=address,undefined',
       '-fno-omit-frame-pointer','-fno-sanitize-recover=all','-fno-pie','-no-pie',
       '-DKUI_RETAIL_ASYNC_TEST=1','-DKUI_SCI_STREAM_TEST=1',
       '-DKUI_RETAIL_ASYNC=1','-DKUI_RETAIL_GD_ASYNC=1','-DKUI_RETAIL_CE=1',
       '-DKUI_RETAIL_TRANSPORT=1','-DKUI_ARMADA_CE_VMU_WRITE_RUNTIME=1',
       '-Iinclude','-Isrc/loader','-Itests')
CASES=('callback-clear','dma-failure-active-piece','dma-failure-no-piece')
DMA_FIX='''    /* A failed active piece releases the DMA thread as well as the request's
     * interrupt thread. No further piece can produce its DMA-end wake. */
    if(s->error && s->xfer_left) s->interrupts |= KUI_RETAIL_GD_IRQ_DMA_END;
'''
CALLBACK_FIX='''#endif
#if defined(KUI_RETAIL_CE) || KUI_NATIVE_GD_PIO_STREAM
        /* Removing a registration also cancels its undelivered callback.
         * Keeping a due flag with no callback can never be drained by EXEC
         * and would permanently prevent an otherwise idle VMU loan. */
'''
# Later changes, off in this test's build, are undone to rebuild the baseline.
# Each (current, historical) pair must occur exactly once.
# A later reviewed CE change: DMA stream pieces in PVR memory
# (KUI_RETAIL_CE_VRAM_DMA, docs/wince-vram-stream.md).
VRAM_STREAM_HELPER='''#if KUI_RETAIL_CE_VRAM_DMA
/* A DMA stream's transfer may also name PVR video memory: CE's driver sends
 * a locked buffer's body straight to the 64-bit window, between RAM bounce
 * pieces for its unaligned head and tail. The whole piece stays inside one
 * window, 32-byte aligned; the mapper writes it uncached through P2. With
 * KUI_RETAIL_CE_VRAM_READ an ordinary read's destination is admitted the
 * same way: the driver sends DMAREAD for whole sectors into an aligned
 * buffer, so it needs no bounce pieces. */
static uint8_t *stream_guest(struct kui_retail_gd *s, uint32_t address,
                             uint32_t bytes, int writing) {
    uint32_t vram = kui_retail_vram_dma_map(address, bytes, 32u);
    if(vram) return s->ops.map(s->ops.context, vram, bytes, writing);
    return dma_guest(s, address, bytes, 32, writing);
}
#define STREAM_GUEST(s, address, bytes, writing) stream_guest(s, address, bytes, writing)
#else
#define STREAM_GUEST(s, address, bytes, writing) dma_guest(s, address, bytes, 32, writing)
#endif
'''
VRAM_CPU_GUARD='''#if KUI_RETAIL_CE_VRAM_DMA
        /* P1/P2 outside RAM is PVR memory or nothing: only a DMA's
         * destination may name it (stream_guest), never a CPU pointer. */
        if((address >> 29) - 4u < 2u) return NULL;
#endif
'''
# A later native change, off in this test's build and in every native profile
# below: the CD music reader's sound-memory read (KUI_NATIVE_GD_SOUND_READ,
# docs/cdda-sound-memory-read-spec.md).
SOUND_READ_INCLUDE='''#if KUI_NATIVE_GD_SOUND_READ
/* docs/cdda-sound-memory-read-spec.md 4.1: the CD music reader's resident,
 * whose VALIDATE callers are the REQUEST's read destination and GETSCD. */
#if defined(KUI_RETAIL_CE) || KUI_NATIVE_GD_MMU_BUFFERS || KUI_NATIVE_OCRAM_BOOTSTRAP || KUI_NATIVE_GD_LEGACY_STREAM || KUI_NATIVE_GD_DMA_STREAM || KUI_NATIVE_GD_VRAM_DMA
#error "The sound-memory read is built for the native background reader's plain RAM service"
#endif
#include "kui/native_gd_sound.h"
#endif
'''
SOUND_READ_AREA='''#if KUI_NATIVE_GD_SOUND_READ
    /* docs/cdda-sound-memory-read-spec.md 4.1 (a): a VALIDATE caller's
     * destination outside main RAM is the map's to decide, with the
     * alignment in its access (0x60 DMA, 0x42 PIO, 0x41 GETSCD). Before the
     * stage's bind the resident's map stops on it, as before; after it the
     * worker's sound map admits sound memory clear of the reader's rings. */
    if(area != 0x0c000000u && area != 0x8c000000u && area != 0xac000000u)
        return writing == KUI_RETAIL_MAP_VALIDATE ?
            s->ops.map(s->ops.context, address, bytes, (int)(KUI_RETAIL_MAP_SOUND_VALIDATE + align)) : NULL;
#else
    if(area != 0x0c000000u && area != 0x8c000000u && area != 0xac000000u) return NULL;
#endif
'''
SOUND_READ_REQUESTS='''#if KUI_NATIVE_GD_SOUND_READ
    /* docs/cdda-sound-memory-read-spec.md 4.6, T2: the low resident's room.
     * Only the GD stop page reads the count, not in this recipe; it stays 0. */
#else
    DIAG_OBSERVE(++s->diag.requests);
#endif
'''
SOUND_READ_EXEC='''#if KUI_NATIVE_GD_SOUND_READ
    /* docs/cdda-sound-memory-read-spec.md 4.6, T1: the low resident's room.
     * Nothing in this recipe reads the count; it stays 0. */
#else
    DIAG_OBSERVE(++s->diag.exec_calls);
#endif
'''
# The same admission for an ordinary DMA read (KUI_RETAIL_CE_VRAM_READ), and
# the foreground reader's DMA reads into sound memory (KUI_NATIVE_GD_WAVE_DMA,
# docs/pack-sound-memory-dma-spec.md): both off here and in every profile below.
READ_GUEST_MACRO='''#if KUI_RETAIL_CE_VRAM_READ
#define READ_GUEST(s, address, bytes, writing) stream_guest(s, address, bytes, writing)
#else
#define READ_GUEST(s, address, bytes, writing) dma_guest(s, address, bytes, 32, writing)
#endif
'''
READ_STEP='''#if KUI_RETAIL_CE_VRAM_READ
        /* One step of a read whose whole destination request() admitted: an
         * odd run of 2,352-byte sectors leaves the next 16-byte aligned. */
        uint32_t vram = s->command == KUI_GD_DMAREAD ? kui_retail_vram_dma_map(at, bytes, 2u) : 0u;
        uint8_t *out = vram ? s->ops.map(s->ops.context, vram, bytes, 1) :
            s->command == KUI_GD_DMAREAD ? dma_guest(s, at, bytes, 2, 1) : guest(s, at, bytes, 2, 1);
#else
        uint8_t *out = s->command == KUI_GD_DMAREAD ? dma_guest(s, at, bytes, 2, 1) :
            guest(s, at, bytes, 2, 1);
#endif
'''
LATER_CHANGES=((VRAM_STREAM_HELPER,''),(VRAM_CPU_GUARD,''),
    (READ_GUEST_MACRO,''),
    ('READ_GUEST(s, destination, bytes, KUI_RETAIL_MAP_VALIDATE)',
     'dma_guest(s, destination, bytes, 32, KUI_RETAIL_MAP_VALIDATE)'),
    (READ_STEP,'        uint8_t *out = s->command == KUI_GD_DMAREAD ? dma_guest(s, at, bytes, 2, 1) :\n'
     '            guest(s, at, bytes, 2, 1);\n'),
    ('#if KUI_NATIVE_GD_WAVE_DMA\n#include "kui/retail_wave_dma.h"\n#endif\n',''),
    ('        else if(\n#if KUI_NATIVE_GD_WAVE_DMA\n'
     '                !(cmd == KUI_GD_DMAREAD && kui_retail_wave_dma_map(destination, bytes)) &&\n#endif\n'
     '                !guest(','        else if(!guest('),
    ('    uint8_t *out = STREAM_GUEST(s, s->xfer_destination, n, 1);\n',
     '    uint8_t *out = dma_guest(s, s->xfer_destination, n, 32, 1);\n'),
    ('       !STREAM_GUEST(s, destination, bytes, KUI_RETAIL_MAP_VALIDATE)) return -1;\n',
     '       !dma_guest(s, destination, bytes, 32, KUI_RETAIL_MAP_VALIDATE)) return -1;\n'),
    (SOUND_READ_INCLUDE,''),
    (SOUND_READ_AREA,
     '    if(area != 0x0c000000u && area != 0x8c000000u && area != 0xac000000u) return NULL;\n'),
    (SOUND_READ_REQUESTS,'    DIAG_OBSERVE(++s->diag.requests);\n'),
    (SOUND_READ_EXEC,'    DIAG_OBSERVE(++s->diag.exec_calls);\n'),
    ('#if !(KUI_NATIVE_STOP_STEP && defined(KUI_RETAIL_GD_ASYNC))\n'
     '        DIAG_OBSERVE(s->diag.sectors_read += sectors - done; ++s->diag.read_steps);\n#endif\n',
     '        DIAG_OBSERVE(s->diag.sectors_read += sectors - done; ++s->diag.read_steps);\n'),
    ('#if KUI_NATIVE_STOP_STEP && defined(KUI_RETAIL_GD_ASYNC)\n'
     "    /* Diag A: the stop page shows none of the dropped counters, and\n"
     "     * diag.rejected holds the reader's STEP word. */\n"
     '    DIAG_OBSERVE(s->diag.last_function = r7;\n'
     '        if(r7 == KUI_GD_REQUEST) s->diag.last_command = r4);\n#else\n'
     '    DIAG_OBSERVE(++s->diag.calls; s->diag.last_function = r7;\n'
     '        if(r7 == KUI_GD_REQUEST) s->diag.last_command = r4);\n#endif\n',
     '    DIAG_OBSERVE(++s->diag.calls; s->diag.last_function = r7;\n'
     '        if(r7 == KUI_GD_REQUEST) s->diag.last_command = r4);\n'),
    ('#if !(KUI_NATIVE_STOP_STEP && defined(KUI_RETAIL_GD_ASYNC))\n'
     '    DIAG_OBSERVE(if(result < 0 || (r7 == KUI_GD_REQUEST && result == 0)) ++s->diag.rejected);\n#endif\n',
     '    DIAG_OBSERVE(if(result < 0 || (r7 == KUI_GD_REQUEST && result == 0)) ++s->diag.rejected);\n'))
NATIVE_PROFILES={
    'native-sync':(),
    'native-background':('KUI_RETAIL_GD_ASYNC=1',),
    'native-session':('KUI_RETAIL_GD_ASYNC=1','KUI_NATIVE_SESSION_CONTROLS=1'),
    'native-mmu-stream':('KUI_RETAIL_GD_ASYNC=1','KUI_NATIVE_OCRAM_BOOTSTRAP=1',
        'KUI_NATIVE_GD_LEGACY_STREAM=1','KUI_NATIVE_GD_MMU_BUFFERS=1',
        'KUI_NATIVE_GD_DMA_STREAM=1','KUI_NATIVE_GD_PIO_STREAM=1','KUI_NATIVE_GD_VRAM_DMA=1')}
def digest(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def run(command):
    return subprocess.run(command,cwd=ROOT,text=True,stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0',
        UBSAN_OPTIONS='halt_on_error=1'))
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--cc',default='cc');parser.add_argument('--report',type=Path)
    parser.add_argument('--baseline-ref',help='Optional historical Git ref; its full core hash must match the fixed reference')
    args=parser.parse_args();compiler=shutil.which(args.cc)
    if not compiler:raise RuntimeError('C compiler unavailable: '+args.cc)
    paths=[*SOURCES,'src/core/retail_gd.c',TEST,
           'tests/test_retail_async_ce.c','tests/sci_stream_model.h']
    before={name:digest(ROOT/name) for name in paths}
    report=dict(schema='kui.ce.gd-completion-lifecycle.v1',status='FAIL',
        baseline_ref=BASELINE,source_sha256=before,runs={},hardware_executed=False,
        limits=['SCI timing, CPU mappings, interrupt handoff and source card bytes use the existing authored fixture.',
                'Production GD dispatch, read_part, stream error handling and VMU loan execute; no CE kernel or complete game executes.'])
    try:
        if args.baseline_ref:
            old=subprocess.check_output(['git','show',args.baseline_ref+':src/core/retail_gd.c'],cwd=ROOT)
        else:
            # The local delivery commit can have a different commit identity
            # from its published, identical source tree. Reconstruct only the
            # two exact old hunks, then require the complete historical hash;
            # a fresh clone needs neither an unpublished object nor a network.
            text=(ROOT/'src/core/retail_gd.c').read_text()
            if text.count(DMA_FIX)!=1 or text.count(CALLBACK_FIX)!=1:
                raise AssertionError('Exact lifecycle fix hunks changed; supply --baseline-ref')
            for current,historical in LATER_CHANGES:
                if text.count(current)!=1:
                    raise AssertionError('Exact later CE hunk changed; supply --baseline-ref')
                text=text.replace(current,historical)
            old=text.replace(DMA_FIX,'').replace(CALLBACK_FIX,'').encode()
        if hashlib.sha256(old).hexdigest()!=BASELINE_SHA256:
            raise AssertionError('Historical GD core differs from the pinned full-source hash')
        report['baseline_core_sha256']=hashlib.sha256(old).hexdigest()
        with tempfile.TemporaryDirectory(prefix='ce-gd-completion-') as temporary:
            directory=Path(temporary);reference=directory/'old-retail-gd.c';reference.write_bytes(old)
            report['native_preservation']={}
            for name,defines in NATIVE_PROFILES.items():
                command=[compiler,'-E','-P','-Iinclude','-DKUI_ON_CONSOLE=1',*['-D'+define for define in defines]]
                a=run([*command,str(reference)]);b=run([*command,'src/core/retail_gd.c'])
                if a.returncode or b.returncode or code_tokens(a.stdout)!=code_tokens(b.stdout):
                    raise AssertionError('Native preprocessed core changed: '+name+'\n'+a.stderr+b.stderr)
                report['native_preservation'][name]=dict(preprocessed_identical=True,
                    sha256=hashlib.sha256(b.stdout.encode()).hexdigest(),defines=defines)
            for variant,core in [('current',ROOT/'src/core/retail_gd.c'),('baseline',reference)]:
                binary=directory/variant
                command=[compiler,*FLAGS,*SOURCES,str(core),TEST,'-o',str(binary)]
                built=run(command)
                if built.returncode:raise AssertionError(built.stdout+built.stderr)
                report['runs'][variant]={}
                for case in CASES:
                    result=run([str(binary),case])
                    expected=1 if variant=='baseline' and case!='dma-failure-no-piece' else 0
                    if result.returncode!=expected or result.stderr:
                        raise AssertionError(f'{variant}/{case}: expected exit{expected}, got{result.returncode}\n{result.stdout}{result.stderr}')
                    row=json.loads(result.stdout)
                    report['runs'][variant][case]=dict(exit_code=result.returncode,result=row)
        if before!={name:digest(ROOT/name) for name in paths}:raise AssertionError('Input source changed during test')
        report['status']='PASS'
    finally:
        if args.report:
            args.report.parent.mkdir(parents=True,exist_ok=True)
            args.report.write_text(json.dumps(report,indent=2)+'\n')
    print('PASS CE callback removal releases VMU loan; DMA failure wakes active piece; old source fails both controls')
if __name__=='__main__':main()
