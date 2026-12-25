#!/usr/bin/env python3
"""docs/cdda-run-spec.md 11.6: every row of today's report is still written
with the run row.

Usage: test_toy_cdda_run_report.py WITHOUT WITH

WITHOUT and WITH are the outputs of tests/test_toy_cdda_run_report.c built
without and with KUI_TOY_CDDA_RUN. For each filling the report with runs,
its run row taken out, must be the report without runs, byte for byte. The
run row's own presence is listed for each filling."""
import re
import sys

ROW = "RUN ARM SHORT BLK BAD\n"


def reports(path):
    text = open(path, encoding="ascii").read()
    parts = re.split(r"^== FILL ([0-9A-F]{2}) (\d+)\n", text, flags=re.M)
    assert parts[0] == "", "output before the first filling"
    out = {}
    for i in range(1, len(parts), 3):
        fill, body, report = parts[i], int(parts[i + 1]), parts[i + 2]
        assert len(report) == body, (fill, len(report), body)
        out[fill] = report
    return out


def main():
    without, with_runs = reports(sys.argv[1]), reports(sys.argv[2])
    assert without.keys() == with_runs.keys() and without
    for fill in sorted(without):
        report = with_runs[fill]
        at = report.find(ROW)
        if at < 0:
            stripped, written = report, False
        else:
            end = report.index("\n", at + len(ROW)) + 1
            assert report.count(ROW) == 1 and end == len(report), \
                f"fill {fill}: the run row is not the last row"
            stripped, written = report[:at], True
        rows = without[fill].count("\n") // 2 - 2
        assert stripped == without[fill], f"fill {fill}: a row of today's report changed or was left out"
        print(f"  fill {fill}: {rows} rows of today's report all written ({len(without[fill])} bytes); "
              f"run row {'written, ' + str(len(report)) + ' bytes' if written else 'left out for room'}")
    print("PASS 11.6: every row of today's report is still written with the run row")


if __name__ == "__main__":
    main()
