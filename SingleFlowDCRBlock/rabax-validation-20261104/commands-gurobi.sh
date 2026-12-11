#!/usr/bin/env bash
# Optional independent Gurobi checks; run from smspp-project after commands.sh.
# Requires the configured MILPSolver build with Gurobi and a working license.
set -euo pipefail
root=$PWD
report=tests/SingleFlowDCRBlock/rabax-validation-20261104
exe=/tmp/rabax-gurobi-independent-check
c++ -O3 -DNDEBUG -std=c++20 "$report/metadata/gurobi_independent_check.cpp" -o "$exe" \
 -I SingleFlowDCRBlock/include -I BranchAndXSolver/include -I SMS++/include -I build/SMS++ -I /usr/include/eigen3 \
 -L build/SingleFlowDCRBlock -L build/BranchAndXSolver -L build/SMS++ -L build/MILPSolver \
 -Wl,--no-as-needed -lSingleFlowDCRBlock -lBranchAndXSolver -lSMS++ -lMILPSolver -lnetcdf_c++4 -lnetcdf \
 "-Wl,-rpath,$root/build/SingleFlowDCRBlock" "-Wl,-rpath,$root/build/BranchAndXSolver" \
 "-Wl,-rpath,$root/build/SMS++" "-Wl,-rpath,$root/build/MILPSolver"
cd tests/SingleFlowDCRBlock
data="$root/SingleFlowDCRBlock/data/subsolver_comparison/subsolver_comparison"
"$exe" "$data/giul39_1/event1/PPH_benders/iter2_call73.nc4" GRBCfg.txt 10
"$exe" "$data/sun_10/event1/PPH_benders/iter0_call68.nc4" GRBCfg.txt 10
