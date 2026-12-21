#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the run reader's return-page rows (docs/background-run-spec.md 10).

Runs the linked terminal report as check_native_stream_report.py does, on the
run reader's resident (Makefile.native-standalone-bgrun-test): SCI3's first
two SD rows, then the run reader's two rows in place of the third:
  RUN ARM SHORT BLK SKIP  the first four words of the scheduler's run counts
  RDR IRQ CALL WAIT       the engine's irq_blocks, call_blocks and waits
Labels, selected words and counts; no MMIO, no other call, no write but the
caller's stack; every counter unchanged. The engine counters' offset is
compiled with the recipe's own flags. A host check, not a console result.
"""
import argparse
import json
from pathlib import Path
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import check_native_stream_report as report
from check_native_stream_report import ReportCPU, check as reader_check, require
from test_native_dual_readers import object_section

RECIPE = 'Makefile.native-standalone-bgrun-test'
RUN_ROW = ('RUN ARM SHORT BLK SKIP', '_run', 4)
READER_ROW = 'RDR IRQ CALL WAIT'
READER_STATS = ('irq_blocks', 'call_blocks', 'waits')


def reader_stats_offset():
    compiler = shutil.which('sh-elf-gcc')
    require(compiler is not None, 'sh-elf-gcc must be on PATH for the reader counter layout')
    with tempfile.TemporaryDirectory(prefix='kui-bgrun-layout-') as temporary:
        directory = Path(temporary)
        flags_file = directory / 'flags'
        (directory / 'flags.mk').write_text('include ' + str(ROOT / RECIPE) + '\n' +
            'dump-bgrun-flags:\n\t$(file >' + str(flags_file) + ', $(RESIDENT_FLAGS))\n\t@true\n')
        subprocess.run(['make', '--no-print-directory', '-s', '-f', str(directory / 'flags.mk'),
                        'dump-bgrun-flags'], cwd=ROOT, check=True)
        flags = [x for x in shlex.split(flags_file.read_text()) if x.startswith(('-D', '-I'))]
        require('-DKUI_BG_RUN=1' in flags, 'The recipe does not build the run reader')
        source = directory / 'layout.c'
        binary = directory / 'layout.o'
        source.write_text('#include <stddef.h>\n#include "retail_async.h"\n' +
            'const uint32_t bgrun_layout[] __attribute__((section(".rodata.bgrun_layout"),used))={' +
            ','.join('offsetof(kui_retail_async_region_type,engine.stats.' + name + ')'
                     for name in READER_STATS) + '};\n')
        subprocess.run([compiler, '-std=c11', '-Os', '-m4-single', '-ml', '-ffreestanding', *flags,
                        '-c', str(source), '-o', str(binary)], cwd=ROOT, check=True)
        data = object_section(binary, '.rodata.bgrun_layout')
    require(len(data) == 4 * len(READER_STATS), 'Reader counter layout count differs')
    offsets = struct.unpack('<3I', data)
    require([at - offsets[0] for at in offsets] == [0, 4, 8], 'The reader counters are not three contiguous words')
    return offsets[0]


class RunReportCPU(ReportCPU):
    stats_offset = None

    def __init__(self, resident, layout, values, seed=0, mask=15, bank=0):
        super().__init__(resident, layout, values, seed, mask, bank)
        label, name, count = RUN_ROW
        address = self.symbols[name][0]
        words = tuple((0x2468ace1 * (i + 1) ^ seed) & 0xffffffff for i in range(count))
        for i, word in enumerate(words):
            self.write(address + 4 * i, word)
        self.run = (address, 32)
        # SCI3's third row (repairs) gives way to the run rows.
        require(self.expected[2][0] == 'SD FIX AHEAD DEFER', 'Unexpected base rows')
        at = report.REGION + self.stats_offset
        self.expected[2:] = [(label, words), (READER_ROW, tuple(self.read(at + 4 * i) for i in range(3)))]
        self.run_before = self.bytes_at(*self.run)
        self.writes = []

    def check(self):
        shown = super().check()
        require(self.bytes_at(*self.run) == self.run_before, 'Terminal report changed the run counts')
        return shown


def check(path):
    RunReportCPU.stats_offset = reader_stats_offset()
    original = report.ReportCPU
    report.ReportCPU = RunReportCPU
    try:
        result = reader_check(path, self_test=False)
    finally:
        report.ReportCPU = original
    return dict(schema='kui.bgrun.report.audit.v1', reader_stats_offset=RunReportCPU.stats_offset,
                actual_linked_report_cases=result['actual_linked_report_cases'],
                rows=[row['label'] for row in result['rows'][:2]] + [RUN_ROW[0], READER_ROW],
                no_transport_or_mmio_calls=True, counters_unchanged=True, hardware_executed=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('elf', type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(check(args.elf), indent=2))
    except (OSError, KeyError, ValueError, AssertionError) as error:
        parser.exit(2, 'Run reader report audit refused: ' + str(error) + '\n')


if __name__ == '__main__':
    main()
