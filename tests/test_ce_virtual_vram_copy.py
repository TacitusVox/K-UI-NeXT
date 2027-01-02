#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise generic CE payload delivery and reject its old byte-copy paths.

The production GD/reader/cursor/image/SCI code executes with the existing card
and scheduler fixture. An instrumented memcpy identifies unsafe sink selection;
it is not a physical VRAM model. The actual halfword function separately runs
on guarded host RAM and has an emitted-SH instruction audit when --toolchain is
supplied. No game, CE page-fault handler or console executes.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tests'))
from test_native_virtual_vram_copy import COPY_HARNESS
from toy_test_switches import resolve_toy_switches
from test_ce_crc16_factoring import without_reader_switches
sys.path.insert(0,str(ROOT/'tools'))
from check_ce_virtual_vram_width import audit_code
from check_vmu_native_worker_gateway import read_elf,symbol_bytes

BASELINE='d393b859a9ee23d372daca54ef13c7839072097a'
BASELINE_HASHES={
    'src/loader/retail_async.c':'e17b7517e5d442d01a3488ce0de322a10116c4c2c3332464d60ee237715fa4cf',
    'src/core/retail_image.c':'08b6e2db82bf77f91c2ad944235d3233e96eff59f711d782984a605e1018455c'}
# Later reviewed hunks this control predates, each off in its build: the CE
# reader's slow-refetch exception (KUI_CE_SCI_SLOW_AFTER_OVERRUN), the
# combined Armada CD music and virtual VMU build's fixed spill
# (KUI_ARMADA_CE_CDDA_VMU), the WinCE data probe's reader
# (KUI_WCE_PROBE) and the GUI's 64/96-slot CE map encoder
# (KUI_RETAIL_MANIFEST_CAPACITY). Each must occur exactly once.
# Later native background reader switches, off in this control's builds and
# in every CE build, resolve off like the Toy switches: the CD music reader's
# sound-memory read (KUI_NATIVE_GD_SOUND_READ), the run reader (KUI_BG_RUN)
# and the tail trials (KUI_BG_TAIL, KUI_BG_TAIL_WIDE). So do the foreground
# reader's reads into sound memory (KUI_NATIVE_GD_WAVE_DMA) and the newer
# Windows CE readers' switches: reads into video memory
# (KUI_RETAIL_CE_VRAM_READ), the music by runs (KUI_ARMADA_CE_STREAM_RUNS),
# its 256 KiB pool (KUI_CE_CDDA_COMPACT) and the Quartz player (KUI_CE_QUARTZ).
LATER_SWITCHES=('KUI_NATIVE_GD_SOUND_READ','KUI_BG_RUN','KUI_BG_TAIL','KUI_BG_TAIL_WIDE','KUI_NATIVE_STOP_STEP',
    'KUI_NATIVE_GD_WAVE_DMA','KUI_RETAIL_CE_VRAM_READ','KUI_ARMADA_CE_STREAM_RUNS','KUI_CE_CDDA_COMPACT','KUI_CE_QUARTZ')
