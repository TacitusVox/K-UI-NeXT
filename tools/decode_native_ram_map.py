#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Decode the RAM row (RAM UNUSED in older builds) of the standalone RAM-map test's return screen.

Give the four hex words in the order shown. Bit i of word w is the 128 KiB
page at 0x8c000000 + (32*w + i) * 0x20000; a set bit means every word of that
page still held the stage's pattern when the game returned. A clear bit means
the game wrote the page, or the stage never marked it: everything below the
executable's end, the stage's own pages from 0x8ce00000 and the last page.

--low gives the LOW row's four words (KUI_NATIVE_RAM_MAP_LOW builds): 8 KiB
pages from 0x8c370000, the same bit order. The stage marks from the
executable's end rounded up to 8 KiB. With --pool-begin (the game's SDK pool
begin), it prints R, the lowest written LOW page's start less the pool's
begin, and the bound U from the RAM row: the lowest unwritten RAM page above
that LOW page, less the LOW page's start (docs/cdda-speed-devils-ram-map.md).
"""
import argparse
import json

BEGIN = 0x8c000000
PAGE = 0x20000
LOW_BEGIN = 0x8c370000
LOW_PAGE = 0x2000
LEASE = 384*1024


def unused_pages(words):
    if len(words) != 4:
        raise ValueError('The row has exactly four words')
    return [bool(words[i//32] >> (i % 32) & 1) for i in range(128)]


def unused_ranges(words, begin=BEGIN, page=PAGE):
    pages = unused_pages(words)
    ranges, start = [], None
    for i, free in enumerate(pages+[False]):
        if free and start is None:
            start = i
        elif not free and start is not None:
            ranges.append((begin+start*page, begin+i*page))
            start = None
    return ranges


def low_bounds(ram, low, pool_begin):
    """R and U, in bytes, or None where the rows give no answer."""
    first = (pool_begin+LOW_PAGE-1) & ~(LOW_PAGE-1)
    low_free = unused_pages(low)
    written = [LOW_BEGIN+i*LOW_PAGE for i in range(128)
               if LOW_BEGIN+i*LOW_PAGE >= first and not low_free[i]]
    result = dict(first_marked_low_page=f'0x{first:08x}')
    if first >= LOW_BEGIN+128*LOW_PAGE:
        raise ValueError('The pool begins above the LOW row')
    if not written:
        result.update(R=None, R_at_least=LOW_BEGIN+128*LOW_PAGE-pool_begin, U_at_most=None,
                      note='No marked LOW page was written: the deepest allocation lies above 0x8c470000.')
        return result
    lowest = written[0]
    result.update(lowest_written_low_page=f'0x{lowest:08x}', R=lowest-pool_begin)
    ram_free = unused_pages(ram)
    above = [BEGIN+i*PAGE for i in range(128) if ram_free[i] and BEGIN+i*PAGE > lowest]
    if above:
        result.update(lowest_unwritten_ram_page=f'0x{above[0]:08x}', U_at_most=above[0]-lowest)
    else:
        result.update(U_at_most=None, note='No RAM page above the LOW page stayed unwritten.')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    hex_word = lambda text: int(text, 16)
    parser.add_argument('words', nargs=4, type=hex_word, help='the RAM row')
    parser.add_argument('--low', nargs=4, type=hex_word, metavar='WORD', help='the LOW row')
    parser.add_argument('--pool-begin', type=hex_word, help="the game's SDK pool begin, hex")
    args = parser.parse_args()
    if args.pool_begin is not None and args.low is None:
        parser.error('--pool-begin needs --low')
    ranges = unused_ranges(args.words)
    out = dict(
        unused=[dict(begin=f'0x{a:08x}', end=f'0x{b:08x}', kib=(b-a)//1024) for a, b in ranges],
        holds_384k_lease=[f'0x{a:08x}-0x{b:08x}' for a, b in ranges if b-a >= LEASE],
        note='One session only: a page this game writes in another mode reads used there.')
    if args.low is not None:
        out['low_unused'] = [dict(begin=f'0x{a:08x}', end=f'0x{b:08x}', kib=(b-a)//1024)
                             for a, b in unused_ranges(args.low, LOW_BEGIN, LOW_PAGE)]
    if args.pool_begin is not None:
        out['low_bounds'] = low_bounds(args.words, args.low, args.pool_begin)
    print(json.dumps(out, indent=2))


if __name__ == '__main__':
    main()
