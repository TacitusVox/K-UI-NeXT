#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Checks of the run probe's test reader (Makefile.native-standalone-runprobe-test).

The link itself proves the renames: run_probe.c defines the four public names
whose originals were renamed, so a missed rename is a duplicate definition.
This checks that the probe's state and its interrupt front were linked, then
runs the linked terminal report as check_native_stream_report.py does, with
the probe's three rows in front of the reader's three: labels, selected
words and counts, no MMIO, no other call, no write but the caller's stack,
and the reader's and the probe's counters unchanged.
"""
import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'tools'), str(ROOT / 'tests')]
import check_native_stream_report as report
from check_native_stream_report import ReportCPU, check as reader_check, require
from check_vmu_native_worker_gateway import read_elf

PROBE_ROWS = (('RUN ARM IRQ FOR SKIP BYTES', '_run', 5),
              ('CUT KB 0 1 2 4 8 16 32 FULL', '_cut', 4),
              ('LIVE KB 0 1 2 4 8 16 32', '_live', 4))
LINKED = ('_kui_run_probe_inner_dispatch', '_kui_retail_sdk_sci_dispatch',
          '_candidates', '_state', '_ours', '_sink', '_run', '_cut', '_live')


class ProbeReportCPU(ReportCPU):
    def __init__(self, resident, layout, values, seed=0, mask=15, bank=0):
        super().__init__(resident, layout, values, seed, mask, bank)
        self.probe = []
        for n, (label, name, count) in enumerate(PROBE_ROWS):
            address = self.symbols[name][0]
            words = tuple((0x2468ace1 * (n * 8 + i + 1) ^ seed) & 0xffffffff for i in range(count))
            for i, word in enumerate(words):
                self.write(address + 4 * i, word)
            self.probe.append((address, 4 * count))
            self.expected.insert(n, (label, words))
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
    original = report.ReportCPU
    report.ReportCPU = ProbeReportCPU
    try:
        result = reader_check(path, self_test=False)
    finally:
        report.ReportCPU = original
    return dict(schema='kui.run-probe.report.audit.v1', linked=list(LINKED),
                actual_linked_report_cases=result['actual_linked_report_cases'],
                rows=[label for label, _, _ in PROBE_ROWS] + [row['label'] for row in result['rows']],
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
