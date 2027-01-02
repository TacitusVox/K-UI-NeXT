# SPDX-License-Identifier: GPL-3.0-only
"""table.py RUNDIR ...   a line for each run and movie.
short: visits to the player's shortfall path. late/seen: requests made while the player's late flag was set, of all.
lost/k: lost bytes per 1,000 card blocks. slow: blocks at half speed. gap: mean ms from one read's end to the next request.
least: fewest sample pairs ready at a request. end: how long the movie played in this run (s)."""
import sys
from pathlib import Path
import report

if __name__ == '__main__':
    print('%-16s %-7s %5s %9s %7s %6s %6s %6s %6s' % ('run', 'movie', 'short', 'late/seen', 'lost/k', 'slow', 'gap', 'least', 'end'))
    for d in sys.argv[1:]:
        try:
            movies = report.analyse(d)
        except Exception as e:
            print(Path(d).name, 'failed:', e)
            continue
        for i, o in enumerate(movies):
            print('%-16s %-7s %5d %9s %7.1f %5.1f%% %6.1f %6s %6.1f' % (Path(d).name if not i else '', o['clip'], o['SHORT'],
                  '%d/%d' % (o['LATE'], o['seen']), o['per1000'], o['slowpct'], o['wait'], o['minready'], o['play']))
