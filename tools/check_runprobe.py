#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Checks of the run probe's test reader (Makefile.native-standalone-runprobe-test).

The link itself proves the renames: run_probe.c defines the four public names
whose originals were renamed, so a missed rename is a duplicate definition.
This checks that the probe's state and its interrupt front were linked, then
runs the linked terminal report as check_native_stream_report.py does, with
the probe's three rows in front of the reader's three: labels, selected
words and counts, no MMIO, no other call, no write but the caller's stack,
and the reader's and the probe's counters unchanged. The probe's third row
is the reader's own block, wait, level and interrupt counts, five contiguous
words of its engine, located by an offsetof compiled with the recipe's flags.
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
from check_vmu_native_worker_gateway import read_elf
from test_native_dual_readers import object_section

RECIPE = 'Makefile.native-standalone-runprobe-test'
# The probe's own rows: label, symbol, byte offset in it, words.
PROBE_ROWS = (('RUN ARM IRQ REQ PASS BYTES', '_probe', 0, 5),
              ('CUT KB 0 1 2 4 8 16 32 F LATE', '_probe', 20, 5))
READER_ROW = 'RDR IRQ CALL WAIT LVL INT'
READER_STATS = ('irq_blocks', 'call_blocks', 'waits', 'execs', 'exec_int')
LINKED = ('_kui_run_probe_inner_dispatch', '_kui_retail_sdk_sci_dispatch', '_probe', '_sink')


def reader_stats_offset():
    """The engine counters' offset in the region, compiled with the recipe's flags."""
    compiler = shutil.which('sh-elf-gcc')
    require(compiler is not None, 'sh-elf-gcc must be on PATH for the reader counter layout')
    with tempfile.TemporaryDirectory(prefix='kui-runprobe-layout-') as temporary:
        directory = Path(temporary)
        flags_file = directory / 'flags'
        (directory / 'flags.mk').write_text('include ' + str(ROOT / RECIPE) + '\n' +
            'dump-probe-flags:\n\t$(file >' + str(flags_file) + ', $(RESIDENT_FLAGS))\n\t@true\n')
        subprocess.run(['make', '--no-print-directory', '-s', '-f', str(directory / 'flags.mk'),
                        'dump-probe-flags'], cwd=ROOT, check=True)
        flags = [x for x in shlex.split(flags_file.read_text()) if x.startswith(('-D', '-I'))]
        source = directory / 'layout.c'
        binary = directory / 'layout.o'
        source.write_text('#include <stddef.h>\n#include "retail_async.h"\n' +
            'const uint32_t probe_layout[] __attribute__((section(".rodata.probe_layout"),used))={' +
            ','.join('offsetof(kui_retail_async_region_type,engine.stats.' + name + ')'
                     for name in READER_STATS) + '};\n')
        subprocess.run([compiler, '-std=c11', '-Os', '-m4-single', '-ml', '-ffreestanding', *flags,
                        '-c', str(source), '-o', str(binary)], cwd=ROOT, check=True)
        data = object_section(binary, '.rodata.probe_layout')
    require(len(data) == 4 * len(READER_STATS), 'Reader counter layout count differs')
    offsets = struct.unpack('<5I', data)
    require([at - offsets[0] for at in offsets] == [0, 4, 8, 12, 16],
            'The reader counters are not five contiguous words')
    return offsets[0]


class ProbeReportCPU(ReportCPU):
    stats_offset = None

    def __init__(self, resident, layout, values, seed=0, mask=15, bank=0):
        super().__init__(resident, layout, values, seed, mask, bank)
        self.probe = []
        for n, (label, name, offset, count) in enumerate(PROBE_ROWS):
            address = self.symbols[name][0] + offset
            words = tuple((0x2468ace1 * (n * 8 + i + 1) ^ seed) & 0xffffffff for i in range(count))
            for i, word in enumerate(words):
                self.write(address + 4 * i, word)
            self.probe.append((address, 4 * count))
            self.expected.insert(n, (label, words))
        # The reader's own counters lie in the region, already filled by the
        # base model; the report must show those five words and change none.
        at = report.REGION + self.stats_offset
        self.expected.insert(len(PROBE_ROWS), (READER_ROW, tuple(self.read(at + 4 * i) for i in range(5))))
        self.probe_before = [self.bytes_at(a, c) for a, c in self.probe]
        self.writes = []

    def callee(self):
        require(self.pc in self.targets, 'Terminal report called transport or an unexpected helper')
        label = []
        for at in range(64):
            byte = self.read(self.r[4] + at, 1)
            if not byte:
                break
            label.append(byte)
        else:
            raise ValueError('Unbounded counter label')
        count = self.r[6]
        require(0 < count <= 5, 'Terminal row count escaped the display row')
        self.shown.append((bytes(label).decode('ascii'), tuple(self.read(self.r[5] + 4 * i) for i in range(count))))
        continuation = self.pr
        for i in range(8):
            self.r[i] = (0x913579bd + i * 0x13579bd + len(self.shown)) & 0xffffffff
        self.pr = continuation; self.sr ^= 1; self.pc = continuation

    def check(self):
        shown = super().check()
        require([self.bytes_at(a, c) for a, c in self.probe] == self.probe_before,
                'Terminal report changed the probe counters')
        return shown


def check(path):
    resident = read_elf(path)
    missing = [name for name in LINKED if name not in resident[4]]
    require(not missing, 'Probe symbols missing: ' + ', '.join(missing))
    require(resident[4]['_kui_run_probe_inner_dispatch'][0] != resident[4]['_kui_retail_sdk_sci_dispatch'][0],
            'The interrupt front is not in front of the reader dispatch')
    ProbeReportCPU.stats_offset = reader_stats_offset()
    original = report.ReportCPU
    report.ReportCPU = ProbeReportCPU
    try:
        result = reader_check(path, self_test=False)
    finally:
        report.ReportCPU = original
    return dict(schema='kui.run-probe.report.audit.v2', linked=list(LINKED),
                reader_stats_offset=ProbeReportCPU.stats_offset,
                actual_linked_report_cases=result['actual_linked_report_cases'],
                rows=[label for label, _, _, _ in PROBE_ROWS] + [READER_ROW] +
                     [row['label'] for row in result['rows']],
                no_transport_or_mmio_calls=True, reader_and_probe_counters_unchanged=True,
                hardware_executed=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('elf', type=Path)
    args = parser.parse_args()
    try:
        print(json.dumps(check(args.elf), indent=2))
    except (OSError, KeyError, ValueError, AssertionError) as error:
        parser.exit(2, 'Run probe audit refused: ' + str(error) + '\n')


if __name__ == '__main__':
    main()
