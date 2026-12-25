#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""MagForce stack spec, section 3: where every startup program's stack is at its first heap call, and what
the design changes for each. Reads stored outputs only; it runs no program and no model.

usage: python3 -I model_stacks.py MODEL_BASE_JSONL CORPUS_ROWS_JSON [REPO]

MODEL_BASE_JSONL  docs/evidence/cdda-f1-study-2026-12-11/model-base.jsonl: the F-1 study's start-up model,
                  one row for each of the 426 programs, with R4, R5, PR and the stack pointer at the first
                  entry of the allocator's initializer.
CORPUS_ROWS_JSON  docs/evidence/cdda-f1-study-2026-12-11/proto/corpus-rows-on.json: K-UI's production record
                  code run on the same 426 programs (the same bytes as F-1 round 1's rows-on.json,
                  docs/evidence/cdda-f1-round-1/corpus-compare.txt): which programs K-UI gives a record, and
                  their route.
REPO              optional: the repository, to read the image sizes of the reader's reviewed rows (the eight
                  second-heap-start rows, the one fixed-call plan and the one arena plan) and show where
                  those programs' stacks are."""
import hashlib, json, os, re, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import window_rule as w

TAIL = ('833', '965', '966', '968', '969', '973')   # the six the earlier diagnosis left unfollowed


def place(sp, file_end, pool, size):
    p = sp & w.P
    if w.IP[0] <= p <= w.IP[1]:
        return 'IP window'
    if w.TOP[0] <= p <= w.TOP[1]:
        return 'top window'
    if w.stack_in(sp, w.game_window(file_end, w.STAGE, pool, size)):
        return 'game window'
    if w.EXEC <= p < file_end:
        return 'inside the loaded file'
    return 'elsewhere'


def main():
    model_path, rows_path = sys.argv[1:3]
    for path in (model_path, rows_path):
        data = open(path, 'rb').read()
        print(f'input {os.path.basename(path)}: {len(data):,} bytes, SHA-256 {hashlib.sha256(data).hexdigest()}')
    model = [json.loads(line) for line in open(model_path)]
    rows = json.load(open(rows_path))
    print(f'{len(model)} model rows, {len(rows)} corpus rows; the same programs: '
          f'{sorted(r["id"] for r in model) == sorted(rows)}')
    records = sum(1 for v in rows.values() if v['gates'].get('record'))
    print(f'K-UI gives a record to {records} of them')
    print()

    classes, table, changed, tail, unknown = {}, [], [], [], []
    admitted = {}
    pool_differs = pr_differs = unaligned = 0
    for r in model:
        name = r['id']
        number = name.split('-')[0]
        row = rows[name]
        gates = row['gates']
        record = bool(gates.get('record'))
        if not r.get('hits'):
            where = ('no allocator initializer found by the study' if not r.get('inits')
                     else 'the initializer not reached in the model')
            classes[where] = classes.get(where, 0) + 1
            if record:
                admitted[where] = admitted.get(where, 0) + 1
                unknown.append((number, row.get('title', ''), row.get('region', '')))
            continue
        hit = r['hits'][0]
        sp, pool, size, pr = (int(hit[k], 16) for k in ('sp', 'r4', 'r5', 'pr'))
        file_end = w.EXEC + r['bytes']
        where = place(sp, file_end, pool, size)
        classes[where] = classes.get(where, 0) + 1
        unaligned += 1 if sp & 3 else 0
        if record:
            admitted[where] = admitted.get(where, 0) + 1
            if (gates.get('pool'), gates.get('pool_bytes')) != (pool, size):
                pool_differs += 1
            call = gates.get('record_call')
            if call and call[2] & w.P != pr & w.P:
                pr_differs += 1
        # The corpus run's route: 1 the SCI route, 0 the other low reader, -1 not decided (counted here as
        # the SCI route, the case in which the design could change an outcome).
        sci = gates.get('sci') != 0
        route = {1: 'SCI', 0: 'other'}.get(gates.get('sci'), 'unknown')
        was = w.today(sp, pool, size)
        now = w.designed(sp, file_end, w.STAGE, pool, size, sci=sci)
        line = (number, row.get('title', ''), row.get('region', ''), sp, pool, size, record, route, where, was, now,
                file_end)
        if where != 'IP window':
            table.append(line)
        if was != now:
            changed.append(line)
        if number in TAIL:
            tail.append(line)

    print('the caller\'s stack pointer at the first heap call:')
    for where in sorted(classes, key=lambda k: -classes[k]):
        print(f'  {where}: {classes[where]} programs, {admitted.get(where, 0)} of them with a K-UI record')
    print(f'  ({unaligned} unaligned stack pointers)')
    print(f'programs with a record whose call names another pool than the record: {pool_differs}; '
          f'another return address: {pr_differs}')
    print(f'programs with a record whose first heap call the model did not reach ({len(unknown)}): ' +
          '; '.join(f'{n} {title} ({region})' for n, title, region in sorted(unknown, key=lambda t: int(t[0]))))
    print()
    print('every program whose stack is not in the IP window:')
    print('  id    region  stack     pool      pool end  record  route    where                    today -> designed  title')
    for number, title, region, sp, pool, size, record, sci, where, was, now, file_end in sorted(table, key=lambda t: (t[8], int(t[0]))):
        print(f'  {number:5} {region:6}  {sp:08X}  {pool:08X}  {(pool + size) & 0xFFFFFFFF:08X}  '
              f'{"yes" if record else "no ":6}  {sci:7}  {where:24} '
              f'{was} -> {now}  {title}')
    print()
    print(f'programs whose outcome at the first heap call differs under the design: {len(changed)}')
    for number, title, region, sp, pool, size, record, sci, where, was, now, file_end in changed:
        low, high = w.game_window(file_end, w.STAGE, pool, size)
        print(f'  {number} {title} ({region}): stack {sp:08X}, window {low:08X}..{high:08X}, '
              f'K-UI record {"yes" if record else "no"}: {was} -> {now}')
    print()
    print('the six programs that hold the same ten-byte ending as MagForce\'s stack-move routine:')
    for number, title, region, sp, pool, size, record, sci, where, was, now, file_end in sorted(tail, key=lambda t: int(t[0])):
        print(f'  {number} {title} ({region}): stack {sp:08X}, {where}; {was} -> {now}')
    seen = {t[0] for t in tail}
    for number in TAIL:
        if number not in seen:
            print(f'  {number}: the initializer not reached in the model')
    print()
    print('the stored model\'s rows for the programs in a game window (the model\'s own write ranges):')

    def span(pair):
        low, high = (int(v, 16) for v in pair)
        return 'none' if low > high else f'{low:08X}..{high:08X}'
    for r in model:
        if r['id'].split('-')[0] not in {t[0] for t in changed}:
            continue
        hit = r['hits'][0]
        sr = int(hit['sr'], 16)
        print(f'  {r["id"].split("-")[0]}: SR at the call {sr:08X} (interrupt mask {sr >> 4 & 15}); before the call, '
              f'writes to the low reader\'s area 0C004000..0C008000: {span(hit["reader_low_writes"])}; '
              f'to 0CE00000..0CFF0000 (the stage up to the relay stack): {span(hit["stage_writes"])}; '
              f'in the {r["steps"] - hit["steps"]:,} model steps after the call, writes to the low reader\'s '
              f'area: {span(r["reader_low_writes_after_first_hit"])}')
    if len(sys.argv) > 3:
        reviewed(sys.argv[3], model, rows)


