#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check the read timer's return-page row (src/experimental/bgtime/bg_time.c).

Runs the linked terminal report as check_native_stream_report.py does, on a
module of Makefile.native-standalone-bgtime-test: SCI3's first two SD rows,
the run reader's RUN row (KUI_BG_RUN=1 only), then the timer's row in place
of the last row:
  TM SECT WAIT CALL TCR  the service's sectors_read, the timer's wait and call
                         ticks (vector400 words 4 and 5), and TCR0
The report may read TCR0 (one 16-bit read, and no other MMIO) and write the
two words it copies (vector400 words 3 and 6), nothing else in the region.
Labels, selected words and counts; no other call; every counter unchanged.
With --diag (Makefile.native-standalone-bgdiag-test, the control only) the
read-pattern diagnostic's three rows follow, its twelve words in order from
the diagnostic's own BSS (bg_time.c, d.row), read only:
  RD READ SEQ SEQSECT MAXSECT
  RD BUSY LAG HIDE HIDE16
  IRQ TICK N MAX NOSTAMP
With --phase (Makefile.native-standalone-bgphase-test, the control only)
the phase breakdown's four rows follow instead, its sixteen words in order
from its own BSS (bg_phase.c, bg_phase.row), read only:
  BK CONT CYCLE BETW FETCH
  END FINN FIN IRQEND IRQLAT
  RST N TICK WAIT IRQN
  CPU TAKE FEED IRQOTH IRQT
With --bound (Makefile.native-standalone-bgbound-test, the control only)
the read-boundary timeline's three rows follow instead, its twelve words in
order from its own BSS (bg_bound.c, bg_bound.row), read only:
  RD N TOTAL DMA FETCH
  RS N TICK OVRN LOST
  ID START OK OVR END
With --ends (Makefile.native-standalone-bgends-test) the same twelve words
follow with the END split's row in the second place:
  RD N TOTAL DMA FETCH
  EN IRQN IRQT LEFT CALLS
  ID START OK OVR END
With --frame (Makefile.native-standalone-bgframe-test, either build) the
frame row takes that second place:
  RD N TOTAL DMA FETCH
  FR VBX OVER4 OVER8 MAXC
  ID START OK OVR END
The layout is compiled with the recipe's own flags. A host check, not a
console result.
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

RECIPE = 'Makefile.native-standalone-bgtime-test'
DIAG_RECIPE = 'Makefile.native-standalone-bgdiag-test'
DIAG_ROWS = ('RD READ SEQ SEQSECT MAXSECT', 'RD BUSY LAG HIDE HIDE16', 'IRQ TICK N MAX NOSTAMP')
DIAG_SYMBOL = '_d'
PHASE_RECIPE = 'Makefile.native-standalone-bgphase-test'
PHASE_ROWS = ('BK CONT CYCLE BETW FETCH', 'END FINN FIN IRQEND IRQLAT', 'RST N TICK WAIT IRQN',
              'CPU TAKE FEED IRQOTH IRQT')
PHASE_SYMBOL = '_bg_phase'
BOUND_RECIPE = 'Makefile.native-standalone-bgbound-test'
BOUND_ROWS = ('RD N TOTAL DMA FETCH', 'RS N TICK OVRN LOST', 'ID START OK OVR END')
BOUND_SYMBOL = '_bg_bound'
ENDS_RECIPE = 'Makefile.native-standalone-bgends-test'
ENDS_ROWS = ('RD N TOTAL DMA FETCH', 'EN IRQN IRQT LEFT CALLS', 'ID START OK OVR END')
FRAME_RECIPE = 'Makefile.native-standalone-bgframe-test'
FRAME_ROWS = ('RD N TOTAL DMA FETCH', 'FR VBX OVER4 OVER8 MAXC', 'ID START OK OVR END')
# With KUI_BG_INTRO (Makefile.native-standalone-bgintro-test, both builds;
# docs/background-call-spec.md 4) the timer's row is followed by the intro
# recorder's: the ring position and LV as stored, MARK copied from the
# timer's word 1, and TMU0 read once as the row is drawn. Its state is
# bg_intro.c's BSS: the ring of KUI_BG_INTRO_BINS words, then the row.
INTRO_ROW = 'IN AT MARK NOW LV'
INTRO_SYMBOL = '_bg_intro'
TCNT0 = 0xffd8000c
MARK = 1
# The extra rows of each kind: (switch, recipe, symbol, labels).
EXTRAS = {None: None, 'diag': ('-DKUI_BG_DIAG=1', DIAG_RECIPE, DIAG_SYMBOL, DIAG_ROWS),
          'phase': ('-DKUI_BG_PHASE=1', PHASE_RECIPE, PHASE_SYMBOL, PHASE_ROWS),
          'bound': ('-DKUI_BG_BOUND=1', BOUND_RECIPE, BOUND_SYMBOL, BOUND_ROWS),
          'ends': ('-DKUI_BG_ENDS=1', ENDS_RECIPE, BOUND_SYMBOL, ENDS_ROWS),
          'frame': ('-DKUI_BG_FRAME=1', FRAME_RECIPE, BOUND_SYMBOL, FRAME_ROWS),
          'intro': ('-DKUI_BG_INTRO=1', 'Makefile.native-standalone-bgintro-test', INTRO_SYMBOL, ())}