LATER_HUNKS={'src/loader/retail_async.c':(
    # What is left of the sound-memory and 256 KiB pool switches, resolved off.
    ('#if defined(KUI_RETAIL_CE)\nextern void kui_retail_async_test_write32(uint32_t, uint32_t);\n',
     '#ifdef KUI_RETAIL_CE\nextern void kui_retail_async_test_write32(uint32_t, uint32_t);\n'),
    ('#if defined(KUI_RETAIL_CE)\n#define wr32 kui_retail_async_test_write32\n',
     '#ifdef KUI_RETAIL_CE\n#define wr32 kui_retail_async_test_write32\n'),
    ('#if defined(KUI_RETAIL_CE)\nstatic void wr32(','#ifdef KUI_RETAIL_CE\nstatic void wr32('),
    ('#include "kui/native_stop_step.h"\n',''),
    ('    if(result == KUI_SCI_STREAM_OVERRUN\n#if KUI_CE_SCI_SLOW_AFTER_OVERRUN\n'
     '       /* A fast overrun is refetched by DMA at the slower clock first. */\n'
     '       && !kui_sci_stream_slow_pending()\n#endif\n      ) e.early_polled = 1;\n',
     '    if(result == KUI_SCI_STREAM_OVERRUN) e.early_polled = 1;\n'),
    ('#if KUI_ARMADA_CE_CDDA_VMU\n_Static_assert(KUI_RETAIL_ASYNC_SPILL_BYTES=='
     'KUI_ARMADA_CE_CDDA_VMU_SPILL_BYTES,"combined spill size");\n'
     '#define CE_DATA_SPILL ((uint8_t *)(uintptr_t)KUI_ARMADA_CE_CDDA_VMU_SPILL_P2)\n'
     '#else\n#define CE_DATA_SPILL (R.spill)\n#endif\n',''),
    ('        place(CE_DATA_SPILL + e.spill_from, n);\n','        place(R.spill + e.spill_from, n);\n'),
    ('        memcpy(CE_DATA_SPILL + at, bytes, n);\n','        memcpy(R.spill + at, bytes, n);\n'),
    ('#if KUI_WCE_PROBE && defined(KUI_RETAIL_CE)\n/* The Windows CE data probe (test ce-boot.kui only). */\n'
     '#include "wce_probe_reader.inc"\n#endif\n',''),
    # The background reader's later test switches leave one plain comment.
    ('            /* (The wide tail trial does not keep the waits counter: no row\n'
     '             * of its page shows it, and the module has no bytes to spare.) */\n','')),
    'src/core/retail_image.c':(
    ('#if KUI_RETAIL_MANIFEST_CAPACITY\n#include "kui/native_map_capacity.h"\n#endif\n',''),
    ('#if KUI_RETAIL_MANIFEST_CAPACITY\n'
     "/* The GUI encodes the generic Windows CE module's map with that module's\n"
     ' * capacity (64 or 96 background slots). Without this switch, as in every\n'
     ' * loader, the source is exactly the fixed-capacity validator. */\n'
     'static enum kui_game_result validate_capacity(const struct kui_retail_manifest *m, uint32_t async_slots) {\n'
     '#define KUI_RETAIL_VALIDATE_ASYNC_SLOTS async_slots\n#else\n'
     'enum kui_game_result kui_retail_manifest_validate(const struct kui_retail_manifest *m) {\n'
     '#define KUI_RETAIL_VALIDATE_ASYNC_SLOTS KUI_RETAIL_ASYNC_SLOTS\n#endif\n',
     'enum kui_game_result kui_retail_manifest_validate(const struct kui_retail_manifest *m) {\n'),
    ('           (m->storage_transport != KUI_STORAGE_SCI || m->track_count > KUI_RETAIL_VALIDATE_ASYNC_SLOTS ||\n'
     '            m->extent_count > KUI_RETAIL_VALIDATE_ASYNC_SLOTS - m->track_count)) ||\n',
     '           (m->storage_transport != KUI_STORAGE_SCI || m->track_count > KUI_RETAIL_ASYNC_SLOTS ||\n'
     '            m->extent_count > KUI_RETAIL_ASYNC_SLOTS - m->track_count)) ||\n'),
    ('#undef KUI_RETAIL_VALIDATE_ASYNC_SLOTS\n#if KUI_RETAIL_MANIFEST_CAPACITY\n'
     'enum kui_game_result kui_retail_manifest_validate(const struct kui_retail_manifest *m) {\n'
     '    return validate_capacity(m, KUI_RETAIL_ASYNC_SLOTS);\n}\n'
     'enum kui_game_result kui_retail_manifest_encode_capacity(const struct kui_retail_manifest *m,\n'
     '    uint8_t out[KUI_RETAIL_IMAGE_WIRE_BYTES], uint32_t async_slots) {\n'
     '    if(!out || (async_slots != KUI_RETAIL_ASYNC_SLOTS && async_slots != KUI_RETAIL_CE_MAP_SLOTS &&\n'
     '#if KUI_GUI_LONG_MAP\n'
     '                async_slots != KUI_NATIVE_LONG_MAP_SLOTS &&\n'
     '#endif\n'
     '                async_slots != KUI_NATIVE_MAP_STANDALONE_SLOTS && async_slots != KUI_NATIVE_MAP_CAP_SLOTS))\n'
     '        return KUI_GAME_INVALID;\n'
     '    enum kui_game_result r = validate_capacity(m, async_slots);\n#else\n'
     'enum kui_game_result kui_retail_manifest_encode(const struct kui_retail_manifest *m,\n'
     '    uint8_t out[KUI_RETAIL_IMAGE_WIRE_BYTES]) {\n'
     '    if(!out) return KUI_GAME_INVALID;\n'
     '    enum kui_game_result r = kui_retail_manifest_validate(m);\n#endif\n',
     'enum kui_game_result kui_retail_manifest_encode(const struct kui_retail_manifest *m,\n'
     '    uint8_t out[KUI_RETAIL_IMAGE_WIRE_BYTES]) {\n'
     '    if(!out) return KUI_GAME_INVALID;\n'
     '    enum kui_game_result r = kui_retail_manifest_validate(m);\n'),
    ('#if KUI_RETAIL_MANIFEST_CAPACITY\n'
     'enum kui_game_result kui_retail_manifest_encode(const struct kui_retail_manifest *m,\n'
     '    uint8_t out[KUI_RETAIL_IMAGE_WIRE_BYTES]) {\n'
     '    return kui_retail_manifest_encode_capacity(m, out, KUI_RETAIL_ASYNC_SLOTS);\n}\n#endif\n',''))}
