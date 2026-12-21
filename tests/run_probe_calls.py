#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The run probe's call rules on the host (tests/test_run_probe_calls.c).

Builds src/experimental/runprobe/run_probe.c with RUN_PROBE_HOST, the
recipe's reader definitions (Makefile.native-standalone-runprobe-test) and the
host layout of the reader's region, twice: with UBSan and with ASan+UBSan.
Host model only: no SD hardware, not a console result.
usage: run_probe_calls.py [--output DIR] [--cc CC]
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
# The console recipe's definitions for run_probe.c, with the host's region
# layout (KUI_RETAIL_ASYNC_TEST) and the probe's register seams.
DEFINITIONS = ['KUI_ON_CONSOLE=1', 'KUI_GENERAL_SCI_RESUME_FIX=1', 'KUI_NATIVE_COOP_PUMP=1',
    'KUI_NATIVE_IRQ_REARM=1', 'KUI_NATIVE_LOADER_TIMELINE=1', 'KUI_NATIVE_READER_DIAGNOSTIC=1',
    'KUI_NATIVE_REQUEST_TIMING=1', 'KUI_NATIVE_SDK_SCI_ROUTE=1', 'KUI_NATIVE_SDK_SCI_STRUCTURAL=1',
    'KUI_NATIVE_STANDALONE_MAP128=1', 'KUI_NATIVE_STANDALONE_READER=1',
    'KUI_NATIVE_STANDALONE_STRUCTURAL=1', 'KUI_NATIVE_STREAM_REPORT=1', 'KUI_RETAIL_ASYNC=1',
    'KUI_RETAIL_FAST_IO=1', 'KUI_RETAIL_GD_ASYNC=1', 'KUI_RETAIL_LOW_RESIDENT=1',
    'KUI_RETAIL_MANIFEST_SLOTS=128', 'KUI_RETAIL_NATIVE_DISC_CHECK=1',
    'KUI_RETAIL_NATIVE_DRIVE_STATE=1', 'KUI_RETAIL_NATIVE_HYBRID=1', 'KUI_RETAIL_TRANSPORT=1',
    'KUI_SCI3=1', 'KUI_SCI_SD_NO_BLOCK=1', 'KUI_RETAIL_ASYNC_TEST=1', 'RUN_PROBE_HOST=1']
UNITS = ['tests/test_run_probe_calls.c', 'src/experimental/runprobe/run_probe.c']
BOUND = UNITS + ['src/loader/retail_async.h', 'src/loader/sci_stream.h',
                 'include/kui/gd_service.h', 'tests/run_probe_calls.py']


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=ROOT / 'build/run-probe-calls')
    parser.add_argument('--cc', default=os.environ.get('HOST_CC', 'cc'))
    args = parser.parse_args()
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=True)
    flags = ['-std=c11', '-O1', '-g', '-Wall', '-Wextra', '-Werror', '-fno-omit-frame-pointer',
             '-fno-pie', '-fno-sanitize-recover=all', '-Iinclude', '-Isrc/loader']
    results, logs = {}, []
    for mode in ('ubsan', 'asan-ubsan'):
        sanitize = 'undefined' if mode == 'ubsan' else 'address,undefined'
        objects = []
        for unit in UNITS:
            obj = out / (mode + '-' + Path(unit).stem + '.o')
            command = [args.cc, *flags, '-fsanitize=' + sanitize, *['-D' + d for d in DEFINITIONS],
                       '-c', unit, '-o', str(obj)]
            built = subprocess.run(command, cwd=ROOT, text=True, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT)
            logs.append(mode + ' ' + unit + '\n' + ' '.join(command) + '\n' + built.stdout)
            if built.returncode:
                (out / 'run-probe-calls.log').write_text('\n'.join(logs))
                raise SystemExit('FAIL compiling ' + unit + '\n' + built.stdout)
            objects.append(str(obj))
        exe = out / ('test-run-probe-calls-' + mode)
        linked = subprocess.run([args.cc, '-fsanitize=' + sanitize, '-no-pie', *objects,
                                 '-o', str(exe)], cwd=ROOT, text=True,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        logs.append(mode + ' link\n' + linked.stdout)
        if linked.returncode:
            (out / 'run-probe-calls.log').write_text('\n'.join(logs))
            raise SystemExit('FAIL linking\n' + linked.stdout)
        env = dict(os.environ, ASAN_OPTIONS='detect_leaks=0', UBSAN_OPTIONS='halt_on_error=1')
        ran = subprocess.run([str(exe)], cwd=ROOT, env=env, text=True,
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        logs.append(mode + ' execution\n' + ran.stdout)
        (out / 'run-probe-calls.log').write_text('\n'.join(logs))
        if ran.returncode:
            raise SystemExit('FAIL ' + mode + ' (exit %d)\n' % ran.returncode + ran.stdout[-4000:])
        rows = [line[len('RUN_PROBE_CALLS_JSON '):] for line in ran.stdout.splitlines()
                if line.startswith('RUN_PROBE_CALLS_JSON ')]
        if len(rows) != 1:
            raise SystemExit('FAIL: missing unique run probe call result')
        result = json.loads(rows[0])
        assert result['result'] == 'PASS' and result['failures'] == 0
        assert result['cases'] >= 12 and result['probes'] >= 10 and not result['hardware_executed']
        results[mode] = dict(result=result, executable=str(exe), sha256=sha(exe))
    receipt = dict(schema='kui.run-probe.calls.host.v1', result='PASS',
        model='Recording stubs for the reader; plain structures for the SCI, channel 1 and '
              'port A; a model of SCI3\'s end of a reception. No SD hardware.',
        modes=results, source_sha256={name: sha(ROOT / name) for name in BOUND},
        console_compatibility_proved=False, hardware_executed=False)
    (out / 'run-probe-calls.json').write_text(json.dumps(receipt, indent=2) + '\n')
    print('PASS run probe call rules:', {k: v['result']['cases'] for k, v in results.items()})


if __name__ == '__main__':
    main()
