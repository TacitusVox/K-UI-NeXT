#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deliberate faults in the run reader's sketch: each is planted in a copy of
the sketched tree and must stop the host checks (run_check.py, quick run
first, the whole run where the quick one lets it through; then the repo's
demand proof with runs on). Host model only.

usage: faults.py <sketched tree> <work directory> [name ...]
"""
import os
import shutil
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DRIVER = 'src/experimental/sci3/sci3.c'
SCHED = 'src/loader/retail_async.c'

# name, file, the text as sketched, the fault, what the fault is
FAULTS = [
 ('purge-none', DRIVER,
  '''#ifdef SCI3_HOST
    sci3_host_purge(lines, purge);
#else
    for(uint32_t line = 0; line < purge; line += 32u)''',
  '''#ifdef SCI3_HOST
    if(bytes == DMA_BYTES) sci3_host_purge(lines, purge);
#else
    for(uint32_t line = 0; line < purge; line += 32u)''',
  "a run's lines are not purged before the channel starts"),
 ('purge-short', DRIVER,
  '''                        (to & 31u) + bytes + 2u, bytes);''',
  '''                        (to & 31u) + bytes - 30u, bytes);''',
  "the purge stops one cache line short of the reception's end"),
 ('purge-unaligned', DRIVER,
  '''launch(s, LINES(to & ~UINT32_C(31)), (to + 1u)''',
  '''launch(s, LINES(to), (to + 1u)''',
  "the purge begins at the token's byte, not at its line"),
 ('tail-dropped', DRIVER,
  '''            *RAW(base + bytes) = (uint8_t)tail;
''', '',
  "the byte the receiver holds behind a reception is not stored"),
 ('token-unwritten', DRIVER,
  '''    *RAW(to) = WIRE_TOKEN;
''', '',
  "the token the channel did not see is not put where the stream has it"),
 ('base-wrong', DRIVER,
  '''        base = (RUN_AT(s) + RUN_HAVE(s)) & UINT32_C(0x1fffffff);''',
  '''        base = RUN_AT(s) & UINT32_C(0x1fffffff);''',
  "a reception's end is measured from the run's first unread byte"),
 ('follow-anywhere', DRIVER,
  '''            if(struck >= RUN_LIMIT) RUN_GAP(s) = RUN_NEVER;
            return KUI_SCI_STREAM_OK;
        }''',
  '''            if(struck >= RUN_LIMIT) RUN_GAP(s) = RUN_NEVER;
            break;
        }''',
  "the next reception is started wherever the last one ended"),
 ('never-never', DRIVER,
  '''            if(struck >= RUN_LIMIT) RUN_GAP(s) = RUN_NEVER;
''', '',
  "receptions that end elsewhere never end the planning"),
 ('score-kept', DRIVER,
  '''    if(RUN_STRUCK(s)) --RUN_STRUCK(s);
''', '',
  "a reception that ends well takes nothing off the score"),
 ('gap-last-seen', DRIVER,
  '''if(fill && gap != RUN_NEVER && (!gap || fill + 1u < gap))''',
  '''if(fill && gap != RUN_NEVER)''',
  "the card's gap is the last one seen, not the smallest"),
 ('gap-assumed-two', DRIVER,
  '''    gap += gap ? 514u : 516u;''',
  '''    gap += gap ? 514u : 517u;''',
  "a card's gap not seen yet is taken as two fill bytes"),
 ('ready-stays', DRIVER,
  '''        s->ready[i] = 0;
        if(!in) in = (const volatile alias_word *)area;''',
  '''        if(!in) { s->ready[i] = 0; in = (const volatile alias_word *)area; }''',
  "a receive area a run's block was lifted into still counts as holding a received block"),
 ('lift-in-flight', DRIVER,
  '''    uint32_t at = RUN_AT(s), have = RUN_HAVE(s), fill = 0;''',
  '''    uint32_t at = RUN_AT(s), have = RUN_HAVE(s) + (s->state == DMA ? RUN_BYTES(s) : 0u), fill = 0;''',
  "blocks are taken from a reception that is still in flight"),
 ('position-stays', DRIVER,
  '''            s->position = lba + 1u;
            ++LIFTED(s);''',
  '''            ++LIFTED(s);''',
  "a lifted block does not move the stream's position"),
 ('clean-not-paused', DRIVER,
  '''                RUN_FLAGS(s) = 0;
                s->state = PAUSED;''',
  '''                RUN_FLAGS(s) = 0;''',
  "a run that ended on a block's end does not leave the card paused"),
 ('crc-from-next', DRIVER,
  '''            s->rdr[i] = raw[514];''',
  '''            s->rdr[i] = raw[515];''',
  "a lifted block's second CRC byte is read one byte late"),
 ('channel-taken', DRIVER,
  '''    if(!bytes || !channel_idle(dmac_base())) return KUI_SCI_STREAM_PENDING;''',
  '''    if(!bytes) return KUI_SCI_STREAM_PENDING;''',
  "a run starts on a channel another owner is using"),
 ('fetch-past-run', DRIVER,
  '''    if(RUN_FLAGS(s) & RUN) return KUI_SCI_STREAM_BUSY;
#endif
    if(s->state == DMA) return KUI_SCI_STREAM_BUSY;''',
  '''#endif
    if(s->state == DMA) return KUI_SCI_STREAM_BUSY;''',
  "a block is fetched past a run"),
 ('stop-leaves-run', DRIVER,
  '''#if KUI_SCI3_RUN
    if(RUN_FLAGS(s) & RUN) halt(s);
#endif
    if(s->state == DMA) result = kui_sci_stream_wait();''',
  '''    if(s->state == DMA) result = kui_sci_stream_wait();''',
  "a stop does not drop the run first"),
 ('halt-counts-overrun', DRIVER,
  '''        } else if(status & ORER) ++s->stats.overruns;''',
  '''        } else ++s->stats.overruns;''',
  "a reception that was stopped counts as a lost byte"),
 ('halt-keeps-flag', DRIVER,
  '''    if(s->state == DMA) (void)finish(s);
    RUN_FLAGS(s) = 0;''',
  '''    if(s->state == DMA) (void)finish(s);''',
  "a dropped run is still there"),
 ('slack-two', DRIVER,
  '''RUN_BLOCKS = 8, RUN_SLACK = 4,''',
  '''RUN_BLOCKS = 8, RUN_SLACK = 2,''',
  "no room for the two bytes a block's last word may reach"),
 ('room-ignored', DRIVER,
  '''    for(unsigned n = 1; n < RUN_BLOCKS && bytes + gap + RUN_SLACK <= room; ++n) bytes += gap;''',
  '''    (void)room;
    for(unsigned n = 1; n < RUN_BLOCKS; ++n) bytes += gap;''',
  "a reception is eight blocks whatever the room"),
 ('room-not-spent', DRIVER,
  '''    RUN_ROOM(s) = (alias_half)(room - bytes - 2u);''',
  '''    RUN_ROOM(s) = (alias_half)room;''',
  "a reception takes nothing off the run's room"),
 ('one-block-run', DRIVER,
  '''    return bytes == 513u ? 0 : bytes; /* one block is fetched alone */''',
  '''    return bytes + RUN_SLACK <= room ? bytes : 0;''',
  "a run's reception may be one block"),
 ('fault-swallowed', DRIVER,
  '''    return result == KUI_SCI_STREAM_RESET ? result : KUI_SCI_STREAM_OK;''',
  '''    return KUI_SCI_STREAM_OK;''',
  "a port that failed as a reception was started is not reported"),
 ('edge-line-below', SCHED,
  '''        uint32_t to = (e.edge + 31u) & ~31u, room = 0;''',
  '''        uint32_t to = e.edge & ~31u, room = 0;''',
  "a run begins on the cache line the delivered edge lies in"),
 ('end-unaligned', SCHED,
  '''            uint32_t end = (e.destination + R.shared.service.request_bytes) & ~31u;''',
  '''            uint32_t end = e.destination + R.shared.service.request_bytes;''',
  "a run may use the destination's last, partial cache line"),
 ('blocks-uncapped', SCHED,
  '''                room = e.cursor.run * 516u + 4u;
                if(room > end - to) room = end - to;''',
  '''                room = end - to;''',
  "a run is not held to the blocks the read needs"),
 ('cap-as-before', SCHED,
  '''           && (!e.active || e.failed || kui_sci_stream_busy())
#endif
          ) return;''',
  '''#endif
          ) return;''',
  "a visit that has delivered its limit ends with nothing in flight"),
 ('wait-before-taking', SCHED,
  '''                r = KUI_SCI_STREAM_OK;
#else
                if(!e.active || e.failed || delivered >= wait) return;''',
  '''                if(!e.active || e.failed || delivered >= wait) return;
                r = kui_sci_stream_wait();
#else
                if(!e.active || e.failed || delivered >= wait) return;''',
  "a visit that finds a reception in flight takes nothing of what ended ones brought"),
 ('cancel-keeps-run', SCHED,
  '''        kui_sci_stream_halt(); /* not by a run's channel either */
''', '',
  "a cancelled read's run goes on until the next visit"),
 ('dead-read-keeps-run', SCHED,
  '''        if(!e.active || e.failed) kui_sci_stream_halt();
''', '',
  "a failed read's run goes on"),
 ('prefetch-always', SCHED,
  '''           && !(room > 516u && kui_sci_stream_runs(room - 516u))
''', '',
  "a block alone is started early even where a run could start"),
 ('prefetch-never', SCHED,
  '''           && !(room > 516u && kui_sci_stream_runs(room - 516u))
''',
  '''           && !e.active
''',
  "no block alone is started before the last is checked and copied"),
 ('prefetch-clause-loose', SCHED,
  '''           && !(room > 516u && kui_sci_stream_runs(room - 516u))
''',
  '''           && !kui_sci_stream_runs(65535u)
''',
  "no block alone is started early while the card's gap is planned with, room or not"),
 ('edge-not-reset', SCHED,
  '''    e.edge = e.destination; /* nothing delivered yet */
''', '',
  "a new read begins with the last read's delivered edge"),
 ('edge-not-moved', SCHED,
  '''    e.edge = e.destination + offset + count;
''', '',
  "delivered bytes do not move the edge"),
 ('room-truncated', DRIVER,
  '''    RUN_ROOM(s) = (alias_half)(room > 0xffffu ? 0xffffu : room);''',
  '''    RUN_ROOM(s) = (alias_half)room;''',
  "a run's room over 65,535 bytes is cut to its low 16 bits"),
 ('overrun-follows', DRIVER,
  '''    if(result == KUI_SCI_STREAM_OK && (RUN_FLAGS(s) & RUN)) result = follow(s);''',
  '''    if(RUN_FLAGS(s) & RUN) result = follow(s);''',
  "a reception that lost a byte counts against the card's gap"),
 ('follow-partial-block', DRIVER,
  '''        if(have < 515u || *raw != WIRE_TOKEN) {''',
  '''        if(*raw != WIRE_TOKEN) {''',
  "a reception that ended inside a block counts as ended on a block's end"),
 ('whole-partial-block', DRIVER,
  '''    else if(have >= 515u) {''',
  '''    else if(have >= 2u) {''',
  "a block is taken before all of it is stored"),
 ('run-anywhere', DRIVER,
  '''    if(s->state != PAUSED || s->position != lba) return KUI_SCI_STREAM_PENDING;''',
  '''    (void)lba;
    if(s->state != PAUSED) return KUI_SCI_STREAM_PENDING;''',
  "a run starts at another block than the card is paused in front of"),
 ('lift-into-kept', DRIVER,
  '''            i = s->kept == 1u;''',
  '''            i = s->kept != 1u;''',
  "a run's block is lifted into the area that holds the block taken before it"),
 ('other-block-keeps-run', DRIVER,
  '''        if(s->position != lba) halt(s);
        else {''',
  '''        if(s->position != lba) {}
        else {''',
  "a take for another block than the run is at does not drop the run"),
 ('plan-off-by-one', DRIVER,
  '''    for(unsigned n = 1; n < RUN_BLOCKS && bytes + gap + RUN_SLACK <= room; ++n) bytes += gap;''',
  '''    for(unsigned n = 1; n < RUN_BLOCKS && bytes + gap + RUN_SLACK < room; ++n) bytes += gap;''',
  "a block that fits its room exactly is not planned"),
 ('irq-waits', SCHED,
  '''            if(delivered >= wait) return;
            r = kui_sci_stream_wait();
            if(r != KUI_SCI_STREAM_OK) failure(r);''',
  '''            if(delivered >= wait && !e.in_irq) return;
            r = kui_sci_stream_wait();
            if(r != KUI_SCI_STREAM_OK) failure(r);''',
  "an interrupt entry waits for the reception in flight"),
 ('room-512', SCHED,
  '''                room = e.cursor.run * 516u + 4u;''',
  '''                room = e.cursor.run * 512u + 4u;''',
  "a run's room is counted at 512 bytes for each block the read needs"),
]


def run(root, out, quick, mode='ubsan'):
    env = dict(os.environ, RUN_CHECK_ROOT=str(root), RUN_CHECK_C=str(HERE / 'run_check.c'),
               RUN_CHECK_FLAGS='-DRUN_CHECK_QUICK=1' if quick else '')
    try:
        done = subprocess.run([sys.executable, str(HERE / 'run_check.py'), '--output', str(out), '--only', mode],
                              env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              timeout=120 if quick else 900)
    except subprocess.TimeoutExpired:
        subprocess.run(['pkill', '-f', str(out / ('test-run-check-' + mode))])
        return 1, 'the checks did not end (stopped after %d s; they take %s)' % (
            (120, 'under 20 s') if quick else (900, 'about 90 s'))
    if 'FAIL compiling' in done.stdout or 'FAIL linking' in done.stdout:
        raise SystemExit('the fault does not build:\n' + done.stdout[-1500:])
    return done.returncode, done.stdout


def demand(root, out):
    env = dict(os.environ, RUN_CHECK_ROOT=str(root), KUI_EXTRA_DEFS='KUI_SCI3=1 KUI_SCI3_RUN=1')
    done = subprocess.run([sys.executable, str(HERE / 'run_demand.py'), '--output', str(out)],
                          env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    return done.returncode, done.stdout


def why(text):
    lines = [l for l in text.splitlines() if 'Assertion' in l or 'error:' in l or 'runtime error' in l or 'FAIL' in l or 'ERROR: AddressSanitizer' in l]
    for line in lines:
        if 'ERROR: AddressSanitizer' in line:
            where = [l.strip() for l in text.splitlines() if l.strip().startswith('#0 ') or l.strip().startswith('#1 ')]
            return (line[line.index('AddressSanitizer'):].split(' on address')[0] + ' ' + ' '.join(w.split(' in ', 1)[-1] for w in where[:2]))[:230]
    for line in lines:
        if 'Assertion' in line:
            return line[line.index(':') + 1:].strip()[:230]
    return (lines[0] if lines else text.strip().splitlines()[-1] if text.strip() else 'no output')[:230]


def main():
    tree, work = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    names = sys.argv[3:]
    work.mkdir(parents=True, exist_ok=True)
    caught = 0
    chosen = [f for f in FAULTS if not names or f[0] in names]
    for name, rel, old, new, what in chosen:
        root = work / 'tree'
        if root.exists():
            shutil.rmtree(root)
        for part in ('src/loader', 'src/core', 'src/experimental/sci3', 'include'):
            shutil.copytree(tree / part, root / part)
        (root / 'tests').mkdir()
        for item in (tree / 'tests').iterdir():
            if item.is_file() and item.suffix in ('.h', '.c', '.py', '.inc'):
                shutil.copy2(item, root / 'tests' / item.name)
        text = (root / rel).read_text()
        if text.count(old) != 1:
            raise SystemExit('%s: the sketch has %d of its text' % (name, text.count(old)))
        (root / rel).write_text(text.replace(old, new))
        code, text = run(root, work / 'out', True)
        stage = 'quick run'
        if not code:
            code, text = run(root, work / 'out', True, 'asan-ubsan')
            stage = 'quick run with the address sanitizer'
        if not code:
            code, text = run(root, work / 'out', False)
            stage = 'whole run'
        if not code:
            code, text = demand(root, work / 'out-demand')
            stage = 'demand proof'
        if code:
            caught += 1
            print('CAUGHT %-22s %s\n       %s: %s' % (name, what, stage, why(text)))
        else:
            print('MISSED %-22s %s' % (name, what))
        sys.stdout.flush()
    print('%d of %d deliberate faults caught' % (caught, len(chosen)))
    return 0 if caught == len(chosen) else 1


if __name__ == '__main__':
    sys.exit(main())
