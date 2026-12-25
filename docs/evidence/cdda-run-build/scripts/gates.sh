#!/bin/bash
# The E proof and the 11.7 gates on /home/user/wt-e, one after another.
WT=/home/user/wt-e
echo "start $(date)"
bash /home/user/K-UI-NeXT/docs/evidence/cdda-sci3-port/scripts/build15.sh $WT /home/user/gates/delivered
echo "delivered done $(date)"
bash /home/user/scripts/build15run.sh $WT 0 > /home/user/gates/run0.txt 2>&1
echo "run0 done $(date)"
bash /home/user/scripts/build15run.sh $WT 1 > /home/user/gates/run1.txt 2>&1
echo "run1 done $(date)"
echo ALLDONE
