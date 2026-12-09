#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Groups B and D after E1 (docs/cdda-groups-b-d-after-e1-study.md): run the study over the owner's 426 programs,
# read in place, and write the evidence outputs. Run from the repository root after build.sh.
# BUNDLE: the unpacked CD-audio bundle of 20 November (library.json and games/). Nothing from it is copied.
# usage: bash docs/evidence/cdda-groups-b-d-after-e1/run.sh BIN BUNDLE OUTPUTS
set -e
E=docs/evidence/cdda-groups-b-d-after-e1; B=${1:?bin}; G=${2:?bundle}; O=${3:?outputs}; R=$B/runs; mkdir -p $R $O
END=8ced4d28   # E1 reader 36d3b303a1cd's stage end [record: cdda-e1-round.md, Room and stack]
for spec in prod:3f none:3f none:7f none:bf none:13f none:23f none:3ff cen:3f cenff:3f cenff:3ff d3:3f d34:3f \
            gclose:7f tight:3ff all:3f all:3ff spec:1ff; do
  b=${spec%%:*}; m=${spec#*:}
  python3 -I -B $E/run_all.py "$(pwd)" $G $B/g2_$b $R/$b-$m.json $m $END > /dev/null
done
python3 -I -B $E/run_all.py "$(pwd)" $G $B/g2_all $R/all-3ff-end5128.json 3ff 8ced5128 > /dev/null
{
  echo "# Group counts (A record and no pool rule; F no SCI family; E heap, call or release; D driver or layout;"
  echo "# C a record a pool rule refuses; B the rest). Production, then every study rule on, then the spec's set."
  for r in prod-3f all-3ff spec-1ff; do echo -n "$r: "; python3 -I -B $E/groups.py $R/$r.json; done
} > $O/groups.txt
{
  c() { python3 -I -B $E/bd_compare.py $R/$1.json $R/$2.json "$3"; echo; }
  c prod-3f none-3f "sanity: the prototype with no study switch and round 1's bits is production"
  c prod-3f none-7f "rule g alone (bit 0x40)"
  c prod-3f none-bf "rule h alone (bit 0x80), relaxed restart witness"
  c none-3ff tight-3ff "rule h and i with the tight restart witness against the relaxed one"
  c prod-3f none-13f "rule i alone (bit 0x100)"
  c prod-3f none-23f "rule j alone (bit 0x200)"
  c prod-3f none-3ff "the four exit rules together"
  c prod-3f gclose-7f "rule g with family 8's loader closure"
  c prod-3f cen-3f "census data words, island proof as today"
  c prod-3f cenff-3f "census data words, 0xffff taken as the island's alignment halfword"
  c none-3ff cenff-3ff "census data words beside the four exit rules"
  c prod-3f d3-3f "layout D3"
  c prod-3f d34-3f "layout D3 and D4"
  c prod-3f all-3f "census and layout switches, round 1's bits"
  c prod-3f all-3ff "every study rule"
  c all-3ff all-3ff-end5128 "every study rule, the stage end 1 KiB higher"
  c prod-3f spec-1ff "the spec's set: g, h, i (tight witness), census data words, D3, D4; no j"
} > $O/compare.txt
python3 -I -B $E/in_scope.py $G $R/prod-3f.json $R/all-3ff.json $O
IDS=$(cut -f1 $O/in-scope.tsv | tail -n +2)
python3 -I -B $E/run_why.py "$(pwd)" $G $B/bd_exit_why $R/prod-3f.json $B/why.json $IDS > /dev/null
python3 -I -B $E/compact_why.py $O/why-in-scope.json $B/why.json
P() { echo "== $1"; shift; "$@"; }
g() { echo $G/games/$(ls $G/games | grep "^$1-")/1ST_READ.BIN; }
{
  echo "# closure_hits.py: outside references into the compact loader body (family 8's closure question)"
  for x in 1077:1770728 1078:1810088 1079:1255568 1467:1769672 422:884168 1066:829580 1068:830028 1026:837932 \
           183:71324 239:199388; do P "${x%%:*}" python3 -I -B $E/closure_hits.py $(g ${x%%:*}) 8c010000 ${x#*:}; done
  echo "# island_at: is the referring halfword held as data by the literal island proof (and with 0xffff)?"
  P 1077 $B/island_at $(g 1077) 1774168; P 1078 $B/island_at $(g 1078) 1813844; P 1079 $B/island_at $(g 1079) 1254700
  P 1467 $B/island_at $(g 1467) 1769644; P 422 $B/island_at $(g 422) 884116 884120 884124
  P 1026 $B/island_at $(g 1026) 837800; P 183 $B/island_at $(g 183) 71140 71148; P 239 $B/island_at $(g 239) 199220 199244 199288
  P "183 any alignment halfword" $B/island_at_any $(g 183) 71140 71148
  P "432 census hit" $B/island_at $(g 432) 734436; P "1370 census hit" $B/island_at $(g 1370) 1470064
  P "698 release window source" $B/island_at $(g 698) 438112
  P "282 submit window source, boot load" $B/island_at $(g 282) 2222824 1498316
  P "416 restart body source" $B/island_at $(g 416) 2208
  echo "# pool_reads.py: who reads Virtual-On US's pool before its pair (offsets 71122 to 71184)"
  P 183 python3 -I -B $E/pool_reads.py $(g 183) 8c010000 71122 71184
  echo "# entry_refs.py: who names each restart routine's entry (rules h and i)"
  for x in 629:8100 630:8100 167:914176 168:913016 283:726928 284:728028 748:22440 697:26352; do
    P "${x%%:*}" python3 -I -B $E/entry_refs.py $(g ${x%%:*}) 8c010000 ${x#*:}; done
} > $O/probes.txt 2>&1
{
  echo "# Room estimates: sh-elf-size -A of each object, the lines that matter"
  for o in shape-prod shape-proto prearm-prod prearm-gen layout-prod layout-nod3 layout-d3; do
    echo "== $o"; $(pwd)/.deps/sh-elf/bin/sh-elf-size -A $B/size/$o.o | grep -E "shape|window|prearm|bind" | sed "s|$B|<work>|" || true; done
} > $O/sizes.txt
echo done