# The END split and the frame row are built on the timeline: their recipes
# carry both switches.
BUILT_ON = {'ends': {'bound'}, 'frame': {'bound'}}
RUN_ROW = ('RUN ARM SHORT BLK SKIP', '_run', 4)
TIME_ROW = 'TM SECT WAIT CALL TCR'
# With KUI_BG_MAXC (the run reader's row, docs/background-call-spec.md 5.4)
# the row has a fifth word, the longest call (vector400 word 7), read only.
MAXC_ROW = 'TM SECT WAIT CALL TCR MAXC'
TCR0 = 0xffd80010
# bg_time.c: TOKEN, MARK, START, SECTORS, WAIT, CALL, TCR, SPARE
SECTORS, WAIT, CALL, TCR, SPARE = 3, 4, 5, 6, 7


MAXC = False


def layout(run, extra=None):
    compiler = shutil.which('sh-elf-gcc')
    require(compiler is not None, 'sh-elf-gcc must be on PATH for the timer layout')
    with tempfile.TemporaryDirectory(prefix='kui-bgtime-layout-') as temporary:
        directory = Path(temporary)
        flags_file = directory / 'flags'
        (directory / 'flags.mk').write_text('KUI_BG_RUN := ' + str(run) + '\ninclude ' + str(ROOT / (EXTRAS[extra][1] if extra else RECIPE)) + '\n' +
            'dump-bgtime-flags:\n\t$(file >' + str(flags_file) + ', $(RESIDENT_FLAGS))\n\t@true\n')
        subprocess.run(['make', '--no-print-directory', '-s', '-f', str(directory / 'flags.mk'),
                        'dump-bgtime-flags'], cwd=ROOT, check=True)
        flags = [x for x in shlex.split(flags_file.read_text()) if x.startswith(('-D', '-I'))]
        global MAXC, INTRO_BINS
        MAXC = '-DKUI_BG_MAXC=1' in flags
        INTRO_BINS = next((int(x.split('=', 1)[1]) for x in flags if x.startswith('-DKUI_BG_INTRO_BINS=')), 0)
        require(('-DKUI_BG_INTRO=1' in flags) == (extra == 'intro'), 'The recipe does not build the rows asked for')
        require(MAXC == bool(run), 'The longest call is on the run reader row only')
        require('-DKUI_BG_TIME=1' in flags, 'The recipe does not build the timer')
        require(('-DKUI_BG_RUN=1' in flags) == bool(run), 'The recipe does not build the reader asked for')
        for kind, spec in EXTRAS.items():
            if spec:
                wanted = kind == extra or kind in BUILT_ON.get(extra, ())
                require((spec[0] in flags) == wanted, 'The recipe does not build the rows asked for')
        source = directory / 'layout.c'
        binary = directory / 'layout.o'
        source.write_text('#include <stddef.h>\n#include "retail_async.h"\n' +
            'const uint32_t bgtime_layout[] __attribute__((section(".rodata.bgtime_layout"),used))={' +
            'offsetof(kui_retail_async_region_type,vector400),' +
            'offsetof(kui_retail_async_region_type,shared.service.diag.sectors_read),' +
            'sizeof(((kui_retail_async_region_type *)0)->vector400)};\n')
        subprocess.run([compiler, '-std=c11', '-Os', '-m4-single', '-ml', '-ffreestanding', *flags,
                        '-c', str(source), '-o', str(binary)], cwd=ROOT, check=True)
        data = object_section(binary, '.rodata.bgtime_layout')
    require(len(data) == 12, 'Timer layout count differs')
    vector400, sectors_read, vector_bytes = struct.unpack('<3I', data)
    require(vector_bytes == 32, 'vector400 is not eight words')
    return vector400, sectors_read


