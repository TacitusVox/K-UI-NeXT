#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The run reader's host check (docs/run-reader-spec.md section 10).

Builds run_check.c (beside this file) with the stand-alone reader's own
scheduler, cursor, image and GD code and src/experimental/sci3/sci3.c with
its runs, on the card/SCI/DMA model the reader's demand proof uses
(tests/test_retail_async.c through tests/test_retail_async_standalone.c,
tests/sci_stream_model.h, tests/sci3_demand_model.h), once with the undefined-
behaviour sanitizer and once with the address sanitizer as well, and runs
it. Host model only: no SD hardware, not a console result.

usage: run_check.py [--output DIR] [--cc CC] [--only ubsan|asan-ubsan]
  RUN_CHECK_ROOT   the tree with the sketch applied (default: the current directory)
  RUN_CHECK_C      another copy of run_check.c
  RUN_CHECK_FLAGS  -DRUN_CHECK_QUICK=1   leave out the sweep of lost-byte positions
                   -DRUN_CHECK_COUNT=1   no check: count what the design does with reads of
                                         several lengths (the COUNT lines of counts.txt)
                   -DRUN_CHECK_SEARCH=1  no check: look for reads whose last cache line
                                         would lengthen a reception
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(os.environ.get('RUN_CHECK_ROOT', '.')).resolve()
# The delivered runner's definitions, unchanged (tools/run_native_standalone_demand.py).
DEFINITIONS = ['KUI_SCI3=1', 'KUI_SCI3_RUN=1', 'KUI_ON_CONSOLE=1', 'KUI_NATIVE_READER_DIAGNOSTIC=1',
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
    (os.environ.get('RUN_CHECK_C', str(Path(__file__).resolve().with_name('run_check.c'))),
     ['-include', 'tests/sci3_demand_model.h',
      '-Dkui_sci_sd_healthy=sci3_demand_old_model_healthy', *os.environ.get('RUN_CHECK_FLAGS','').split()]),
    ('src/loader/retail_async.c', ['-Dkui_sci_stream_wait=run_check_wait']),
    ('src/experimental/sci3/sci3.c',
     ['-DSCI3_HOST=1', '-DSCI3_HOST_REGION=1', '-DKUI_SCI3=1',
      '-Dkui_sci_sd_acquire=sci3_real_acquire']),
    ('src/core/retail_cursor.c', []),
    ('src/core/retail_image.c', []),
    ('src/core/retail_gd.c', []),
]
BOUND = [unit for unit, _ in UNITS[1:]] + [
    'tests/test_retail_async.c', 'tests/sci_stream_model.h', 'tests/sci3_demand_model.h',
    'src/loader/native_standalone_reader.inc', 'src/loader/retail_async.h',
    'include/kui/native_standalone_reader.h', 'include/kui/native_sdk_sci_runtime.h',
    'src/loader/sci_stream.h', 'src/loader/sci_sd_bus.h', 'tests/run_sci3_demand.py']


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'build/run-check')
    parser.add_argument('--cc', default=os.environ.get('HOST_CC', 'cc'))
    parser.add_argument('--only', default='')
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    flags = ['-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-fno-omit-frame-pointer',
             '-fno-pie', '-fno-sanitize-recover=all', '-ffunction-sections', '-fdata-sections',
             '-Iinclude', '-Isrc/loader', '-Itests']
    results, logs = {}, []
    for mode in ([args.only] if args.only else ['ubsan', 'asan-ubsan']):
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
                (out / 'run-check.log').write_text('\n'.join(logs))
                raise SystemExit('FAIL compiling ' + unit + '\n' + built.stdout)
            objects.append(str(obj))
        exe = out / ('test-run-check-' + mode)
        linked = subprocess.run([args.cc, '-fsanitize=' + sanitize, '-no-pie', *objects,
                                 '-Wl,--gc-sections', '-o', str(exe)], cwd=ROOT, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        logs.append(mode + ' link\n' + linked.stdout)
        if linked.returncode:
            (out / 'run-check.log').write_text('\n'.join(logs))
            raise SystemExit('FAIL linking\n' + linked.stdout)
        env = dict(os.environ, ASAN_OPTIONS='detect_leaks=0', UBSAN_OPTIONS='halt_on_error=1')
        ran = subprocess.run([str(exe)], cwd=ROOT, env=env, text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        logs.append(mode + ' execution\n' + ran.stdout)
        (out / 'run-check.log').write_text('\n'.join(logs))
        if ran.returncode:
            raise SystemExit('FAIL ' + mode + ' (exit %d)\n' % ran.returncode + ran.stdout[-4000:])
        if 'RUN_CHECK_COUNT' in os.environ.get('RUN_CHECK_FLAGS', '') or \
           'RUN_CHECK_SEARCH' in os.environ.get('RUN_CHECK_FLAGS', ''):
            print(ran.stdout, end='')   # not a check: its lines are its result
            return
        rows = [line[len('RUN_CHECK_JSON '):] for line in ran.stdout.splitlines()
                if line.startswith('RUN_CHECK_JSON ')]
        if len(rows) != 1:
            raise SystemExit('FAIL: missing unique run check result')
        result = json.loads(rows[0])
        assert not result['hardware_executed']
        results[mode] = dict(result=result, executable=str(exe), sha256=sha(exe))
    receipt = dict(schema='kui.sci3.run-reader-host-model.v1', result='PASS',
        binder='structural SDK family', driver='src/experimental/sci3/sci3.c',
        transport='Explicit byte/card/SCI/DMA register model (tests/sci_stream_model.h with '
                  'SCI3 registers, tests/sci3_demand_model.h); no SD hardware',
        modes=results, source_sha256={name: sha(ROOT / name) for name in BOUND},
        console_compatibility_proved=False, hardware_executed=False)
    (out / 'run-check.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print('PASS run reader host checks:', {k: v['result'] for k, v in results.items()})


if __name__ == '__main__':
    main()
