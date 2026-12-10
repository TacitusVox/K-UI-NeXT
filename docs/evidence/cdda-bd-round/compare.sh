#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Round 3 (docs/cdda-groups-b-d-after-e1-study.md): the production record path over the owner's 426 programs at
# each K-UI commit, against production and against the study's prototype runs. Each run is
# docs/evidence/cdda-groups-b-d-after-e1/run_all.py with the harness built from that commit's src/core
# (bd_gates2.c for commits 3 to 6, this folder's bd_gates3.c for 8 and 9, with and without -DBD_UNALIGNED=1).
# RUNS: this round's runs (base = c09ef9b1's tree, equal to the study's prod-3f); STUDY: the study's runs.
# mapped.py maps the prototype's layout_rule numbers (136 to 3; 140 and 132 to 4). The prototype counted census
# data words in data_words; production keeps no count (432's 1 is 0).
# usage: compare.sh RUNS STUDY
R=${1:?runs}; T=${2:?study}; E=docs/evidence/cdda-groups-b-d-after-e1; H=docs/evidence/cdda-bd-round
s() { python3 -I -B $H/same.py "$@"; }; m() { python3 -I -B $H/mapped.py "$@"; }
c() { python3 -I -B $E/bd_compare.py "$@"; echo; }
echo "# Field-level equality (same.py; mapped.py where layout rule numbers differ)"
s $T/prod-3f.json $R/base-3f.json "baseline c09ef9b1 (0x3f) vs study prod-3f:"
s $R/base-3f.json $R/c3-3f.json "commit 3 (g), 0x3f vs baseline:"
s $T/none-7f.json $R/c3-7f.json "commit 3 (g), 0x7f vs study none-7f:"
s $R/base-3f.json $R/c4-3f.json "commit 4 (h), 0x3f vs baseline:"
s $T/none-bf.json $R/c4-bf.json "commit 4 (h), 0xbf vs study none-bf:"
s $R/base-3f.json $R/c5-3f.json "commit 5 (i), 0x3f vs baseline:"
s $T/none-13f.json $R/c5-13f.json "commit 5 (i), 0x13f vs study none-13f:"
s $T/tight-3ff.json $R/c5-1ff.json "commit 5, 0x1ff vs study tight-3ff (0x3ff: j's bit too):"
m $T/cenff-3f.json $R/c6-3f.json "commit 6 (census), 0x3f vs study cenff-3f:"
m $T/cenff-3ff.json $R/c6-1ff.json "commit 6, 0x1ff vs study cenff-3ff (0x3ff: j's bit too):"
s $R/c6-3f.json $R/c8off-3f.json "commit 8 (D3) without the flag vs commit 6:"
m $T/d3-3f.json $R/c8on-3f.json "commit 8 with the flag vs study d3-3f (no census there):"
s $R/c6-3f.json $R/c9off-3f.json "commit 9 (D4) without the flag vs commit 6:"
m $T/d34-3f.json $R/c9on-3f.json "commit 9 with the flag vs study d34-3f (no census there):"
s $R/c9on-1ff.json $R/c9on-1ff-end4fa8.json "the round's set, stage end 8ced4fa8 (commit 2's reader) vs 8ced4d28:"
echo
echo "# Groups and records"
c $R/base-3f.json $R/c3-7f.json "commit 3: rule g (bit 0x40)"
c $R/base-3f.json $R/c4-bf.json "commit 4: rule h (bit 0x80)"
c $R/base-3f.json $R/c5-13f.json "commit 5: rule i (bit 0x100)"
c $R/base-3f.json $R/c6-3f.json "commit 6: census data words (0x3f)"
c $R/c6-3f.json $R/c8on-3f.json "commit 8: D3 on top of commit 6 (0x3f)"
c $R/c8on-3f.json $R/c9on-3f.json "commit 9: D4 on top of D3 (0x3f)"
c $R/base-3f.json $R/c9on-1ff.json "the round's set over production: g, h, i, census data words, D3, D4 (K-UI 0x1ff, the flag)"