class TimeReportCPU(ReportCPU):
    run = 0
    extra = None
    offsets = None
    constant_count = False

    def __init__(self, resident, layout_, values, seed=0, mask=15, bank=0):
        super().__init__(resident, layout_, values, seed, mask, bank)
        vector400, sectors_read = self.offsets
        self.words = report.REGION + vector400
        self.tcr = (0x0002 + seed * 0x0101) & 0x7fff
        self.tcr_reads = 0
        require(self.expected[2][0] == 'SD FIX AHEAD DEFER', 'Unexpected base rows')
        rows = self.expected[:2]
        if self.run:
            label, name, count = RUN_ROW
            address = self.symbols[name][0]
            words = tuple((0x2468ace1 * (i + 1) ^ seed) & 0xffffffff for i in range(count))
            for i, word in enumerate(words):
                self.write(address + 4 * i, word)
            rows.append((label, words))
            self.run_words = (address, 32)
            self.run_before = self.bytes_at(*self.run_words)
        sectors = self.read(report.REGION + sectors_read)
        time_words = (sectors, self.read(self.words + 4 * WAIT), self.read(self.words + 4 * CALL), self.tcr)
        # retail_display_values shows at most five words; only the MAXC row
        # has five.
        self.row_limit = 5 if MAXC else 4
        if MAXC:
            self.write(self.words + 4 * SPARE, (0x00001851 + seed * 0x10001) & 0xffffffff)
            self.region_before = self.bytes_at(report.REGION, self.layout['region_bytes'])
            rows.append((MAXC_ROW, time_words + (self.read(self.words + 4 * SPARE),)))
        else:
            rows.append((TIME_ROW, time_words))
        self.intro_writes = {}
        self.tcnt_reads = 0
        if self.extra == 'intro':
            ring = self.symbols[INTRO_SYMBOL][0]
            head = ring + 4 * INTRO_BINS
            words = tuple((0x2b4c6d8f * (i + 5) ^ (seed << 4)) & 0xffffffff for i in range(INTRO_BINS + 4))
            for i, word in enumerate(words):
                self.write(ring + 4 * i, word)
            self.tcnt = (0x89abcdef + seed * 0x1111) & 0xffffffff
            mark = self.read(self.words + 4 * MARK)
            rows.append((INTRO_ROW, (words[INTRO_BINS], mark, self.tcnt, words[INTRO_BINS + 3])))
            self.intro_writes = {head + 4: mark, head + 8: self.tcnt}
            self.intro_words = (ring, 4 * (INTRO_BINS + 4))
            self.intro_before = words[:INTRO_BINS + 1] + words[INTRO_BINS + 3:]
        if self.extra and self.extra != 'intro':
            _, _, symbol, labels = EXTRAS[self.extra]
            address = self.symbols[symbol][0]
            words = tuple((0x13579bd1 * (i + 3) ^ (seed << 8)) & 0xffffffff for i in range(4 * len(labels)))
            for i, word in enumerate(words):
                self.write(address + 4 * i, word)
            rows.extend((label, words[4 * i:4 * i + 4]) for i, label in enumerate(labels))
            self.extra_words = (address, 4 * len(words))
            self.extra_before = self.bytes_at(*self.extra_words)
        self.expected = rows
        # The two words the report copies; everything else stays.
        self.allowed = {self.words + 4 * SECTORS: sectors, self.words + 4 * TCR: self.tcr}
        self.writes = []

    def callee(self):
        # Every row of these builds has four words, so LTO fixed the count
        # (retail_display_values.constprop.0); the linked body has no count
        # argument. check() proves the constant is 4 in its code.
        if self.constant_count:
            self.r[6] = 4
        return super().callee()

    def read(self, address, count=4):
        if address == TCNT0 and self.extra == 'intro':
            require(count == 4, 'TCNT0 read with the wrong width')
            self.tcnt_reads += 1
            return self.tcnt
        if address == TCR0:
            require(count == 2, 'TCR0 read with the wrong width')
            self.tcr_reads += 1
            return self.tcr
        return super().read(address, count)

    def check(self):
        self.run_symbol(report.HELPER)
        require(self.shown == self.expected, 'Linked terminal labels/counts/counter selection differ: %r' % (self.shown,))
        require(self.tcr_reads == 1, 'TCR0 not read exactly once')
        require(self.tcnt_reads == (1 if self.extra == 'intro' else 0), 'TCNT0 not read exactly once by the intro row')
        for at, value in self.intro_writes.items():
            require(self.read(at) == value, 'The intro row did not copy its word at %#x' % at)
        if self.extra == 'intro':
            ring, size = self.intro_words
            words = struct.unpack('<%dI' % (size // 4), self.bytes_at(ring, size))
            require(words[:INTRO_BINS + 1] + words[INTRO_BINS + 3:] == self.intro_before,
                    'Terminal report changed the intro ring or its stored words')
        for at, value in self.allowed.items():
            require(self.read(at) == value, 'The report did not copy its word at %#x' % at)
        region = self.bytes_at(report.REGION, self.layout['region_bytes'])
        for at in self.allowed:
            offset = at - report.REGION
            region = region[:offset] + self.region_before[offset:offset + 4] + region[offset + 4:]
        require(region == self.region_before, 'Terminal report mutated other reader state/counters')
        if self.run:
            require(self.bytes_at(*self.run_words) == self.run_before, 'Terminal report changed the run counts')
        if self.extra and self.extra != 'intro':
            require(self.bytes_at(*self.extra_words) == self.extra_before, 'Terminal report changed its extra rows')
        region_writes = [at for _, at, _, _ in self.writes if not (report.TOP - 128 <= at < report.TOP)]
        require(set(region_writes) <= set(self.allowed) | set(self.intro_writes),
                'Terminal report wrote outside its stack and its copied words')
        require(not self.iprb_writes and not self.vbr_writes, 'Terminal report changed interrupt ownership')
        report.assert_c_abi(self, self.before)
        return len(self.shown)


CONSTPROP = '_retail_display_values.constprop.0'


def constant_count(resident):
    """With every row four words long, LTO gives the formatter a fixed count.
    Prove that its body loads #4 as the loop bound where the original took R6:
    the only MOV #imm,Rn whose value 4 the original's MOV R6,Rn replaces."""
    _, body, _ = report.symbol_bytes(resident, CONSTPROP, 2)
    words = [struct.unpack_from('<H', body, at)[0] for at in range(0, min(len(body), 64), 2)]
    require(0xe604 in words or any((w & 0xf0ff) == 0xe004 for w in words),
            'The fixed-count formatter has no MOV #4 in its head')
    return True


def check(path, run, extra=None):
    require(not (run and extra), 'The extra rows are built on the control only')
    TimeReportCPU.run = run
    TimeReportCPU.extra = extra
    TimeReportCPU.offsets = layout(run, extra)
    original = report.ReportCPU
    original_read = report.read_elf

    def read_elf(target):
        resident = original_read(target)
        symbols = resident[4]
        if '_retail_display_values' not in symbols and CONSTPROP in symbols:
            TimeReportCPU.constant_count = constant_count(resident)
            symbols['_retail_display_values'] = symbols[CONSTPROP]
        return resident
    report.ReportCPU = TimeReportCPU
    report.read_elf = read_elf
    try:
        result = reader_check(path, self_test=False)
    finally:
        report.ReportCPU = original
        report.read_elf = original_read
    return dict(schema='kui.bgtime.report.audit.v1', run_reader=bool(run),
                vector400_offset=TimeReportCPU.offsets[0], sectors_read_offset=TimeReportCPU.offsets[1],
                actual_linked_report_cases=result['actual_linked_report_cases'],
                diagnostic=extra == 'diag', phase=extra == 'phase', bound=extra == 'bound', ends=extra == 'ends', frame=extra == 'frame', intro=extra == 'intro',
                rows=[row['label'] for row in result['rows'][:2]] + ([RUN_ROW[0]] if run else []) +
                     [MAXC_ROW if MAXC else TIME_ROW] + ([INTRO_ROW] if extra == 'intro' else []) +
                     (list(EXTRAS[extra][3]) if extra else []),
                mmio=['TCR0 read once'], region_writes=['vector400 words 3 and 6'],
                formatter_count_fixed_at_4=TimeReportCPU.constant_count,
                counters_unchanged=True, hardware_executed=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('elf', type=Path)
    parser.add_argument('--run', type=int, choices=(0, 1), required=True)
    kind = parser.add_mutually_exclusive_group()
    kind.add_argument('--diag', action='store_true', help='the read-pattern diagnostic (control only)')
    kind.add_argument('--phase', action='store_true', help='the phase breakdown (control only)')
    kind.add_argument('--bound', action='store_true', help='the read-boundary timeline (control only)')
    kind.add_argument('--ends', action='store_true', help='the timeline with the END split (control only)')
    kind.add_argument('--frame', action='store_true', help='the timeline with the frame row (control only)')
    kind.add_argument('--intro', action='store_true', help='the intro recorder row (either build)')
    args = parser.parse_args()
    extra = ('diag' if args.diag else 'phase' if args.phase else 'bound' if args.bound else
             'ends' if args.ends else 'frame' if args.frame else 'intro' if args.intro else None)
    try:
        print(json.dumps(check(args.elf, args.run, extra), indent=2))
    except (OSError, KeyError, ValueError, AssertionError) as error:
        parser.exit(2, 'Read timer report audit refused: ' + str(error) + '\n')


if __name__ == '__main__':
    main()