SOURCES=('src/loader/retail_async.c','src/loader/sci_stream.c',
         'src/core/retail_cursor.c','src/core/retail_image.c','src/core/retail_gd.c')
FLAGS=('-std=c11','-O1','-g','-Wall','-Wextra','-Werror','-Wpedantic',
       '-Wno-unused-function','-fno-pie','-no-pie','-fno-builtin-memcpy',
       '-U_FORTIFY_SOURCE','-D_FORTIFY_SOURCE=0',
       '-fsanitize=address,undefined','-fno-sanitize-recover=all',
       '-DKUI_RETAIL_ASYNC_TEST=1','-DKUI_SCI_STREAM_TEST=1',
       '-DKUI_RETAIL_ASYNC=1','-DKUI_RETAIL_GD_ASYNC=1','-DKUI_RETAIL_CE=1',
       '-DKUI_RETAIL_TRANSPORT=1','-Dmemcpy=ce_copy_test_memcpy',
       '-Iinclude','-Isrc/loader','-Itests')

HARNESS=r'''
#define main inherited_ce_suite_main
#include "test_retail_async_ce.c"
#undef main
#undef memcpy
static unsigned virtual_byte_copies;
void *ce_copy_test_memcpy(void *destination,const void *source,size_t bytes) {
    uintptr_t d=(uintptr_t)destination,begin=(uintptr_t)vram;
    if(bytes && d>=begin && d<begin+sizeof(vram))++virtual_byte_copies;
    uint8_t *out=destination;const uint8_t *in=source;
    for(size_t i=0;i<bytes;i++)out[i]=in[i];
    return destination;
}
static void no_byte_sink(const char *name) {
    if(virtual_byte_copies) {
        fprintf(stderr,"%s: generic CE virtual payload reached memcpy (%u times)\n",
            name,virtual_byte_copies);exit(1);
    }
}
static void ordinary(void) {
    test_virtual_pio_read();no_byte_sink("ordinary-virtual");
    test_prefetched_virtual_tail();no_byte_sink("virtual-spill-tail");
    test_prefetch_crc_failure();no_byte_sink("crc-refusal");
}
static void pio(void) {
    static const uint32_t sizes[]={1u,3u,17u,510u,1023u,2049u,4095u};
    setup(48,true);mode(2048);reference_read(45020u,8u);
    int32_t token=request(KUI_RETAIL_GD_PIOREAD_STREAM,45020u,8u,0u);
    uint32_t done=0u;
    for(unsigned i=0u;done<8u*2048u;i++) {
        uint32_t n=sizes[i%7u];if(n>8u*2048u-done)n=8u*2048u-done;
        /* Every destination is aligned as the API requires. Odd stream
         * offsets and page-edge pieces must retain all neighboring bytes. */
        uint32_t offset=4094u+(i%2u)*8192u;
        memset(vram,0xa5,sizeof(vram));
        (void)interrupts(40u);
        put(PIECE,VBASE+offset);put(PIECE+4u,n);
        CHECK(gd(KUI_GD_PIO_TRANSFER,(uint32_t)token,PIECE)==0);
        CHECK(!memcmp(vram+offset,expected+done,n));
        CHECK(vram[offset-1u]==0xa5u && vram[offset+n]==0xa5u);
        no_byte_sink("pio-odd-page-piece");
        done+=n;(void)gd(KUI_GD_EXEC,0u,0u);R.shared.service.callback_due=0u;
    }
    CHECK(status(token)==KUI_GD_COMPLETED);
}
static void synchronous(void) {
    setup(48,true);reference_read(45020u,8u);
    static const uint32_t starts[]={0u,1u,4093u,4094u,4095u};
    static const uint32_t counts[]={1u,3u,511u,512u,2049u,4097u};
    for(unsigned i=0;i<5u;i++)for(unsigned j=0;j<6u;j++) {
        memset(vram,0xa5,sizeof(vram));
        uint32_t start=starts[i],n=counts[j],skip=17u+i;
        CHECK(kui_retail_image_read_part(&reference,45020u,skip,n,
            KUI_GAME_SECTOR_MODE1,vram+start)==KUI_GAME_OK);
        CHECK(!memcmp(vram+start,expected+skip,n));
        if(start)CHECK(vram[start-1u]==0xa5u);
        CHECK(vram[start+n]==0xa5u);no_byte_sink("sync-image-part");
    }
    CHECK(kui_retail_image_read(&reference,45020u,8u,KUI_GAME_SECTOR_MODE1,
        vram,sizeof(vram))==KUI_GAME_OK);
    CHECK(!memcmp(vram,expected,8u*2048u));no_byte_sink("sync-image-sectors");
}
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    if(!strcmp(argv[1],"ordinary"))ordinary();
    else if(!strcmp(argv[1],"pio"))pio();
    else if(!strcmp(argv[1],"synchronous"))synchronous();
    else return 2;
    printf("{\"case\":\"%s\",\"checks\":%u,\"virtual_byte_copies\":%u}\n",
        argv[1],checks,virtual_byte_copies);return 0;
}
'''

