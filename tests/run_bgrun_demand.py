#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The run reader's scheduler half on the host (docs/background-run-spec.md 6.4).

tests/run_sci3_demand.py's demand proof, the same units and definitions, with
KUI_BG_RUN=1 in every unit and tests/bgrun_demand.c (the test file with the
run hooks) in place of the test file: the real scheduler arms, takes and ends
runs on the card/SCI/DMA model. Host model only: no SD hardware, not a
console result. With --stop-step (Deep Fighter's reader, docs/cdda-deep-
fighter-run-reader.md) every unit is built with the stop step switch and
tests/bgrun_stop_step.c, which runs the same test and then the STEP cases.
With --wave (docs/pack-new-spec.md) every unit is built with reads into
AICA wave memory and tests/bgrun_wave.c, which adds the wave cases likewise.
With --music tests/bgrun_music_read.c adds raw reads of a music track.
usage: run_bgrun_demand.py [--stop-step | --wave | --music] [--output DIR] [--cc CC]
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tests'))
import run_sci3_demand as base  # noqa: E402

# sci3.c's kui_sci_run_next is renamed so that the test sees each look the
# scheduler makes (tests/bgrun_demand.c, the call rule's checks).
UNITS = [('tests/bgrun_demand.c', ['-Dkui_sci_sd_healthy=sci3_demand_old_model_healthy'])] + \
    [(unit, own + ['-Dkui_sci_run_next=bgrun_inner_run_next'] if unit == 'src/experimental/sci3/sci3.c' else own)
     for unit, own in base.UNITS if unit != 'tests/test_retail_async_standalone.c']
WAVE = ['KUI_NATIVE_GD_WAVE_DMA=1']
STOP_STEP = ['KUI_NATIVE_STOP_STEP=1', 'KUI_NATIVE_STREAM_REPORT=1']


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    variant = parser.add_mutually_exclusive_group()
    variant.add_argument('--stop-step', action='store_true')
    variant.add_argument('--wave', action='store_true')
    variant.add_argument('--music', action='store_true')
    parser.add_argument('--output', type=Path)
    parser.add_argument('--cc', default=os.environ.get('HOST_CC', 'cc'))
    args = parser.parse_args()
    out = (args.output or ROOT / ('build/bgrun-stop-step' if args.stop_step else 'build/bgrun-wave'
                                   if args.wave else 'build/bgrun-music' if args.music else 'build/bgrun-demand')).resolve()
    out.mkdir(parents=True, exist_ok=True)
    units = UNITS
    definitions = list(base.DEFINITIONS)
    if args.stop_step:
        units = [('tests/bgrun_stop_step.c' if unit == 'tests/bgrun_demand.c' else unit, own) for unit, own in UNITS]
        definitions += STOP_STEP
    if args.wave:
        units = [('tests/bgrun_wave.c' if unit == 'tests/bgrun_demand.c' else unit, own) for unit, own in UNITS]
        definitions += WAVE
    if args.music:
        units = [('tests/bgrun_music_read.c' if unit == 'tests/bgrun_demand.c' else unit, own) for unit, own in UNITS]
    flags = ['-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-fno-omit-frame-pointer',
             '-fno-pie', '-fno-sanitize-recover=all', '-ffunction-sections', '-fdata-sections',
             '-Iinclude', '-Isrc/loader', '-Itests', '-DKUI_BG_RUN=1']
    for mode in ('ubsan', 'asan-ubsan'):
        sanitize = 'undefined' if mode == 'ubsan' else 'address,undefined'
        extra = ['-DKUI_STANDALONE_DEMAND_ASAN=1'] if mode == 'asan-ubsan' else []
        objects = []
        for unit, own in units:
            obj = out / (mode + '-' + Path(unit).stem + '.o')
            command = [args.cc, *flags, '-fsanitize=' + sanitize, *['-D' + d for d in definitions],
                       *extra, *own, '-c', unit, '-o', str(obj)]
            built = subprocess.run(command, cwd=ROOT, text=True, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT)
            if built.returncode:
                raise SystemExit('FAIL compiling ' + unit + '\n' + built.stdout)
            objects.append(str(obj))
        exe = out / ('test-bgrun-demand-' + mode)
        linked = subprocess.run([args.cc, '-fsanitize=' + sanitize, '-no-pie', *objects,
                                 '-Wl,--gc-sections', '-o', str(exe)], cwd=ROOT, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        if linked.returncode:
            raise SystemExit('FAIL linking\n' + linked.stdout)
        env = dict(os.environ, ASAN_OPTIONS='detect_leaks=0', UBSAN_OPTIONS='halt_on_error=1')
        ran = subprocess.run([str(exe)], cwd=ROOT, env=env, text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        (out / (mode + '.log')).write_text(ran.stdout)
        if ran.returncode:
            raise SystemExit('FAIL ' + mode + ' (exit %d)\n' % ran.returncode + ran.stdout[-4000:])
        rows = [line for line in ran.stdout.splitlines() if line.startswith('BGRUN_DEMAND_JSON ')]
        if len(rows) != 1:
            raise SystemExit('FAIL: missing unique run demand result\n' + ran.stdout[-2000:])
        result = json.loads(rows[0][len('BGRUN_DEMAND_JSON '):])
        if args.stop_step:
            steps = [line for line in ran.stdout.splitlines() if line.startswith('BGRUN_STOP_STEP ')]
            if len(steps) != 1:
                raise SystemExit('FAIL: missing the STEP cases\n' + ran.stdout[-2000:])
            print('PASS', mode, steps[0])
        if args.wave:
            waves = [line for line in ran.stdout.splitlines() if line.startswith('BGRUN_WAVE ')]
            if len(waves) != 1:
                raise SystemExit('FAIL: missing the wave cases\n' + ran.stdout[-2000:])
            print('PASS', mode, waves[0])
        if args.music:
            music = [line for line in ran.stdout.splitlines() if line.startswith('BGRUN_MUSIC_READ ')]
            if len(music) != 1:
                raise SystemExit('FAIL: missing the music reads\n' + ran.stdout[-2000:])
            print('PASS', mode, music[0])
        print('PASS', mode, json.dumps(result))


if __name__ == '__main__':
    main()
