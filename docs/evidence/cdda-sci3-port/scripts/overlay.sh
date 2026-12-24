#!/bin/bash
# The scratch model of the merge (2236bae7 + 814d9fb7), as the spec used it. Not the merge itself:
# the merge is the coordinator's, in its own worktree. usage: overlay.sh REPO WT
set -eu; REPO=$1; WT=$2
git -C "$REPO" worktree add --detach "$WT" 2236bae7bdd546bccef18ebb5678a559d540bc6c
ln -sfn "$REPO/.deps" "$WT/.deps"
cd "$WT"
git checkout 814d9fb7 -- Makefile.native-standalone-runprobe-test Makefile.native-standalone-sci3-test Makefile.retail-physical-sci4-test Makefile.vmu-native-vmu-lite-paced-sci3-test Makefile.vmu-native-vmu-lite-paced-sci4-test resources/distribution/apps/games/retail-physical.kui src/core/native_vmu_standard.c src/experimental/runprobe/run_probe.c src/experimental/sci3/sci3.c tests/run_probe_calls.py tests/run_sci3.sh tests/run_sci3_demand.py tests/run_sci3_faults.sh tests/run_sci3_standard_gates.py tests/sci3_demand_model.h tests/sci3_faults.py tests/sci3_model.h tests/test_image_loader_layout.py tests/test_native_stream_report_scope.py tests/test_native_vmu_sci_rx_policy.py tests/test_retail_package.py tests/test_retail_stack_graph.py tests/test_run_probe_calls.c tests/test_sci3_block.c tests/test_sci3_stream.c tests/test_sci4_physical_account.py tools/build_sci4_physical.py tools/check_native_vmu_only.py tools/check_retail_loader_layout.py tools/check_retail_stack.py tools/check_runprobe.py tools/stage_distribution.py 
# The merged top-level Makefile, from the in-progress merge commit 088fd7bb (this thread's Makefile plus
# the test-sci3, test-sci3-faults and test-sci4-physical targets).
git -C "$REPO" show 088fd7bb:Makefile > Makefile
python3 -c "import sys; sys.path.insert(0, \"tools\"); import stage_distribution as s; print(s.reader_digest())" # expect fced255e...
