#!/bin/sh
# The run reader's host results on the final sketch, for the evidence folder.
cd /tmp/spec/host
export RUN_CHECK_ROOT=/tmp/spec/wt
F=/tmp/spec/host/final
(python3 run_check.py --output /tmp/spec/host/out-check) > $F/run_check.txt 2>&1; echo "exit $?" >> $F/run_check.txt
cp /tmp/spec/host/out-check/run-check.json $F/run-check.json 2>/dev/null
RUN_CHECK_FLAGS='-DRUN_CHECK_COUNT=1' python3 run_check.py --output /tmp/spec/host/out-count --only ubsan > $F/counts.txt 2>&1; echo "exit $?" >> $F/counts.txt
rm -rf /tmp/spec/mut
python3 faults.py /tmp/spec/wt /tmp/spec/mut > $F/faults.txt 2>&1; echo "exit $?" >> $F/faults.txt
(python3 run_demand.py --output /tmp/spec/host/out-demand-off) > $F/demand-off.txt 2>&1; echo "exit $?" >> $F/demand-off.txt
(KUI_EXTRA_DEFS='KUI_SCI3=1 KUI_SCI3_RUN=1' python3 run_demand.py --output /tmp/spec/host/out-demand-on) > $F/demand-on.txt 2>&1; echo "exit $?" >> $F/demand-on.txt
echo done > $F/done