POLICY=r'''
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static unsigned wide,fast;
#define kui_retail_ce_vram_write actual_halfword_write
#define kui_retail_ce_payload_copy actual_payload_copy
#include "kui/retail_ce_payload_copy.h"
#undef kui_retail_ce_vram_write
#undef kui_retail_ce_payload_copy
static void kui_retail_ce_vram_write(uint8_t *d,const uint8_t *s,uint32_t n) {
    (void)d;(void)s;(void)n;++wide;
}
static void *fast_copy(void *d,const void *s,size_t n) {
    (void)s;(void)n;++fast;return d;
}
#define memcpy fast_copy
FUNCTION
#undef memcpy
int main(void) {
    static const uint32_t addresses[]={0x00100ffeu,0x0c800001u,0x4243e600u,
        0x7fffffffu,0xc0000000u,0xdfffffffu,0x8c300000u,0xac300001u};
    for(unsigned i=0;i<8u;i++) {
        wide=fast=0u;kui_retail_ce_payload_copy((uint8_t *)(uintptr_t)addresses[i],0,1u);
        if(wide!=(i<6u) || fast!=(i>=6u))return 1;
    }
    printf("{\"cases\":8,\"virtual_halfword_policy\":true,\"physical_fast_path\":true}\n");
}
'''

