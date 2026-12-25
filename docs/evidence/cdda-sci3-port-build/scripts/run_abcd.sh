#!/bin/bash
# Proofs a-d for the SCI3 line merge, run in sequence. usage: run_abcd.sh SCRATCH
S=$1; W=/home/user/K-UI-NeXT/.claude/worktrees/sci3cd; M=$(git -C $W rev-parse 0c3dccf3); O=$S/out
mkdir -p $O; export TMPDIR=$S/work PYTHONDONTWRITEBYTECODE=1
echo "merged head $M" > $O/head.txt
# a
( time bash $S/scripts/h1.sh $M merged $O/a ) > $O/a.log 2>&1
# b and c: clean detached worktree of the merged head, tools run from it
T=$S/work/tools-wt; git -C $W worktree add --detach $T $M >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $T/.deps
cd $T; source .deps/kos/environ.sh >/dev/null 2>&1
for job in "b-stop-step build_standalone_stop_step.py a23c0014c59d402e6355bbb40710e99d5954c2a8" \
           "b-disc-header build_standalone_disc_header.py 2397bf1951cae3c11b1d1d84d0af5ec7a9c13aa1" \
           "c-vga-sd build_vga_sd.py 5032d31d211d56389ed2c845f7a8663cf79aae63" \
           "c-sci4-physical build_sci4_physical.py 9209cc9e1e4215e6e676af4252df06f6bbc022c2"; do
  set -- $job
  echo "## python3 tools/$2 <new folder> --revision $3  (in $(git rev-parse HEAD), changes $(git status --porcelain --untracked-files=no | wc -l))" > $O/$1.txt
  ( time python3 tools/$2 $O/$1 --revision $3 ) >> $O/$1.txt 2>&1; echo "exit $?" >> $O/$1.txt
done
echo "tools worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)" >> $O/c-sci4-physical.txt
cd $S; git -C $W worktree remove --force $T
# d
( time SCRATCH=$O/d bash $S/scripts/readers.sh b40b84d9 $M commit3 ) > $O/d.txt 2>&1
echo ALL DONE > $O/done