def reviewed(repo, model, rows):
    """The reader's reviewed exact-image rows, by image size: the worker's second-heap-start rows and the
    stage's two plan tables (fixed_plans: an allocator with no initializer slot, initialized in a reviewed
    arena through a borrowed call; arena_plans: no SDK allocator, the arena is the whole lease). Shows that
    none of them is a program whose first heap call is in a game window."""
    sizes = {}
    text = open(os.path.join(repo, 'include/kui/native_heap_restart.h')).read()
    for size in re.findall(r'\{(\d+)u,\{0x', text):
        sizes[int(size)] = 'second heap start'
    text = open(os.path.join(repo, 'src/core/vmu_native_heap.c')).read()
    plans = text[text.index('fixed_plans[]={'):text.index('KUI_VMU_NATIVE_HEAP_TEST_FIXED_PLAN')]
    for size in re.findall(r'\{(\d+)u,\{0x', plans):
        sizes[int(size)] = 'fixed-call plan'
    plans = text[text.index('arena_plans[]={'):text.index('KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN')]
    for size in re.findall(r'\{(\d+)u,\{0x', plans):
        sizes[int(size)] = 'arena plan'
    print()
    print(f'the reader\'s reviewed exact-image rows, by image size: {len(sizes)} '
          f'({sum(1 for v in sizes.values() if v == "second heap start")} second-heap-start rows, '
          f'{sum(1 for v in sizes.values() if v == "fixed-call plan")} fixed-call plan, '
          f'{sum(1 for v in sizes.values() if v == "arena plan")} arena plan)')
    by_size = {}
    for r in model:
        by_size.setdefault(rows[r['id']]['gates'].get('bytes', r.get('bytes')), []).append(r)
    for size, kind in sorted(sizes.items()):
        found = by_size.get(size, [])
        if not found:
            print(f'  {size:,} bytes ({kind}): no program of that size in the bundle')
        for r in found:
            row = rows[r['id']]
            if not r.get('hits'):
                print(f'  {size:,} bytes ({kind}): {r["id"].split("-")[0]} {row.get("title", "")} '
                      f'({row.get("region", "")}): first heap call not reached in the model')
                continue
            hit = r['hits'][0]
            sp, pool, n = (int(hit[k], 16) for k in ('sp', 'r4', 'r5'))
            print(f'  {size:,} bytes ({kind}): {r["id"].split("-")[0]} {row.get("title", "")} '
                  f'({row.get("region", "")}): stack {sp:08X}, {place(sp, w.EXEC + size, pool, n)}')
    print('  MagForce\'s two sizes (537,376 and 535,880) are in none of the three tables: '
          f'{537376 not in sizes and 535880 not in sizes}')


if __name__ == '__main__':
    main()