# The generic module's read-ahead (KUI_RETAIL_CE_READAHEAD), later still and
# off in this control's builds: only its exact condition resolves, and any
# other use of the switch fails.
READAHEAD=('KUI_RETAIL_CE_READAHEAD',)
READAHEAD_CONDITIONS={'#if KUI_RETAIL_CE_READAHEAD':False}
def sha(data):return hashlib.sha256(data).hexdigest()
def old_source(source):
    """Reverse only exact reviewed hunks, then bind the complete old file.

    LATER_HUNKS go first, then this control's own two hunks.

    This runs in shallow CI checkouts without requesting historical Git bytes.
    Future unrelated changes need a reviewed new baseline hash/control rather
    than silently executing a guessed old source.
    """
    # The Toy test modules' switches, and LATER_SWITCHES, are off in this
    # control's builds.
    body=resolve_toy_switches((ROOT/source).read_text(),also_off=LATER_SWITCHES)
    body=without_reader_switches(body,READAHEAD,READAHEAD_CONDITIONS)
    for new,old in LATER_HUNKS.get(source,()):
        if body.count(new)!=1:raise AssertionError('Later reviewed hunk changed: '+source)
        body=body.replace(new,old,1)
    include='#ifdef KUI_RETAIL_CE\n#include "kui/retail_ce_payload_copy.h"\n#endif\n'
    if body.count(include)!=1:raise AssertionError('CE include changed: '+source)
    body=body.replace(include,'',1)
    if source.endswith('retail_async.c'):
        old='    memcpy(out, bytes, count);'
        new='    kui_retail_ce_payload_copy(out,bytes,count);'
    else:
        old='        memcpy(out, image->block + inside, take);'
        new='#ifdef KUI_RETAIL_CE\n        kui_retail_ce_payload_copy(out,image->block+inside,take);\n#else\n'+old+'\n#endif'
    if body.count(new)!=1:raise AssertionError('CE sink hunk changed: '+source)
    body=body.replace(new,old,1)
    if sha(body.encode())!=BASELINE_HASHES[source]:raise AssertionError('Historical source hash differs: '+source)
    return body
