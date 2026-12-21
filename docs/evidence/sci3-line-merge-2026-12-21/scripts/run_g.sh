#!/bin/bash
# Proof g: the K-UI ELF of BEFORE (2236bae7) and of the merged head, same scratch build ID, then objcmp.
S=$1; ID=00000000c3e1; O=$S/out/g; mkdir -p $O
for t in base kmerged; do
  echo "$t: $(git -C $S/work/$t rev-parse HEAD) changes $(git -C $S/work/$t status --porcelain --untracked-files=no | wc -l)" >> $O/trees.txt
  ( time SCRATCH=$S/work bash $S/scripts/kui_build_elf.sh $S/work/$t $ID $O/$t ) > $O/$t-build.txt 2>&1; echo "$t exit $?" >> $O/trees.txt
done
echo done > $O/done
