#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The stand-alone reader's demand proof on SCI3, with the run reader's switch.

tests/run_sci3_demand.py of the repository (docs/sci3-spec.md 13.1, 15.5)
with two additions for docs/run-reader-spec.md section 10.4: the tree is
named by RUN_CHECK_ROOT (default: the current directory), and KUI_EXTRA_DEFS
adds definitions to every unit, so that the same proof runs with
KUI_EXTRA_DEFS='KUI_SCI3=1 KUI_SCI3_RUN=1'. Host model only: no SD hardware,
not a console result. usage: run_demand.py [--output DIR] [--cc CC]
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(os.environ.get("RUN_CHECK_ROOT", ".")).resolve()
# The delivered runner's definitions, unchanged (tools/run_native_standalone_demand.py).
DEFINITIONS = [*os.environ.get("KUI_EXTRA_DEFS", "").split(), 'KUI_ON_CONSOLE=1', 'KUI_NATIVE_READER_DIAGNOSTIC=1',
    'KUI_RETAIL_NATIVE_HYBRID=1', 'KUI_SCI_SD_NO_BLOCK=1', 'KUI_GENERAL_SCI_RESUME_FIX=1',
    'KUI_RETAIL_NATIVE_DISC_CHECK=1', 'KUI_RETAIL_NATIVE_DRIVE_STATE=1',
    'KUI_RETAIL_ASYNC_TEST=1', 'KUI_SCI_STREAM_TEST=1', 'KUI_RETAIL_ASYNC=1',
    'KUI_RETAIL_GD_ASYNC=1', 'KUI_RETAIL_TRANSPORT=1', 'KUI_RETAIL_LOW_RESIDENT=1',
    'KUI_NATIVE_REQUEST_TIMING=1', 'KUI_NATIVE_COOP_PUMP=1', 'KUI_NATIVE_IRQ_REARM=1',
    'KUI_NATIVE_LOADER_TIMELINE=1', 'KUI_NATIVE_SDK_SCI_ROUTE=1',
    'KUI_NATIVE_SDK_SCI_STRUCTURAL=1', 'KUI_NATIVE_STANDALONE_READER=1',
    'KUI_NATIVE_STANDALONE_STRUCTURAL=1']
# Each unit with what it adds. The old model's health answer is renamed so
# that SCI3's is the one the scheduler calls. The claim stays the test's
# (tests/sci3_demand_model.h says why), so SCI3's is renamed out of the way.
UNITS = [
    ('tests/test_retail_async_standalone.c',
     ['-include', 'tests/sci3_demand_model.h',
      '-Dkui_sci_sd_healthy=sci3_demand_old_model_healthy']),
    ('src/loader/retail_async.c', []),
    ('src/experimental/sci3/sci3.c',
     ['-DSCI3_HOST=1', '-DSCI3_HOST_REGION=1', '-DKUI_SCI3=1',
      '-Dkui_sci_sd_acquire=sci3_real_acquire']),
    ('src/core/retail_cursor.c', []),
    ('src/core/retail_image.c', []),
    ('src/core/retail_gd.c', []),
]
BOUND = [unit for unit, _ in UNITS] + [
    'tests/test_retail_async.c', 'tests/sci_stream_model.h', 'tests/sci3_demand_model.h',
    'src/loader/native_standalone_reader.inc', 'src/loader/retail_async.h',
    'include/kui/native_standalone_reader.h', 'include/kui/native_sdk_sci_runtime.h',
    'src/loader/sci_stream.h', 'src/loader/sci_sd_bus.h', 'tests/run_sci3_demand.py']


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'build/sci3-demand')
    parser.add_argument('--cc', default=os.environ.get('HOST_CC', 'cc'))
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    flags = ['-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-fno-omit-frame-pointer',
             '-fno-pie', '-fno-sanitize-recover=all', '-ffunction-sections', '-fdata-sections',
             '-Iinclude', '-Isrc/loader', '-Itests']
    results, logs = {}, []
    for mode in ('ubsan', 'asan-ubsan'):
        sanitize = 'undefined' if mode == 'ubsan' else 'address,undefined'
        extra = ['-DKUI_STANDALONE_DEMAND_ASAN=1'] if mode == 'asan-ubsan' else []
        objects = []
        for unit, own in UNITS:
            obj = out / (mode + '-' + Path(unit).stem + '.o')
            command = [args.cc, *flags, '-fsanitize=' + sanitize, *['-D' + d for d in DEFINITIONS],
                       *extra, *own, '-c', unit, '-o', str(obj)]
            built = subprocess.run(command, cwd=ROOT, text=True, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT)
            logs.append(mode + ' ' + unit + '\n' + ' '.join(command) + '\n' + built.stdout)
            if built.returncode:
                (out / 'sci3-demand.log').write_text('\n'.join(logs))
                raise SystemExit('FAIL compiling ' + unit + '\n' + built.stdout)
            objects.append(str(obj))
        exe = out / ('test-sci3-demand-' + mode)
        linked = subprocess.run([args.cc, '-fsanitize=' + sanitize, '-no-pie', *objects,
                                 '-Wl,--gc-sections', '-o', str(exe)], cwd=ROOT, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        logs.append(mode + ' link\n' + linked.stdout)
        if linked.returncode:
            (out / 'sci3-demand.log').write_text('\n'.join(logs))
            raise SystemExit('FAIL linking\n' + linked.stdout)
        env = dict(os.environ, ASAN_OPTIONS='detect_leaks=0', UBSAN_OPTIONS='halt_on_error=1')
        ran = subprocess.run([str(exe)], cwd=ROOT, env=env, text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        logs.append(mode + ' execution\n' + ran.stdout)
        (out / 'sci3-demand.log').write_text('\n'.join(logs))
        if ran.returncode:
            raise SystemExit('FAIL ' + mode + ' (exit %d)\n' % ran.returncode + ran.stdout[-4000:])
        rows = [line[len('STANDALONE_DEMAND_JSON '):] for line in ran.stdout.splitlines()
                if line.startswith('STANDALONE_DEMAND_JSON ')]
        if len(rows) != 1:
            raise SystemExit('FAIL: missing unique demand test result')
        result = json.loads(rows[0])
        # The delivered runner's own expectations, unchanged.
        assert result['byte_exact_requests'] >= 10
        assert result['route_loss_cases'] == 5 and result['cancel_cases'] == 3
        assert result['pio_bounded_entries'] > 100 and not result['hardware_executed']
        results[mode] = dict(result=result, executable=str(exe), sha256=sha(exe))
    receipt = dict(schema='kui.sci3.standalone-reader-demand-model.v1', result='PASS',
        binder='structural SDK family', driver='src/experimental/sci3/sci3.c',
        transport='Explicit byte/card/SCI/DMA register model (tests/sci_stream_model.h with '
                  'SCI3 registers, tests/sci3_demand_model.h); no SD hardware',
        modes=results, source_sha256={name: sha(ROOT / name) for name in BOUND},
        console_compatibility_proved=False, hardware_executed=False)
    (out / 'sci3-demand.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print('PASS SCI3 stand-alone demand models:', {k: v['result'] for k, v in results.items()})


if __name__ == '__main__':
    main()
