# SPDX-License-Identifier: GPL-3.0-only
# Per-game triage: sorts each soundtrack disc that is not heard and did not run asking for no track into a category
# (in flight; a: batchable; b: new mechanism; c: out or shelved; copy: by evidence) and a fix group, from
# soundtrack.tsv (table.py) and the hand-entered standing (standing.py). Prints a TSV; ids, titles and flags only.
# usage: python3 -I triage.py soundtrack.tsv > triage.tsv
import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from standing import HEARD, EVIDENCE, NO_TRACK
# id prefix -> (category, group, note). Sources: docs/cdda-per-game-triage.md.
T = {
 '987': ('flight', 'F-L1', 'kit L fix L1: the stage finder object gets the loop switch'),
 '457': ('flight', 'F-V', 'trial reader V (TOY_VIVA_START); race-start reset risk'),
 '1146': ('flight', 'F-TW', 'twin start-up row (K-UI only)'),
 '606': ('a', 'A0', 'needs no row; never launched'),
 '698': ('a', 'A0', 'READY on the standard reader since the R3 merge; never launched'),
 '1326': ('a', 'A1', 'direct-start row to RELEASE.BIN on kit D; needs the owner\'s files'),
 '677': ('a', 'A1', 'direct-start row to SPACERACE.BIN; needs the owner\'s file'),
 '473': ('a', 'A2', 'memory-fit row (5b form) on kit D: request 3 400000 to 3C0000; needs a host bound first'),
}
for i in ('1147', '1322', '1324', '239'): T[i] = ('b', 'B1', 'pool 448 KiB or 63 KiB, taken at once: the lease needs a home outside the pool')
for i in ('1314', '1358', '1359', '1393', '226', '228', '230', '232', '449'): T[i] = ('b', 'B1', 'E2: no SDK start-up; every other check passes: a fixed plan (home and hook) per title')
for i in ('1204', '1205', '454', '989', '757', '758', '759'): T[i] = ('b', 'B2', 'E2 and no layout: a fixed plan and a layout rule per title')
T['156'] = ('b', 'B3', 'pd 2.02 controller driver family (precedents pd 1.07, pd 1.09)')
for i in ('1230', '1231', '890', '891'): T[i] = ('b', 'B4', '9 MB program; the SDK pool starts inside it; K-UI cannot hold it whole')
for i in ('714', '1108'): T[i] = ('b', 'B5', 'W: no visible route to the start-up (study 1.3)')
T['1252'] = ('b', 'B5', 'S: the pool takes program data (study 1.3)')
T['183'] = ('b', 'B6', 'pool 64 KiB and no exit rule (a second island)')
for i in ('007', '008'): T[i] = ('b', 'B7', 'extent, register-fed layout root, TAIL32 wrapper, exits in a second library: new kinds')
T['1440'] = ('b', 'B8', 'layout continuation and a start-up model that reaches the call: per title')
for i in ('1102', '336', '333', '302', '483', '274', '276', '279', '1421'): T[i] = ('c', 'C-menu', 'disc menu starts other programs (F-2 study, 8)')
for i in ('268', '354', '484', '865'): T[i] = ('c', 'C-off', 'fails with CD music Off too')
for i in ('944', '945'): T[i] = ('c', 'C-off', 'fails with CD music Off too; launcher; game program in a subdirectory')
T['1090'] = ('c', 'C-own', 'plays on its own accepted Smash modules')
for i in ('1218', '1219', '1220', '1221', '607', '464'): T[i] = ('c', 'C-shelved', 'shelved by the owner (shelved.md)')
for i in ('1018', '1019', '131'): T[i] = ('c', 'C-sound', 'shelved: needs the sound-memory read (Roadsters\' reboot not diagnosed)')
for i in ('571', '573'): T[i] = ('c', 'C-sound', 'needs the shelved sound-memory read (WRAP.KAT into 00830040)')
for i in ('662', '581', '582', '1098'): T[i] = ('c', 'C-size', 'program too large, or does not fit even the small lease')
for i in ('574', '1445', '524', '525'): T[i] = ('c', 'C-none', 'no allocator, family or sound driver the reader plays')
rows = [l.split('\t') for l in open(sys.argv[1]).read().splitlines()]
head = rows[0]; ix = {k: n for n, k in enumerate(head)}
print('\t'.join(['id', 'title', 'region', 'product', 'version', 'hd_tracks', 'crc32', 'answer', 'reader', 'group', 'category', 'fix_group', 'note', 'log']))
for r in rows[1:]:
    k = r[0].split('-')[0]
    if k in HEARD or k in NO_TRACK: continue
    cat, grp, note = ('copy', 'A0c', 'a copy of a heard game; same rule') if k in EVIDENCE else T[k]
    print('\t'.join([r[ix['id']], r[ix['title']], r[ix['region']], r[ix['product']], r[ix['version']], r[ix['hd_tracks']],
          r[ix['crc32']], r[ix['answer']], r[ix['reader']], r[ix['group']], cat, grp, note, r[ix['log']]]))