def run(command,**kwargs):
    return subprocess.run(command,cwd=ROOT,text=True,capture_output=True,
        env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0',UBSAN_OPTIONS='halt_on_error=1'),**kwargs)
def require(result,label):
    if result.returncode:raise AssertionError(label+'\n'+result.stdout[-2000:]+result.stderr)
    return result.stdout
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output',type=Path);p.add_argument('--toolchain',type=Path)
    a=p.parse_args();cc=os.environ.get('HOST_CC','cc')
    report=dict(schema='kui.generic-ce.virtual-vram-copy.v1',status='FAIL',
        baseline_ref=BASELINE,hardware_executed=False,source_sha256={
            s:sha((ROOT/s).read_bytes()) for s in (*SOURCES,'include/kui/retail_ce_payload_copy.h')},runs={},
        limits=['Existing fixture authors hardware, scheduler and guest mappings; no CE kernel or game executes.',
            'Sink instrumentation identifies memcpy selection; physical VRAM/MMU permissions remain hardware checks.'])
    with tempfile.TemporaryDirectory(prefix='kui-ce-payload-') as temporary:
        d=Path(temporary);h=d/'harness.c';h.write_text(HARNESS)
        old={}
        for source in ('src/loader/retail_async.c','src/core/retail_image.c'):
            body=old_source(source)
            path=d/Path(source).name;path.write_text(body);old[source]=path
        for variant in ('current','baseline'):
            binary=d/variant
            sources=[str(old[s]) if variant=='baseline' and s in old else s for s in SOURCES]
            require(run([cc,*FLAGS,*sources,str(h),'-o',str(binary)]),'build '+variant)
            report['runs'][variant]={}
            for case in ('ordinary','pio','synchronous'):
                result=run([str(binary),case])
                if variant=='baseline':
                    if result.returncode!=1 or 'generic CE virtual payload reached memcpy' not in result.stderr:
                        raise AssertionError('Old control failed to reproduce '+case+'\n'+result.stdout+result.stderr)
                    report['runs'][variant][case]=dict(rejected=True,reason=result.stderr.strip())
                else:report['runs'][variant][case]=json.loads(require(result,case))
        copy=d/'copy.c';copy.write_text(COPY_HARNESS.replace('"retail_vram_copy.h"',
            '"kui/retail_ce_payload_copy.h"').replace('native_vram_write','kui_retail_ce_vram_write'))
        hostflags=[cc,*FLAGS[:15],'-Iinclude']
        copybin=d/'copy';require(run([*hostflags,str(copy),'-o',str(copybin)]),'real copy build')
        report['real_halfword_copy']=json.loads(require(run([str(copybin)]),'real copy'))
        header=(ROOT/'include/kui/retail_ce_payload_copy.h').read_text()
        function=header[header.index('static inline void kui_retail_ce_payload_copy'):header.rindex('#endif')]
        policy=d/'policy.c';policy.write_text(POLICY.replace('FUNCTION',function))
        policybin=d/'policy';require(run([*hostflags,str(policy),'-o',str(policybin)]),'policy build')
        report['policy']=json.loads(require(run([str(policybin)]),'policy'))
        report['native_preservation']={}
        # Ask the real recipe for its fully inherited flags instead of
        # approximating the foreground/MMU profile's structural prerequisites.
        make_flags=require(run(['make','--no-print-directory','-s','-f','Makefile.native-ocram-bootstrap',
            '--eval=ce-copy-preservation-flags: ; @printf \'%s\\n\' \'$(RESIDENT_FLAGS)\'',
            'ce-copy-preservation-flags']),'effective native MMU flags')
        mmu_defines=tuple(x[2:] for x in shlex.split(make_flags) if x.startswith('-D'))
        report['native_mmu_effective_defines']=mmu_defines
        for name,defines in {'standard':(), 'background':('KUI_RETAIL_ASYNC=1','KUI_RETAIL_GD_ASYNC=1'),
            'native-mmu':mmu_defines}.items():
            for source in old:
                flags=[cc,'-E','-P','-Iinclude','-Isrc/loader',*['-D'+x for x in defines]]
                current=require(run([*flags,source]),'current preprocess')
                previous=require(run([*flags,str(old[source])]),'baseline preprocess')
                if current!=previous:raise AssertionError('Native preprocessing changed: '+name+'/'+source)
            report['native_preservation'][name]=True
        if a.toolchain:
            shcc=a.toolchain/'bin/sh-elf-gcc'
            shsource=d/'sink.c';shsource.write_text('#include "kui/retail_ce_payload_copy.h"\n'
                'void entry(unsigned char *d,const unsigned char *s,unsigned n) {kui_retail_ce_vram_write(d,s,n);}\n')
            elf=d/'sink.elf'
            require(run([str(shcc),'-Os','-m4-single','-ml','-ffreestanding','-fno-builtin',
                '-mfixed-range=fr0-fr15,fpul-fpul','-nostdlib','-Iinclude','-Wl,-e,_entry',
                '-Wl,-Ttext=0x8c004000',str(shsource),'-o',str(elf)]),'SH sink link')
            image=read_elf(elf);address,code,_=symbol_bytes(image,'_kui_retail_ce_vram_write',2)
            report['linked_halfword_sink']=audit_code(address,code)
        report['status']='PASS'
    if a.output:
        a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(report,indent=2))
if __name__=='__main__':main()
