#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter fix A spec: the diagnosis's host model with fix A's answer
to BIOS function 2, then the diagnosis's runs with it.

Step 1 (patch): reads the diagnosis's model source emu-df.c (made by
../cdda-deep-fighter-ret-2026-12-20/patch_emu.py) and writes emu-fixa.c with
two opt-in options; each anchor must match once:
  EMU_KUI_IP=1    after the IP is loaded at 8C008000, clear bit 0x20 of its
                  byte 0xFC, as K-UI's stage does before bootstrap 2
                  (src/loader/retail_stage.c, ip[0xfcu]&=~0x20u).
  EMU_FN2_FIXA=1  a call through 8C0000E0 with r4 = 2 copies the 256 bytes
                  at 8C008000 to 8C008100 when 8C008000 starts with "SEGA",
                  else writes nothing; r0 = 0 (the model's firmware answer)
                  either way. This is fix A's answer (the spec, section 3).
  EMU_FN2_FIXA=src4  mutation: copy from 8C008004 instead.
  EMU_FN2_FIXA=nosega  mutation: the guard sees no "SEGA" (writes nothing).
Step 2 (run): the identity check alone (disc 1 and 2) and the start from
the entry, as run_emu.py runs them, with the fix A answer and the two
mutations. Prints the lines; no program bytes.

usage: python3 -I model_fix_a.py patch <emu-df.c> <emu-fixa.c>
       python3 -I model_fix_a.py run <emu-fixa> <games folder> <sites.json> <diag dir> <out.txt>
"""
import importlib.util
import json
import os
import sys


def once(src, old, new):
    if src.count(old) != 1:
        raise SystemExit('anchor not found once: ' + old[:60])
    return src.replace(old, new)


def patch(src_path, out_path):
    s = open(src_path).read()
    s = once(s, '    FILE *f=fopen(argv[1],"rb");size_t ipn=0;if(f){ipn=fread(ram+0x8000u,1,0x8000u,f);fclose(f);}\n',
             '    FILE *f=fopen(argv[1],"rb");size_t ipn=0;if(f){ipn=fread(ram+0x8000u,1,0x8000u,f);fclose(f);}\n'
             '    if(getenv("EMU_KUI_IP"))ram[0x80fcu]&=(uint8_t)~0x20u;\n')
    s = once(s, '                if(r[4]==2u&&getenv("EMU_FN2_HEADER"))memmove(ram+0x8100u,ram+0x8000u,0x3800u);\n',
             '                if(r[4]==2u&&getenv("EMU_FN2_HEADER"))memmove(ram+0x8100u,ram+0x8000u,0x3800u);\n'
             '                if(r[4]==2u&&getenv("EMU_FN2_FIXA")){const char *m=getenv("EMU_FN2_FIXA");\n'
             '                    int sega=!memcmp(ram+0x8000u,"SEGA",4)&&strcmp(m,"nosega");\n'
             '                    if(sega)memmove(ram+0x8100u,ram+(strcmp(m,"src4")?0x8000u:0x8004u),0x100u);}\n')
    open(out_path, 'w').write(s)


def run_all(emu, games, sites_path, diag, out_path):
    spec = importlib.util.spec_from_file_location('run_emu', os.path.join(diag, 'run_emu.py'))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    allsites = json.load(open(sites_path))
    folders = {'226': '226-T17704D-05-DEEP-FIGHTER', '228': '228-T17704D-09-DEEP-FIGHTER',
               '230': '230-T17704D-18-DEEP-FIGHTER', '232': '232-T17705N-DEEP-FIGHTER'}
    lines = []
    for disc_id, folder in folders.items():
        s = allsites[disc_id]['sites']
        path = os.path.join(games, folder)
        for answer in ('1', 'src4', 'nosega'):
            for disc in (1, 2):
                env = {'EMU_START': '%s,%s,%d' % (s['identity_check'][2:], s['startup_product_at'][2:], disc),
                       'EMU_SKIP': s['idle_helper'][2:], 'EMU_KUI_IP': '1', 'EMU_FN2_FIXA': answer}
                out, extra = m.run(emu, path, [s['parse_current']], env, 5000000)
                lines.append('%s check disc %d answer fixA%s -> r0 %s (%s, %d steps); function 2 calls from %s; '
                             'parse of 8C008100 entered %d times; branches on a modelled value: %d'
                             % (disc_id, disc, '' if answer == '1' else '(' + answer + ')', extra['r0'], out['end'],
                                out['steps'], sorted({c['caller'] for c in extra['calls'] if c['r4'] == '00000002'}),
                                len(out['hits']), out['marked_branches']))
        breaks = [s['outer_routine'], s['startup_init'], s['identity_check'], s['parse_current'],
                  s['startup_fail_return'], s['main_exit_jsr']]
        skip = '%s=1,%s,%s' % (s['rw_engine_start'][2:], s['idle_helper'][2:], s['skeleton_term_call'][2:])
        env = {'EMU_HW': m.HW, 'EMU_FN1_STOP': '1', 'EMU_PAGES': '1', 'EMU_SKIP': skip,
               'EMU_KUI_IP': '1', 'EMU_FN2_FIXA': '1'}
        out, extra = m.run(emu, path, breaks, env)
        lines.append('== %s start, answer fixA, skipped as the diagnosis' % disc_id)
        for h in out['hits']:
            lines.append('  step %10d  %-20s %s  r4 %s r5 %s' % (h['steps'], m.name_of(s, '0x' + h['at']),
                                                                h['at'], h['r4'], h['r5']))
        lines.append('  end: %s at step %d; function 1 caller %s; calls through 8C0000E0: %s'
                     % (out['end'], out['steps'], extra['fn1_caller'],
                        [(c['r4'][-1], c['caller']) for c in extra['calls']]))
    open(out_path, 'w').write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    if sys.argv[1] == 'patch':
        patch(sys.argv[2], sys.argv[3])
    else:
        run_all(*sys.argv[2:7])
