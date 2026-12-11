#!/usr/bin/env bash
# Run from the smspp-project root. A complete replay may take several minutes.
set -euo pipefail
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_SingleFlowDCRBlock=ON -DBUILD_BranchAndXSolver=ON -DBUILD_TESTING=ON
cmake --build build --target SingleFlowDCRBlock_unit_test BranchAndXSolver_unit_test SingleFlowDCRBlock_test SingleFlowDCRBlock_rabax_replay -j 4
ctest --test-dir build -R '^(SingleFlowDCRBlock|BranchAndXSolver)_unit_test$' --output-on-failure
exe=build/tests/SingleFlowDCRBlock/SingleFlowDCRBlock_rabax_replay
inner=tests/SingleFlowDCRBlock/InnerBSCfg-RABaX-replay.txt
data=SingleFlowDCRBlock/data/subsolver_comparison/subsolver_comparison
"$exe" "$data/giul39_1/event1/PPH_benders/iter2_call73.nc4" "$inner" 10
"$exe" "$data/sun_10/event1/PPH_benders/iter0_call68.nc4" "$inner" 10
python3 tests/SingleFlowDCRBlock/replay_rabax.py --exe "$exe" --inner "$inner" --data "$data" --output /tmp/rabax-reproduced --seconds 2 --timeout 10 --jobs 16
