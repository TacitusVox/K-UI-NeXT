#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter RET study: run the four startup programs on the host SH-4
model (emu-df, built by rerun.sh from the F-1 study's emu.c and
patch_emu.py) at the addresses find_sites.py found. Not a console model:
the model has no interrupts, no video and no GD service, so the steps it
cannot run are skipped and named in the output.

A "branch on a modelled value" tests a value the model made up: a hardware
read, a firmware answer or a floating-point result (see the F-1 study's
README). Its path may differ from the console's there.

Two firmware answers to BIOS system function 2 (the disc check):
  kui   r0 = 0 and nothing written: what K-UI's low resident does.
  bios  r0 = 0 after the disc's first 7 sectors are copied to 8C008100:
        the contract that docs/evidence/windows-ce-polling-review-2026-10-02.md
        cites from Flycast's BIOS model (the booted disc is the current one).

usage: python3 -I run_emu.py <emu-df> <games folder> <sites.json> <out dir>
"""
import json
import os
import subprocess
import sys

# Fixed hardware reads the programs test before they go on: the PowerVR
# chip's identity and revision (Kamui stops in a loop unless it reads
# 17FD11DB and a revision of at least 0x11), and the clock, which the
# start-up reads until three reads agree.
HW = 'a05f8000=17fd11db,a05f8004=11,a0710000=0,a0710004=0'
STEPS = 400000000


def run(emu, folder, breaks, env, steps=STEPS):
    e = dict(os.environ)
    for k in list(e):
        if k.startswith('EMU_'):
            del e[k]
    e.update(env)
    br = ','.join('%08x' % (int(b, 16) & 0x1FFFFFFF) for b in breaks)
    p = subprocess.run([emu, folder + '/IP.BIN', folder + '/1ST_READ.BIN', str(steps), br],
                       env=e, capture_output=True, text=True, check=True)
    out = json.loads(p.stdout)
    extra = {}
    for line in p.stderr.splitlines():
        d = json.loads(line)
        extra.update(d)
    return out, extra


def name_of(sites, addr):
    for k, v in sites.items():
        if isinstance(v, str) and v == addr:
            return k
    return addr


def main():
    emu, games, sites_path, outdir = sys.argv[1:5]
    allsites = json.load(open(sites_path))
    os.makedirs(outdir, exist_ok=True)
    folders = {'226': '226-T17704D-05-DEEP-FIGHTER', '228': '228-T17704D-09-DEEP-FIGHTER',
               '230': '230-T17704D-18-DEEP-FIGHTER', '232': '232-T17705N-DEEP-FIGHTER'}
    checks, starts = [], []
    for disc_id, folder in folders.items():
        s = allsites[disc_id]['sites']
        path = os.path.join(games, folder)
        # 1. The identity check alone, called as the start-up calls it.
        for disc in (1, 2):
            for answer in ('kui', 'bios'):
                env = {'EMU_START': '%s,%s,%d' % (s['identity_check'][2:], s['startup_product_at'][2:], disc),
                       'EMU_SKIP': s['idle_helper'][2:]}
                if answer == 'bios':
                    env['EMU_FN2_HEADER'] = '1'
                out, extra = run(emu, path, [s['parse_current']], env, 5000000)
                checks.append('%s disc %d answer %-4s -> r0 %s (%s, %d steps); function 2 calls from %s; '
                              'parse of 8C008100 entered %d times; branches on a modelled value: %d, at %s'
                              % (disc_id, disc, answer, extra['r0'], out['end'], out['steps'],
                                 sorted({c['caller'] for c in extra['calls'] if c['r4'] == '00000002'}),
                                 len(out['hits']), out['marked_branches'],
                                 out['hits'][0]['first_marked_branches'] if out['hits'] else '-'))
        # 2. The start from the program's entry, three steps skipped.
        breaks = [s['outer_routine'], s['startup_init'], s['identity_check'], s['parse_current'],
                  s['startup_fail_return'], s['main_exit_jsr']]
        skip = '%s=1,%s,%s' % (s['rw_engine_start'][2:], s['idle_helper'][2:], s['skeleton_term_call'][2:])
        for answer in ('kui', 'bios'):
            env = {'EMU_HW': HW, 'EMU_FN1_STOP': '1', 'EMU_PAGES': '1', 'EMU_SKIP': skip}
            if answer == 'bios':
                env['EMU_FN2_HEADER'] = '1'
            out, extra = run(emu, path, breaks, env)
            starts.append('== %s start, answer %s, skipped: RwEngineStart (returns 1) %s, idle helper %s, '
                          'skeleton end %s' % (disc_id, answer, s['rw_engine_start'], s['idle_helper'],
                                               s['skeleton_term_call']))
            for h in out['hits']:
                starts.append('  step %10d  %-20s %s  r4 %s r5 %s  return to %s  (branches on a modelled value so far: %d)'
                              % (h['steps'], name_of(s, '0x' + h['at']), h['at'], h['r4'], h['r5'], h['pr'],
                                 h['marked_branches']))
            starts.append('  end: %s at step %d; function 1 caller %s; calls through 8C0000E0: %s'
                          % (out['end'], out['steps'], extra['fn1_caller'],
                             [(c['r4'][-1], c['caller']) for c in extra['calls']]))
            starts.append('  8 KiB pages written from 8C424000 up: %s' % extra['written_8k_runs_from_8c424000'])
    # 3. 226's start with nothing skipped, the K-UI answer: where the model stops.
    s = allsites['226']['sites']
    path = os.path.join(games, folders['226'])
    out, extra = run(emu, path, [s['rw_engine_start'], s['outer_routine'], s['startup_init'],
                                 s['identity_check'], s['main_exit_jsr']],
                     {'EMU_HW': HW, 'EMU_FN1_STOP': '1', 'EMU_PAGES': '1'})
    full = ['== 226 start, answer kui, nothing skipped']
    for h in out['hits']:
        full.append('  step %10d  %-20s %s  return to %s' % (h['steps'], name_of(s, '0x' + h['at']), h['at'], h['pr']))
    full.append('  end: %s at step %d; function 1 caller %s; calls through 8C0000E0: %s'
                % (out['end'], out['steps'], extra['fn1_caller'], [(c['r4'][-1], c['caller']) for c in extra['calls']]))
    full.append('  8 KiB pages written from 8C424000 up: %s' % extra['written_8k_runs_from_8c424000'])
    open(os.path.join(outdir, 'check-runs.txt'), 'w').write('\n'.join(checks) + '\n')
    open(os.path.join(outdir, 'start-runs.txt'), 'w').write('\n'.join(starts) + '\n')
    open(os.path.join(outdir, 'start-226-nothing-skipped.txt'), 'w').write('\n'.join(full) + '\n')
    print('\n'.join(checks + starts + full))


if __name__ == '__main__':
    main()
