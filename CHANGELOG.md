# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- `MasterProblemBlock`: `-f m` of the tester, by which the vertical rows
  are the feasibility cuts of a region of m facets of each component at
  the trial point of the masters just solved, which they cut off while
  holding at the centre, as a bundle method on a function with a
  constraint part gets them, with the serious steps in the region and the
  rows kept with the trust region and no stabilization as `BundleSolver`
  keeps them (`intVrtMng`);
  `batch-grid`, the grid of the comparison of the `Solver` with `-C 0`
  over the shapes, the stabilizations, the forms, the boxes, the bounds,
  the empty level sets and the constraints (none, few and many
  feasibility cuts), by default without `BDMinQuadSolver`, and
  `grid-summary.py`, its tables per class of master problems with the
  exponents of the growth of the time in N and K

- `MasterProblemBlock`: `-C 0` and `-C 2` of the tester, by which each
  `Solver` is certified by itself, by the dual value of its multipliers,
  on a sequence of master problems that the tester alone determines, the
  same for every `Solver`, stabilization and form (`-C 0` with no
  reference, `-C 2` also comparing with the first `Solver`), with the bar
  `-G`; the variables added and removed in a round (`-k` 256 and 512,
  `-Y`), the flat cuts of `-L 2`, the boxes on a fraction of the variables
  and on one side (`-x 10 D + S`), the scales of the values and of the box
  (`-z`, `-Z`); the pairs of vertical rows that empty the master, with the
  recovery of the sequence from them (`-y`), the empty masters of `-I` and
  `-y` checked in every `Solver` (the status, an exception as a failure),
  the level above the model at the centre when the trial step is zero,
  the periods of `-w` as mean ones (`-P 1`), the entries of the list of
  `-S` to use (`-o`), the time of each `Solver` split into that of the
  routine of the library that solves, that of the interface and that of
  the changes of its master; `batch-bdmq` in
  the CI, `MPBSolvers-paper.txt` with every `Solver` on 1 thread,
  `MPBCfg-HiGHS-1.txt` and `QPCfg-HiGHS.txt`, which `MPBCfg-HiGHS.txt` now
  includes

- `MasterProblemBlock`: the long sequences of master problems of a bundle
  method, with the cuts added and removed in a round (`-A`, `-R`), the
  slots of each component (`-B`), the removal first of the cuts with a
  zero multiplier in the last solves of the first `Solver` (`-W`, `-O`),
  the periods of the changes (`-w` of the rounds of changes, in
  `common_utils`), the early drop of a `Solver` slow in the re-solves
  (`-X`, `-F`) and, with `-v 3`, the time of each solve and that of the
  first solve and of the re-solves of each `Solver`

- `UCBlock`: the 23rd to the 25th `Solver` of `BSCfg.txt`, the 8th and
  the 4th with incumbents and the 5th with the domination of the sweeps of
  different on nodes of `ThermalUnitDPSolver` (`intSweepDom` 1,
  `TUDPCfg-sdom.txt`, `TUDPCfg-sdom-b1.txt`, `TUDPCfg-sdom-noinc.txt`),
  of which `BSCfg-strict.txt` takes the 23rd and the 25th as its 15th and
  16th; `batches-tub/batch` also runs a few units with the commitment
  fixed and freed at random (`-k` 4096)

- `UCBlock`: the 18th to the 22nd `Solver` of `BSCfg.txt`, and the 10th
  to the 14th of `BSCfg-strict.txt`, `ThermalUnitExtDPSolver` with 64
  intervals of the band in its cost-to-go W (`TUEDPCfg-wctg64.txt`), with
  the intervals of the rule of `ThermalUnitDPSolver`
  (`TUEDPCfg-wctg0rule.txt`), with the multipliers of the rows of the band
  and of the ramps in the bound of its states (`TUEDPCfg-lag.txt`), also
  with no W (`TUEDPCfg-lag-nowctg.txt`), and with the bound of the
  completion by the roles of the instants (`TUEDPCfg-roles.txt`)

- `TwoStageStochasticBlock`: `InnerBCfg-le.txt` and `TSSBCfg-le.txt`,
  which declare the recourse of the `TwoStageStochasticBlock` and of the
  `MultiStageStochasticBlock` monotone, so that their Benders forms couple
  the copies to their master by u - z <= 0

- `UCBlock`: the 16th and the 17th `Solver` of `BSCfg.txt`, the 7th and
  the 14th with no cost-to-go W (`intWCtgIntervals` -2), and the 21st of
  `BSCfg-nuc.txt`, `NuclearUnitDPSolver` by the bounds with no W
  (`NUDPCfg-nowctg.txt`); `BSCfg-strict.txt` and `BSCfg-nuc-strict.txt`
  of `batches-tub/batch-strict` attach those with the multipliers of
  `intBoundLag` and with no W as well, so that the strict battery also
  checks them. The 14th and the 15th of `BSCfg.txt` are now the
  `ComputeConfig` `TUDPCfg-lag.txt` and `TUDPCfg-lag-wctg64.txt`, which
  the strict battery shares

- `UCBlock`: the 14th and the 15th `Solver` of `BSCfg.txt`, the 7th and
  the 12th with the multipliers of the rows of the band and of the ramps
  in the bounds of the search (`intBoundLag` 7), and the 20th of
  `BSCfg-nuc.txt`, `NuclearUnitDPSolver` by the bounds with the same
  multipliers (`NUDPCfg-lag.txt`), so that the batteries that use them
  compare them with the others

- `UCBlock`: the 12th and the 13th `Solver` of `BSCfg.txt`, the
  `ThermalUnitDPSolver` of `TUDPCfg-reuse.txt` with 64 intervals of the
  band of the reserves in its cost-to-go W at every horizon and with the
  fixed tent at every horizon (`intWCtgIntervals` 64 and -1), and a second
  run of each unit of `batches-tub/batch-reserve` with the powers and the
  reserves priced through the `Objective` (`-k 2183`), which rewards the
  reserves of these units, so that the band of W is built on units that
  have reserves; the run takes the formulations of
  `TUBForm-PC-3bin-T-PRes.txt`, `TUBCfg-3bin-PC-PRes.txt` and
  `TUBCfg-T-PC-PRes.txt`, whose Configuration of the `Objective` puts the
  reserves there also with no cost, as a `LagBFunction` asks, without which
  the dynamic programs refuse the terms that `-k 2048` adds

- `BinaryKnapsackBlock`: the rows 41-43 of `BSPar.txt`, `BranchAndXSolver`
  keeping up to 4 solutions (`intMaxSol`) best-first with `dblRAccSol`
  1e-2, depth-first on 4 workers and by the scheme `shared` on 4 workers,
  and the row 12 of `BSPar-reopt.txt`, best-first keeping its tree and up
  to 4 solutions; `test.cpp` also checks that the solutions of
  `new_var_solution()` are sorted by value and within `dblRAccSol` and
  `dblAAccSol` of the bound when these are finite
- `MILPSolver/ConvexMIQP`: the rows 24-25 of `BSPar-MILP.txt`, the r2f of
  `BranchAndXSolver` on `HiGHSMILPSolver` and, with 4 threads, on
  `CPXMILPSolver`, keeping up to 5 solutions, whose pool `test.cpp` checks
  on the data of the instance (feasibility, value, order, accuracy, no
  repetition, at most `intMaxSol`), as that of every other `Solver` with
  `intMaxSol` > 1, `CPXMILPSolver` among them

- `SMS++/MasterProblemBlock`: the rows of `MPBCfg-HiGHS.txt`, the
  `HiGHSMILPSolver` by HiPO, its interior point, which the fallback of
  HiGHSMILPSolver to the active set completes on the masters that HiPO does
  not solve, and of `MPBCfg-Clarabel-MT.txt`, the `ClarabelMILPSolver` on 8
  threads, both in `MPBSolvers.txt`; the ComputeConfig of Clarabel is
  `QPCfg-Clarabel.txt`, which the two rows of Clarabel include.
  `MPBCfg-PDHCG.txt` is for the new `PDHCGMILPSolver`, which is not in
  `MPBSolvers.txt`, since it does not tell a master with no solution and
  stops at its time limit (6 of the 56 cases of `batch-qp` without
  cutoffs, the 50 others solved).

- `MILPSolver/ConvexMIQP/BSPar-MILP.txt` and the batteries `batch-pump` and
  `batch-pump-L` (the latter out of the CI): the `BranchAndXSolver` on the
  `MILPRelaxationSolver` of `GRBMILPSolver`, `HiGHSMILPSolver`,
  `CPXMILPSolver` and `SCIPMILPSolver` with no rounding, the rounding and
  the feasibility pump (`intRoundRelaxation` 0, 1, 2, and 2 with
  `intPumpFreq` 1, also with 4 threads), cross-checked on linear instances
  with equality rows and on the integer knapsacks with a planted solution
  of the new option `-P` of the tester, which prints the sources of the
  true solutions of each `BranchAndXSolver` (`print_incumbent_sources()`
  of `common_utils`, read by `sources_found()` and `sources_absent()` of
  `batch_common.sh`); a sequential row with no rounding may have no true
  solution of the rounding or the pump, one with the rounding none of the
  pump, and the rounding and the pump of each back-end have to find one in
  the battery.
  `MILPCfg-GRB.txt` and `RelaxCfg-<B>.txt` hold what the rows of
  `GRBMILPSolver`, and the relaxations of each back-end, had written in
  `BSPar.txt` and in `InnerBSCfg-BX-GRB.txt` and `InnerBSCfg-BX-CPX.txt`

- `UCBlock/BSPar-BX.txt` has two `BranchAndXSolver` more, whose
  sub-Blocks are solved exactly, at the relative gap, the time limit and
  the one thread of its `:MILPSolver` (`BXLDCfg-DP-bench.txt`), and the
  same with the bundle stopped at a coarser violation at the nodes
  (`BXLDCfg-DP-node.txt`, `strNodeISCfg` `ISCfg-LDRS-node.txt`)

- `BinaryKnapsackBlock/BSPar-reopt.txt` has two `SCIPMILPSolver` more,
  which keeps the search of SCIP from a solve to the next
  (`intReoptimize` 1, the default) and which solves from scratch
  (`MILPCfg-reopt0.txt`); `batch-reopt-switch` swaps their
  `intReoptimize` between 0 and 1 (`MILPCfg-reopt1.txt`), the battery
  `batch-reopt-restrict` changes only the sense, the profits and the
  fixings of the items, which never enlarge the feasible region, and
  `BinaryKnapsackBlock_test` leaves out of each `BlockSolverConfig` of
  `-A`, which now names the `:Solver` of `-S`, those that the build lacks,
  as it does for `-S` (`drop_missing_Solvers()`)

- `TUDPS_test` takes the bit 32768 of `-k`: the Solver after the 1st are
  given, at each solve, the value of the 1st as the upper end of an
  estimate of the optimal value, and 10% of it (at least 1) less at
  alternate solves, and a dynamic program of the unit
  (`ThermalUnitDPSolverBase`) that the wrong estimate has limited must
  have solved again without it; `batches-tub/batch` sets it, and
  `UCBlock/BSCfg.txt` has six more `ThermalUnitDPSolver`, by bounds and by
  each scheme of `strAStarScheme` (`TUDPCfg-reuse.txt`), bounded by the
  estimate, by the schedule of their last solve and by the costs of the
  arcs that they keep from it (`intUseEstimate`, `intIncumbent`,
  `intReuse`), and the estimate on in its `ThermalUnitExtDPSolver`

- `UCBlock/BSPar-DP.txt` has a 5th Solver, the `LagrangianDualSolver` of
  `LDCfg-DPe-est.txt`, whose thermal units are solved by the A* of
  `ThermalUnitDPSolver` bounded by the estimate of the optimal value that
  each `LagBFunction` gives it and by its last schedule
  (`InnerBSCfg-DP-est.txt`, `TUBSCfg-DP-est.txt`); the batteries that run
  it declare it a relaxation as the 2nd (`-R ,r,,r,r`)

- with `-K`, `print_tree_stats()` gives, for a `BranchAndXSolver` whose
  own serial exploration keeps its tree, a line with the nodes of the
  frontier, those evaluated again and whether the incumbent of the last
  `compute()` has been kept

- `AbstractBlock_BDS_test` solves a master whose optimal face is not a
  single point, by the two `BendersDecompositionSolver` in the MILP regime
  of `SMS++/AbstractBlock/BSPar-BDS-Gap.txt` (the ordinary and the unified
  cuts), and checks that the first stops at the round where the master
  value is within `dblRelAcc` of the best upper bound, with the solution of
  that bound in the Block, and that both give its value

- `AbstractBlock_BDS_test` attaches a `BendersDecompositionSolver` with
  its default parameters, which keeps its reformulation, to a Block held
  locked by another owner, and checks that the Block is refused and the
  father of the subproblems is left as it is

- `BinaryKnapsackBlock_test` takes `-A f1[,f2...]`, differential
  `BlockSolverConfig` applied in turn to the attached Solver before each
  re-solve, and the battery `batch-reopt-switch` uses it to switch
  `intReoptimize` of each `BranchAndXSolver` of `BSPar-reopt.txt` between 1
  and 2 while it keeps its tree (`BSPar-reopt-to1.txt`,
  `BSPar-reopt-to2.txt`, `BX-reopt1Cfg.txt`, `BX-reopt2Cfg.txt`); the
  array `bkb_extra` of a battery passes further options to `bkb_run`

- `TwoStageStochasticBlock/BDSMCfg-Kelley-par-HiGHS.txt`, the
  `ParallelBundleSolver` of `BDSMCfg-Kelley-par.txt` with its master
  problem solved by HiGHS, whose `ComputeConfig` the two share
  (`KelleyCfg-par.txt`): the `BendersDecompositionSolver` with HiGHS of
  `BSPar-BDS-2S-par.txt` evaluates the subproblems of an iteration in up
  to 32 threads as the one with GUROBI does, instead of one after the
  other

- `TwoStageStochasticBlock/SRBSCfg-cssc.txt`, the `BlockSolverConfig` of a
  `CSSCScenarioReductionSolver` whose MILPs are those of the
  `BSCfg-scenred.txt` of the suite, which `TSSB_scenred_test -m cssc` now
  gives to `DiscreteScenarioSet::init_representative_pool()` (the new `-s`
  names another one, as `--reduction` of the `batches-scenred` batteries of
  `UCBlock` and `CapacitatedFacilityLocationBlock`), instead of building
  the `Solver` and its scenario applicator in code

- `-k 512` of `MILPSolver_ObjectiveWeight_test`, with which each leaf of
  the weighted tree has, as its father, a `Block` of its own out of the
  tree, as the subproblem of a `BendersBFunction` has the latter; the
  settings of `batch-weight` with all the changes have it too

- `print_tree_stats()` of `common_utils` prints, for a `BranchAndXSolver`
  whose scheme explorer keeps its tree, the rest of what the repair did
  (`BranchAndXSolver::KeptTreeRepair`): its counters, the events by class,
  the evaluations of the seeds, the nodes of the last search from the root
  and the time of the repair

- `AbstractBlock_BDS_test` checks that the master of the MILP regime,
  dismantled when the `BendersDecompositionSolver` is detached, leaves (B)
  under the father to which someone else has moved it meanwhile

- `PlanningBlock/BCfg-S-V.txt`, the state equation with a bound on the
  optimal cost and the visit rows, one more heuristic of `BSPar-PSS.txt`
  in `batches/batch`; `BCfg-S-LV.txt`, the integer state equation with the
  labels combined and the visit rows, and `BCfg-C-LC.txt`, `kChoose` with
  integer counts over the systematic groups completed by the cover and
  with the landmark rows, both run by `BSPar.txt` with the two `Solver`
  declared relaxations against the optimal cost, on the gripper, the line
  and three tasks of the IPC in the test directory of the module
  (childsnack pfile01, logistics98 prob32, trucks p01)

- the suite `PlanningBlock` runs the `PlanningSearchSolver` of
  `BSPar-Stubborn.txt`, with the strong stubborn sets and without, on two
  small tasks of the IPC in `instances/`, p03 of elevators-opt08-strips
  and probLOGISTICS-11-0 of logistics00, against their optimal costs 55
  and 48, which the stubborn sets of `PlanningBlock` missed when they kept
  only the applicable operators that interfere with one of the set

- the role `r=k` of `-R` of the testers of `common_utils`, a relaxation
  that has to give the same bound as the `k`-th `Solver` (1-based, in the
  order of registration) when both return `kOK` (`solver_twin`), a `k`
  beyond the `Solver` registered being said; `CSPBlock/batches/batch-structure`
  declares so the `LagrangianDualSolver` on copies of the sub-`CSPBlock`,
  the twin of the one on the sub-`CSPBlock`

- `CSPBlock/BSPar-LD.txt` has a third row, the `LagrangianDualSolver` of
  `LDCfg.txt` on copies of the sub-`CSPBlock` (`LDCfg-copy.txt`,
  `int_LDSlv_iBCopy` 1), which `batch-structure` declares a relaxation as
  the second; the ComputeConfig of the second is the fragment `LDCfg.txt`;
  and two rows of `BranchAndXSolver` (`BXCfg.txt`, one thread, and
  `BXCfg-par.txt`, 4 threads), whose nodes are solved by the
  `LagrangianDualRelaxationSolver` of `LDRSCfg.txt` branching on the
  indicators in the sub-`CSPBlock`, which must give the optimum

- `TSSB_test/batches/batch-sat`, a stochastic weighted MaxSAT whose
  scenarios are the `SATBlock` of the WCNF instance spot5_wt-8 of
  `SATBlock`, written by `sat_stochastic_gen` with the `SimpleDataMapping`
  of `SATBlock::chg_weights`, `SATBlock::chg_active` (a group of hard
  clauses on or off by one 0/1 datum) and `SATBlock::chg_costs`, and
  complete recourse: the `:MILPSolver` on the deterministic equivalent
  against the Lagrangian dual over the scenarios solved by OLL
  (`BSPar-SAT-LD.txt`, `SATBSCfg.txt`), with no here-and-now variable and
  with uncertain weights or hard clauses

- the makefile of the suite `TwoStageStochasticBlock` links `MMCFBlock`,
  `PlanningBlock` and `SATBlock` with its SAT solvers to `TSSB_test` and
  builds the generators `mmcf_tssb_gen`, `planning_stochastic_gen` and
  `sat_stochastic_gen` (`make generators`), so that `batch-mmcf`,
  `batch-planning` and `batch-sat` run with it as with CMake

- `AbstractBlock_BDS_test` checks that a `FakeSolver` attached to the
  father of the `Block` of a `BendersDecompositionSolver` in the MILP regime
  is told of a change of that `Block`, not of the cuts of the master, while
  the Solver is attached and after it has gone (`BSPar-BDS-Deepest.txt`)

- the suite `BinaryKnapsackBlock` cross-checks the
  `CoreDPBinaryKnapsackSolver` also with 4 solutions (`CDPCfg-ksol.txt`),
  for which the test walks `new_var_solution()` and checks each solution
  (feasible, of the value it reports, not better than the first, not
  repeated), and within a relative error of 1e-3, spent on the cuts
  (`CDPCfg-eps.txt`) or half on an eps-dominance (`CDPCfg-epsdom.txt`);
  `BSPar-reopt.txt` adds `intReopt 5`, also with 4 solutions
  (`CDPCfg-reopt5.txt`), and ctest runs the sweep of `batch` on it
  (`BinaryKnapsackBlock_test/batch-reopt`)

- `BinaryKnapsackBlock_test/grid`, a regression of the
  `CoreDPBinaryKnapsackSolver` warm started on a value off the grid of the
  profits of its core, which missed the optimum by 1 (`knapPI_grid.csv`,
  `BSPar-grid.txt`)

- the suites `GeneralizedAssignmentBlock` and `MultiKnapsackAssignBlock`
  cross-check three more `LagrangianDualSolver`, whose knapsacks are
  solved by the `CoreDPBinaryKnapsackSolver` with 4 solutions fetched by
  the bundle, with the cutoffs and within the accuracy that the bundle asks
  (`LDCfg-ksol.txt`, `LDCfg-cut.txt`, `LDCfg-eps.txt`, with their
  `SubBSPar-*.txt` and `KnapBSCfg-*.txt`)

- `UCBlock`: `TUDPS_test -U <class>[,<k>]` reads the `k`-th `UnitBlock` of
  that class of a `UCBlock` instance alone, so that the dynamic programs of
  any unit are compared with the `:MILPSolver`; the new bits of `-k` change
  the prices in the `Objective`, the fixings, the costs and the size of the
  unit, and `-A` asks the Solver that close their gap to agree within it;
  `batches-tub/batch-conversion` runs so the `ConversionUnitBlock` with
  `BSCfg-cu.txt` (`ConversionUnitExtDPSolver` with `CUEDPCfg.txt` and its
  overrides, `ConversionUnitDPSolver` with `CUDPCfg.txt` and one override
  per search), `batches-tub/batch-battery` the `BatteryUnitBlock` with
  `BSCfg-bu.txt` (`BatteryUnitDPSolver` with the defaults,
  `BUDPCfg-exact.txt` and `BUDPCfg-iter.txt`); `CUBSCfg-DP.txt`,
  `CUBSCfg-EDP.txt` and `BUBSCfg-DP.txt` read `CUDPCfg.txt`,
  `CUEDPCfg.txt` and `BUDPCfg-exact.txt`, so that the Lagrangian Duals of
  `batch-conversion` and `batch-pypsa` run them with the same options; both
  `batch-conversion` run `chp_3n_3g_1cl_ramp1`, whose ramps, of one `p_nom`
  per hour as in PyPSA-Eur, cannot bind, so that the dynamic programs take
  it

- `UCBlock/batches/batch-conversion` runs `BSPar-DP-CU.txt`, i.e.,
  `BSPar-DP.txt` with two more `LagrangianDualSolver` whose
  `ConversionUnitBlock` is solved by `ConversionUnitDPSolver` and by
  `ConversionUnitExtDPSolver` (`LDCfg-DP-CU.txt`, `LDCfg-DP-CUE.txt`,
  `InnerBSCfg-DP-CU.txt`, `InnerBSCfg-DP-CUE.txt`, `CUBSCfg-DP.txt`,
  `CUBSCfg-EDP.txt`), declared relaxations as the 2nd; the instances with
  ramps or a continuous design, which the two refuse, keep `BSPar-DP.txt`

- `LagBFunction_test` prints, with -v and at any KO, under the line of the
  round the line `verdicts:` with the value of the LP and the verdict of
  each `Solver` of NDOBlock, since that line gives only the first KO

- `MMCFBlock`: `MMCFND_test` solves each formulation with every `Solver` of
  its `BlockSolverConfig`, each against the monolithic optimum, and
  `batch-nd` takes the file of the formulations; where the build has the
  `BranchAndXSolver`, CMake gives it `NDForm-BX.txt`, whose arc formulation
  is also solved by a `BranchAndXSolver` with the
  `LagrangianDualRelaxationSolver` of one knapsack per arc at its nodes
  (`BSPar-ND-Arc-BX.txt`, `BXCfg-ND.txt`, `InnerBSCfg-ND.txt`,
  `LDRSCfg-ND.txt`); `makefile-nd`, which `MMCFND_test` lacked, and its
  section in the README

- `LagBFunction_test -P 1` also asks for no rounding residue: a Variable x
  of NDOBlock at a rounding off its bound 0, or a Lagrangian cost left of a
  cancellation, below 1e-13 and not 0, is a KO; `batch` runs with it the
  hard LagBFunction of `NDOPar-Hard.txt`, among which a multiplier that the
  master problem put on its bound 0 used to come out as 2^-50

- `UCBlock`: `BSPar-PYPSA-BUDP.txt`, for `batch-pypsa`, compares the
  Lagrangian Dual whose `BatteryUnitBlock` are solved by
  `BatteryUnitDPSolver` (`LDCfg-BUDP.txt`, `InnerBSCfg-BUDP.txt`,
  `BUBSCfg-DP.txt`) with the one whose inner Block are all LP and with the
  `:MILPSolver`; the extendable batteries, which have a design variable,
  are refused by the dynamic programming

- `LagBFunction_test -P 1` (`--precise`) asks the Solver of NDOBlock for
  an exact answer: `kLowPrecision` is a KO, and so is an optimal answer
  whose bounds leave out the value of the LP; `batch-easy` runs with it the
  level master with an easy component that is not scaled
  (`NDOPar-Lvl-NoCopy.txt`, size 0), whose lambda is fixed to 1 and which
  used to stop with `kLowPrecision` at `intMaxLevelNR`

- `HQPBlock`: the nonlinear hard rows as cones, the formulations F2 of
  `HQPForms-quad.txt` and F8 of `HQPForms-conic.txt` (`HQPBCfg-cone.txt`),
  solved in `batch-qcqp` by MOSEK and Clarabel (`HQPBSCfg-cone.txt`), and
  F2 of `HQPForms-trots.txt` (`HQPBCfg-trots-cone.txt`), solved in
  `batch-trots` by MOSEK with 8 threads on the primal form of the problem
  (`HQPBSCfg-trots-cone.txt`, `InnerBSCfg-mosek-trots-cone.txt`,
  `MOSEKCfg-trots-cone.txt`) and each level scaled by `intLevelScale 2`
- `HQPBlock`: the formulations F3 to F6 of `HQPForms-trots.txt`, the sum-exp
  and p-norm rows lifted with the cuts of their terms covering 90% of the
  excess (`HQPBCfg-trots-lift.txt`, only one kind in `-lift-se.txt` and
  `-lift-pn.txt`) and the implied rows of the terms
  (`HQPBCfg-trots-impl.txt`), F9 and F10 of `HQPForms-conic.txt` the same
  on the conic hierarchy (`HQPBCfg-cuts-cover.txt`,
  `HQPBCfg-cuts-implied.txt`), and the instance `<case>-log.nc4` of
  `batch-trots`, the LTCP rows in the logarithmic form
- `HQPBlock`: the formulations F7 to F9 of `HQPForms-trots.txt`, F4 with
  three tangents of each term cut (`HQPBCfg-trots-tan.txt`), then with the
  terms below their mean share in one aggregate cut
  (`HQPBCfg-trots-agg.txt`), then with the fraction of the excess covered
  adaptive (`HQPBCfg-trots-adapt.txt`), and F11 of `HQPForms-conic.txt`
  with the three on the conic hierarchy (`HQPBCfg-cuts-pieces.txt`)
- `HQPBlock`: the 5th and the 6th `HQPSolver` of `HQPBSCfg-trots.txt`, with a
  single inner Solver for all the levels, Gurobi with the barrier after
  10^5 iterations of the simplex (`InnerBSCfg-gurobi-ipmfb.txt`,
  `GRBCfg-ipmfb.txt`) and the sparse backend of ProxQP warm started
  (`InnerBSCfg-proxqp-sparse.txt`, `ProxQPCfg-sparse.txt`)

- the suite `GeneralizedAssignmentBlock` cross-checks also a
  `BranchAndXSolver` whose heuristic starts the primal recovery from the
  best assignment and prices it by the multipliers (`intRecoveryStart` and
  `intRecoveryPrices` of `PrimalProximalHeur`, `intStart` and `intPrices`
  of the repair heuristic, in `InnerBSCfg-LD-rec.txt` and
  `RepairBSCfg-imp.txt`), as the 12th Solver of `BSPar.txt`

- `MasterProblemBlock_test` takes `-s 3`, the master problem with no
  stabilization, when the data bound it (the box on all the variables, the
  global lower bound, or the lower bounds on the components and no linear
  part); `batch` runs it on the primal and on the dual master problems with
  the box (`none`, default 1)

- `MasterProblemBlock_test` takes `-p 1`, a copy of the first master
  problem in the other form, and checks for each master problem solved the
  identities of its step scale t~ (`get_step_scale()`): d* = - t~ z*,
  - v* = Sigma* + 2 D*_{t~}( z* ) and 0 <= Delta* <= - v* (- v* = Delta*
  under the trust region), and that the two forms of the first Solver give
  the same v*, Sigma*, || z* ||^2, mass and t~; `batch` runs it on the
  primal master problems of each stabilization, with and without the lower
  bounds and the box (`pform`, default 1)

- `BSPar-PSS.txt` of the suite `PlanningBlock` has three more
  `PlanningSearchSolver`, whose potentials are reweighted into the tables of
  `intPSSDualTables`: the tables alone (`intPSSHeur` 2), lazy A* with the
  tables of the dual solutions kept and of the last one, and lazy A* with
  those of the Lagrangian dual of `HeurBSCfg-LD.txt`; the structures over a
  horizon keep the potentials

- `batch` of the suite `PlanningBlock` also solves the optimal cost
  partitioning over the interesting patterns of at most two variables with
  the graphs shrunk to their coarsest bisimulation (`BCfg-G2-B.txt`), and
  the state equation with the pair rows separated until none is violated
  (`BCfg-S-P.txt`) by the `:MILPSolver` of `BSPar-P.txt`, whose
  `MILPCfg-sep.txt` has `intRelaxIntVars` 2, against the values of the pairs
  over the default groups of kGroups, 7 on the gripper and 3 on the line

- `MasterProblemBlock_test` takes `-a <r>`, a copy of the first master
  problem that recomputes the constants of the cuts exactly every `r`
  moves of the reference (`set_alpha_refresh()`), and `batch` gives it
  (`aref`, default 1) to the primal and to the dual sweeps

- the battery `batch-k` of `MMCFBlock_test` cross-checks with the
  `LagrangianDualSolver` of before a first one whose `BundleSolver`
  evaluates the components in a single thread, in the order of their model
  errors over their costs (`intIncrOrder` 1), and defers the null steps that
  the predicted model error says serious (`dblIncrPred` 1); both take their
  `ComputeConfig` from `LDCfg-K.txt`, and `MMCFBlock_ML_bench` keeps the
  last one

- `BSPar-PSS.txt` of `PlanningBlock_test` also cross-checks with the
  `PlanningSearchSolver` four `BranchAndXSolver` (`BXCfg.txt`) whose inner
  Solver is the `PlanningRelaxationSolver`, over the prefixes of the plans
  with the states reached by a costlier prefix pruned (`PRSCfg.txt`):
  best-first with the bound of the cost of the prefix (`PRSBSCfg.txt`) and
  plus that of the `:MILPSolver` of `HeurBSCfg-LP.txt` from the state it
  reaches (`PRSBSCfg-LP.txt`), depth-first, and depth-first on two
  workers; `HeurBSCfg-LP.txt` is in additive mode, so that the
  `PlanningRelaxationSolver` leaves the other Solver registered to the
  `PlanningBlock` (since SMS++ 0.9.0).

- `BSPar-PSS.txt` of the suite `PlanningBlock` also compares the
  `PlanningSearchSolver` whose heuristic is maxed with the saturated cost
  partitionings over the abstractions of the task (`intPSSMaxSCP`), in
  every state and by lazy A* with the memo of the values of the relaxation
  (`intPSSLPMemo`), on one and two workers, and with the Lagrangian dual

- `TUBForm-startup.txt` has 3bin and T with Perspective Cuts and the
  start-up type indicators (`TUBCfg-3bin-PC-STI.txt`,
  `TUBCfg-T-PC-STI.txt`, differential ones of `TUBCfg-3bin-PC.txt` and
  `TUBCfg-T-PC.txt`) and pt, DP, SU, SD and SUSD with Perspective Cuts as
  its 12th to 18th formulations, `TUBForm-startup-3bin-T.txt` 3bin with
  Perspective Cuts and 3bin and T with both as its 5th, 7th and 8th, and
  `NUBForm-startup.txt` 3bin with the default rows and pt
  with the caps of the runs by the rules (`NUBCfg-pt-RC.txt`) as its 5th
  and 6th, so that
  `batch-startup` compares these options with the tiers too.

- `BSCfg-nuc.txt` attaches `NuclearUnitExtDPSolver` within the larger of
  the relative and of the absolute accuracy asked (`NUEDPCfg-acc-rel.txt`,
  `dblRelAcc` 1e-4 and `dblAbsAcc` 1) as its 19th `Solver`, and
  `NUBForm-rules-opt.txt` has F1 with the bit `F1Strong`
  (`NUBCfg-T-F1S.txt`) as its 9th formulation.

- `BSCfg-nuc.txt` attaches `NuclearUnitExtDPSolver` and
  `NuclearUnitDPSolver` by the bounds with `dblDomEps` 100
  (`NUEDPCfg-eps.txt`, `NUDPCfg-eps.txt`) as its 14th and 15th `Solver`,
  and `TUDPS_test` takes a `Solver` whose lower bound is below its value
  when that interval contains the optimum of the 1st one.

- `BSCfg-nuc.txt` attaches `NuclearUnitExtDPSolver` within the same
  error that also cuts the pieces of the value functions
  (`NUEDPCfg-pieces.txt`, `intDomPieces` 1), within the error of the
  absolute accuracy asked (`NUEDPCfg-acc.txt`, `dblDomAcc` 1 and
  `dblAbsAcc` 100) and with the bound of the completion from more than 3
  on-states (`NUEDPCfg-cb.txt`, `intCBMinStates` 3) as its 16th, 17th
  and 18th `Solver`, so that the batteries solve these options too.

- `batch-startup` also runs the units of 96 instants with a first delay
  of the tiers below the minimum down time and no start-up cost
  (`96below` of `gen_startup_tiers.py`), as in the fleets with tiers, in
  the formulations of `TUBForm-startup-3bin-T.txt`, `SUTypes` included.

- `-k 1024` of `TUDPS_test` changes, in turn, the start-up costs and the
  shut-down costs of the unit after the `Solver`s are attached, by the
  setter or, half of the times with `-k 128`, through the `Objective`;
  `batch-nuclear` runs it in the rounds of `-k 1400 -b 2` (before
  `-k 376`) on units given a shut-down cost (`-d 100`), and
  `batch-startup` in those of `-k 1735` and, on the nuclear units with
  `-d 100`, of `-k 2040` (before 711 and 1016), so that the labelled
  dynamic programs hear `eSetSUC` and `eSetSDC`.

- `cutoff_gap_test` of `BundleSolver`, for `dblCutOffGap`: the run that
  stops at a trial point beyond the cutoff without it, the one that stops
  only at a stability centre within the margin with it, and a second call
  after the global pool is emptied, whose master has no model; the
  configurations are differential overrides of `BSCfg-bdmq.txt`

- `-k checkcfg` and `-q levels` of `MMCFMaxMin_test`: each run is checked
  level by level by the Linear Programs of the linear algorithm
  (`MMCFMaxMinSolver::max_level()` of the `MMCFMaxMinSolver` of checkcfg),
  binding for the inexact Newton method, with the levels of `-q` expected
  to fail; a Solver with the archive and a cutoff must reject no
  certificate and, with a `LagrangianDualSolver` that has solved twice,
  must have moved some entries of its global pools

- the 10th Solver of `BSPar-MMF.txt` (`MMFCfg-N10.txt`), the inexact
  Newton method on the Lagrangian decomposition of
  `MMFLDBSCfg-cap-sides.txt`, whose global pools follow the deficits, with
  the levels left open closed by HiGHS; `batch-mmf` runs all the cases
  with `-k MMFCfg.txt`; `BSPar-MMF-close1.txt` has the same with few
  iterations of the bundle and the variant that closes a level at its
  lower bound, run on `toy-u1`; the `ComputeConfig` of the
  `LagrangianDualSolver` of `MMFLDBSCfg-cap.txt` is the fragment
  `MMFLDCfg-cap.txt`, which `MMFLDBSCfg-cap-sides.txt` includes with its
  changes

- `MMCFMaxMin_unit_test` (`makefile-mmfu`), for the parameters of the
  Newton method of `MMCFMaxMinSolver`

- `-K k[,seed[,kind]]` of `MMCFBlock_test`, whose steps change the demand of
  a commodity (kind `d`), after each of which every `Solver` is solved
  again and compared with the first; at the end the entries of the global
  pools of the `LagBFunction` of each `LagrangianDualSolver` that followed
  the new deficits and those deleted are printed

- `batch-s` of `MMCFBlock_test`, which runs the four smallest Canad
  instances with `-K 5,1,d` and `BSPar-2S-sides.txt`, a `HiGHSMILPSolver`
  and two `LagrangianDualSolver` with `LDCfg-BDMQ.txt` (the master problem
  solved by `BDMinQuadSolver`), the second with `str_LagBF_CCfg LBFCfg.txt`
  (`intPoolSides 1`, the tolerance of `LBFChkCfg.txt`) and bit 2 of
  `intFrcLstSS`; a test only with `MCFClassSolver` and `BDMinQuadSolver`

- `BundleSolver`, the testers of `BundleSolver` whose master problem is
  solved by `BDMinQuadSolver` (label `SMS++;BundleSolver;BDMinQuadSolver`):
  `center_reeval_test` and `center_reeval_shf_test`, for bit 2 of
  `intFrcLstSS`, which computes at the stability centre at the beginning of
  `compute()` the components whose value there is not known, the second
  with bit 3 of `intRstAlg` on a `LagBFunction` solved by HiGHS, and
  `cutoff_frc_test`, for bit 0 after a `kCutOff` at a centre changed by a
  Modification; the configurations are differential overrides of
  `BSCfg-bdmq.txt`, whose master is that of `MPBCfg-BDMQ-prox.txt` of
  `PolyhedralFunctionBlock`

- the fourth Solver of `BSPar-2S-LD.txt` is again the recursive dual
  (`LDrecCfg.txt`), whose units that are linear programs are now easy
  (`intDoEasy` 1), and `batch-ec` also solves the Benders form of the
  energy communities with `BSPar-BDS-2S-LD.txt`, whose subproblems are
  solved by that dual (since SMS++ 0.9.0).

- `SMS++/ThinComputeInterface`, a tester that checks at compile time that
  `BundleSolver`, `MILPSolver`, `MILPRelaxationSolver`,
  `LagrangianDualSolver`, `PrimalProximalHeur`,
  `LagrangianDualRelaxationSolver` and `BendersDecompositionSolver` have all
  the `set_par()` and `get_*_par()` of `ThinComputeInterface`, by index and
  by name, when they are the static type of the call, and on objects that
  an int parameter set by name and a double one set by index are read back

- `batch-ec` of `TSSB_test` also solves every energy community with the
  nested Lagrangian duals of `BSPar-2S-LD.txt`, whose third Solver is now
  the nested dual with a `ParallelBundleSolver` as the outer bundle in
  place of the recursive dual, which on these instances does not reach the
  accuracy in 30 minutes (since SMS++ 0.9.0).

- on the first unit of the first seed of each family `batch-nuclear` also
  runs the rounds of `-k 143` and, outside CI, of `-k 112` with
  `BSCfg-nuc-copy.txt`, whose `:MILPSolver` follows the
  changes and whose `BlockCopySolver` writes the unit as it is at each
  solve and solves the copy from scratch by the `:MILPSolver` of
  `BSCfg-nuc-milp.txt` (`BCSCfg-nuc.txt`), so that the reoptimization is
  compared with a unit that has seen no change; not with the negative
  costs of the rules of `-k 256`, which the data of a unit cannot have.
- outside CI, on the first unit of the first seed of each family,
  `batch-nuclear` runs the compact formulations of the rules
  (`NUBForm-rules.txt`) through the rounds of `-k 376 -b 2`, and so, also
  as read, the options of `NUBForm-rules-opt.txt`: F2 with its rows
  separated (F2-WC), F2 with the perspective cuts on the bands (F2-BP), F0,
  F3a and F2A with the coupled rows of the stability, F2 on the DP
  formulation on every run and the pt formulation with the caps of the
  runs.

- the battery `batches-tub/batch-startup` of `TUDPS_test` runs the units of
  `1UC_Data` (24 and 96 instants, also off before the horizon, and two
  nuclear units) with the start-up tiers that `gen_startup_tiers.py` of
  UCBlock gives them, comparing every formulation (`TUBForm-startup.txt`,
  `TUBForm-startup-3bin-T.txt`, `NUBForm-startup.txt`), the start-up type
  indicators of `TUBCfg-3bin-STI.txt` and `TUBCfg-T-STI.txt` included,
  with the dynamic programs; the new bit 512 of `-k` changes the costs of
  the tiers, by the setter or through the `Objective`.
- `batches-tub/batch-startup` also runs the two nuclear units with
  `-k 1016`, the tiers changed in the same rounds as the costs, the
  fixings and the modulation ramps of the rules and the thermal data.

- with `-v 2`, `MasterProblemBlock_test` also writes, after the time of the
  solves of each `Solver`, a line `<Solver> phases:` for each `:MILPSolver`
  with that time split by `MILPSolver::get_phase_time()` into `compute()`,
  its model, `guts_of_compute()`, the setup and the solve of the library of
  the back-end and the reading of the solution, and with the time of the
  interface between the `Block` and the back-end

- the battery `batch-generated` of `HQPBlock_test` compares three more
  Solvers (`HQPBSCfg.txt`): `HQPDAQPSolver` eliminating the equality rows
  of the levels solved (`intEqReduction`), which must take fewer
  iterations than the one that does not, `HQPSolver` with the levels zero
  at the previous `compute()` merged into the next one (`intMergeZero`),
  whose `x` is not checked, and `HQPSolver` with DAQP eliminating the
  equality rows also from a warm start (`intDAQPEqReduction`)

- the battery `batch-mmf` of `MMCFMaxMin_test` also computes the max-min
  fair rates with the Newton method of `MMCFMaxMinSolver` (`intSearch` 2),
  the slack copy solved by HiGHS and by the Lagrangian decomposition of its
  capacities (`MMFLDBSCfg-cap.txt`), with `MCFSolver<MCFSimplex>` for the
  components and `BDMinQuadSolver` for the master problem
- `batch-nuclear` of `TUDPS_test` attaches seven more dynamic programs
  (`NUDPCfg-b1.txt`, `-hda`, `-farm`, `-kbfs`, `NUEDPCfg-nobnd.txt`,
  `-nodom`, `-wctg0`) and runs each unit with the rules also with `-k 112`
  and `-k 264`: the new bits of `-k` fix and free the variables of the rules
  (16, to 0, and m_t and d_t also to 1), change the modulation ramps (32)
  and the thermal data (64) after the Solvers are attached, and write
  negative costs of the rules in the `Objective` (256, those of the
  downward steps, of the deep decreases and of the starts of the downward
  modulations), with the `:MILPSolver` still the reference, since every
  formulation of the rules is exact for them; one more run makes all these
  changes three rounds at a time (`-k 376 -b 2`), the new option `-b` of
  `TUDPS_test` solving every k + 1 rounds, so that the `Modification`s of
  several rounds reach the Solvers together.

- `HQPBlock/HQPBSCfg.txt` attaches as the 20th and the 21st HQPSolver
  `HQPStageSolver` with the residuals of the rows updated along the steps
  (`intResUpdate` 50, `HQPStageCfg-res.txt`) and with the warm start
  shifted by one stage (`intWarmStart` 2, `HQPStageCfg-shift.txt`), as
  differential overrides of `HQPCfg-stage.txt`; the positions of the
  tolerances of `batch-generated` follow

- `HQPBlock/HQPBSCfg.txt` attaches as the 22nd HQPSolver `HQPStageSolver`
  with each solve from scratch (`intWarmStart` 0, `HQPStageCfg-cold.txt`),
  and `batch-radial`, outside CI, solves the step `radial8_N010_s086` also
  from its own solution (`-P` with the file itself), where the 15th and
  the 21st must take fewer iterations than the 22nd (`-I`); the positions
  of the tolerances of `batch-generated` follow

- `HQPBlock/HQPBSCfg.txt` attaches as the 23rd HQPSolver `HQPStageSolver`
  with the warm start repaired (`intWarmRepair` 1,
  `HQPStageCfg-repair.txt`), which in `batch-radial`, outside CI, must
  take fewer iterations than the 22nd on the step `radial8_N010_s086`
  reached from `radial8_N010_s085` (`-I 23:22`); the positions of the
  tolerances of `batch-generated` follow

- the battery `batch-nuclear` of `TUDPS_test` also compares, outside CI and
  once per unit with the operating rules, the compact formulations of the rules
  of `NuclearUnitBlock` with the default one (`NUBForm-rules.txt`: F1T, F0, F2
  and its variants, F3a, F3b, F4, on the T formulation without Perspective
  Cuts, and F2 on the SUSD formulation with the caps of the runs by the reach
  of the rules, `NUBCfg-SUSD-F2-RC.txt`; F2 with the coupled rows of the
  stability, with the starts and the ends continuous, with the automaton of
  the modulations and with the perspective cuts on the cases of the move,
  and the formulation of Jenkins et al., `NUBCfg-T-F2-CS.txt`,
  `NUBCfg-T-F2-CB.txt`, `NUBCfg-T-F2A.txt`, `NUBCfg-T-PC-F2-CP.txt`,
  `NUBCfg-T-JZ.txt`, with the codes of the formulation of
  `NuclearUnitBlock` in the bits 8-11), and on the first unit of each
  family the flows on the label graph of the rules (`NUBForm-graph.txt`),
  whose `:MILPSolver` stops at 300 seconds (`BSCfg-nuc-lim.txt`), the
  `:MILPSolver` of a single unit being written once in `MILPCfg-NUB.txt`;
  `TUDPS_test` compares the copies of the unit as `SolveAll()` compares
  the Solver of one, a copy whose 1st Solver stops before closing its gap
  giving the interval between its bound and its value, which must contain
  the optimum of the others

- `UCBlock/BlockCopySolver`, a `Solver` of the testers that solves a copy of
  its `Block` in the formulation of a `BlockConfig` of its own, so that the
  formulations can be compared in one run as further `Solver` of one
  `BlockSolverConfig`, each with its own time; it is built with
  `TUDPS_test`

- `UCBlock/BSCfg-nuc.txt` attaches as the 6th Solver the
  `NuclearUnitExtDPSolver` that bounds its states also by the cost-to-go
  per label (`intWCtg` 2, `NUEDPCfg-wctg2.txt`), so that `batch-nuclear`
  and `batch-edf` compare it with the others

- `HQPBlock`: the 4th `HQPSolver` of `HQPBSCfg-trots-lazy.txt`, MOSEK with
  8 threads and tolerances `1e-6` (`InnerBSCfg-mosek-trots.txt`,
  `MOSEKCfg-trots.txt`) as the single inner Solver, with which
  `Head-and-Neck_05` of TROTS is solved
- `HQPBlock`: `batch-trots` takes the cases of any protocol of TROTS out of
  the zip of the protocol, and `TROTS_CASES=cover` gives 7 cases of
  different sizes (proton, head-and-neck and prostate VMAT ones); a weighted
  sum that `trots2nc4.py` refuses (nonlinear objectives) is skipped
- the battery `batches-tub/batch-edf` of the suite `UCBlock`: the test
  `Block`s of the nuclear unit of EDF (`1UC_Data/edf` in the data of
  `UCBlock`), each solved on the formulations of `NUBForm.txt` by the
  `Solver` of `BSCfg-nuc.txt` and checked against its optimum, the value of
  the expected output of EDF; `TUDPS_test` takes that optimum with `-r`,
  the 1st `Solver` of each copy having to give it at the first solve

- the tester `MMCFMaxMin_test` of the suite `MMCFBlock` and its battery
  `batch-mmf`: the max-min fair rates of `MMCFMaxMinSolver` (`BSPar-MMF.txt`,
  linear and binary and linear with HiGHS and Gurobi, linear with the
  barrier of Gurobi and with the Lagrangian decomposition of
  `MMFLDBSCfg.txt`, linear with HiGHS from scratch, `intScratch`) on small
  NCFlow instances (`data-mmf`), a commodity per pair and per origin,
  against those of the exact algorithm of Danna et al. in the code of
  Soroush, with the time of each `compute()`

- the suite `MILPSolver/ConvexMIQP`: `MILPSolver_ConvexMIQP_test` generates
  from a seed the random strictly convex MIQPs of the paper of FAST-QPA, and
  those it does not have (equality and ranged rows, bounded and binary
  integer variables, bounded continuous ones, a maximization, two kinds of
  infeasible instance, a singular Hessian whose kernel is on the integer
  variables, on all of them or on the continuous ones, and a zero one), and
  cross-checks the `FASTQPAMILPSolver`, with its defaults and three
  variants, against `GRBMILPSolver` and `CPXMILPSolver` (`BSPar.txt`),
  checking the solution each of them writes on the data, and the
  `FASTQPAMILPSolver` by its check of the optimality conditions
  (`dblKKTTol`), which on a problem with no integer variable checks its dual
  solution too; with `-r`, an instance that the `FASTQPAMILPSolver` must
  refuse with `kError`; the batteries `batch-paper`, `batch-edge` and
  `batch-singular`

- the `BranchAndXSolver` whose relaxation is the `FASTQPARelaxationSolver`
  in `MILPSolver/ConvexMIQP`, as the 7th `Solver` of `BSPar.txt`
  (`BXCfg.txt`, depth-first with the lazy protocol and the `State` of the
  father, and `InnerBSCfg-BX-FQ.txt`) and, with 4 threads, as the 8th, so
  that the batteries compare the tree of `FASTQPAMILPSolver` explored by
  the driver with the `FASTQPAMILPSolver` and with the references; the
  tester links `BranchAndXSolver` when it is in the build

- the `BranchAndXSolver` whose relaxation is a `:MILPSolver` itself, which
  as every `:MILPSolver` is a `RelaxationSolver`, in
  `MILPSolver/ConvexMIQP`, as the 9th and the 10th `Solver` of
  `BSPar.txt`, one for `GRBMILPSolver` and one for `CPXMILPSolver`
  (`HiGHSMILPSolver` and `DAQPMILPSolver` do not solve all the relaxations
  of these instances): `BXCfg.txt`, the `ComputeConfig` of all the
  `BranchAndXSolver` of the suite, with `InnerBSCfg-BX-GRB.txt` and
  `InnerBSCfg-BX-CPX.txt`, the continuous relaxation of `RelaxCfg.txt` with
  the dual simplex, since the default method of GUROBI and CPLEX for a QP
  does not start from the basis of the father (with it, the evaluations of
  a node are about 5 times as long, and CPLEX calls some nodes unbounded);
  `drop_missing_Solvers()` leaves out a `BranchAndXSolver` whose
  `BlockSolverConfig` names a `Solver` that is not in the build

- `SMS++/MasterProblemBlock/MPBCfg-FASTQPA.txt`, the `FASTQPAMILPSolver`
  for a list of the primal master problems and of the dual ones with few
  cuts: it is not in `MPBSolvers.txt`, since the dual of a dual master
  problem with hundreds of cuts, whose bounds are rows, is degenerate, and
  FAST-QPA, meant for few rows, does not solve it

- `NuclearUnitDPSolver` of UCBlock in the nuclear batteries of UCBlock:
  `BSCfg-nuc.txt`, `BSCfg-nuc-strict.txt`, `BSCfg-nuc-lim.txt` and
  `BSCfg-nuc-lp.txt` attach it as the 3rd Solver, serial (`NUDPCfg.txt`),
  as the 4th, with the economic dispatches of its on nodes on 4 threads
  (`NUDPCfg-par.txt`), and as the 5th, searching its graph by the bounds of
  `intBoundPrune` (`NUDPCfg-bnd.txt`), after `NuclearUnitExtDPSolver`, so
  that `batch-nuclear`, `batch-strict` and the batteries that use the other
  two compare it with the MILP and with the run-length DP; `test.cpp` checks
  it on the nuclear unit as it does `NuclearUnitExtDPSolver`

- `SMS++/MasterProblemBlock`: `-t tmin` and `-T tmax` of the tester draw
  t log-uniform in [ tmin , tmax ] instead of in [ 0.1 , 10.1 ], and `-I p`
  puts each new level, with probability p, below a lower bound of the model
  over the box, so that the level set is empty and the master problem has
  no solution; `tscales` and `infeas` of `batch` sweep them, and
  `batch-long` runs both

- `SMS++/MasterProblemBlock`: `-i eps` of the tester gives every `Solver`
  but the first the improvement cutoff eps [see
  `MasterProblemBlock::set_improvement_cutoff()`], `-u eps` the
  `dblUpCutOff` C - eps, C the value at the centre; both put the master
  problems in the raw form and compare `get_ub()` with that of the first
  `Solver`, and a `kCutOff` is checked to be proven by `get_ub()` and the
  value of its d, or by `get_lb()` and the optimum; `cutoffs` of `batch`
  runs the primal master problems of its shapes with each eps of it, as
  `-i`, as `-u` and as both, by default `cutoffs="0 1e-3 1 100"`, with the
  `Solver` of `cutpar`, by default `MPBSolvers-cut.txt`, whose
  `GRBMILPSolver` stops at the upper cutoff of the trust region with no
  point

- `HQPBlock/HQPForms-trots.txt`, `HQPBCfg-trots-lazy.txt` and
  `HQPBSCfg-trots-lazy.txt`: the formulations of the cases of TROTS, all the
  hard rows in the model or the linear ones lazy

- `HQPBlock/HQPForms-conic.txt` has six more formulations, the variants of
  the cuts at the boundary point: the conic rows in the lifted formulation
  (`HQPBCfg-cuts-lift.txt`), with 16 initial cuts (`HQPBCfg-cuts-init.txt`),
  with two cuts of a row at each separation (`HQPBCfg-cuts-multi.txt`),
  with the ageing of the cuts (`HQPBCfg-cuts-age.txt`), and two
  combinations (`HQPBCfg-cuts-turbo.txt`, `HQPBCfg-cuts-lift-init.txt`), so
  that `batch-qcqp` checks that they give the same levels

- `InvestmentBlock/batches-sddp/batch-pypsa` trains the cuts of the
  `SDDPBlock`s with more stages a third time, with the
  `LagrangianDualSolver` of the `UCBlock` of a stage in the forward pass too
  (`SDDPSCfg-sddp-LDf.txt`): the value of a stage there is the upper bound
  of the dual, which it has once its convexified solution is feasible

- `CSPBlock/batches/batch-structure` solves the random crosswords of
  `smspp_cwgen` with the structure of `BPar-D.txt`, one sub-`CSPBlock` per
  slot and the crossings in the father, and checks the bound of the
  `LagrangianDualSolver` of `BSPar-LD.txt`, whose sub-`CSPBlock` are solved
  by `TableCSPSolver` (`SubBSCfg.txt`), against the optimum of
  `FlatZincCSPSolver` on the whole instance

- the makefiles of `MILPSolver/ObjectiveWeight`, `SATBlock` and
  `SMS++/BendersBFunction`, which link the same modules as their
  CMakeLists.txt; in `SMS++/BendersBFunction`, `make linearization` builds
  `BendersBFunction_linearization_test`

- `InvestmentBlock/batches-sddp/batch-pypsa` and `batch-man0euvre` train the
  cuts of the `SDDPBlock`s with more stages a second time with the
  `LagrangianDualSolver` of the `UCBlock` of a stage in the backward pass
  and HiGHS in the forward one (`SDDPSCfg-sddp-LD.txt`,
  `UCBSCfg-sddp-LD.txt`), and simulate the scenarios on these cuts with
  HiGHS and GUROBI as on the others: the backward and forward values of a
  training must be finite, and the mean of the simulations no lower than the
  optimum of PyPSA; only where GUROBI, which solves the master problem of
  the dual, is in the build, and in `batch-man0euvre` only outside CI, where
  the 12 stages take longer than a runner allows

- `SMS++/MasterProblemBlock`: `MPBSolvers.txt` compares with the
  `GRBMILPSolver` of the reference the `:MILPSolver` that solve a convex QP
  (CPLEX, MOSEK, DAQP, qpOASES, Clarabel, OSQP, PIQP, ProxQP, HPIPM, PERMON),
  each by an `MPBCfg-<backend>.txt`, a differential override of `QPCfg.txt`
  with the tolerances that the comparison needs, while HiGHS, SCIP,
  PIPS-IPM++, quadprog and qpmad are left out, since they fail on master
  problems that the others solve (the comment of `MPBSolvers.txt` says how);
  `-s` of the tester chooses the stabilization as `intMPStbl` of
  `BundleSolver` (proximal, level, doubly stabilized, trust region), `-l 1`
  being `-s 2`, the step is checked against the level and the trust region
  too, only the value is compared on the linear master of the trust region and
  only the step on the level one, and a master with no solution matches the
  `kStopIter` or the error of a `Solver` that cannot tell it, and with `-v 2`
  the time of the solves of each `Solver` is printed at the end; `batch`
  sweeps the four stabilizations on the primal and on the dual master, takes
  the list of `Solver` as its `< par file >` (`MPBSolvers.txt` by default),
  and the CI gives it `MPBSolvers-ci.txt` (the reference with DAQP and
  BDMinQuad); the new `batch-qp`, also in the CI, compares all the backends of
  `MPBSolvers.txt` on a smaller sweep (one shape, no linear part nor vertical
  rows, 3 rounds), and a case that fails shows its first rounds that failed,
  with the distance of the step of each `Solver` that differs from that of the
  reference

- `batch` of the suite `PlanningBlock` runs `BSPar-PSS.txt`, which compares
  the `PlanningSearchSolver` of `PSSCfg.txt` with the heuristics of
  `intPSSHeur` (the relaxation in every state, by the `:MILPSolver` of
  `HeurBSCfg-LP.txt` or by the Lagrangian dual of `HeurBSCfg-LD.txt`, lazy
  A* and HDA* with the potentials of their dual solutions, the potentials
  alone) on each continuous relaxation of the battery, against the cost of
  the optimal plan

- `batch` of the suite `PlanningBlock` also solves the state equation with
  the labels combined (`BCfg-S-L.txt`) and the optimal cost partitioning
  over the interesting patterns of at most two variables, without and with
  the labels (`BCfg-G2.txt`, `BCfg-G2-L.txt`), against their values

- `MSSB_test -b` solves the nested Benders form of a
  `MultiStageStochasticBlock`, the option being `add_Benders_form_option()`
  of `stochastic_test`, which `TSSB_test` uses as well; `batch-planning` of
  the suite `MultiStageStochasticBlock` solves the design of the gripper on
  it, over three stages with two levels of Benders (`BSPar-NBDS.txt`) and
  over four with one per level (`BSPar-NBDS-4.txt`), against the MILP.
  `planning_stochastic_gen` takes lists in -L and -K, one entry per stage
  below the first, and with -g a soft goal

- `TwoStageStochasticBlock/planning_stochastic_gen` writes a stochastic
  planning task as a `TwoStageStochasticBlock`, or with -L as a
  `MultiStageStochasticBlock` of three stages, whose scenarios are the
  `PlanningBlock` of a task, with its structure over a horizon (-T),
  changed through the methods factory in the costs, the availability of
  the operators or the initial state; the here-and-now `Variable` are the
  operators of the first steps of each stage and, with -d, the design
  `Variable` of the operators. `batch-planning` of the suite
  `TwoStageStochasticBlock` cross-checks on the gripper task the MILP on
  the deterministic equivalent and the Lagrangian dual over the scenarios,
  and that of the suite `MultiStageStochasticBlock` HiGHS and GUROBI on the
  deterministic equivalent of three stages, as the continuous relaxation
  and as the integer problem (`BSPar-MS-IP.txt`), against the values of the
  deterministic task when the costs do not change; both batteries carry the
  label `PlanningBlock` too. With -x the PlanningBlock has the structure
  with no time index, and `batch-planning` of the suite
  `TwoStageStochasticBlock` solves the design with linear second stages
  (`PBCfg-relax.txt` in `InnerBCfg.txt`) on its Benders form by the MILP
  and by `BendersDecompositionSolver`, with a MILP master and in the convex
  regime, which all give the optimum
- the suite `PlanningBlock`, which cross-checks a `:MILPSolver` and a
  `LagrangianDualSolver` with a `BundleSolver` and an `MCFSolver` in each
  `MCFBlock` on the structures of a `PlanningBlock`: the continuous
  relaxations with no time index and over a horizon, which both solve, and
  the integer problem over a horizon, with the cost of the optimal plan,
  and the same `:MILPSolver` with a `BendersDecompositionSolver` on the
  star topology over a horizon, whose master holds the center and whose
  subproblems are the leaves
- `PlanningBlock/planning_sddp_gen` writes a planning task split into
  stages as an `SDDPBlock`, the problem of each stage being the
  `PlanningBlock` with a future cost on its final state, the one-hot
  encoding of the values of the variables, and its scenarios being
  multipliers of the costs of the operators at each stage but the first;
  with -c each stage copies its state, for SDDiP, and with -g its goal is
  soft. `batches/batch-sddp` trains the cuts by `sddp_solver`: with linear
  stages solved by HiGHS, the lower bound must be the continuous
  relaxation over the whole horizon on the gripper and the line split in 2
  to 5 stages, and the reference value on the gripper with 5 scenarios;
  with SDDiP, the integer stage in the forward pass and the Lagrangian dual
  of the copy of the state in the backward one, it must be the cost of the
  optimal plan however the horizon is split, and with 5 scenarios over two
  stages the expected cost of the policy; the simulations of the scenarios
  must give the same costs with the cuts read from `BellmanValuesOUT.nc4`
  and from `BellmanValuesOUT.csv`. `MILPCfg.txt` asks HiGHS for a gap of
  1e-9

- `UCBlock_test/thermal`: the setters of the data of ThermalUnitBlock (maximum
  power, availability, costs, initial power and up/down time, replicate), by
  range and by subset, in the seven formulations with and without the
  perspective cuts, each checked against the optimum of the changed instance
  written by serialize() and read again; an initial up/down time that would
  make Variable appear must be refused

- `-K k[,seed[,kind]]` of the testers of `GeneralizedAssignmentBlock` and of
  `BinaryKnapsackBlock` (on the instances of `-C`): after the first solve,
  `k` steps of one to three random changes made by the methods of the
  `Block` that issue a `Modification` (the capacities and the costs of the
  agents, the capacity, the weights and the profits of the knapsack), each
  followed by a new `compute()` of every `Solver` and by the cross-check,
  and for each `BranchAndXSolver` the nodes it evaluated and what it did of
  its kept tree (`print_tree_stats()` of `common_utils`); `BSPar.txt` of
  `GeneralizedAssignmentBlock` and `BSPar-fast.txt` of `BinaryKnapsackBlock`
  attach the `BranchAndXSolver` keeping its tree, serial (`intReoptimize`)
  and by the work stealing of PBeFS (`intPBeFSIncremental`), and by PBeFS
  from scratch, the latter also serial from scratch, and their batteries
  run 2 steps in CI and 5 otherwise

- `GeneralizedAssignmentBlock`: `BSPar.txt` also attaches the
  `RepairGeneralizedAssignmentSolver` that goes on over the ejection chains
  (`RepairCfg-EC.txt`), next to the one with the shift and swap moves alone,
  and the one that goes on with the path relinking after the ejection chains
  (`RepairCfg-PR.txt`)

- `UCBlock/batches-tub/batch-strict` checks the nuclear units as well:
  `NuclearUnitExtDPSolver` against the MILP with the operating rules at a
  gap of 1e-9 (`BSCfg-nuc-strict.txt`), with the optima compared at 1e-6
  and the schedules checked against the rows

- `UCBlock/batches-tub/batch-strict`: the dynamic programmes against the
  MILP of the TUDPS paper with the MILP at a relative gap of 1e-9
  (`BSCfg-strict.txt`), the optima compared at 1e-6 and the schedule of each
  dynamic programme checked against the rows of the formulation, on the T
  formulation with Perspective Cuts with the reserves in their own rows and
  in those that bound the active power (`TUBForm-strict.txt`,
  `TUBCfg-T-PC-TRes.txt`); `TUDPS_test` gets the options `-a` (relative
  tolerance of the comparison, 1e-4 as before by default) and `-f` (the
  schedule must satisfy the rows), and a Solver that stops before closing
  its gap is compared on the interval between its bound and its value; the
  MILP separates the Perspective Cuts up to 1e-9 instead of the default
  1e-7 (the differential override of the `BlockConfig` in
  `TUBForm-strict.txt`), since on `S12ramp55_24`, whose optimum of 6.57 is
  small against its terms of about 100, the default threshold leaves the
  MILP about 1.5e-5 (relative) under its optimum, more than the relative
  1e-6 of the comparison; the plan4res units are run a second time with
  the spinning reserves priced at -2, which makes the dynamic programmes
  run the residual-ramp transition, the secondary one at -0.5 on one unit
  out of two (`-s v,w` prices the two reserves apart), which gives the
  reward of the reserves its two breakpoints, `run-validation` runs `batch-strict`
  too, and `TUDPS_test` scales the violation of a row by the magnitude of
  its terms, a Perspective Cut with right-hand side 0 being violated by the
  rounding of terms of 1e9 and more

- `InvestmentBlock`: `batches-sddp/batch` asks the trainer of `sddp_solver`
  for 3 simulations in the forward pass of an `SDDPBlock` with 2 scenarios
  (`SDDPSCfg-sddp-many.txt`), which it must refuse, since the simulations
  are drawn without replacement

- `InvestmentBlock/batches-sddp/batch-man0euvre`: the 12-day cases of
  Man0euVRE as `SDDPBlock`s of pypsa2smspp at the capacities of the
  two-stage optimum, with one stage and with 12 (data of `UCBlock`
  2026-12-02b), simulated with HiGHS and with GUROBI as in `batch-pypsa` of
  the same directory: with one stage the two must agree scenario by
  scenario and their mean be the optimum of PyPSA, with 12 each mean must be
  no lower than it, the two taking different releases of the water;
  d12_s21 in the nightly, s52 and s105 under the label `berlin`

- `UCBlock/batches/batch-man0euvre`: three scenarios (2020, 2030, 2040) of
  the case d12 of Man0euVRE as `UCBlock`s with the expansion in their units and
  lines (data of `UCBlock` 2026-12-02b), solved by a `GRBMILPSolver` and a
  `HiGHSMILPSolver` (`BSPar-MILP-HiGHS.txt`), checked against each other and
  against the optimum of PyPSA + HiGHS

- `MultiStageStochasticBlock/batches/batch-man0euvre`: the 12-day cases of
  Man0euVRE as scenario trees whose outer realizations are the climate
  years (`man0euvre_<case>_o<k>_mssb.nc`, written by
  `pypsa_instances/man0euvre_tree_generator.py`), the deterministic
  equivalent solved by HiGHS and by GUROBI (`BSPar-MS-GRB.txt`,
  `MILPCfg-GRB.txt`) and checked against the optimum of PyPSA on the flat
  network; d12_s21 in the nightly, s52 and s105 under the label `berlin`;
  `InvestmentBlock/batches/batch-man0euvre` runs the same trees with the
  `InvestmentBlock` outside them (`man0euvre_<case>_o<k>_mssb_ib.nc`)

- the first scenario of the PyPSA-Eur network of the stochastic batteries
  (`smspp_network_small_fewsectors__snap24.nc`, written by
  `tree_instance_generator.py --det`) in `UCBlock/batches/batch-pypsa` and
  `InvestmentBlock/batches/batch-pypsa`, with its PyPSA reference; the
  deterministic equivalent of `MultiStageStochasticBlock/batches/batch-pypsa`
  is solved by GUROBI too (`BSPar-MS-GRB.txt`), the two being checked against
  each other

- `InvestmentBlock/batches-sddp/batch-pypsa`: the PyPSA-Eur network of the
  stochastic batteries as `SDDPBlock`s of pypsa2smspp at the capacities of
  its two-stage optimum (`pypsa_instances/sddp_instance_generator.py`),
  whose simulations with one stage must give the optimum of PyPSA and with
  4 stages must not be below it, every scenario being simulated with HiGHS
  and with GUROBI as the `Solver` of a stage (`SDDPSCfg-sddp-sim-GRB.txt`,
  `UCBSCfg-sddp-GRB.txt`, `MILPCfg-sddp-GRB.txt`), which must agree

- `HQPBlock`: the Benders decomposition with the reformulation kept from a
  level to the next one, the only inner `Solver` of its `HQPSolver`
  (`intOneInner`) on an `HQPDistBlock` of its own, as the third formulation
  of `HQPDistForms.txt` (`HQPDistBSCfg-bds-keep.txt`,
  `InnerBSCfg-bds-keep.txt`), the 26th `HQPSolver` of `batch-generated`

- the surrogate formulation of `MultiKnapsackAssignBlock` in the suite
  `MultiKnapsackAssignBlock`, as the 6th `Solver` of `BSPar.txt`: an
  `R3BSolver` solves the Lagrangian dual of a copy in that formulation
  (`R3BSCfg-srg.txt`, `MKABCfg-srg.txt` and `MKABSCfg-srg.txt`), declared a
  relaxation with `-R`, whose bound must stay above the best solution of
  the `:MILPSolver`

- the arc formulation of `MMCFNetworkDesignBlock` in the battery `batch-nd`
  of `MMCFBlock`, as the 3rd formulation of `NDForm.txt`
  (`BPar-ND-Arc.txt`, solved by the `:MILPSolver` of `BSPar-ND.txt`), whose
  optimum must be the one of the monolithic formulation; `MMCFND_test`
  compares every formulation after the first two with the monolithic one

- `BinaryKnapsackBlock`: `BSPar.txt` and `BSPar-mixed.txt` also attach the
  `DPBinaryKnapsackSolver` that prunes the states by bounds
  (`DPCfg-bnd.txt`), which must give the same optimum as the full table

- `UCBlock`: `BSCfg.txt`, the lineup of the batteries of `batches-tub`, also
  attaches the `ThermalUnitDPSolver`, with the whole graph and searched by
  bounds in topological order and in A* order (`intBoundPrune` 0, 1 and 2)

- `SMSpp_TESTS_IMPORT` (`OFF` by default, and only with
  `SMSpp_BUILD_MODULE`): the testers import the C++20 modules of SMS++ and
  of the modules they test instead of including their headers

- the `BranchAndXSolver` with `intDeltaCutOff` of its
  `LagrangianDualRelaxationSolver` in the suite `MultiKnapsackAssignBlock`,
  as the 5th `Solver` of `BSPar.txt` [see `BXCfg-delta.txt` and
  `BXBSCfg-delta.txt`]

- the `BranchAndXSolver` on the Lagrangian dual in the suite
  `MultiKnapsackAssignBlock`, as the 4th `Solver` of `BSPar.txt`: its nodes
  are solved by the `LagrangianDualRelaxationSolver` of `BXBSCfg.txt`,
  depth-first within 60 seconds [see `BXCfg.txt`], and its interval is
  cross-checked with that of the `:MILPSolver`; with `$CI` set the battery
  runs the 6 instances with 50 items

- `ECNBCfg.txt` in the suites `TwoStageStochasticBlock`,
  `MultiStageStochasticBlock` and `UCBlock`, the `BlockConfig` of the
  `ECNetworkBlock` with the tolerance of `is_feasible()` (`1e-6`, relative)
  as that of the `PolyhedralFunctionBlock`, which `InnerBCfg.txt` maps by
  classname: the `ECNetworkBlock` of the energy community instances had none,
  i.e., the tolerance 0

- the testers that cross-check several `Solver` through `SolveAll()` and
  `SolveFormulations()` print, next to the time of each `Solver`, the peak
  of the resident memory of the process while it computed, in MB, where
  the system says it (Linux), without changing the verdict

- the test of `GeneralizedAssignmentBlock` is labelled also with the core,
  `BinaryKnapsackBlock`, `BranchAndXSolver` and `SubGradSolver`, which its
  battery uses, so that their CI runs it

- `SMS++/PolyhedralFunction`: `NDOPar.txt` attaches a 4th `BundleSolver`,
  that of `BSCfg.txt` with the lazy reference of the dual master problem
  (`dblMPXRefTol` 1e-2), and a 5th, the 4th with the quadratic term of the
  master fixed (`intMPFixQuad` 1), checked against the LP as the others

- `SMS++/MasterProblemBlock`: `-r tol` of the tester gives a copy of the
  dual master problem of the first `Solver` the lazy reference of tolerance
  tol [see `MasterProblemBlock::set_xref_tol()`], compared with it as the
  other `Solver` are, and `batch` runs the dual master problems of its
  shapes, with and without box, linear part and vertical rows, with `-r 1`

- the suite `CSPBlock`, which cross-checks the `FlatZincCSPSolver` running
  CP-SAT, Gecode and Chuffed through MiniZinc on the RCPSP of PSPLIB j30,
  graphs of the DIMACS colouring benchmark, Golomb rulers and quasigroup
  completion problems, against their known optima, and runs
  `cspblock_solver` of the tools on its example

- the suite `GeneralizedAssignmentBlock`, which cross-checks on the
  OR-Library instances of types A, B, C and D a `:MILPSolver` on the whole
  tree and the Lagrangian dual of the assignment constraints, solved by a
  `BundleSolver` and by a `SubGradSolver`, with free multipliers

- the batches of the UCBlock suite solve the instances also with the
  balance rows of the networks in the `UCBlock` [see
  `UCBlock/InnerBCfg-balance.txt` and `UCBlock/UCBCfg-balance.txt`]:
  `batch-pypsa`, `batch-conversion` and `batch-ec` as the 4th formulation of
  `InnerBForm-DCN.txt` (the 3rd of `InnerBForm-DCN-CI.txt`), `batch-ac` as
  the 2nd of `InnerBForm-AC.txt`, each copy compared with the others

- the heuristics of the suite `GeneralizedAssignmentBlock`: the
  `RepairGeneralizedAssignmentSolver` alone, a `PrimalProximalHeur` whose
  primal recovery is the `RepairGeneralizedAssignmentSolver` and a
  `BranchAndXSolver` whose `LagrangianDualRelaxationSolver` runs that
  heuristic at every node, as the 4th to 6th Solver of `BSPar.txt`

- the Benders decomposition of the `HQPDistBlock` in the convex regime in
  `batch-generated` of `HQPBlock`, as the 4th `HQPSolver` of
  `HQPDistBSCfg-bds.txt`: a `BundleSolver` with the trust region as the
  master, the phase one of DAQP to `1e-10` and the `Objective` of each level
  at value about 1, held to `3e-4` on the values of the levels and to
  `3e-3` on `x`

- the Lagrangian dual of the consensus rows of the `HQPDistBlock` in
  `batch-generated` of `HQPBlock`, as the 5th `HQPSolver` of
  `HQPDistBSCfg.txt`: a `LagrangianDualSolver` with a `BundleSolver` to
  `1e-9` relative and DAQP with the rows held to `1e-10` on each sub-Block,
  held to `5e-5` on the values of the levels

- the bit 256 of `-k` of `MILPSolver_ObjectiveWeight_test`, which issues
  the changes of the coefficients of a round in a channel of each root, and
  the two settings of `batch-weight` that use it (`-k 463` and `-k 491`)

- `batch-man0euvre` of `TwoStageStochasticBlock` and of `InvestmentBlock`:
  the instances of the EDF case Man0euVRE as the workflow of
  SPSUnipi/RESILIENT-instances hands them to SMS++, for the Benders
  decomposition and with the `InvestmentBlock` outside, against the optimum
  of PyPSA + HiGHS, run by CTest

- the cases d12_s21, d12_s52 and d12_s105 of Man0euVRE in both
  `batch-man0euvre`, with the configurations of the runs of
  SPSUnipi/RESILIENT-instances among the compared ones: the
  `BendersDecompositionSolver` with GUROBI and with HiGHS on 32 threads
  (`BSPar-BDS-2S-par.txt`) and the `ParallelBundleSolver` of the
  `InvestmentBlock` with the inner Block solved by GUROBI
  (`InnerBForm-par.txt`); d12_s21 runs with the others, the two largest
  cases in a test of their own labelled `berlin`, which reads the archive
  `man0euvre` of `UCBlock` and which the CI leaves out

- `batch-pypsa-invest` and `batch-pypsa-modular` of
  `TwoStageStochasticBlock` are run by CTest, the first where
  `BendersDecompositionSolver` is in the build, the second where the
  Lagrangian duals and `MultiStageStochasticBlock` are too

- `InvestmentBlock`: `batches-sddp/batch` also solves the hydro-thermal
  SDDPBlock again with its scenarios changed by 1 %, 5 % and 20 %: the cuts
  moved (`SDDPSCfg-sddp-warm.txt`) must reach the lower bound of the cuts
  removed (`SDDPSCfg-sddp.txt`) in no more iterations, and the cuts kept
  (`SDDPSCfg-sddp-keep.txt`), whose bound need not be valid, are shown

- `BinaryKnapsackBlock`: `BSPar.txt` and `BSPar-reopt.txt` also re-seed
  best-first with `intReoptimize` 2 (the frontier bounded by shifting), with
  the eager and with the lazy protocol, as the 35th and 36th Solver of the
  former

- `LagrangianDualSolver_Box_test`: the regime `NOSHIFT` of `batch-box`, with
  `BSPar-NoShift.txt`, whose `BundleSolver` drops the global lower bound at
  a change of the costs of a sub-Block (bit 3 of `intRstAlg` off), which
  that of `LDS` keeps by default; the ComputeConfig of the
  `LagrangianDualSolver` is `LDSCfg.txt` for both; the extended output gives
  the iterations of each call, and `-v` the log of the Solver; ctest runs it
  as `batch-box-NOSHIFT`

### Changed

- `SMS++/MasterProblemBlock`: the tester compares the values of the master
  problems with a tolerance relative also to the value of the `Objective`,
  if finite, which is what the accuracy of a `Solver` refers to, rather
  than only to the value in its own frame, which can be much smaller

- the ComputeConfig of the `BundleSolver` of the suites are differential
  overrides of two files of `BundleSolver` that include no other file,
  since a path after `*` is relative to the directory of the tester:
  `BSCfg-prox.txt`, the 22 entries that the proximal bundles of 31 of them
  had in common, which each of them now writes as
  `*../BundleSolver/BSCfg-prox.txt +` (`*../../BundleSolver/` from
  `SMS++/*`) followed by its own, and `BSCfg-Kelley.txt`, the
  cutting-plane method of Kelley, of which the `KelleyCfg.txt` of
  `HQPBlock`, `PlanningBlock`, `SVMBlock`, `TwoStageStochasticBlock` and
  `SMS++/AbstractBlock` are overrides renamed `BSCfg-Kelley.txt`
  (`KelleyCfg-par.txt` of `TwoStageStochasticBlock` is
  `BSCfg-Kelley-par.txt`); every value is the same as before. The
  variants of the stabilization have the same names in all the suites:
  in `SMS++/LagBFunction`, `BSCfg-Lvl.txt` and `BSCfg-DS.txt` are
  `BSCfg-level.txt` and `BSCfg-doubly.txt`, and the `NDOPar-Lvl*.txt` and
  `NDOPar-DS*.txt` of `batches/batch-easy` are `NDOPar-level*.txt` and
  `NDOPar-doubly*.txt`

- `UCBlock`: `PPHCfg.txt`, and the `PrimalProximalHeur` of every file that
  includes it, gives the primal recovery `RecoveryBSCfg.txt`
  (`strRecoveryBSC`), whose `GRBMILPSolver` runs on one thread, instead
  of the default `RecoveryCfg.txt` of `LagrangianDualSolver`, on all the
  cores of the machine

- the Benders forms couple the copies to their master by u - z = 0 by
  default: `batch-planning` of `MultiStageStochasticBlock` solves its
  nested forms with u - z <= 0 (`InnerBCfg-le.txt`), as before, since
  with u - z = 0 the nested convex regime stops far below the optimum;
  `BDSCfg-2S-CVX.txt` takes the feasibility cuts of the phase one
  (`int_BDSlv_FeasCut` 3), since with u - z = 0 the scenarios of
  `_demand_invest` of `batch-pypsa-invest` are infeasible at some masters
  and the Farkas ray of `GRBMILPSolver` there is not usable

- `SMS++/MasterProblemBlock`: each master problem is solved by calling
  `compute()` of its `Solver` directly and having it write the solution,
  rather than by `MasterProblemBlock::solve_master()`, so that each change
  is checked to leave the abstract representation up to date by itself; the
  cutoff of `-i` is computed from `MasterProblemBlock::get_objective_shift()`

- the `:MILPSolver` of `UCBlock/BSPar-BX.txt` stops at the relative gap
  1e-4 or after 3600 seconds, on one thread (`MILPCfg-bench.txt`), as its
  `BranchAndXSolver` of the benchmark, and the primal recovery of the
  `LagrangianDualRelaxationSolver` of `UCBlock/LDRSCfg.txt` and
  `LDRSCfg-DP.txt` solves its restricted MIPs on one thread
  (`RecoveryBSCfg.txt`) instead of all the cores of the machine

- `UCBlock/NUBForm-rules-opt.txt` solves its 7th formulation, F2 on the DP
  formulation written on the output of every run (`NUBCfg-DP-F2-RU.txt`),
  by the Solver of `BSCfg-nuc-lim.txt`, whose `:MILPSolver` stops at 300
  s, as the flows of `NUBForm-graph.txt` are: on the unit of e5 (495000
  rows, 241000 columns) the dual simplex of the continuous relaxation at
  the root stalled for hours and ended on a wrong value (GUROBI 13.0 and
  14.0), and `batch-nuclear` now checks that the optimum of the reference
  lies between the bound and the value the `:MILPSolver` stops with

- `GeneralizedAssignmentBlock_test` makes the steps of `-K` by
  `chg_costs()` and `chg_capacity()` of the `GeneralizedAssignmentBlock`,
  and its battery changes the costs too (kind `cb` of `-K`): changed in the
  `BinaryKnapsackBlock` alone, the costs were not those that
  `RepairGeneralizedAssignmentSolver` read, so that kind `c` was left out

- the parameters of each stabilization of the bundle are written once, in
  an override `*BSCfg.txt +` of its own that the configurations of the
  `Solver` take as their base: `BSCfg-TR.txt`, `BSCfg-Lvl.txt` and
  `BSCfg-DS.txt` in `SMS++/LagBFunction`, `BSCfg-TR.txt` in
  `SMS++/PolyhedralFunction` and `BSCfg-Kelley.txt` in
  `SMS++/PolyhedralFunctionBlock`; there, `BDMQCfg.txt` no longer has the
  `dblRelAcc` 1e-10 of the level method, which goes to
  `MPBCfg-BDMQ-level.txt` (taken by `MPBCfg-BDMQ.txt`) as the 1e-6 of the
  proximal one is in `MPBCfg-BDMQ-prox.txt`; every battery reads the same
  values as before

- `HQPBlock_test` accepts against the solution of each level that an
  instance file carries one that is lexicographically better (the values
  of the levels equal up to the first one where they differ, and lower
  there) and says so, since the file comes from the solver that generated
  it and may be suboptimal, as on the steps 96, 97 and 194 of the 30
  robots of the radial Model Predictive Control

- `UCBlock/PPHCfg-AC-24h.txt`, the time limit of the
  `PrimalProximalHeur` and of the `LagrangianDualRelaxationSolver` on the
  AC instances over 24 hours of `batch-ac`, is 1800 s rather than 300 s:
  the limit counts the warm start on the whole QCP, which on a loaded
  machine takes up to 341 s, and with 300 s both ended with no bound and
  the battery said KO
- the dual over the scenarios with exact components of `BSPar-MMCF-LD.txt`
  is the fragment `LDCfg-IP.txt`, which `BSPar-SAT-LD.txt` takes with
  other components

- `HQPBlock`: F0 of `HQPForms-trots.txt` (`HQPBCfg-trots.txt`) separates the
  cuts as F1 does, at `1e-7`, at the boundary point and in the logarithmic
  form, rather than the cuts of Kelley at the default tolerance

- `BSCfg1.txt` and `BSCfg2.txt` of TwoStageStochasticBlock solve the
  subproblems on one thread (`intMaxThread 1`): with the default threads,
  Gurobi solves an LP by its concurrent method, which is not deterministic,
  and on a scenario whose optimum is not unique the Lagrangian dual got a
  different subgradient from run to run (53 or 59 iterations on the same
  instance)

- `UCBlock/batches/batch-conversion` holds the `LagrangianDualSolver` to
  the default tolerances on `me_bppol_carrier`, `me_bppol_unitcarrier` and
  `chp_3n_3g_1cl_ramp_carriers` too: with the `dblNZEps` 1e-8 of
  `LDCfg-DPe.txt` they reach the Lagrangian dual (22350 and 67181.9) on
  every formulation, and the note on the stop at 1e-2 is gone

- `LDCfg-DPe.txt` and `LDCfg-easy.txt` of UCBlock no longer keep the
  `BatteryUnitBlock` out of the easy components: one with no binary
  variable goes whole into the master of the bundle, as the `BundleSolver`
  never takes as easy a component with integer variables. The duals are
  the same and the iterations fewer (e.g., 334 to 182 on pypsa, 24 to 2 on
  the carriers, where the dual becomes one LP).

- `UCBlock`: the `ComputeConfig` of the `LagrangianDualSolver` of
  `BSPar-PYPSA.txt` is the file `LDCfg-PYPSA.txt`, which
  `LDCfg-BUDP.txt` also starts from

- `PolyhedralFunctionBlock`: the `ComputeConfig` of `MPBCfg-BDMQ.txt` is the
  fragment `BDMQCfg.txt`, with `dblRelAcc` 1e-10, and `MPBCfg-BDMQ-prox.txt`
  includes it with `dblRelAcc` 1e-6 for the proximal bundles of
  `MMFLDBSCfg-cap.txt` (`MMCFBlock`) and `BSPar-LD.txt` (`CSPBlock`): the
  1e-10 the level method needs kept the proximal bundle of `batch-mmf` out
  of time on `b4-b1`

- `PolyhedralFunctionBlock`: `batch-kelley` runs the cutting-plane method
  of Kelley on instances whose functions all have a finite bound, which the
  new option `-G` (`--finite-lb`) of the tester and the variable `flb` of
  `batch` give, and over every seed of `batch`: its master problem is then
  bounded below whatever the domain, while the instances of the first seed
  it took before had been found by trial, and on seeds 2 to 4 Kelley failed
  on half of them with an unbounded master

- `HQPBlock`: `batch-radial`, outside CI, also requires the 23rd HQPSolver
  of `HQPBSCfg.txt` (`HQPStageSolver` with the warm start repaired) to take
  fewer iterations than the 22nd (each solve from scratch) on the step
  `radial8_N010_s041` reached from `radial8_N010_s040` (`-I 23:22`)

- `HQPBlock/InnerBSCfg-daqp-cuts.txt` gives DAQP the primal tolerance
  `1e-7`, below the `1e-6` at which the cuts are separated: at its default
  of `1e-6`, DAQP kept the point that a cut violates by `1e-6`, and the
  next level of the lifted formulation of the conic hierarchy of
  `batch-qcqp` turned out infeasible

- the `ComputeConfig` of the `InvestmentFunction` of `InvestmentBlock`
  (`IFCfg.txt`, `IFCfg-GRB.txt`, `IFCfg-LD.txt`) gives the UCBlock of its
  inner `Block` the `BlockConfig` of `UnitBCfg.txt` (`-GRB`), whose
  extra Configuration is the `BlockSolverConfig` of the copy of a unit with
  no copies, the same as that of the inner `Block`, which the
  `InvestmentFunction` no longer gives it by itself

- the error of `check_var_solutions()` names the class of the Solver and
  says that one of a relaxation must be declared so by `-R`: a
  `LagrangianDualSolver` run without it reports the value of the Lagrangian
  Dual, above what its reconstructed solution is worth when the Objective is
  convex and not linear, and the message did not say which Solver it was

- The formulations of `NUBForm.txt` (`TUBCfg-T-PC.txt` and the
  `NUBCfg-T-PC-*.txt`) ask the `Objective` of a `NuclearUnitBlock` for the
  terms of the costs of its rules that the unit does not pay (bits 2, 3 and
  4 of its `Configuration`), and `-k 256` of `TUDPS_test` gives the cost
  of the starts of the downward modulations a negative value through the
  `Objective` also where the unit does not pay it, 1 times a factor in
  `[ 0.5 , 2 ]`, so that `batch-nuclear` gives a cost of the starts of
  the downward modulations to units whose dynamic programs had loaded none.

- `CSPBlock/BSPar.txt` and `CSPBlock/BSPar-LD.txt` read the ComputeConfig
  of the backend from the `config/FlatZincCfg.txt` of CSPBlock, with their
  time limit of 30 seconds as an override, and `CSPBlock/FlatZincCfg.txt`,
  a copy of it, is removed

- the `LagrangianDualSolver` of `CSPBlock/BSPar-LD.txt` has its primal
  master problem solved by `BDMinQuadSolver`, by `strMPBSolverCfg`,
  `intMPPrimal` 1 and `intMPHScaling` 0 in its override of the `LDCfg.txt`
  of `SATBlock`, in place of the Gurobi of `CSPBlock/MPBCfg.txt`, which is
  removed, so that `batch-structure` no longer needs Gurobi at run time
  without saying so; CMake runs it where `BDMinQuadSolver` is built

- the `BundleSolver` of `MMCFBlock` (`MMFLDBSCfg.txt`,
  `MMFLDBSCfg-cap.txt`), `TwoStageStochasticBlock` (`BSPar-Inv.txt`) and
  `InvestmentBlock` (`BSPar-par.txt`) have `intRstAlg` 10, the new default,
  instead of the old one 2 that they wrote, so that they keep their lower
  bounds through a change known in an interval as all others do

- the configurations of `BinaryKnapsackBlock`, `GeneralizedAssignmentBlock`
  and `SingleFlowDCRBlock` name the parameters of the parallel schemes of
  `BranchAndXSolver` by their current names (`strBnXScheme`,
  `intBnXIncremental`, `intBnXRaceNodes`, `vintBnXRace`), and
  `SingleFlowDCRBlock/BXCfg-pbefs.txt` is `BXCfg-scheme.txt`; the line
  `tree #k` of the `-K` checks says `scheme` where it said `PBeFS`

- In CI `batch-nuclear` runs the changes after the `Solver` are attached
  (`-k 112`, `-k 376 -b 2`), whose solves took most of its time, only on
  the units of e9 and of EDF and with fewer rounds, the others outside CI
  only, so that it ends within the time that ctest gives it.
- `TUDPS_test` fails if a copy refuses a change of the costs of the
  start-up tiers, which are valid by construction, where before it only
  logged it, and prints how many changes of each kind the copies refused.

- `UCBlock_test` reads the `BlockSolverConfig` of the Lagrangian dual of
  A2 with the copies from `BSCfg-LD-tight.txt` instead of building it

- breaking: `MILPSolver_ObjectiveWeight_test`, `AbstractBlock_test_bds`
  and the test of `UCBlock` call the constraints weight by its new name
  [see `Block::set_constraints_weight()`], the old one being gone

- outside CI, `GeneralizedAssignmentBlock_test/batches/batch` is given 5
  hours by ctest, since it takes about 3.5 hours on all the instances

- `-k 64` of `TUDPS_test` also changes the maximum power of the unit, and
  `-k 256` leaves the `:MILPSolver` out of the comparison only after a
  negative cost of the deep decreases counted at every instant, the
  formulations being exact for the other costs of the rules of any sign

- `CSPBlock/FlatZincCfg.txt` asks for the CP-SAT of OR-Tools as `cp-sat`,
  its name in the bundle of MiniZinc from 2.8.6 on, which
  `FlatZincCSPSolver` passes to an older driver as `com.google.ortools.sat`

- `InvestmentBlock/test.cpp` reads the flow of a `HydroUnitBlock` with
  `get_flow_rate_value()`, since an arc may not have the flow Variable
- The checks of `UCBlock/test.cpp` attach their Solvers with the
  `ComputeConfig` of `MILPCfg-quiet.txt` instead of setting `intLogVerb` in
  the code, and `UCScenarioGenerator` has no `--timeout`: the time limit of a
  scenario is `dblMaxTime` of its `BlockSolverConfig` (10 seconds in
  `BSCfg-scenred.txt`, the old default).
- the `PIQPMILPSolver` and the `ProxQPMILPSolver` of
  `SMS++/MasterProblemBlock` use their sparse backend
  (`MPBCfg-PIQP.txt`, `MPBCfg-ProxQP.txt`): the dense one keeps the dual
  master problem, whose variables include one z per variable of the primal
  one, in dense matrices, slower already with 1000 variables and beyond
  32 GB with 10000, where it ended in `std::bad_alloc`

- `batch-nuclear` (of `batches-tub` and of `batches`) and `batch-edf` fail
  when an instance they run is missing, by `need_files` of
  `batch_common.sh`, instead of passing with fewer runs or none: every
  family of `1UC_Data/nuclear` (l0, e1-e9 and x1), the instances of
  `singlebus-nuclear`, `pypsa-data/nuclear` and `1UC_Data/edf` have to be
  there.
- the last run of each unit of `batch-nuclear` changes the costs half of
  the times through the abstract representation (`-k 143` instead of
  `-k 15`), and `TUDPS_test` changes the three costs of the operating rules
  of a nuclear unit in turn rather than one drawn at random, so that every
  run changes the cost of the downward modulations too.
- `HQPBlock/HQPBCfg-trots-lazy.txt` separates the cuts of the nonlinear
  hard rows of TROTS at the boundary point and those of the sum-exp rows in
  the logarithmic form (bits 1 and 2 of the method in
  `dynamic_constraints`): with the cuts at the point in the exponential
  form level 0 of `Prostate_VMAT_107` and `Prostate_VMAT_305` did not end
  in 999 passes, while now all their 11 levels do

- the comments of `BinaryKnapsackBlock/FWCfg.txt`, `FatherBSCfg.txt` and
  `README.md` call `intAlgorithm` 2 the pairwise method, which is what
  `AlgBPCG` does, and those of `LukFiBlock/LukFiB.txt` give the range of
  the functions (1 to 26), the function of index 1 (Rosenbrock), those that
  read the number of variables (23 to 25) and the one of `intNrCmp` and
  `intseed` (25, MaxQR)

- `CFL_test` changes the maximum number of open facilities as well (+1024
  in `wchg`), which `batch-cuts`, `batch-ld` and `batch-ben` do, with the
  row of it in the `BlockConfig` of the original Block and of the copy R3
  Block (bit 3 of `static_constraints`), so that a copy that loses it gives
  a different bound
- `SMS++/MasterProblemBlock/MPBSolvers.txt` no longer compares
  `PERMONMILPSolver`, whose SMALXE ends with a breakdown on 3 of the 8
  primal master problems of the level stabilization, whose Hessian is
  singular; its `MPBCfg-PERMON.txt` stays for the others
- the makefiles of the testers put the objects of the modules in their
  shared libraries by `SMSppSOlib` of the core, as the `makefile-c` of a
  module does, so that the classes that wrap an external library are
  plugins and the testers link none of those libraries [see
  `lib/makefile-shared` of SMS++]

- `MMCF_test` and `MMCFBlock_test` link `BundleSolverML` by
  `smspp_link_modules()` of the core, i.e., only where it is static: with
  the shared libraries the factory loads it as a plugin when `batchML`
  asks for it
- the `BendersDecompositionSolver` of every suite solves its master in the
  convex regime, by the cutting-plane method of Kelley of a `BundleSolver`
  (`KelleyCfg.txt` and `BDSMCfg-Kelley.txt` of `SMS++/AbstractBlock`,
  `TwoStageStochasticBlock`, `HQPBlock` and `PlanningBlock`, with their
  HiGHS and parallel variants), instead of the MILP regime; the
  configurations whose subproblems are nonnegative say it with `dblSubLB` 0,
  which the epigraph `Variable` of the MILP regime said implicitly, and the
  variants of `SMS++/AbstractBlock` are lines of `BSPar-BDS-*.txt` on the
  master of `BDSMCfg-{Par,Single,TR,Norm,Pareto}.txt`; the master of HQPBlock
  stops at 3e-8 (its Solver solves it to 1e-9, which leaves a gap that no
  cut closes), and the Benders decompositions of `batch-generated` are held
  to 1e-4 on the values of the levels and to 2e-2 on x (5e-5 and 5e-3 with
  the levels at their scale) instead of 1e-5 and 1e-2
- `HQPBlock/batches/batch-generated` holds the 19th HQPSolver,
  `HQPDAQPSolver`, to `2e-5` on the values, since it fixes the slacks of
  the equality rows of a level up to the primal tolerance of DAQP in its
  scaled rows

- `UCBlock/BSCfg-nuc-lim.txt` attaches the Solver of `BSCfg-nuc.txt`, the
  6th one included, its `:MILPSolver` being that of `MILPCfg-NUB.txt` with
  the time limit of 300 seconds

- `HQPBlock/batches/batch-trots` loads each case of TROTS once for each
  formulation of `HQPForms-trots.txt`, all the hard rows in the model or
  the linear ones lazy (`HQPBCfg-trots-lazy.txt`, whose `HQPSolver` of
  `HQPBSCfg-trots-lazy.txt` separate them), and checks the hard rows at
  the solution of each `HQPSolver`; `HQPBlock_test` takes `-F` also with an
  instance file with no reference, and prints how many lazy rows have
  entered the model; the slacks of the levels of TROTS are fixed 3% above
  their values (`dblSlackRelTol` in `HQPCfg-trots.txt`) rather than `1e-3`
  above them, which is out of scale on levels whose values range from 0 to
  5e4

- `BinaryKnapsackBlock`: the cross-check holds a `:MILPSolver` with
  `intRelaxIntVars` 0 as an exact `Solver`, as it was before every
  `:MILPSolver` became a `RelaxationSolver`

- every master problem solved by `GRBMILPSolver` with the simplex, in the
  suites of the decomposition methods, is given to the barrier after
  `intIPMFallback` 100000 iterations, with `BarConvTol` 1e-12: on the
  largest instances of `MMCFBlock` the simplex of the QP otherwise stalls
  for millions of iterations that the barrier does in a few dozen, and only
  that tight a gap gives multipliers that the stopping test of the bundle
  accepts

- `InvestmentBlock/batches-sddp/batch-pypsa` holds the simulations on the
  cuts of 4 stages, as `batch-man0euvre` those of 12, only to a mean of each
  Solver no lower than the optimum of PyPSA, no longer to HiGHS and GUROBI
  agreeing scenario by scenario: the stages have more than one optimal
  release of the water, from which the two Solvers may take different ones

- no tester reads its verbosity from the environment any more: `run_test`
  of `batch_common.sh` turns the shell variable `verbose` of the battery
  (`verbose=2 ./batch ...`, `verbose=1 ctest ...`) into the option `-v` of
  the tester, put before its arguments, and `run_cmd` runs without it a
  program that is not a tester (`design_converter` in
  `InvestmentBlock/batches-design/batch`), and the batteries that run a
  tester by themselves, its output piped or parsed, put there the same
  option by `verbose_opt` (`batch-jooken`, `batch-pisinger-large` and
  `test.sh` of `BinaryKnapsackBlock`, `batch-mmcf` of
  `TwoStageStochasticBlock`, the `batch` of `MasterProblemBlock` and of
  `PolyhedralFunctionBlock`, `batch-weight` of `MILPSolver/ObjectiveWeight`,
  `batch-mirror` of `AbstractBlock`); `IB_test`,
  `BendersBFunction_test`, `BendersBFunction_linearization_test` and
  `AbstractBlock_mirror_test` read their command line by `process_args()`,
  their positional arguments being the same as before, hence they all
  understand `-v [ level ]`

- `TUDPS_test` takes the reserve cost, the reactive cost and the fixed
  modulations from the options `-s` (`--rescost`), `-o` (`--qcost`) and `-x`
  (`--fixmod`) instead of the environment variables `TUDPS_RESCOST`,
  `TUDPS_QCOST` and `TUDPS_FIXMOD`; `batch-nuclear` and `batch-reserve-red`
  of `UCBlock/batches-tub` pass them

- `MultiStageStochasticBlock`: the check of the weights through
  serialization writes the `Block` by `Block::serialize( netCDF::NcFile & ,
  int )`, which writes the data after all the variables are defined, in
  linear rather than quadratic time [see `NcDeferredPuts` in the core]: on
  the cases of Man0euVRE with 21 outer realizations the tester spent about
  2200 seconds out of the solve, and spends about 90.

- the 4th Solver of `BSPar-BX.txt` of `SingleFlowDCRBlock` names the scheme
  `shared` of PBeFS, and the 5th takes the default, `stealing` as
  `BranchAndXSolver` now has it, so that the two schemes are still compared

- `BinaryKnapsackBlock/BSPar.txt` also runs the BranchAndXSolver whose tree
  is explored by the branch-and-bound of PBeFS (`intTreeExplorer`):
  sequentially, on 4 workers by each of its schemes and after a race of 4
  strategies, and on 16 workers by 7 of the schemes with the incremental
  greedy relaxation, as its 16th to 34th Solver; the rows of PBeFS, and the
  `BSPar-bx-astar-*.txt`, name the scheme by `strPBeFSScheme`

- `SingleFlowDCRBlock/BSPar-BX.txt` also runs the BranchAndXSolver whose
  tree is explored by the branch-and-bound of PBeFS on 4 workers, with one
  shared queue and by work stealing (`BXCfg-pbefs.txt`), held by
  `batches/batch-instances-bx` to the same contract as the other one

- `UCBlock/BSPar-DP-BX.txt` also runs the BranchAndXSolver that explores
  the tree best-estimate by the pseudocosts of the
  `LagrangianDualRelaxationSolver` (`BXLDCfg-DP-est.txt`,
  `InnerBSCfg-BX-LD-DP-est.txt`, `LDRSCfg-DP-est.txt`)

- `InnerBCfg-PTDF.txt` and `InnerBCfg-CYCLE.txt` of
  `TwoStageStochasticBlock`, `MultiStageStochasticBlock` and `UCBlock`, and
  `InnerBCfg-SOCP.txt` of `UCBlock`, are `InnerBCfg.txt` with the classes
  that differ overridden, as those of `InvestmentBlock`

- the `BranchAndXSolver` of `batch` of `GeneralizedAssignmentBlock` stops
  at 10 nodes (`intMaxNodes`) rather than at 10 seconds, the time limit
  being only a safety, so that the cross-check does not depend on the
  speed of the machine

- `batch` of `GeneralizedAssignmentBlock` runs in CI only on the instances
  with 100 jobs, as the other batteries keep the small ones

- `-b` of `TSSB_test` solves the Benders form of
  `TwoStageStochasticBlock::get_Benders_form()`, and the copy of it that the
  tester kept in `benders_form.cpp` is gone

- the suites keep the modules they link and copy the DLLs as the modules do
  [see `SMSppModule.cmake` of SMS++], with no test on the system or on the
  compiler; CMake 3.24 or later is needed

- the batteries and the scripts that write the data are run by the `bash`
  that `SMSpp_BASH` finds, with the testers named by `$<TARGET_FILE>`, on
  every system, those that ran only on Unix included

- the DLLs of Torch are copied next to the benchmarks of the machine-learning
  bundle wherever Torch has any

- the tests of UCBlock name their temporary directories by
  `std::random_device` instead of `getpid()`, and the tests of UCBlock and
  MMCFBlock no longer include `unistd.h`, so that they build with every
  compiler; mnetgen uses its own copy of the generator of `drand48()` on
  every system, not only on Windows, which gives the same instances as the
  one of glibc

- the defaults of the variables of Open MPI and UCX that are not set yet
  are set by `putenv()`, which POSIX and the C library of Windows both
  have, instead of `setenv()` and `_putenv_s()`

- `CFL_test` solves the R3Block through the `R3BSolver` of the
  BlockSolverConfig of the original Block, one per Solver of the R3Block
  [see `R3BSCfg-*.txt`], each compared with the other Solver in the same
  run, instead of making the R3Block and an `UpdateSolver` in the code; the
  formulation of `-F` is the original Block only, the `MCFBSCfg*.txt` are
  in the `R3BSCfg-MCF*.txt`, and the ComputeConfig of the :MILPSolver of
  `batch-cuts` is `MILPCfg-cuts.txt`

- a Solver of a BlockSolverConfig is left out of a battery also when a
  Solver that it needs is not in the build, looked for recursively in the
  inner Solver of a LagrangianDualSolver, in the master of a BundleSolver
  and in the R3Block of an R3BSolver

- `BinaryKnapsackBlock`: `-v` sets the log of the Solver, as in the other
  testers

### Removed

- `SMS++/PolyhedralFunctionBlock`: `MPBCfg-BDMQ.txt`, the alias of
  `MPBCfg-BDMQ-level.txt`; `NDOPar.txt` and the `MPBSolvers*.txt` of
  `SMS++/MasterProblemBlock` name `MPBCfg-BDMQ-level.txt`, the 1e-10 of
  the level stabilization that they had through the alias

- `cmake/FindCPLEX.cmake`, the one of the core being used

### Fixed

- `UCBlock`: `batches-tub/run-validation`, the run of the TUDPS paper,
  is no longer a test of `ctest`: it only re-runs `batch`, `batch-reserve`,
  `batch-singlebus-tpc`, `batch-nuclear` and `batch-strict`, which are tests
  of their own, so that a whole `ctest` ran them twice and the run went out
  of its time; the `README.md` says how it is launched by hand
- `MMCFBlock`: `MMCFMaxMin_test` asks a Solver with the archive of
  certificates and a cutoff to have moved some entries of the global pools
  of its `LagrangianDualSolver` only if they follow the sides
  (`intPoolSides` of `LagBFunction`): a Lagrangian dual with fixed pools was
  `KO` with the right rates
- `InvestmentBlock`: `IFCfg-LD.txt` gives the copy of a unit the Solver of
  `UnitBCfg.txt`, the `LagrangianDualSolver` of `UnitBCfg-LD.txt`, removed,
  refusing it; `batch-pypsa` solves `InvestmentBlockBus.nc4` of `tools`

- `HQPBlock`: `batch-generated` holds the 36th `HQPSolver`, the Benders
  decomposition with the master of the bundle, to 2e-2 on x rather than to
  3e-3: x, unique, is free within the gap 1e-7 at which the bundle stops by
  about sqrt( 2 delta / eps ), up to about 4e-2 on the last level of the
  robots coupled at the last stage, where the point at which it stops moves
  with the Gurobi of its master (3e-3 from x with Gurobi 14)

- `SingleFlowDCRBlock`: `sndlib/nobel-eu_6` joins `socp-unstable.txt`,
  Gurobi 14 stopping on it with status 12 with the numerical focus 2 of
  `GRBCfg.txt` and with 3, where Gurobi 13 solves it with each setting, as
  CPLEX does in `batch-instances-cplex`; the README and the batteries count
  107 instances there

- `TUDPS_test -k 2048` prices also a `ThermalUnitBlock`, whose prices it
  did not save and whose `change_prices()` read them out of bounds; its
  Objective is given, as that of the other units, a term of coefficient
  0 for each Variable that a `LagBFunction` prices and that it has not
  (say, a reserve of cost 0), a Variable not in the Objective is taken to
  cost 0 when the prices are saved, and `batches-tub/batch` sets the bit
  2048

- `UCBlock/batches/batch-acad-s` declares a relaxation, in CI, also the
  5th Solver of `BSPar-DP.txt`, the `LagrangianDualSolver` of
  `LDCfg-DPe-est.txt` (`-R ,r,,r,r`), whose lower bound alone was taken as
  a claimed optimum on the units of size 20 and 50

- the testers of `CapacitatedFacilityLocationBlock`, `MILPSolver`
  (`ConvexMIQP`, `ObjectiveWeight`), `SMS++` (`AbstractBlock`,
  `BendersBFunction`, `BoxSolver`, `LagBFunction`, `PolyhedralFunction`,
  `PolyhedralFunctionBlock`), `SVMBlock` and `TwoStageStochasticBlock`
  delete the `Objective` and the containers of the `AbstractBlock` they
  build, which an `AbstractBlock` does not delete, and
  `AbstractBlock_readwrite_test` deletes the Block of each round

- `AbstractBlock_BDS_test` checks that a `BendersDecompositionSolver`
  whose reformulation throws leaves the Block as it was: the subproblems
  with their fathers, the rows of the master untouched and no `Solver`
  registered

- `UCBlock/BSCfg-scenred.txt` gives the `:MILPSolver` 3600 seconds again,
  as the same file of the other suites does: 10 seconds, the time limit
  of a scenario of `UCScenarioGenerator` written there when the generator
  stopped setting it in its code, also bounded the whole problem of 25
  scenarios that `TSSB_scenred_test` solves with the file, which stopped
  at the limit (`solver status=11`, i.e., `kStopTime`) and made
  `UCScenarioGenerator/batches-scenred/batch` fail before the reduction;
  a validation of the scenarios that has to be quicker is given a file
  with a lower `dblMaxTime` by `--solver-config`

- `BlockCopySolver::compute()` of the suite of `UCBlock` holds the mutex
  of the `Solver` while it runs [see `Solver::compute()`]

- the batteries of `InvestmentBlock` that run `IB_test` (`batch-man0euvre`,
  `batch-pypsa` and `batch-stochastic` in `batches/`, and
  `batches-design/batch`) run it in a temporary directory of their own,
  removed at the end, with the configurations of the suite given by `-c`:
  before, the `investment_candidates.txt` that `IFCfg.txt` names was
  written in the suite and appended to by all of them at once under
  `ctest -j`; if a battery fails, the file is printed. The helpers
  `enter_work_dir` and `abs_path` of `batch_common.sh` do it
- `TwoStageStochasticBlock/batches-scenred/batch` names each
  `BSCfg-scenred*.txt` after the `:MILPSolver` it names (`cplex`, `grb`,
  `scip`, `highs`), and its default is the one of `BSCfg-scenred.txt`:
  before, that file had an empty name, which bash refused as an array
  subscript, and the default was called `cplex` while the file ran
  `GRBMILPSolver`
- the comments of `BSPar-NoShift.txt` and of the README of
  `SMS++/AbstractBlock`, of `batch-mmcf` and of `BSPar-MMCF-LD.txt`,
  `BSPar-MMCF-LDLD.txt` and `BSPar-MMCF-LDrec.txt` of
  `TwoStageStochasticBlock` no longer say that two `LagrangianDualSolver`
  that do not copy their components cannot share them: they hold the same
  ones in turn, and what remains is that the components of one inside those
  of the other are not seen as shared

- `UCBlock_test --pollutant` changes the kappa of a battery, of its
  converter and of an `IntermittentUnitBlock` after a first solve by the two
  `LagrangianDualSolver` of `BSCfg-LD-copy.txt`, one on the sub-Block of the
  UCBlock and one on their copies (`LDCfg-copy.txt`, `int_LDSlv_iBCopy` 1):
  both must give the Lagrangian dual of the instance changed before, where
  the copies kept the old kappa

- `UCBlock/batches/batch-acad-s` is given 2 hours by ctest out of CI,
  where it runs the `BranchAndXSolver` on all its 15 instances and on a
  loaded machine took more than the hour it had

- `TwoStageStochasticBlock/test_scenred` and `test_reduction` remove and
  delete the Solver of each solve, by applying the `clear()`-ed
  BlockSolverConfig again; they were never deleted

- the recursive `LagrangianDualSolver` of `TwoStageStochasticBlock`
  (`LDrecCfg.txt`) has `intDoEasy` 7, `int_InnerS_WVarSCfg` 0 and
  `vstr_LDSl_Cfg` with `GetInnerVarSolConfig.txt`, so that the
  `BendersBFunction` of `BDSSCfg-LDrec.txt` reads the duals of its easy
  units, which the `BundleSolver` now writes and which were not written
  before, `LagrangianDualSolver` now throwing in that case (since SMS++
  0.9.0)

- `makefile-xcheck` of `MMCFBlock_test` builds `MCFClassSolver` and
  `BDMinQuadSolver` too, which the components of `BSPar-2S.txt` and the
  master problem of `LDCfg-BDMQ.txt` ask for; before, the tester it built
  stopped with "MCFSolver<MCFSimplex> not present in Solver factory"

- `BlockCopySolver` keeps in view all the `set_par()` and `get_str_par()` of
  `Solver`, by index and by name

- `LukFi_test` of `tests/LukFiBlock` solved Rosenbrock, which is nonconvex,
  and since `is_convex()` of `LukFiFunction` says so (LukFiBlock `aaf564e`)
  the `BundleSolver` refused it ("only convex or concave objectives
  allowed"); the test was in no `ctest`, so nobody saw it. `LukFiB.txt` now
  gives Maxquad, and the `BlockSolverConfig` copied after its
  `ComputeConfig`, which nothing read, is gone. The new battery
  `batches/batch`, in `ctest`, solves the 18 convex functions of known
  optimal value of `instances/`, and `LukFi_test` takes that value as a
  third argument and fails unless the `BundleSolver` ends with `kOK` at
  it, up to `1e-6` relative.

- `LDLDCfg.txt` sets no target to the scenarios (`intTrgtMng` 0): with them
  the nested dual of `TSSB_EC_CO_Test_TUB.nc4` ended with low precision 2e-5
  below the optimum, with a `BundleSolver` and with a `ParallelBundleSolver`
  as the outer bundle (since SMS++ 0.9.0).

- the box of the header of `BSCfg-LD-tight.txt` of UCBlock has its width

- `batch-pypsa` of InvestmentBlock also solves by the Lagrangian dual
  three small networks with investment in lines or batteries, whose
  coefficients are dual values of the components

- `MMCFMaxMin_test` links `LagrangianDualSolver`, `BundleSolver`,
  `MCFClassSolver` and `BDMinQuadSolver` when the build has them (with
  CMake and in `makefile-mmf`), and the testers leave out a `Solver` whose
  inner `Solver` of `strInnerBSC` (of `MMCFMaxMinSolver` and `HQPSolver`)
  needs one that is not in the build: `batch-mmf` died with
  "BDMinQuadSolver not present in Solver factory" on the last `Solver` of
  `BSPar-MMF.txt` in a build without `BDMinQuadSolver`

- the thermal checks of `UCBlock_test` name their directory by a random
  number rather than by `getpid()`, which the clang++ of MSYS2 does not
  declare; `cross_check_test`, `compare_formulations` and
  `import_modules_test` get the DLLs they need copied next to them, as
  the other testers do, without which `cross_check_unit_test` did not
  start on Windows

- `HQPBlock/MOSEKCfg-trots.txt` sets to `1e-6` also the tolerances of the
  interior point of MOSEK on the conic problems
  (`MSK_DPAR_INTPNT_CO_TOL_*`), which MOSEK reads instead of the quadratic
  ones (`MSK_DPAR_INTPNT_QO_TOL_*`) when the hard rows are cones: left at
  `1e-8`, level 1 of `Head-and-Neck_02` of TROTS stopped on
  `MSK_RES_TRM_STALL`, while with them it ends optimal
- `TSSB_reduction_test` and `TSSB_scenred_test` write their reduced
  instances in the temporary directory of the system with a name that ends
  with a random number drawn at each run, instead of under fixed names in
  `/tmp`, which two runs at the same time shared and on which one failed
  with "Permission denied"

- `InvestmentBlock/BSCfg.txt` gives `HiGHSMILPSolver` one thread: with
  the stages solved in parallel by `SDDPSolver` (`batches-sddp/batch-man0euvre`
  with the Lagrangian), HiGHS left to its default started half the cores in
  each of them, and the process ended in `std::terminate`

- `InvestmentBlock/UCBSCfg-sddp-LD.txt` gives the Bundle of the Lagrangian
  dual a positive `dbltStar`: with the absolute threshold of the residual
  as the only stopping test, near the optimum the noise of the oracle kept
  it in null steps, up to the 10000 iterations of a call in
  `batches-sddp/batch-man0euvre`

- `InvestmentBlock/SDDPSCfg-sddp-LDf.txt` gives the UCBlock of a stage the
  `LagrangianDualSolver` of the new `UCBSCfg-sddp-LDf.txt`, with the
  negative `dbltStar` of `UCBlock/LDCfg.txt`, instead of that of
  `UCBSCfg-sddp-LD.txt`: its positive `dbltStar` stopped the Bundle before
  the convexified solution was feasible, the dual had no upper bound, and
  the forward value of `batches-sddp/batch-pypsa` was `inf`; the parameters
  the two share are in `LDCfg-sddp.txt`

- `InvestmentBlock/batches-sddp/batch-man0euvre` trains the cuts with the
  Lagrangian dual (`SDDPSCfg-sddp-LD.txt`) on 10 sub-Blocks per stage
  (`SDDP_LD_BLOCKS`), whose states `ParallelSDDPSolver` solves in parallel
  with one thread each: in sequence the backward pass solves each stage
  again at every state visited so far, with a Bundle of some 250
  iterations, the training took 4 to 7 hours, and on `d12_s21` it stopped
  in the sixth iteration when one of these Bundles reached its 10000
  iterations; the configuration of the training is unchanged, and the mean
  cost of the simulations on its cuts is within the spread of the runs in
  sequence

- `TSSB_test -b` solves again the two-stage Benders form of the instance
  also when it is a `MultiStageStochasticBlock`, as `batch-pypsa-modular`
  wants, while `MSSB_test -b` solves the nested one: since
  `get_Benders_form()` is virtual, the shared option gave `TSSB_test` the
  nested form of such an instance, whose subproblems hold the copies of the
  Variable of the stage above, which `LagrangianDualSolver` refuses
  (`BSPar-BDS-2S-LD.txt` and `BSPar-BDS-2S-CVX-LD.txt`, run outside the CI)

- `UCBlock/InnerBCfg-balance.txt` is `InnerBCfg.txt` with the line of the
  `UCBlock` added, as `InnerBCfg-PTDF.txt` and `InnerBCfg-CYCLE.txt` are
  with that of the `DCNetworkBlock`, so that the formulation with the
  balance rows in the `UCBlock` of `batch-pypsa`, `batch-conversion`,
  `batch-ec` and `batch-ac` also gives the `ECNetworkBlock` the
  `is_feasible()` tolerances of `ECNBCfg.txt`, which it lacked as a copy
  of the map written before them

- `SolveAll()` gives the Solver the log of `-v` [see
  `apply_solver_verbosity()`] and honours `-D`, which checks the
  configuration and computes nothing, so that both work in every tester
  that solves through it, as its help says
- `override_short_opt()` also erases the standard long name and the help of
  the letter: `fw_test -F` and the `-E` and `-R` of `SVM_test` no longer
  show two meanings, and the testers that read no BlockConfig, no
  formulation, no BlockSolverConfig, no tolerance or no relaxation no
  longer advertise `-B`, `-F`, `-S`, `-E` or `-R`, which getopt now refuses
- `CFL_test -k 8` rounds the new demands of an instance whose demands are
  integer, since in the knapsack formulation they are the weights of the
  knapsacks, which `CoreDPBinaryKnapsackSolver` wants integer
- the :MILPSolver of `CFLBSCfg-ldvscuts.txt` solves the continuous
  relaxation with the separation loop (`intRelaxIntVars` 2), whose bound is
  the Lagrangian dual of the knapsack formulation, and `batch-ldvscuts` is
  among the tests of `ctest` at the default tolerance; the bound of the root
  node of the integer program, which it took, lay on either side of the
  Lagrangian dual
- the READMEs of UCBlock, TwoStageStochasticBlock (`TSSB_test` and
  `TSSB_BDS_test`), MMCFBlock, AbstractBlock (`Box_test`),
  SingleFlowDCRBlock, MCFBlock, HQPBlock, compare_formulations and SVMBlock
  give the command lines that the testers have

- `CFL_test` takes the original Block from `-B` and `-S` as well as from
  `-F`, as the other testers do [see `get_formulations()`], where it
  refused any run without `-F`, and with `-v` its Solver write their log
  on the standard output

- `CapacitatedFacilityLocationBlock/CFLBCfg-KF-LD.txt` and
  `CFLBCfg-KF-SFsep.txt` declare the knapsack structure, so that the
  knapsack sub-Block of the facilities exist as soon as the BlockConfig is
  applied: a tool that attaches the Solver right after it, as
  `smspp_cflblock_solver`, stopped with "LagrangianDualSolver: no
  sub-Block"

- `UCBlock/LDCfg-easy.txt` declares the residual of the `BundleSolver` 0
  below 1e-5 instead of 1e-4: on `EC_CO_Test` the bundle stopped on a
  residual whose gap estimate was 1.5e-6 (relative), above its `dblRelAcc`
  of 1e-6, and the solution of the `LagrangianDualSolver` was worth 5.6 less
  than the bound it reported, which `batch-ec` refused

- the `BundleSolver` inside the `LagrangianDualRelaxationSolver` of
  `MultiKnapsackAssignBlock` (`BXBSCfg.txt`, `BXBSCfg-delta.txt`) and inside
  the `PrimalProximalHeur` and `LagrangianDualRelaxationSolver` of
  `GeneralizedAssignmentBlock` solves the Lagrangian dual up to 1e-7, as
  `LDCfg.txt` meant, instead of its default 1e-6: the `dblRelAcc` of the
  ComputeConfig of a `PrimalProximalHeur` is that of its heuristic, so the
  accuracy of the inner `Solver` now is in its `ISCfg-LD.txt`

- `SMS++/MasterProblemBlock`: the level of the doubly stabilized master is
  given in the frame of the stability centre, as the global lower bound,
  rather than in that of the data, where it did not ask for the decrease it
  is meant to

- `cross_check()` fails a `Solver` that has a solution and gives no finite
  bound on the side it is read on, whatever its tolerance: a relaxation
  declared by `-R` that ends at `[ -inf , inf ]`, whatever its status, a
  `Solver` that returns `kOK` with no finite bound, and an optimum or a
  lower bound at the wrong infinity (the readings of the stochastic testers,
  of the `MMCFBlock` one and of the `InvestmentBlock` one) passed, the
  comparisons skipping the infinite bounds; a `Solver` that is not a
  relaxation and stopped on a limit having found nothing still passes.
  `cross_check_unit_test` checks the verdict on readings written by hand

- the comparisons of a value with another that scale the tolerance by the
  values themselves (`CheckRefValue()`, the `TUDPS` tester, the pollutant
  checks of the `UCBlock` one, the `BoxSolver` one and the network design
  one of `MMCFBlock`) no longer take an infinite value to agree with any
  other, testing first that both are finite (`rel_close()` of
  `common_utils`)

- `HQPBlock`: `batch-generated` carries also the labels of
  `BendersDecompositionSolver`, `BundleSolver` and `LagrangianDualSolver`
  when they are in the build, which its `HQPDistBlock` are solved by, so
  that the integration pipeline of each of them runs it

- the UCBlock test takes the Solver of the UCBlock as a `Solver`, and asks
  for the dual solution only of a `CDASolver`, where it cast whatever
  `Solver` the configuration attaches to a `CDASolver`

- the tests run by `load_solve_test()` (e.g., those of
  `GeneralizedAssignmentBlock`) make their Solver log at the verbosity of
  `-v`, as the other tests do, which they did not

- the cross-check holds a Solver that returns `kOK` to the larger of its
  `dblRelAcc` and of its `dblAbsAcc` relative to its bounds, as the gap it
  may leave is: a Solver that closes integer costs with `dblAbsAcc` just
  below 1, which ends with the bound less than 1 below the incumbent,
  failed the cross-check

- `CFL_test` prints the time of the `compute()` of each `Solver`, which it
  gave as 0

- `mnetgen` includes `<exception>` and `<typeinfo>`, which libc++ does not
  bring in through the other headers.

- the `MOSEKMILPSolver` of the integer batteries of
  `MILPSolver_QuadFunction_test` (`MOSEKCfg-I.txt`) uses four threads,
  since with one per core its branch and bound ran out of memory on
  QPLib_10005 and QPLib_3980 on a machine with many cores

- `MILPSolver_QuadFunction_test` stops reading `available_instances.txt`
  at the end of the file, where it looped forever when the file was not in
  the current directory or had no `END`

- the Lagrangian dual of the Benders subproblems under a MILP master
  (`BDSSCfg-LDrec.txt`) is the recursive one of `LDrecCfg.txt`, rather than
  that of `LDCfg.txt`, which on the larger thermal instances ran out of
  iterations and stopped the `BendersDecompositionSolver` below the bound;
  under a convex master the subproblems keep that of `LDCfg.txt`
  (`BDSSCfg-LDrec-CVX.txt`), whose cuts take it to the optimum, and the
  master of the cutting-plane method of Kelley moves to
  `BSPar-BDS-2S-CVX-LD.txt`, as the Solver of a `BlockSolverConfig` run on
  the same Benders form share the `LagrangianDualSolver` of its subproblems

- `SingleFlowDCRBlock`: the tester checks that the solution of a Solver that
  does not solve a relaxation meets the deadline up to the tolerances that
  govern it, read from the Solver (feasibility, convergence of the barrier
  on the conic rows, integrality) and carried over the rows of the
  formulation, or 1e-9 if it declares none, saying by how much it does not
  and with which tolerance; and that it costs at least each lower bound
  less the gaps that its Solver declares and the most that violations
  within the declared tolerances can save on the cost of the solution
- `SingleFlowDCRBlock`: `garr/Garr200112_8`, `garr/Garr200912_1`,
  `topo/Garr201001_8` and `topo/Garr201112_1` join `socp-unstable.txt`,
  Gurobi giving on them a lower bound above the cost of the exactly
  feasible solution of the `SingleFlowDCRBendersSolver` by more than its
  gap; the README and the batteries count 106 instances there

- `BinaryKnapsackBlock`: the tester holds the greedy relaxation to the
  width of its bracket that it is sure to have, the profit of the critical
  item, when that is larger than the one its `-E` declares, since no
  relative tolerance bounds it when the optimum is (close to) 0, as with
  `-d 0.01` and no item that fits the capacity

- the `batches-scenred` batteries of `CapacitatedFacilityLocationBlock` and
  `UCBlock` fail, printing the end of what the tester wrote, when a run
  gives no value: they passed with a table of `NA` also when
  `TSSB_scenred_test` died, as it did on every instance of
  `CapacitatedFacilityLocationBlock` while
  `TwoStageStochasticBlock::deserialize()` threw on the weights of the
  scenarios

## [0.9.0] - 2026-11-16

### Added

- `InvestmentBlock`: `batches-sddp/batch` solves the hydro-thermal SDDPBlock
  that `gen_sddp_initud.py` writes and solves it again with its demand
  lowered by 20 %, which lowers the costs: with the cuts removed
  (`SDDPSCfg-sddp.txt`, the default) every lower bound must be at most the
  optimum of a solution from scratch of the new data, and with the cuts kept
  (`SDDPSCfg-sddp-keep.txt`) some lower bound must exceed it

- `HQPBlock`: `batches/batch-qcqp`, a hierarchy with quadratic and one with
  conic hard rows built by the tester (`-Q quad`, `-Q conic`), loaded into
  an `HQPBlock` for each formulation of `-F` (`HQPForms-quad.txt`,
  `HQPForms-conic.txt`) and compared among the `HQPSolver` of all of them,
  the hard rows checked at each solution by `is_feasible()`: the quadratic
  rows with a `QuadFunction` and MOSEK and Gurobi as inner Solvers
  (`HQPBSCfg-quad.txt`), and the quadratic or conic rows as the cuts of
  the `HQPBlock`, of Kelley or at the boundary point (`HQPBCfg.txt`,
  `HQPBCfg-cuts.txt`), with MOSEK, DAQP and qpOASES separating them in a
  loop (`HQPBSCfg-cuts.txt`)

- `MILPSolver`: `LPPar_LC_C.txt` and `LPPar_LC_I.txt`, with which the
  tester of the quadratic functions solves the models of the class `LC`
  (a linear objective and convex quadratic constraints) with
  `MOSEKMILPSolver` next to `SCIPMILPSolver`

- `HQPBlock`: the hard rows of `HQPBlock`, in a hierarchy built by the
  tester (with an `HQPBlock` only) and against the null-space reference,
  which starts at a point feasible for them and works in the null space of
  their equalities; the 16th `HQPSolver` of `HQPBSCfg.txt`, DAQP with a
  single inner Solver for all the levels (`intOneInner`)

- `HQPBlock`: a file with no reference (group `HQPReference`), too large
  for the dense one, is solved by all the `HQPSolver`, which are compared
  with each other (when one of the two has `dblSlackTol > 0`, only up to
  the first level where their values differ, the next ones being not
  unique) and with the point of its group `HQPPoint`, if any, which none
  of them may exceed lexicographically, the time of each `compute()` being
  printed

- `HQPBlock`: `batches/batch-trots`, by hand, the proton cases of TROTS
  (`Protons_04` unless `TROTS_CASES` lists others), downloaded from Zenodo
  and converted by `tools/trots2nc4.py` of HQPBlock, solved by the
  `HQPSolver` of `HQPBSCfg-trots.txt` with MOSEK and Gurobi as inner
  Solvers and compared with each other and with the solution of TROTS,
  and the weighted sum of the objectives of each case, a Linear Program,
  solved by MOSEK and Gurobi (`AbstractBSCfg-trots.txt`); the tester solves
  a file whose Block is not an `HQPBlock` with the Solver of the
  `BlockSolverConfig` of its classname, compared with each other and with
  the value at the point of the file

- `MasterProblemBlock`: the components may start empty (`-M 0`) and become
  empty again, with the fictitious bounds of a bundle method; the dual
  master (`-d`) and its global lower bound (`-g`); with all the components
  empty the step is checked against its closed form (d = 0 with the global
  lower bound, otherwise the projection of - t b on the box); `batch` runs
  these cases on two shapes; the global lower bound is also in the primal
  master, and d is compared within a tolerance relative to t as well, d
  being - t z*
- `AbstractBlock`: the Benders tester has an instance with a minimum shipment
  on every second-stage Variable, whose lower bound the feasibility cut
  counts through the multipliers of the columns

### Changed

- `HQPBlock`: `MOSEKCfg-trots.txt` and `InnerBSCfg-mosek-trots.txt` are now
  `MOSEKCfg-tol8.txt` and `InnerBSCfg-mosek-tol8.txt`, MOSEK with the
  tolerances `1e-8` of its interior point, which also `HQPBSCfg-quad.txt`
  and `InnerBSCfg-mosek-cuts.txt` use, since with the `1e-10` of
  `MOSEKCfg.txt` MOSEK stalls (`MSK_RES_TRM_STALL`) on the next levels of
  the hierarchies with quadratic or conic hard rows, which have almost no
  interior
- `HQPBlock`: in CI `batch-radial` runs only the steps of the control
  horizon 3, since on the two of the horizon 10 the dense inner Solvers
  took the nightly job beyond its time; `HQPStageSolver` solves those in
  the unit test
- `SVMBlock`: the three Benders of `test_bds` read the configuration of the
  subproblems from `BDSSCfg.txt`, of which `BSPar-BDS-sub.txt` was a copy
- `BinaryKnapsackBlock`: `BSPar.txt` has a 14th `BranchAndXSolver` that
  retains its tree for reoptimization and is driven by the incremental greedy
  relaxation, the pairing whose local reductions must not survive a change of
  the data of the Block

### Fixed

- the testers use `smspp_terminate()` of the core, with which each aborts
  with a message when `std::terminate()` is called with no exception, e.g.,
  by the destructor of a `std::thread` that can still be joined, where
  rethrowing the null exception crashed
- `SingleFlowDCRBlock`: Gurobi runs on 4 threads rather than 1 in
  `GRBCfg.txt`, with which it gave a bound above the optimum on
  `topo/Garr201112_1` and failed on `topo/Globenet_8` in the SOCP
  formulation, two instances that `socp-unstable.txt`, measured with more
  threads, does not leave out; `waxman/w1_700_08_1`, which Gurobi solves
  with 1 thread but not with 4, is added to it
- `UCBlock`: `TUDPS_test` solved the unit only with the first and the last
  `Solver` of the `BlockSolverConfig`, leaving out those in between: it now
  solves it with every `Solver` and compares each of them with the first

- `MMCFBlock`: the suite is in the build without `MCFLemonSolver`, which only
  `batch-c` runs and which is then a test (labelled with it) only where the
  module is, so that `MMCFBlock_ML_bench` is no longer lost with it; the ML
  bench of `MMCFBlock` and of `UCBlock` is built wherever
  `SMS++::BundleSolverML` is, which brings Torch along, rather than after a
  second search of Torch that needed `Torch_ROOT` again
- `SMS++/MasterProblemBlock` and `SMS++/PolyhedralFunctionBlock`: the
  makefiles include BDMinQuadSolver only if the module is there, as CMake
  does, rather than stopping the build without it
- `HQPBlock`: qpOASES is told that H is positive definite
  (`QPOASESCfg.txt`), which it is in every level because of the
  regularization, so that a level that qpOASES ends as unbounded is an
  error rather than an unbounded hierarchy; the cold qpOASES is
  `QPOASESCfg.txt` with each solve from scratch
- `HQPBlock`: each `HQPSolver` starts from the x that the `Block` had when
  it was attached, and then from that of its own last solve, rather than
  from the solution left by the `HQPSolver` run before it on the same
  `Block`; `HQPStageSolver`, which starts from the current x, was always
  tested from a nearly optimal point
- `HQPBlock`: Clarabel, as the inner Solver of an `HQPSolver`, has the gap
  of its interior point at 1e-10 (`ClarabelCfg.txt`), since at the default
  1e-8 the values of the levels of some random hierarchies were off by up
  to 6e-5 once each `HQPSolver` starts from its own x
- the feasibility cuts of the Benders in `AbstractBlock`,
  `CapacitatedFacilityLocationBlock`, `SVMBlock` and
  `TwoStageStochasticBlock` no longer cut away the optimum where a column
  of a subproblem has a nonzero bound, the `:MILPSolver` giving the
  multipliers of the columns of a Farkas certificate without the costs; the
  configurations no longer set `intHomogeneousDirection`, of no effect now
- `CapacitatedFacilityLocationBlock`: `batch-cuts` compares the bound of the
  strong relaxation in the natural and in the knapsack formulation, both
  with the strong forcing constraints separated; the Block that declared
  them had a `:MILPSolver` that does not separate, the copy one that
  separates but nothing to separate, so that both gave the weak bound; it
  runs the small ORLib instances only, the separation taking hours on each
  of the 1000-customer ones
- `UCBlock`: `LDCfg-DPe.txt` declares the residual zero at 1e-8 rather than
  1e-2, at which the `LagrangianDualSolver` of the nuclear, conversion and
  p4r batteries published upper bounds below the value of the Lagrangian
  Dual by up to 3%

## [0.8.1] - 2026-11-04

### Fixed

- `MasterProblemBlock`: a `BlockSolverConfig` of `MPBSolvers.txt` whose
  `Solver` is not in the build (e.g., `BDMinQuadSolver`, an optional
  module) is left out, with the warning of the other batteries, instead of
  aborting every case of `batch` when it is applied: the tester uses
  `drop_missing_Solvers()` of `common_utils`, now public, whose `none_ok`
  leaves a configuration with no `Solver` to the caller rather than exiting

## [0.8.0] - 2026-11-03

### Added

- `MasterProblemBlock`: a tester of the `Solver` of a `MasterProblemBlock`
  on synthetic master problems of a bundle method (components, short or
  long cuts, vertical rows, lower bounds, level, box, linear part), which
  compares those of `MPBSolvers.txt` with the first one while the master
  problem is changed as a bundle method changes it; `batch` for the CI and
  `batch-long`, on larger master problems, by hand

- `SVMBlock`: `FWBSCfg.txt` registers the primal-dual bundle method also
  with a refused direction corrected and with a refused step not taken
  (`intFWOnReject` 1 and 2), next to the default, which asks the oracle
  again with the gradient; `batch-fw` holds the two to their bounds on the
  box as the others

- `pypsa_instances`, the scripts that write the instances of the batches
  converted from PyPSA networks (`UCBlock/batches/batch-pypsa`,
  `batch-nuclear`, `InvestmentBlock/batches/batch-pypsa` and the stochastic
  ones) and print their reference values, which were among the tests of
  pypsa2smspp

- `PolyhedralFunctionBlock`: `batch-kelley` runs the battery with the
  `BundleSolver` of `NDOPar-Kelley.txt`, the proximal one and the
  cutting-plane method of Kelley with the primal and with the dual master
  problem, on the instances where the cutting-plane master does not become
  unbounded; the tester takes its `BlockSolverConfig` with -S (`NDOPar.txt`
  if none is given), and `batch` passes it as `sconf`

- `InvestmentBlock`: `batches-sddp/batch` also optimizes an
  `InvestmentBlock` over an `SDDPBlock` whose design is free and has a
  cost (`ib_sddp_invest.nc4` of `gen_sddp_initud.py`), and checks that the
  bundle reaches the value at the optimal design, below those at the fixed
  designs around it, which it reaches only if the linearization read off
  the solution of each simulated scenario is right

- `InvestmentBlock`: `batch-stochastic` solves the network of Italy with 5
  nodes of pypsa-eur-instances, with 5 scenarios of demand, both with the
  `InvestmentBlock` split into a component per scenario and kept whole
  (`ScenarioDecomposition` 0), against the value of PyPSA; the whole form
  is left out in CI

- `SMS++/PolyhedralFunctionBlock`: `NDOPar.txt` also registers the
  `BundleSolver` with the primal master problem solved by `BDMinQuadSolver`
  (`MPBCfg-BDMQ.txt`, unscaled) and by `DAQPMILPSolver` (`MPBCfg-DAQP.txt`),
  as differential overrides of the `ComputeConfig` of the first one, which
  is now the fragment `BSCfg.txt`; the tester checks every `Solver` of
  `NDOBlock` against the LP, doubling the conditional bound at most once per
  round, and reports as "n.a." from then on a `Solver` whose `compute()`
  throws `std::invalid_argument`. A `BundleSolver` whose `strMPBSolverCfg`
  names a `Solver` that the build does not have is left out of a
  `BlockSolverConfig`, as a `LagrangianDualSolver` whose inner `Solver` is
  not there

- `TwoStageStochasticBlock`: `BendersDecompositionSolver` in the convex
  regime with the master solved by the `BundleSolver` that is the
  cutting-plane method of Kelley on the integer design (`KelleyCfg.txt`,
  `BDSMCfg-Kelley.txt`, `MPBCfg-IP.txt`), one more row of
  `BSPar-MMCF-BDS.txt`, `BSPar-MMCF-BDSLD.txt` and `BSPar-BDS-2S-LD.txt`
  beside the MILP regime it is the loop of, written as an override of the
  ComputeConfig of the MILP regime, which for the two of MMCFBlock is now a
  file of its own (`BDSCfg-MMCF.txt`, `BDSCfg-MMCF-LD.txt`)

- `InvestmentBlock`: the battery `batches-design/batch` converts by
  `design_converter` each network of the `UCBlock` archive with the design in
  its units and lines (a `TwoStageStochasticBlock` among them) and holds the
  `InvestmentBlock` it gives to the PyPSA objective of the same network
  written as an `InvestmentBlock`; the references are in
  `batches/ref-pypsa`, which `batch-pypsa` reads too

- `SMS++/AbstractBlock`: `LagrangianDualSolver_Box_test -k 128` gives the
  Objective of the sub-Blocks and of the root random weights, which the
  `:MILPSolver` applies by itself and the `LagrangianDualSolver` through
  its `LagBFunction`, the `BoxSolver` of the sub-Blocks not seeing them

- `MILPSolver/ObjectiveWeight`: `MILPSolver_ObjectiveWeight_test` builds a
  random tree of `AbstractBlock` three levels deep with a weight on the
  `Objective` and one on the Variable of each `Block`, and its twin with no
  weight and the coefficients already multiplied by the weights (those of
  the `Objective` along the path, that of the Variable of a son in the rows
  of its father), attaches the `Solver` of a `BlockSolverConfig` to both
  roots and to a `Block` of the middle level, and checks every `Solver`
  against the twin, then changes both trees in the same way (the
  coefficients of the rows and the weights with the `Solver` attached
  comprised) and checks them again, and checks that a change of the
  weights is refused while a `Solver` that cannot handle it is attached to
  an ancestor; `batch-weight`
  runs it with `Objective` partly quadratic (`BSPar.txt`, without
  `HiGHSMILPSolver`, whose active set calls unbounded some of these convex
  QPs) and all linear (`BSPar-LP.txt`)

- `TwoStageStochasticBlock`: the cross-check of `BSPar-BDS-2S.txt` also
  has the `BendersDecompositionSolver` with HiGHS in the master and in the
  subproblems (`BDSCfg-2S-HiGHS.txt`, `BDSMCfg-MILP-HiGHS.txt`,
  `BDSSCfg-HiGHS.txt`), i.e., the Benders decomposition where there is no
  licence of GUROBI, next to the one with GUROBI, whose `ComputeConfig` is
  now the fragment `BDSCfg-2S.txt` that both include

- `SVMBlock`: `FWBSCfg.txt` also registers `FrankWolfeSolver` with the
  primal-dual bundle direction (`intFWDirection` `eDirPrimalDual`), on the
  balls and on the box of the dual alike

- `SMS++/AbstractBlock`: `AbstractBlock_BDS_test` also runs the phase one
  on four scenarios with the subproblems solved by DAQP, which gives no
  Farkas certificate (`BSPar-BDS-Phase1-DAQP.txt`), the `ComputeConfig` of
  the phase one being the fragment `BDSCfg-Phase1.txt`

- `HQPBlock`, the suite of `HQPBlock`, `HQPDistBlock` and `HQPSolver`:
  `HQPBlock_test` compares level by level every `HQPSolver` of `BSPar.txt`,
  a map from the classname of the Block to its `BlockSolverConfig` (on the
  `HQPBlock`, DAQP, qpOASES, MOSEK and Clarabel as inner Solver, each with
  the rows of the lower levels relaxed or in the model and with the center
  of the regularization at the previous solution or at 0, and DAQP and
  qpOASES solving each level from scratch), and those of each formulation
  of `HQPDistForms.txt`, given with `-F`, on the `HQPDistBlock` of the same
  hierarchies split among 3 owners (with the structure `kConsensus`, DAQP
  and qpOASES on the whole tree; with `kBenders`, DAQP on the whole tree
  and the Benders decomposition of `BendersDecompositionSolver`, if in the
  build, as it is and with the scale of the levels of `HQPSolver`, held to
  their own tolerances on the values and on `x`, the one on `x` given with
  the new option `-X`),
  with an independent null-space implementation; `batch-generated`
  on random and degenerate hierarchies, on a step of Model Predictive
  Control and on a run of 10 small ones, where DAQP and qpOASES starting
  from the previous solve of each level must take fewer iterations than
  from scratch (`-I`), `batch-radial` on the instances in `data/nc4` of the
  module, each step also reached by Modification of the previous one, with
  the label `HQPBlock;MILPSolver`

- `HQPBlock`: `HQPBSCfg.txt` attaches a 15th `HQPSolver`, whose inner
  Solver is `HQPStageSolver` (`InnerBSCfg-stage.txt`), as a differential
  override of `HQPCfg.txt`; the tester leaves out, for a hierarchy, an
  `HQPSolver` whose inner Solver throws `std::invalid_argument` on it, and
  builds also a small Model Predictive Control with the stage structure of
  `HQPBlock`, `batch-radial` also runs two steps with the control horizon
  10, which have it, and an instance on which the null-space reference runs
  out of iterations is compared with the solution in the file only

- `MILPSolver/QuadFunction/LPPar_CL_C-dense.txt` also attaches
  `HPIPMMILPSolver`, with `QPCfg-C.txt`, so that `batchCL_C_dense`,
  `batchMPC_C_dense` and `batchMM_C_dense` run it next to the other dense
  QP :MILPSolver

- `MILPSolver/QuadFunction` also has the convex QPs of two test sets of
  qpbenchmark (Apache License 2.0): the 64 of model predictive control in
  robotics of `mpc_qpbenchmark` in `MPC`, and 61 of the dense subset of
  the Maros-Meszaros test set in `MarosMeszaros`, written as LP files by
  `qpb2lp.py`, with their optimal values in `available_instances.txt`;
  `batchMPC_C`, `batchMM_C` (with `LPPar_CL_C.txt`) and
  `batchMPC_C_dense`, `batchMM_C_dense` (with `LPPar_CL_C-dense.txt`)
  solve them

- `import_modules`, built when `SMSpp_BUILD_MODULE` is `ON`, imports the
  C++20 module of each SMS++ module in the build, names their main classes
  and gets a `Block` or a `Solver` of each one from the factory

- `InvestmentBlock/batches-sddp/batch` compares, at a fixed design, the
  simulation that the `InvestmentFunction` runs over an `SDDPBlock` with the
  simulation of the same `SDDPBlock` by `sddp_solver`, and both with the
  value by hand, on four toy instances written by
  `InvestmentBlock/gen_sddp_initud.py` whose thermal unit is started up at
  the last instant of the first stage with `MinUpTime` 3 or 1, is off
  there, or shuts down there with `MinDownTime` 3, the first being a known
  defect of the `InvestmentFunction` that is printed and does not fail the
  battery; it runs where `investmentblock_solver`, `sddp_solver`, Python and
  `ncgen` are, with the configurations `InvestmentBlock/*-sddp*.txt`
- `SingleFlowDCRBlock/batches-multiflow/batch` also runs the
  `LagrangianDualSolver` whose flows are solved by the
  `SingleFlowDCRBendersSolver` with `intReuseCuts` 1
  (`BSPar-multi-reuse.txt`, `DCRBSCfg-reuse.txt`) and with `intWarmLambda` 1
  (`BSPar-multi-warm.txt`, `DCRBSCfg-warm.txt`), which no test turned on

- `SingleFlowDCRBlock/batches-multiflow/batch` runs the instances with 1
  flow too, and none is left out any more: with the multi-flow instances of
  the data version 2026-10-18 of SingleFlowDCRBlock, whose mutual capacity
  is the sum of the individual ones, the 18 instances of topo that were
  infeasible are not, and Gurobi solves the 6 it did not

- the first-stage rows of `AbstractBlock_BDS_test`: an instance whose
  first-stage `Variable` have `Constraint` of their own, a ramp between
  consecutive ones and a minimum on their sum that the starting point
  violates, solved in the MILP regime and in the convex one with the primal
  (`BSPar-BDS-Primal.txt`, `BDSMCfg-Primal.txt`) and the dual master
  problem in the `BundleSolver` against the monolithic model; the
  `ComputeConfig` of the `BundleSolver` of the master is now the fragment
  `BDSMCCfg.txt`, which `BDSMCfg.txt` includes and `BDSMCfg-Primal.txt`
  overrides

- `batch-instances-bx` of `SingleFlowDCRBlock`: a `BranchAndXSolver` whose
  nodes are solved by the `SFDCRBRelaxationSolver` next to the `Solver` of
  `BSPar.txt` (`BSPar-BX.txt`, `BXCfg.txt`, `InnerBSCfg-BX.txt`), on the
  SOCP formulation with its `BlockConfig`, hence with its feasibility
  tolerance (on the P/C one in CI, as `batch-instances`); the build adds it
  only when it has the `BranchAndXSolver` and the `SingleFlowDCRBlock` in it
  has the `SFDCRBRelaxationSolver`
- the `LagrangianDualRelaxationSolver` next to the `PrimalProximalHeur` in
  the cross-checks of `UCBlock` (`BSPar.txt`, `BSPar-DP.txt`, `BSPar-AC.txt`,
  `BSPar-AC-24h.txt`, `BSPar-PYPSA.txt`, `BSPar-par.txt`,
  `BSPar-par-aggr.txt`) and of `TwoStageStochasticBlock`
  (`BSPar-2S-LD-IP.txt`), with the same `ComputeConfig` (that of
  `BSPar-PYPSA.txt` now the fragment `PPHCfg-PYPSA.txt`); its upper bound is
  the other side of the relaxation, so the batteries declare it a relaxation
  and hold its lower bound to correctness alone (`-R ...,r -E ...,inf`)

- `SVM_FW_test` in the suite of `SVMBlock` and its battery `batch-fw`:
  `FrankWolfeSolver` on two problems built out of the data sets of the
  suite, the least-squares fit in Euclidean balls, a feasible region that is
  not a polytope whose oracle is the closed-form `BallSolver` of the tester,
  and the Wolfe dual of the SVM on a box, whose oracle is `BoxSolver`, the
  variants of the direction of `FWBSCfg.txt` cross-checked against a
  `:MILPSolver` by their bounds

- `sweep` of `batch_common.sh`, which runs a command for every combination
  of the values of some parameters, the batteries of
  `BinaryKnapsackBlock_test` that sweep the parameters of a generated
  instance (`batch`, `batch-mixed`, `batch-negative`) writing only the
  values, and their run once in `batches/bkb_battery.sh`; the runs are
  those they made before

- `UCBlock/batches/batch-acad` also solves the two bus `UCBlock` of
  `constant/` in the data of UCBlock (version 2026-10-13), whose own
  `Objective` has the constant term of the network (+1000 and -1000),
  against their optimum by hand, skipping them when they are not in the
  data: the value a Solver reports of its solution and its bounds must both
  count it

- `SolveVariants()` of `common_utils`: given copies of a `Block`, each
  configured by one variant of its `BlockConfig`, it cross-checks the
  `Solver` of each copy as `SolveAll()` does and then the `Solver` of all
  the copies against each other, since whatever the formulation they bound
  the same optimum; `-F <list>` is a standard option of the testers, the
  list a `SimpleConfiguration<std::vector<Configuration*>>` whose elements
  are (meta-)`BlockConfig` or pairs (meta-)`BlockConfig` +
  `BlockSolverConfig` (`SimpleConfiguration<std::pair<Configuration*,
  Configuration*>>`), read by `get_BlockConfig_variants()`, and
  `solver_config_of()` gives the `BlockSolverConfig` of each copy

- `UCBlock_test` takes `-F`, and `UCBlock/batches/batch-pypsa` runs each
  PyPSA instance once with the formulations of the `DCNetworkBlock` listed
  in `InnerBVar-DCN.txt` (PTDF, CYCLE, KIRCHHOFF) instead of once per
  formulation, comparing them with each other as well as with PyPSA

- `TUDPS_test` compares formulations with each other: given with `-F` a
  list of (meta-)`BlockConfig`, a
  `SimpleConfiguration<std::vector<Configuration*>>` such as
  `UCBlock/TUBVar-PC.txt`, it reads the unit once per element, gives each
  copy its own `BlockConfig` and the same `BlockSolverConfig`, makes each
  random change to all the copies, and besides the two `Solver` of each copy
  checks that the copies have the same optimum, which no battery did while
  each formulation was a run of its own; `read_BlockConfig_variants()` of
  `common_utils` reads the list for any tester

- `UCBlock/batches/batch-ac` also runs 6 of the 53 AC instances over 24
  hours (`ES_acopf_srd_id_*_24h_1`: c01, c14, da, g2, d2_c03, d2_c12, both
  days and the extremes of the total demand), on the SOCP relaxation of
  `ACNetworkBlock` [`InnerBCfg-SOCP.txt`, `ACBCfg-SOCP.txt`], with a limit
  on the iterations of the `LagrangianDualSolver` (with `dblMaxTime` it ends
  with `kError` past the limit) and on the time of the `PrimalProximalHeur`
  [`BSPar-AC-24h.txt`, `LDCfg-AC-24h.txt`, `PPHCfg-AC-24h.txt`]: their
  verdict says that the bounds are consistent, not that the values agree;
  `BSPar-AC.txt` is made of the fragments `MILPCfg-AC.txt` (now with
  `NonConvex 0`, so that GUROBI reports the optimum of the convex relaxation
  as its lower bound and not `OBJBOUND`), `LDCfg-AC.txt` and `PPHCfg-AC.txt`,
  whose warm start [`WSBSCfg-AC.txt`] solves the relaxation with the
  settings of `MILPCfg-AC.txt`, on which it no longer stops on numerical
  trouble (GUROBI status 12)

- `UCBlock/batches/batch-conversion` runs the instances with a
  `ConversionUnitBlock`: the multi-energy ones of UCBlock (a combined heat
  and power plant as a `ConversionUnitBlock` and as a `ThermalUnitBlock`
  with hyperarcs, a meshed network with a heat node) against their known
  optimum, and those that pypsa2smspp makes of the committable links of its
  test networks (`nc4/conversion`, data version 2026-10-15: time-varying
  efficiency, delays, modules, design, also with ramps and on before the
  horizon) against the optimum of PyPSA, each
  with the three formulations of the network (`InnerBVar-DCN.txt`), skipping
  them when they are not in the data; the `ConversionUnitBlock` inner to the
  `LagrangianDualSolver` is solved with its integer commitment [see
  `CUBSCfg-MIP.txt` and `InnerBSCfg-DP.txt`], and on the units of several
  modules, whose commitment is integer and not binary, the
  `PrimalProximalHeur` only bounds the optimum and is declared a
  relaxation

- `UCBlock/batches/batch-conversion` also runs the multi-energy cases with
  the electricity and the heat as two carriers, the plant being a
  `ThermalUnitBlock` with two outputs (`me_*_carrier`) or the
  `ConversionUnitBlock` whose generators have each its output on its
  carrier (`me_*_unitcarrier`), the PyPSA networks with the electricity,
  the hydrogen, the gas and the heat as carriers (`carriers_*`) and the
  cases of the committable links of pypsa2smspp with the gas, the electric
  and the heat buses as three carriers (`conversion/*_carriers.nc4`),
  against the optimum by hand and of PyPSA, and per instance the tolerances
  of its Solver (`EPS_OF`)

- the carrier form of the PyPSA instances, where the buses of each carrier
  of the network are the nodes of a carrier of the `UCBlock` and the links
  between two carriers are units with outputs (`*_carriers.nc`, written by
  the generators of pypsa-eur-instances with `--carriers`), held to the
  same reference as the network form: the networks with the hydrogen in
  `UCBlock/batches/batch-pypsa` and `InvestmentBlock/batches/batch-pypsa`,
  the trees of the PyPSA-Eur network with ten carriers, whose CO2 pipeline
  is a line with a design in the network of its carrier, in
  `MultiStageStochasticBlock/batches/batch-pypsa` and, with the investment
  outside, in `InvestmentBlock/batches/batch-stochastic` (from
  `initial_investment_stochastic_carriers.txt`, the point of the other
  form in the order of the assets of this one), and the flat two-stage
  equivalent of one tree, in both forms, in
  `TwoStageStochasticBlock/batches/batch-pypsa`

### Changed

- the testers of BinaryKnapsackBlock, CapacitatedFacilityLocationBlock,
  MCFBlock, InvestmentBlock and UCBlock, and the scenario generators of
  CapacitatedFacilityLocationBlock and UCBlock, pass the data to the setters
  as spans, the forms taking an iterator being gone

- `UCBlock`: `UCBlock_test --scale` and `--pollutant` check the copies of
  a unit as the weights of its Block, the rows and the Objective of the unit
  keeping the coefficients of one copy, a unit replicated after the model is
  built giving the model (weights included) of one replicated before it,
  and `is_feasible()` at the optimum of the replicated unit and battery

- `InvestmentBlock`: `IB_test` no longer shifts the initial point and the
  solution by the lower bounds of the design Variable, which InvestmentBlock
  no longer reformulates, and the `IBOCfg*.txt` give no Configuration for
  the static constraints

- `InvestmentBlock`: the inner Block of `BSCfg.txt` is solved by
  `HiGHSMILPSolver` by the simplex method, with `intHomogeneousDirection` 1:
  where it is infeasible the InvestmentFunction cuts the point away with the
  homogeneous multipliers of the dual direction, without which
  `batch-stochastic` stopped above the optimum on
  `smspp_stoch_tssb_c3_d3_renewables.nc`; the note of `batch-stochastic`
  says so

- the testers of the stochastic Block give the Solver their log at the
  verbosity of `-v`

- `InvestmentBlock`: the SDDPBlock of `batches-sddp` is solved by the
  `SDDPSimulationSolver` of SDDPBlock, the first Solver of its
  BlockSolverConfig (`SDDPBSCfg-sddp.txt`), which the InvestmentFunction
  takes; `IB_test` and `TSSB_BDS_test` link UCBlock (and `IB_test`
  SDDPBlock and TwoStageStochasticBlock) themselves, InvestmentBlock no
  longer bringing them, and are built only where they are

- `InvestmentBlock`: `IB_test` reaches the inner Block of each
  `InvestmentFunction` of the `InvestmentBlock` [see
  `InvestmentBlock::get_investment_functions()`], the one of its Objective
  or the one of each component of an `InvestmentBlock` that has split its
  inner Block, rather than casting its single Function, which a split one
  does not have; the "meta"-BlockConfig give a component (an
  `AbstractBlock`) the `OBlockConfig` of the `InvestmentBlock`

- `MSSB_test` checks on every instance that the `Block` written in memory
  and read back has the weights of the Objective of the original, as well
  as the round trip of its `Solution`

- `TwoStageStochasticBlock`: `benders_form()` weights the cost of the design
  taken out of each leaf by the factor with which its `Objective` enters the
  `TwoStageStochasticBlock` [see `Block::get_objective_weight()`], the
  probability of the scenario being the weight of its `Objective` rather
  than a factor of its coefficients, and gives the wrapper of a leaf the
  weight of the ancestors the leaf leaves behind

- `tree_objective_value()`, with which `check_var_solutions()` values the
  solution of each `Solver`, multiplies each `Objective` by the weights
  along the path [see `Block::get_objective_weight()`]

- `MILPSolver/QuadFunction`: `HPIPMMILPSolver` has in `LPPar_CL_C-dense.txt`
  the `ComputeConfig` `HPIPMCfg-C.txt`, that of `QPCfg-C.txt` with a limit
  of 1000 iterations instead of the 100 of the default mode of HPIPM, with
  which it stopped with no solution, an interval that the tester accepts,
  on `QCAPRI`, `QSCAGR7` and `QSCAGR25` of `batchMM_C_dense`; with the 1000
  it solves the last two, and returns an error on `QCAPRI`, which
  `batchMM_C_dense` leaves out as it does the other models some of its
  Solver do not solve

- `SVMBlock/BSPar.txt` adds to `GRBMILPSolver` and `SMOSolver` one
  `:MILPSolver` for each other kind of algorithm for a convex quadratic
  program: the active-set `QPOASESMILPSolver`, the interior-point
  `MOSEKMILPSolver` and the first-order `OSQPMILPSolver`, so that the
  batteries of the SVM dual and primal also check how they take the changes
  of the training problem

- the makefiles that include LagrangianDualSolver no longer include
  BranchAndXSolver, which it no longer needs, save those of the tests whose
  configurations use it (UCBlock)

- `MILPSolver/QuadFunction/LPPar_CL_C.txt` gives `MOSEKMILPSolver` two
  threads, with `MOSEKCfg-C.txt`, since its interior point fails on `QGROW7`
  of `batchMM_C` with 4 threads or more and on `QPCSTAIR` with one, and
  solves both with two, so that the outcome of the battery does not depend
  on the cores of the machine

- `SolveAll()` reports a `Solver` whose `compute()` throws as an error in
  the line of the instance, with `Error! (throw)` and the message of the
  exception on the standard error, and goes on with the other `Solver`,
  rather than ending the tester: the exception of one `Solver` (e.g., the
  active set of `HiGHSMILPSolver` that does not solve a QP) left the others
  without a value

- the tester of `UCBlock` is built without the `LagrangianDualSolverML`
  library, whose loading of Torch cost more than many of the instances, and
  `UCBlock_ML_test` is the same tester with it; `batch-acad-s`, whose
  `BSPar-DP-BX.txt` asks for a `Solver` of that library, names it as its
  default executable and is run with it when the build has it

- every test and every battery runs with `OPENBLAS_NUM_THREADS=1`, unless
  the caller sets it, OpenBLAS starting one idle thread per core as soon as
  it is loaded

- `InvestmentBlock/batches-sddp/batch` holds the `InvestmentFunction` to the
  value by hand on minup3 too, now that it simulates on a copy of the
  `SDDPBlock`; `GreedyCfg-sddp.txt` gives the `SDDPGreedySolver` the
  BlockSolverConfig of the stages (`UCBSCfg-sddp.txt`)
- the batteries of `MILPSolver/QuadFunction` solve each model with every
  Solver of their BlockSolverConfig and check them against each other and
  against the known optimal value (`SolveAll()`), where the tester used the
  first one alone; the models of the class CL (a convex objective and linear
  constraints) have configurations of their own, `LPPar_CL_C.txt` with
  `MOSEKMILPSolver`, `ClarabelMILPSolver`, `PIQPMILPSolver` (sparse) and
  `OSQPMILPSolver` next to `SCIPMILPSolver`, and `LPPar_CL_I.txt` with
  `MOSEKMILPSolver`, the ComputeConfig of each Solver being a fragment;
  `batchCL_C_dense` runs the dense `DAQPMILPSolver`, `QPOASESMILPSolver`,
  `ProxQPMILPSolver`, `QPMADMILPSolver` and `QuadProgMILPSolver` (the last
  two with their Hessian regularized) of `LPPar_CL_C-dense.txt`, which the
  tester takes from `-S`, on the models of the class with up to about 2000
  variables

- `intDoEasy` in the configurations follows the new bits of BundleSolver
  (e.g., 13 is now 7, 45 is now 23), as do the comments that name them

- the batteries `batch`, `batch-mcf` and `batch-cuts` of
  `CapacitatedFacilityLocationBlock` run the Yang and TBED instances in CI
  too, the first instance of each Yang size and the first TBED one with
  seed 0 only, and all of them locally as before (`cfl_yang` takes the
  numbers of the instances); they were skipped in CI as running for hours,
  which was `MCFSimplex` pivoting for ever on an infeasible round of the MCF
  R3Block (`batch-cuts`, which has none, had only copied the skip), and with
  it fixed the 40 rounds take seconds

- the LMO of the `MCFBlock` suite (`MCFBlock/MCFBSCfg.txt`) runs `MCFSimplex`
  with the tolerances of `MCFClass`, no longer at 1e-9: they had been set
  because `goto10_8_1` pivoted for ever, which does not happen any more

- what the testers compare with -F is called a formulation everywhere, and
  no longer a variant: the lists are `*Form*.txt` (`TUBForm*.txt`,
  `NUBForm*.txt`, `InnerBForm-DCN*.txt`, `InnerBForm-LD.txt`,
  `CFLBForm*.txt`, `SATBForm.txt`, `DCRForm.txt`, `NDForm.txt`,
  `MetaForm.txt`, formerly `*Var*.txt`), the long option is
  `--formulations`, the functions of `common_utils` are `read_formulations()`,
  `get_formulations()`, `SolveFormulations()` and
  `attach_formulation_Solvers()`, and the output says `formulation Fk:` and
  `formulations against each other:`

- the five options of the rounds of random changes (-e seed, -k what to
  change, -n rounds, -m changes, -q probability) are written once in
  `common_utils` [see `RoundOptions` and `add_round_options()`] and used
  by the nine testers that change their Block at random: those of
  `SMS++/BoxSolver`, `AbstractBlock` (box), `MCFBlock`,
  `CapacitatedFacilityLocationBlock` and `UCBlock` (TUDPS), which had a
  copy each, and those of `SMS++/PolyhedralFunction`,
  `PolyhedralFunctionBlock`, `LagBFunction` and `AbstractBlock`
  (readwrite), which took positional arguments; the NDOBlock configuration
  of `LagBFunction_test` is the standard -S, and `MILPSolver/QuadFunction`
  takes -t and -r in place of its positional arguments

- `IB_test` takes -F, the list of the BlockConfig to compare, like the
  other testers: `InvestmentBlock/batches/batch-pypsa` and `batch-stochastic`
  solve each instance with a network with the three formulations of it
  (`InnerBVar-DCN.txt`, `InnerBVar-DCN-CI.txt` in CI), and the modular
  ones with the inner Block solved as a linear program and by the recursive
  Lagrangian dual in one run (`InnerBVar-LD.txt`), the copies being compared
  with each other

- `BSPar-2S.txt` of `TwoStageStochasticBlock`, the default of `batch-pypsa`
  and `batch-ec`, has the master problem of the bundle of its
  `LagrangianDualSolver` solved by GUROBI's barrier
  (`MPBCfg-barrier.txt`, from the `ComputeConfig` of the master now in
  `MILPCfg-MPB.txt`, which `MPBCfg.txt` includes, as in `UCBlock`): with the
  dual simplex the master of the maxpower instance of `batch-pypsa` failed
  numerically at every call after a few dozen iterations, and the
  Lagrangian Dual ended in error, while with the barrier no master fails

- `UCBlock/batches/batch-p4r` solves the pHydro instances with
  `BSPar-DPb.txt`, whose `LagrangianDualSolver`, `PrimalProximalHeur` and
  `LagrangianDualRelaxationSolver` have the master problem of the bundle
  solved by GUROBI's barrier (`MPBCfg-barrier.txt`, from the `ComputeConfig`
  of the master now in `MILPCfg-MPB.txt`, which `MPBCfg.txt` includes): with
  the dual simplex the Lagrangian Dual stopped at the 300 seconds of the
  battery on four of the five, and on `pHydro_18` its master failed
  numerically, while with the barrier it converges on all of them in less
  than half of that time; a `BlockSolverConfig` given on the command line is
  still used for every instance

- `UCBlock/batches/batch-ec` solves each instance with the three
  formulations of the network (`InnerBVar-DCN.txt`, `InnerBVar-DCN-CI.txt`
  in CI) and compares them with each other

- `UCBlock/batches-tub/batch-nuclear` compares the formulations of the
  `NuclearUnitBlock`: the T formulation with Perspective Cuts and its tight
  forms of the operating rules (`NUBVar.txt` with
  `NUBCfg-T-PC-{R,M,RM,RC}.txt`, `NUBVar-CI.txt` in CI), which describe the
  same set of schedules

- the batteries of `MultiStageStochasticBlock` and `batch-ec` of
  `TwoStageStochasticBlock` solve each instance with the three formulations
  of the network of its inner Block (`InnerBVar-DCN.txt`, PTDF and
  KIRCHHOFF only in CI), comparing them with each other; the copies are
  read as with one copy, by the lower bound of their Solver

- `batch-pypsa` of `TwoStageStochasticBlock` solves each instance with the
  three formulations of the network of its inner Block
  (`InnerBForm-DCN.txt`, `InnerBForm-DCN-CI.txt` in CI), comparing them
  with each other and with the reference, as `batch-ec` does; the runs on
  the Benders form keep the one formulation of `InnerBCfg.txt`

- `SatellitesBlock_test` and `MultiKnapsackAssignBlock_test` are a call of
  `load_solve_test()` of `common_utils`, which loads the Block out of the
  file, once per variant of `-F`, and cross-checks its Solver with
  `SolveVariants()`; their runs are those they made before

- the testers no longer define their own `RED`/`GREEN` macros, which are
  those of `common_utils.h`, and `UCBlock_test` and `MMCFBlock_test` no
  longer carry the commented-out template of a loop of changes they never
  made, nor the random generator and the macros it would have used

- `MCFBlock/batches/batch` and `batch-dense` share `batches/mcf_battery.sh`,
  the sweep of the changes over the instances being the values of its
  parameters [see `sweep`], each battery naming only its sizes; the runs are
  those they made before

- the batteries of `MMCFBlock_test` share `batches/mmcf_battery.sh`, the
  Canad instances with a list of `BlockSolverConfig` and the Mnetgen ones,
  the runs being those they made before (the commented-out instances of 256
  nodes are gone)

- the six batteries of `MILPSolver/QuadFunction` share
  `batches/qf_battery.sh`, each only naming its family of instances and its
  type, the runs being those they made before

- the batteries of `CapacitatedFacilityLocationBlock` share
  `batches/cfl_battery.sh`, the arguments, the runs of an instance for
  every seed and the ORLib, Yang and TBED instances: each of them only says
  its variants, its changes, its seeds and which instances it runs, the
  runs being those it made before

- the header and END boxes of the configuration files that lacked them or
  had them with another name or the name glued to the dashes, the author
  lines and the lines over 77 columns, the comments being rewrapped and
  nothing else of the files changing

- `TSSB_test` and `MSSB_test` are one main, `stochastic_test.{cpp,h}`, the
  two `test.cpp` only saying which class they read and what they add (the
  Benders form of `-b`, the round trip of the `Solution`); both take `-F`,
  reading the instance once per variant of the `BlockConfig` and comparing
  the copies with `SolveVariants()`, and `-R`

- `MMCFND_test` takes the two formulations of `MMCFNetworkDesignBlock`
  with `-F NDVar.txt` (pairs `BlockConfig` + `BlockSolverConfig`) instead
  of `-m`/`-M`/`-b`/`-B`, its options being parsed by `common_utils`

- `SingleFlowDCRBlock/batches/batch` runs each instance in both
  formulations, the SOCP and the P/C one, with `-F DCRVar.txt`, whose
  variants carry their `BlockSolverConfig` and their `-R`, and compares
  them with each other; `batch-pc` is gone, and `batch-instances` runs the
  two formulations in one run where it runs both

- a variant of `-F` may be the vector of its `BlockConfig`, its
  `BlockSolverConfig` and a `SimpleConfiguration<std::vector<int>>` saying
  which of its `Solver` solve a relaxation, i.e., its own `-R`;
  `attach_variant_Solvers()` of `common_utils` applies the
  `BlockSolverConfig` of a copy and gives `SolveVariants()` the `-R` of
  that copy, each copy taking out of it the `Solver` this build does not
  have (before, a run of several copies took them out of `-R` once per
  copy)

- `SATBlock_test` and `SingleFlowDCRBlock_test` take `-F` [see
  `SolveVariants()`], given which they read the instance once per
  `BlockConfig` of the list; `SATBlock/batches/batch-structure` gives each
  instance both structures in one run (`SATBVar.txt`: the relaxation of
  `BPar-R.txt` and the decomposition of `BPar-D.txt`), each round of
  Modification making the same change to both copies, and compares them
  with each other; `get_BlockConfig_variants()` takes `optional`, for the
  testers that may be given no `BlockConfig` at all

- the tester of `CapacitatedFacilityLocationBlock` takes its configuration
  from the list of `-F`, one per battery (`CFLBVar*.txt`): the pair
  `BlockConfig` + `BlockSolverConfig` of the original `Block`, then one or
  more R3Block, each the vector of the `Configuration` it is made with, its
  `BlockConfig` and its `BlockSolverConfig`, with its own `UpdateSolver`;
  the lower bounds of all their `Solver` are compared, not only those of
  the first one, so that the flow relaxation is solved by every
  `:MCFSolver` its `BlockSolverConfig` lists; its positional arguments are
  options (`-t`, `-s`, `-e`, `-k`, `-n`, `-m`, `-q`, `-T`); the sub-folders
  `cuts`, `MCF`, `LD`, `LDVScuts` and `Ben` with their copies of
  `BPar1.txt`, `BPar2.txt`, `BSPar1.txt`, `BSPar2.txt` and `R3BCfg.txt` are
  gone, the configurations being flat files named after what they configure
  (`CFLBCfg-*.txt`, `CFLBSCfg-*.txt`, `MCFBCfg.txt`, `MCFBSCfg*.txt`,
  `R3BCfg-copy.txt`, `R3BCfg-MCF.txt`), the identical ones merged

- `compare_formulations` is a thin wrapper of `SolveVariants()`: it takes
  `-F` and the variants of `MetaVar.txt`, each a pair `BlockConfig` +
  `BlockSolverConfig`, instead of `-X`/`-Y`; its CMake target links
  `UCBlock` and `MILPSolver` when they are in the build, without which it
  could not read the instances of its batch

- `UCBlock_test --scale` no longer builds the `BlockConfig` of the
  formulations of the unit in code: it reads them from the lists
  `UCBlock/TUBVar.txt` (the seven formulations, new) and
  `UCBlock/TUBVar-PC.txt` (the seven with the Perspective Cuts) with
  `read_BlockConfig_variants()`, and it is run in the directory of the
  suite, which holds them

- `b_config_Block()` of `common_utils` applies a clone of a plain
  `BlockConfig`, as it already did for a meta one: `apply()` moves the
  `Configuration` it holds into the `Block`, so the same `BlockConfig`
  applied twice gave nothing the second time

- the batteries of `UCBlock/batches-tub` that looped over the formulations
  of the unit in bash (`batch`, `batch-acad-all`, `batch-acad-red`,
  `batch-mustrun`, `batch-reserve`, `batch-reserve-red`, `batch-shutdown`)
  run each instance once with `-F` and the list of its formulations
  (`TUBVar-PC.txt`, `TUBVar-PC-3bin-T.txt` on the long horizons,
  `TUBVar-mustrun.txt`, `TUBVar-shutdown.txt`); each run reports the
  `Solver` of every formulation as before and, when they agree, the line
  `formulations ... agree in <n> solves` before its verdict

- the comments of `UCBlock/batches/batch-ac` and of the AC configurations
  say what is solved: a convex relaxation of the AC model, whose McCormick
  inequalities are not separated in a continuous solve, by GUROBI (not
  SCIP); the 24h instances stay skipped, with the measured reason (the
  `:MILPSolver` alone solves one in a few minutes, the Lagrangian chain does
  not converge in 90 minutes and exceeds the sessions of the license)

- `compare` of `ml_bench` prints a line when each side of an instance starts
  and one when it ends, with its time and iterations or why it failed, so
  that a side that does not end is seen while it runs

- the tests that set up the instances of a module are named after the
  target they build (`extract_<prefix>_<fmt>`, `run_<tool>`), set up the
  fixture `<prefix>_<fmt>_extracted` or `<tool>_generated` and share the
  lock `<prefix>_data`; `fetch_bk_data`, `fetch_sat_data` and
  `fetch_canad_data` are now `extract_bk_txt`, `extract_sat_cnf` with
  `extract_sat_wcnf`, and `extract_mmcf_Canad`, whose archive MMCFBlock
  downloads as the modules do

### Removed

- `UCBlock/batches-tub/batch-acad-all`, which made the runs of
  `batches-tub/batch` but those of Frank-Wolfe, so that ctest made them
  twice

### Fixed

- `SVMBlock`: the usage line of `batch-fw` names the `BlockSolverConfig` it
  takes as its second argument, before the log file

- on Windows, the executables that copy their DLLs next to themselves
  are linked one at a time (a job pool of Ninja), since two copies of the
  same DLL into one directory collided (e.g., with the clang++ of MSYS2)

- `cmake/FindCPLEX.cmake` drops the cached paths of CPLEX when one of them
  does not exist any more (e.g., in a build directory configured once outside
  and once inside a container, or after an upgrade), so that all of them are
  searched again; the stale include directory was kept, since `find_path()`
  does not search a cached one again, and the configuration stopped on
  reading the version from a header that is not there

- `MMCFBlock`: `mnetgen` has its own `drand48()` and `srand48()` on any
  Windows, the C library of MinGW-w64 lacking them as that of MSVC does

- `TwoStageStochasticBlock/TUBSCfg-DP.txt` declared no ComputeConfig and
  wrote one all the same, empty, which SMS++ never read: it is gone, and
  the dynamic programming Solver runs with its defaults as it did

- the Frank-Wolfe decomposition with the network simplex of LEMON in
  `batch` and `batch-dense` of MCFBlock runs the reduced lineup, as the one
  with the network simplex of MCFClass does, through the new
  `FatherBSPar-fast-lemon.txt`: `FatherBSPar-lemon.txt` gives the whole
  lineup, whose Away-step and Blended Pairwise variants with an unbounded
  active set did not end in hours on those instances

- the makefiles of the tests and of the tools build also with g++: they
  take the option that stops at the first error and the one of the
  debugging information, which clang++ and g++ spell differently
  (`-ferror-limit=1` and `-glldb` against `-fmax-errors=1` and `-ggdb`),
  from `SMSppSWERR` and `SMSppSWDBG` of `lib/makefile-OS` of SMS++

- the makefiles that include the one of LagrangianDualSolver include also
  the one of BranchAndXSolver, whose branching rules LagrangianDualSolver
  uses, and so build again

- `BinaryKnapsackBlock/makefile` links CPLEX only through MILPSolver, which
  adds it when it is there, and so builds without it

- `MMCFBlock/MMCFClass` compiles MMCFCplex only if CPLEX is there
  (`CPLEX_PRESENT` of `extlib`), and
  `MMCFBlock/makefile` then leaves out `MMCF_test`, whose reference solver
  is MMCFCplex, as CMake does

- `MILPSolver/QuadFunction/MOSEKCfg-I.txt` asks MOSEK for the outer
  approximation of the conic relaxations: with the nonlinear ones and the
  few threads of a CI runner, MOSEK 11.0 declared optimal -33.7755 on
  QPLib_10056, whose optimum is -33.8568, and `batchCL_I` failed

- the SingleFlowDCRBlock tester checks the Solution of a Solver against
  the problem only if the formulation of its copy does not declare it a
  relaxation: with -F it read the -R of the command line, which is empty,
  so the point of the P/C relaxation of `DCRForm.txt` was found to violate
  the delay, and `batches/batch-instances` stopped at its first instance;
  each check now also names the formulation of the Solver

- the here-and-now `AbstractPath` of the network design `Variable` of the
  two `s_5` instances of `TwoStageStochasticBlock/data-scenred` give the
  position of each design line, not its line index: past the 11 lines out of
  design they pointed to the wrong `Variable`, and the last 11 past the end
  of the group, on which `TSSB_reduction_test` crashed

- `batches-scenred/batch` of `TwoStageStochasticBlock` fails when the
  tester fails on some instance, rather than always passing

- the Benders form `benders_form.cpp` builds for `TSSB_test` and the check
  of `TSSB_reduction_test` for here-and-now `Variable` shared by the
  scenarios take the elements of a here-and-now `AbstractPath` selecting an
  explicit, non-contiguous subset of a group, rather than the ones following
  the first element

- the `BundleSolver` of `BSPar-Inv.txt` of `TwoStageStochasticBlock` asks
  1e-6 of relative accuracy, the tolerance within which `TSSB_BDS_test`
  compares the ad hoc Benders form with the extensive optimum, not 1e-4,
  where it could stop on the bound of the box of the variables above that
  tolerance

- the `BundleSolver` of `BSPar.txt` of `InvestmentBlock` asks 1e-5 of
  relative accuracy, not 1e-4: `IB_test` reads its value as the optimum
  and compares it with the reference within 1e-5, and the `BundleSolver`,
  which now stops on the bound of the box of the variables, stops where
  1e-4 asks, 1.7e-5 above the reference on `smspp_2n_2c_1g_1lext.nc` of
  `batch-pypsa`

- the Solver that an option names by its position, i.e., the heuristic that
  -w of the stochastic testers reads by its upper bound, follows the Solver
  that the build does not have as -E and -R do [see `name_Solver()`]: it
  moves down past one before it, rather than landing on another Solver, and
  if it is itself not there the warning says so and the run goes on as
  without the option; and a `BlockSolverConfig` that adds its Solver to
  those already registered to the Block (as the reference one of
  `fw_test`) takes out of -E and -R the entries of its Solver after them,
  not of the first ones. `BSPar-2S-IP-missing.txt` names the missing
  Solver before the `PrimalProximalHeur`, and `batch-pypsa` of
  `TwoStageStochasticBlock` runs it also with -w

- with -F and a `BlockSolverConfig` naming a Solver that the build does not
  have, the entry of that Solver in -E was taken out once per copy of the
  Block rather than once, so that the tolerances of the Solver after it
  landed on others (a single entry left applied to all of them): each copy
  now filters -E anew out of what was given [see
  `attach_formulation_Solvers()`]; the Solver of the sub-Block of a meta
  `BlockSolverConfig` that are not in the build no longer take out entries
  of -E and -R, which are positional on the Solver of the root alone, and
  the warning names the `BlockSolverConfig` rather than the formulations.
  `TwoStageStochasticBlock/batches/batch-pypsa` checks it on the thermal
  instance (`BSPar-2S-IP-missing.txt`, with a Solver that no build has)

- the meta `BlockSolverConfig` of the `LagBFunction` of `UCBlock` give the
  `NuclearUnitBlock` its own entry, which fell on `*` since the match is on
  the exact `classname()`: `NUBSCfg-DP.txt` (`NuclearUnitExtDPSolver`) in
  `InnerBSCfg-DP.txt`, as `ThermalUnitBlock` has its dynamic programming,
  and `TUBSCfg-CLP.txt` / `TUBSCfg-QCP.txt` in `InnerBSCfg.txt` /
  `InnerBSCfg-AC.txt`, as `ThermalUnitBlock`

- `MMCFBlock_test` passes only if every round of the online training of
  its Solver passes, not only the last one

- `SMS++/PolyhedralFunctionBlock/batch` exits with 1 on any failure: the
  number of failures, which it returned, is 0 again from 256

- the batteries say at their end which runs they skipped, i.e., exited with
  77 since the build has none of their Solver [see `report_skipped` of
  `batch_common.sh`], as the comment there said they did

- `CapacitatedFacilityLocationBlock/CFLBSCfg-ldvscuts.txt` gives its
  `GRBMILPSolver` the parameters of GUROBI (it gave those of CPLEX, which
  stopped every run of `batch-ldvscuts`), the root node being solved with
  its cut loop (`NodeLimit 1`); the battery stays off ctest, the gap
  between the two bounds being larger than with CPLEX

- `compare_formulations/BSCfg1.txt` and `BSCfg2.txt` attach a
  `GRBMILPSolver` rather than a `HiGHSMILPSolver`, which cannot separate the
  user cuts that `intCutSepPar 7` asks for, so that the batch failed on
  every instance

- `UCBlock/batches/batch-p4r` holds the solution the `LagrangianDualSolver`
  reconstructs on `L_H_C_35` to the violation its convergence gives (`-V
  0.5`, the largest entry of the residual being 0.157 MW on node injection
  rows of right-hand side 0, under the `dblNZEps` test the bundle stops by),
  where the default 0.1 made the battery fail on a correct reconstruction

## [0.7.0] - 2026-10-09

### Added

- the tester of `LagBFunction` takes as its last argument, `detach`, whether
  the Solver of NDOBlock are unregistered and registered again before each
  `compute()`, which was the compile-time macro `DETACH_NDO`; `batch` and
  `batch-easy` have rows with it, with all the changes between two calls

- the suite `MultiKnapsackAssignBlock`, which cross-checks on the instances
  of the module a `:MILPSolver` on the whole tree and the Lagrangian
  decomposition into `BinaryKnapsackBlock` solved by the
  `CoreDPBinaryKnapsackSolver`, the latter declared a relaxation

- the tester of `LagBFunction` can write the transportation components with a
  size Variable tau, their balances and capacities scaled by it, so that the
  master problem scales them by its lambda and the easy components can be used
  with the level and doubly stabilized master problems: the argument `size` of
  the tester, the one before `detach`, is 0 for none, in which case the master
  scales a copy of the inner Block if bit 5 of `intDoEasy` asks for it, 1 for a
  Variable of the inner Block (`Block::set_owned_size_variable()`), which the
  master ties to lambda, and 2 for lambda itself, given to the inner Block, a
  `SizedTransportBlock`, by `Block::set_size_variable()`; bits 4 and 5 of
  `intDoEasy` are taken from the configuration file, so that the file says
  whether the master uses the size Variable and the copies
  `batches/batch-easy`, with the path of `batch_common.sh` corrected, is a
  ctest test, and its `sized` rows (in the default profile) run the three ways
  of scaling with the proximal, level and doubly stabilized masters
  (`NDOPar-Mirror.txt`, `NDOPar-Lvl.txt`, `NDOPar-DS.txt`, all with `intDoEasy`
  33) and with the doubly stabilized one that leaves the easy components
  unscaled (`NDOPar-DS-NoSize.txt`, `intDoEasy` 17), also with bit 12 (4096) of
  the tester, by which the inner Block of an easy `LagBFunction` issues an
  NBModification, which a copy in the master cannot follow and which puts the
  inner Block back in its place

- the testers of `PolyhedralFunction` and `LagBFunction` check every Solver
  the BlockSolverConfig of NDOBlock attaches against the LP, one column each
  in the per-instance line; the `ComputeConfig` of their `BundleSolver` is
  the fragment `BSCfg.txt`. `PolyhedralFunction/NDOPar.txt` attaches three
  `BundleSolver`, with the proximal stabilization and with the trust region
  in the dual and in the primal master problem; `LagBFunction/NDOPar.txt`
  attaches two, with the proximal stabilization and with the trust region,
  both taking the easy components in their master problem

- UCBlock/batch-pypsa runs the edge cases of the network of the UCBlock
  data from 2026-10-03 with the PTDF, CYCLE and KIRCHHOFF formulations
  against the optimum of PyPSA: parallel DC lines in the same and in
  opposite directions, a triangle with a parallel side, DC components joined
  by a link and nodes reached only by links with losses; until then the
  instances of the battery had no susceptance, so that the three
  formulations wrote the same transport model

- `MMCFBlock/BSPar-ML-K-train.txt`, the configuration of the training of
  `MMCFBlock_ML_bench`: `BSPar-ML-K.txt` with the online training of the
  network on, both taking their `ComputeConfig` from `LDCfg-ML-K.txt`;
  `train` stops with an error when the configuration has
  `intMLTrainOnline` at 0, since the run would otherwise write weights
  that learned nothing

- bit 11 (2048) of the `LagBFunction` tester adds at runtime a dual pair to
  a single `LagBFunction` on an x that it does not have, as one does when
  dualizing a constraint born during the search, mirroring it on the LP
  side; the x is a new coordinate of the master when no other component
  has it, and one the master already has otherwise. `batches/batch` runs it
  with the dense and the sparse setup (3583 and 4095), with and without
  the linear objective and the PolyhedralFunction (`nf` = -2, -11, 0), and
  with hard and easy components

- the testers of `PolyhedralFunction` and `PolyhedralFunctionBlock` remove
  dynamic Variable as well as adding them (`DYNAMIC_VAR_REMOVALS` is 1): in
  the dual representation the coupling rows of the removed coordinates go
  first, then the columns of the LP side, which the UpdateSolver mirrors on
  the NDO side, and the Variables of both Blocks; the removal of the
  `PolyhedralFunction` tester uses the positions that follow the static
  Variable, and its ranged removal from the rows of the LP issues the
  Modification it skipped

- the `IntegralityBarrierSolver` of FrankWolfeSolver in the cross-check of
  `SATBlock` (`BSPar.txt`), a heuristic on the MILP formulation whose oracle
  is the `BlockSolverConfig` `IBLPBSCfg.txt`, a `:MILPSolver` on the linear
  relaxation (`LPCfg.txt`) applied to the copy of the formulation
  (`strLMOBSCfg` of `IBCfg.txt`), its Frank-Wolfe method looking at the
  rounding of the iterate every iteration (`intEverykIt` 1 of `FWIBCfg.txt`)

- `MMCFBlock/MMCFND_test` with `batches/batch-nd`: the network design problem
  of `MMCFNetworkDesignBlock`, solved monolithic by the MILP Solver and in
  Benders form, the two optimal values compared on the p33 instances with 3
  and 5 commodities

- the tester of `SATBlock` applies the BlockConfig of `-B`, e.g., giving
  the `SATBlock` a structure out of the groups of its variables, and does
  not check the solution of the Solver declared with `-R`; `batch-structure`
  gives the instances of `smspp_satgen` both structures (`BPar-R.txt`,
  `BPar-D.txt`) and cross-checks the Solver of `BSPar-LD.txt`, i.e., those of
  `BSPar.txt` and the `LagrangianDualSolver` of the rows of the father,
  whose bound has to be below their optimum, also after 3 rounds of
  Modification that keep the structure

- the suite of `SatellitesBlock`: its tester loads an instance of the
  Satellite Constellation Design Problem into the `Block` given with `-b`
  (`ConstellationBlock`, `DiscreteConstellationBlock` or `MultiTargetBlock`)
  and cross-checks, with `SolveAll()`, a `:MILPSolver` on the whole tree with
  the `LagrangianDualSolver`, whose sub-Block get their Solver by classname
  from a meta-`BlockSolverConfig` (`DiscreteSatelliteSolver` or a
  `:MILPSolver`); `batch` runs it on the instances of the module, against
  their optimum, the Lagrangian dual being declared a relaxation, and
  stopped after 50 iterations on `MultiTargetBlock` (`BSPar-target.txt`)

- the suite of `SATBlock`: its tester reads a `SATBlock` out of a CNF, WCNF
  or netCDF file and cross-checks, with `SolveAll()`, the Solver of its
  physical representation (OLL, with CaDiCaL and with MiniSat) with those of
  its abstract one, i.e., the `:MILPSolver` on its MILP formulation,
  checking also on the clauses the solution each of them writes;
  `batch-mse` runs it on the instances of the MaxSAT Evaluation 2024 the
  module distributes, against their optimum, and `batch-groups` on
  instances made of groups of clauses written by `smspp_satgen`

- the tester of `SATBlock` changes the instance with `-n` rounds of
  Modification drawn with the seed of `-e` (the costs of a fifth of the
  variables moved by a step, as a Lagrangian term does, the weights of a
  range of clauses, or clauses added), repeating the cross-check after each
  with the Solver still registered, so that their reoptimization is tested;
  `batch-groups` makes 5 rounds per instance

- the suite of `SATBlock` cross-checks a `BranchAndXSolver` too, which
  enumerates on the `SATSolver` with CaDiCaL, OLL stopping after 20 calls of
  the SAT solver in each node (`BXCfg.txt`, `BXBSCfg.txt`, `OLLCfg-node.txt`)

- `InvestmentBlock/batches/batch-pypsa` runs the modular network with one
  scenario again with the inner UCBlock solved by the recursive Lagrangian
  dual over its units (`InnerBCfg-LD.txt`), against the reference of PyPSA

- the nested forms in the batteries:
  `TwoStageStochasticBlock/batches/batch-pypsa` runs the Benders form of
  the thermal instance with BendersDecompositionSolver whose subproblems
  are solved by the recursive Lagrangian dual (`BSPar-BDS-2S-LD.txt`, a
  relaxation), `batch-pypsa-modular` the same BDS with a bundle master
  (`BSPar-BDS-2S-CVX-LD.txt`, `BDSCfg-CVX-LD.txt`), and
  `InvestmentBlock/batches/batch-stochastic` runs the modular networks
  again with the inner Block of the InvestmentFunction solved by the
  recursive Lagrangian dual (`InnerBCfg-LD.txt`, `IBOCfg-LD.txt`,
  `IFCfg-LD.txt`, `BSCfg-LD.txt`)

- `TSSB_scenred_test` in the `TwoStageStochasticBlock` suite, the generic
  tester of the scenario reduction of a `TwoStageStochasticBlock` read from
  a file, which was the instance mode of the test of ScenarioReductionSolver
  and linked from there the Blocks and the `:MILPSolver` that module does
  not depend on; the `batches-scenred` batteries of `UCBlock` and
  `CapacitatedFacilityLocationBlock` run it, and are labelled with
  `ScenarioReductionSolver`, `StochasticBlock` and `TwoStageStochasticBlock`
  as well

- the tester of `UCBlock` takes `-V`, how much the point a relaxation
  reconstructs may violate the rows it has dualised, the default being the
  1e-1 that was written in the test

- the same networks of pypsa2smspp in every form a module reads, each in
  the batch of its module: one scenario of the modular family with the
  design in the units in `UCBlock/batches/batch-pypsa` and under an
  InvestmentBlock in `InvestmentBlock/batches/batch-pypsa`, the modular
  family as an MSSB in `MultiStageStochasticBlock/batches/batch-pypsa`,
  next to the TSSB of `batch-pypsa-modular`, and the thermal family, whose
  scenarios are unit commitments, in `TwoStageStochasticBlock/batches/
  batch-pypsa` with `BSPar-2S-LD-IP.txt`, i.e., a `:MILPSolver` on the
  integer problem, the `PrimalProximalHeur` and the recursive Lagrangian
  dual; on the modular family with a continuous design `batch-pypsa-modular`
  also runs BDS whose subproblems are solved by the recursive dual
  (`BSPar-BDS-2S-LD.txt`) and the recursive dual itself
  (`BSPar-2S-LDrec-IP.txt`)

- `TSSB_test -R`, which declares the Solver that solve a relaxation and
  makes the tester cross-check the intervals of the bounds of all the
  Solver, as the other testers do, instead of requiring two values to be
  equal: a Lagrangian dual of a unit commitment is below the optimum by
  the duality gap

- `SingleFlowDCRBlock/batches/batch-instances`, the two formulations of
  the DCR problem on the instances of the module, i.e., on 10 flows of each
  of 307 real and random networks, which the build of `SingleFlowDCRBlock`
  downloads and a ctest fixture extracts before the batteries that read
  them: the P/C one on all of them, the SOCP one on the 2969 that Gurobi
  solves with each of the numerical focus settings 0, 2 and 3, the other
  101 being listed in `socp-unstable.txt`; `batch-instances-cplex` solves
  the SOCP formulation of those 101 with CPLEX, where CPLEX is available

- `MultiFlowDCRBlock_test` and `SingleFlowDCRBlock/batches-multiflow/batch`,
  which compare on the instances with the first 2 to 5 flows of each network
  a `:MILPSolver` on the formulation holding all the flows with the
  `LagrangianDualSolver` that relaxes the mutual capacities, its flows solved
  by the `SingleFlowDCRBendersSolver` or by a `:MILPSolver`: they take the
  place of the testers of the multi-flow and single-flow DCR problems that
  lived on the branches `DCRFlow` and `feature/dcr-benders`

- `UCBlock_test --pollutant` scales a unit with a `LagrangianDualSolver`
  attached, whose `LagBFunction` hold only the dual pairs of the rows their
  sub-Block is in, and checks that the rows of that unit follow the scale and
  that the Lagrangian dual is the optimum of the scaled instance, as it is when
  the unit is scaled before the Solver is attached; the test is run next to the
  configurations of the batches, whose `LDCfg.txt` it reads with a tighter
  threshold on the residual

- `TwoStageStochasticBlock/batches/batch-mmcf`: a stochastic multicommodity
  network design problem, i.e., a `TwoStageStochasticBlock` whose scenarios
  are `MMCFBlock` with one knapsack per arc, written by `mmcf_tssb_gen` out
  of the Canad instances, is solved by the MILP, by the Lagrangian dual over
  the scenarios, by the nested and by the recursive one (one run each, since
  duals that do not copy their components cannot share them) and, on its
  Benders form, by `BendersDecompositionSolver` with the scenarios as LPs
  and with the scenarios solved by the recursive Lagrangian dual
  (`BSPar-MMCF-BDSLD.txt`, a run of its own since a
  `BendersDecompositionSolver` reformulates its Block), all cross-checked
  against the MILP; the instances have complete recourse (`mmcf_tssb_gen
  -r`), which the Lagrangian subproblems need, and the knapsacks are solved
  by dynamic programming (`BKBSCfg-DP.txt`, in `InnerBSCfg.txt`)

- a configuration that names a `Solver` this build does not have no longer
  makes a run fail: the testers take those names out of the `BlockSolverConfig`
  before applying it [see `Solver::has_Solver()`] and warn, in the yellow of
  the other warnings and one line per name, that the run solves without it, so
  that the log of a run says what it has actually solved with and a
  configuration can name every `Solver` that makes sense on its instances,
  whatever each machine has; a run left with no `Solver` at all, and a run
  whose one `Solver` was the missing one, has nothing to do rather than
  something to fail, so it exits with the 77 that `ctest` and the batteries
  read as "skipped" (`SKIP_RETURN_CODE`), and a run left with one `Solver` out
  of several warns that there is nothing to cross-check it against. `BSPar.txt`
  and `BSPar-large.txt` of the `MCFBlock` suite and the two configurations of
  the flow relaxation of the capacitated facility location therefore name
  `MCFSolver<MCFCplex>` as well, the network solver of CPLEX, which joins the
  comparison wherever CPLEX is there and is left out, with a line saying so,
  wherever it is not

- the tester of `BendersBFunction` checks the global pool when a dynamic row of
  the sub-Block is removed: a row that is slack at the optimum, hence with a
  zero multiplier, leaves the entry of the pool where it is and the
  linearization it gives is the one it gave before, while a row that is active
  takes the entry away, what is left of its dual solution no longer satisfying
  the dual constraints

- the tester of `MCFBlock` checks what a direction of a `MCFBlock` is: on an
  instance with a negative cost cycle of infinite capacity the `Solution` a
  `:MCFSolver` gives has to say that it holds a direction, which the
  `MCFBlock` takes for one and not for a solution, while a `:MCFSolver` that
  gives no such certificate throws and is skipped

- a batch of `LagBFunction` over the easy components, which nothing was
  exercising

- a batch can set an algorithmic parameter in a `ComputeConfig` and time each
  run, so that a sweep over the values of one parameter is a batch and not a
  script written for the occasion; the two `batch-aggr` take the values of
  `intCmpAggrRule` that way

- `batch-k` of the multicommodity suite, the knapsack formulation asked for
  as a structure, and `MMCFBlock_test` links the ML variant of the
  BundleSolver, which `batchML` attaches

- a driver that runs the batteries backing the validation claim of the
  dynamic programming Solver of the thermal units, and the batteries require
  again the fixture that extracts the instances they read

- the batteries of `UCBlock` run the instances once per value of the rule
  that forms the groups of the parallel inner loop, and cross-check the
  academic and plan4res families over the exact Lagrangian chain; in the AC
  family the Lagrangian dual is declared a relaxation, its point being a
  convex combination, and the QCP sub-problems give the duals that chain
  needs

- the SVM suite cross-checks LIBLINEAR on the formulations that LIBSVM
  cannot express, exercises the exact path and the shrinking, which nothing
  was running, and compares the Lagrangian dual with a `SMOSolver` on each
  chunk

- `batch-ec` runs the Benders form of the energy community instances, the
  form the tester assembles giving the master a cost for every design
  Variable and keeping integer, in the master, a design that counts modules;
  the convex regime of the Benders Solver has its own cross-check
  configuration

- a batch for an `InvestmentBlock` wrapping a whole stochastic Block, two-
  stage or multi-stage, whose instances follow the trees they are built over;
  the inner Solver is asked for homogeneous dual directions, which the HiGHS
  variant cannot give, and the configuration says so where it happens

- the batteries of `BinaryKnapsackBlock` cover what `BranchAndXSolver` does:
  the lazy bounding protocol in every serial exploration strategy, the
  reoptimization with one Solver per strategy, the negative weights and the
  regime of a small instance re-solved many times, over the hard instances of
  Jooken as well, and the benchmarks of the coverage declare the greedy
  relaxation each of their configurations attaches

- the Frank-Wolfe decomposition is posed on the `BinaryKnapsackBlock` of that
  suite as well, in `batch-pisinger`, with the dynamic programme of each
  knapsack as the Linear Minimization Oracle: since no compact formulation
  describes the convex hull of a knapsack, what the decomposition computes is
  a lower bound on the monolithic optimum and not the same number, so the
  battery declares the variants relaxations (`-R`) and holds them to nothing
  (`-E`), so what is checked is that they agree with one another and that none
  of them passes the bound. The instances are the netCDF ones the `bk2nc4` of
  the module writes out of the curated archive the rest of that battery reads

- `UCBlock_test --scale`, which checks the scale factor of a unit, i.e., the
  number of copies of it that a `UCBlock` holds, on two instances the tester
  writes itself, one carrying a thermal unit and one a nuclear one, each of
  them with a cost of every kind its Objective can hold, the two reserves and
  the reactive power: the model of a unit scaled once the abstract
  representation is built has to be the one of a unit scaled before it, which
  is compared coefficient by coefficient over the Objective of every unit and
  the rows of the `UCBlock` that use their Variable, and through the optimum;
  the data of the unit, being those of one copy, must not move although the
  Solver attached to it hears of the scaling; and the three dynamic
  programming Solvers have to answer for all the copies, i.e., to give the
  value of the Objective, also once a price has been written into it the way
  a dualizing Solver writes its multipliers. The thermal unit is taken in
  each of the seven formulations, with and without the perspective cuts. The
  comparison of the models asks for no Solver at all, so that it runs in a
  build that has none; the optimum and the dynamic programming Solvers are
  checked where a `:MILPSolver` is in the build

- the batch `batch-nuclear` of the `ThermalUnitBlock_Solver` suite, which
  compares the `NuclearUnitExtDPSolver` with a `:MILPSolver` on the
  operating rules of nuclear units, in eight families of rules, four
  regimes of the costs (energy only, rewarded reserves, priced reactive
  power, rounds of changes of the costs) and two formulations of the rules,
  the default one and the tight one; a further environment variable,
  `TUDPS_FIXMOD`, fixes one modulation variable out of the given number, so
  that the two Solver are compared on a unit whose rules are partly decided;
  two further BlockSolverConfig serve the study of the solve times,
  `BSCfg-nuc-lim.txt`, which holds the MILP solver to a time limit, and
  `BSCfg-nuc-dponly.txt`, which attaches the dynamic programming Solver
  alone, so that the optimal schedule can be looked at without paying for
  the MILP solve

- the PyPSA instances with the pollutant budget constraints of `UCBlock`
  in `pypsa-data/pollutants/`, run by `UCBlock/batches/batch-pypsa`:
  a PyPSA network with a CO2 limit twice and half the emissions of the
  unconstrained dispatch, a CO2 and a NOx limit, a CO2 floor, a CO2 equality,
  an operational limit on a carrier, and CO2 limits where a store and a hydro
  storage unit contribute through their final level, translated by
  pypsa2smspp and held to the PyPSA objective

- `UCBlock_test --pollutant` (the ctest `UCBlock_test/pollutant`), which
  checks the pollutant budget constraints of `UCBlock` on small instances it
  writes itself, whose optima are known: several zones per pollutant and a
  node in none, rates depending on time, lower bounds and equalities, the
  level of a battery, the scale of a unit, the setters of the budget and of
  its lower bound, the duals through a `UCBlockSolution`, the netCDF round
  trip and the data `UCBlock::deserialize()` must refuse

- the `MILPSolver` suite (the ctest `MILPSolver_test/groups`), which solves
  the same program with every `:MILPSolver` in the build, its `Variable` and
  `Constraint` grouped in every shape a `Block` allows

- the `AbstractBlock_mirror` suite, which checks the copy of the abstract
  representation of a Block that `AbstractBlock::mirror()` builds: that it is
  the same problem as the original, whichever `:MILPSolver` solves the two,
  that solution information moves back to the original, and that the copy
  follows the original when this changes

- the exact Lagrangian chain for UCBlock: BSPar-DP.txt attaches the three
  Solver over sub-Block solved to optimality by the dynamic programming
  Solver (TUBSCfg-DP.txt, InnerBSCfg-DP.txt, LDCfg-DP.txt, PPHCfg-DP.txt)
  and a :MILPSolver that solves the MIP rather than its continuous
  relaxation, stopping on a time limit so that what it gives is a valid
  pair of bounds rather than a claimed optimum (MILPCfg-MIP.txt). With the relaxation in the sub-Block the
  penalty of the PrimalProximalHeur acts on variables that are not binary
  there, and its first penalized call does not converge: on T-Ramp
  10_0_1_w the heuristic goes from 86 to 13 seconds, its bound becomes the
  Lagrangian one rather than the value of the continuous relaxation, and
  every inner call ends on "optimal". No batch uses it yet: the
  LagrangianDualSolver is a relaxation with a duality gap there, so it has
  to be declared with -E ,inf

- the cross-check of common_utils: every Solver enters it as its
  [get_lb(), get_ub()] interval, valid by the base Solver contract, and
  is measured against the best bounds the whole set of them provides,
  since the optimum is not known. Correctness, i.e. not contradicting
  those bounds, is owed by every Solver; the quality it declares is owed
  only by the one that returns kOK, i.e. that says it delivered what it
  was asked, while kLowPrecision promises nothing. No Solver type or
  name is ever inspected

- the tolerance each Solver is held to, which is by default the
  dblRelAcc its ComputeConfig asks of it, and never less than the
  tolerance the cross-check is called with, below which the comparison
  would only measure its own numerical noise

- the -E option, overriding that tolerance per Solver (positionally with
  respect to the BlockSolverConfig, the empty field leaving the Solver
  to its dblRelAcc), for the Solver that does not say with kLowPrecision
  when it did not deliver the accuracy it was asked for, and whose
  dblRelAcc therefore says nothing about what it returns

### Changed

- the tester of `LagBFunction` no longer writes `intDoEasy` of the
  `BundleSolver` it attaches: whether they treat the `LagBFunction` as easy
  components and which of their dual values they keep is in the
  BlockSolverConfig `ndopar`, `NDOPar.txt` by default and `NDOPar-Hard.txt`
  with positive #nt, and the rows of `batch` and `batch-easy` name the one
  their changes want, out of `NDOPar-Hard.txt`, `NDOPar-Dual.txt` (all the
  dual values) and `NDOPar-RC.txt` (the reduced costs), differential
  overrides of `BSCfg.txt` as the `-Dual.txt` version of `NDOPar-Mirror.txt`,
  `NDOPar-Lvl.txt`, `NDOPar-DS.txt` and `NDOPar-DS-NoSize.txt` are

- the inner Solver of the `PrimalProximalHeur` and of the
  `LagrangianDualRelaxationSolver` takes its iterations and its accuracy
  from its own ComputeConfig, given with `str_LDSlv_ISCfg`:
  `ISCfg-PPH.txt` in `UCBlock`, `TwoStageStochasticBlock` and
  `SMS++/AbstractBlock`, and `ISCfg-LDRS.txt` in `UCBlock`, in place of
  `intInnerMaxIter` and `dblInnerRelAcc`; `intMaxThread`, which the two
  Solver now keep for the threads of their primal recovery, is 0 in their
  configurations, as `intRecoveryThreads` was 1, and `UCBlock/PPHCfg-DP.txt`
  is `PPHCfg.txt` with only what differs

- `UCBlock/batches/batch-acad-s` cross-checks a `BranchAndXSolver` too, whose
  nodes are solved by the `LagrangianDualRelaxationSolver` over the same
  sub-Blocks that the dynamic programming solves exactly, as a fourth Solver
  of `BSPar-DP-BX.txt` stopped on time, branching on the commitment variables
  only (`vstrBranchGroups`); in CI it runs on the units of size 10 only, the
  other ones being solved with `BSPar-DP.txt`, as each instance takes 2 to 8
  minutes and a test is given an hour on the runner of the nightly pipeline.
  `batch-bx-ld` and `BSPar-BX-LD.txt`, which ran it alone on four instances,
  are gone, and the configurations of the Lagrangian Dual and of the
  Branch-and-Bound are fragments (`LDCfg-DPe.txt`, `LDRSCfg-DP.txt`,
  `BXLDCfg.txt`, `BXLDCfg-DP.txt`)

- `UCBlock/batches/batch-acad-s` cross-checks a second `BranchAndXSolver`,
  whose nodes are solved by the `LagrangianDualRelaxationSolverML` with the
  branching rule learned online after 2 nodes of strong branching
  (`LDRSCfg-DP-ML.txt`, `InnerBSCfg-BX-LD-DP-ML.txt`, `BXLDCfg-DP-ML.txt`),
  in CI too on the units of size 10; a build without Torch leaves it out of
  the run, and `UCBlock_test` links `LagrangianDualSolverML` when there is

- in CI `MultiFlowDCRBlock` `batches-multiflow/batch` runs one instance in
  10, and `SingleFlowDCRBlock` `batch-instances` the P/C formulation on one
  instance in 10 and not the SOCP one, on which Gurobi stops on numerical
  difficulties on the runner of the nightly pipeline, a different instance
  at each run, while it solves them on the machines of ours

- the meta BlockConfig and BlockSolverConfig of the tests accept the `"*"`
  entry for the classnames they do not name, as those of tools do, and the
  sub-Block of a Block are looked up after it has been configured

- in CI, `MCFBlock/batches/batch` and `batch-dense` leave out the
  Frank-Wolfe decomposition, a single run of which takes the best part of an
  hour there (`batch-small` runs it on the small instances),
  `LagBFunction/batches/batch` runs 3 seeds of the 20, and
  `UCBlock/batches-tub/batch-reserve` one instance in 10 of each family, so
  that each fits in the time limit of a test of the nightly pipeline

- the report of `SolveAll()` starts on a line of its own, below whatever the
  test printed before it, and pads the values to the widest of them, the
  reference included, so that the values and the times of the Solver are
  in columns whatever the length of their names and of their intervals

- `LDCfg-easy.txt` and `BSPar-DP.txt` of `UCBlock` name the hard components
  with `vstrNoEasy` of the inner `BundleSolver`, which replaces
  `vstr_LDSl_NoEasy` of `LagrangianDualSolver`: which components are easy is
  a concept of `BundleSolver`, and the classes listed are the same

- `BDSCfg-LD.txt` recovers a feasible solution at the design of the master
  (`strRecoveryBSC BSCfg1-IP.txt`), and the thermal run of
  `TwoStageStochasticBlock/batches/batch-pypsa` checks the interval of
  BendersDecompositionSolver, its bound below and that solution above,
  against the reference instead of its bound alone

- `BDSMCfg-INV.txt` declares the residual zero at 1e-6 instead of 1e-8:
  with the subproblems solved by a Lagrangian dual, whose linearizations are
  accurate to its own `dblRelAcc`, the bundle of the master reached the
  optimum without ever certifying its lower bound, and
  BendersDecompositionSolver reported `-inf`

- the testers are named after the component they test:
  `AbstractBlock_Box_test` is `LagrangianDualSolver_Box_test`, since what it
  exercises is the `LagrangianDualSolver` (and the `PrimalProximalHeur` of
  the same module) on a box-structured `AbstractBlock` whose `LagBFunction`
  are solved by `BoxSolver`, and its battery is
  `LagrangianDualSolver_Box_test/batches/batch-box`;
  `BendersBFunction_test2` is `BendersBFunction_linearization_test`, whose
  source is `test_linearization.cpp`, since it checks the linearizations the
  `BendersBFunction` produces on small linear programs whose value is known

- `PolyhedralFunctionBlock_prune_test` tests only
  `PolyhedralFunctionBlock::remove_redundant_rows()`, which has to remove
  both the dominated and the inactive row, while the geometric pruning of
  `PolyhedralFunction::remove_parallel_rows()` is tested by
  `PolyhedralFunction_prune_test`, on a convex function with the dominated
  row after and before the dominating one and on a concave function, and
  needs nothing but the core library

- `GenerateRand()`, the random subset of `k` distinct indices out of
  `0 ... m - 1` that eight testers copied (and the tester of `MMCFBlock`
  kept commented out), is written once in `common_utils` and takes the
  generator as argument, the order of the subset being optional as it was
  in the testers of `MCFBlock` and of `CapacitatedFacilityLocationBlock`:
  the draws from the generator are the same as before, so every battery
  generates the same instances

- the `TwoStageStochasticBlock` suite is configured before those of
  `CapacitatedFacilityLocationBlock` and `UCBlock`, whose batteries of the
  scenario reduction run its `TSSB_scenred_test`

- `BendersBFunction_test` runs in the suite, on the 34 small instances of the
  capacitated warehouse location problem (cap41 to cap134), the large ones
  being left to a run by hand: it takes the instances as files as well as a
  directory, prints one line per instance and exits with 1 when an instance
  is KO, while it used to print KO and exit with 0; its directory has the
  `SMS++` label, which `ctest -L "SMS\+\+"` selects (the label is read as a
  regex, where the `+` are operators)

- the `ComputeConfig` of the `:MILPSolver` of the `SingleFlowDCRBlock` suite
  is written once, in `MILPCfg.txt`, which `BSPar.txt`, `BSPar-pc.txt` and
  the configurations of the multi-flow problem include, Gurobi through
  `GRBCfg.txt`, which adds a numerical focus of 2: without it the barrier
  stops short of the optimum of the SOCP formulation on some instances of
  the module, with a "Numeric error" or with a value a little below it

- the configurations of the Benders tester of `SVMBlock` are named as the
  others are, `BSPar-BDS-<variant>.txt` (e.g., `BSPar-BDS-SMO.txt`,
  `BSPar-BDS-LSVM.txt`) and `BSPar-LSVM-only.txt`; the three variants of
  `SMOCfg.txt` are overrides of it, and the `BSPar-SMO*.txt` have the header
  of every other configuration

- the tester of `UCBlock` builds no configuration in code: it reads `-B` and
  `-S` and applies them. The `LagrangianDualSolver` of `BSPar.txt` and
  `BSPar-DP.txt` comes from `LDCfg-easy.txt`, which lists the hard
  components by class (`vstrNoEasy` of the inner `BundleSolver`), the
  parallel variants of `batch-ec-par` are `BSPar-par.txt` and
  `BSPar-par-aggr.txt` rather than a config rewritten by the batch, and the
  network formulations of `batch-pypsa` are `InnerBCfg-PTDF.txt` and
  `InnerBCfg-CYCLE.txt`

- the formulation of the unit of `TUDPS_test` is the BlockConfig given with
  `-B`, one file per formulation (`TUBCfg-<form>.txt`, `-PC` with the
  Perspective Cuts), which the batteries of `batches-tub` loop over; the
  tester reads it back, as the changes it makes depend on it.
  `TUBCfg-DP.txt` (DP with the cuts) is now `TUBCfg-DP-PC.txt`

- the budget of rounds of the two capped runs of `CFL_BDS_test` is
  `int_BDSlv_MaxRounds` in `BDSCfg-MILP.txt`, of which `BDSCfg-Pareto.txt`
  is the override with the Pareto-optimal cuts; `BSPar-BDS-MILP.txt` and
  `BSPar-BDS-Pareto.txt` include them

- what the testers give an `InvestmentBlock` and its `InvestmentFunction`
  comes from the configuration files, the testers only reading and applying
  them: in `InvestmentBlock` and in `test_bds` of `TwoStageStochasticBlock`,
  the `OBlockConfig` of the `InvestmentBlock` (`IBOCfg.txt`, the
  `InvestmentBlock` entry of `InnerBCfg.txt`) reformulates the bounds and
  gives the `InvestmentFunction` its ComputeConfig (`IFCfg.txt`) with the
  BlockSolverConfig of the inner Block, where the code built the BlockConfig,
  named `BSCfg1.txt` in code and set the file of the candidates; the
  `InvestmentBlock` of an `SDDPBlock`, in a problem file, has its stages
  configured by `-B` and its greedy Solvers given the passage of the state.
  `BSCfg1.txt` is now `BSCfg.txt`, and `InvBCfg.txt` of
  `TwoStageStochasticBlock`, a BlockSolverConfig, `InvBSCfg.txt`. The
  threshold of the Lagrangian case of `UCBlock_test --pollutant` is in
  `LDCfg-tight.txt` rather than set in code

- the instances of `batches/batch-ec` whose components are all `ECNetworkBlock`,
  and hence all easy, are solved with the `BSPar.txt` of every other instance
  of that battery, `BundleSolver` handling that case now: the battery no
  longer picks a configuration by the name of the file, the tester no longer
  forces one of the components to be hard, and `UCBlock/BSPar-EASY.txt`, which
  was `BSPar.txt` with `intDoEasy` at 0, is gone

- the Lagrangian duals of `TwoStageStochasticBlock` declare the residual
  zero at `1e-6` rather than `1e-2` (`LDCfg.txt`, which every one of them
  includes): with `1e-2` the bundle stopped with a dual value up to 1.6%
  below the optimal one and bounds that both lay below it, whence the cut
  of `BendersDecompositionSolver` over such a subproblem was never tight and
  its loop repeated it

- `SMS++/LagBFunction/TPPar.txt` asks HiGHS for feasibility tolerances of
  `1e-7`, the default, rather than `1e-9`: the tolerances are absolute, and
  `1e-9` goes beyond what double precision holds as soon as the objective
  grows past `1e7`, which is how the suite of `InvestmentBlock` failed

- the `ComputeConfig` of the flow relaxation of the capacitated facility
  location, all of them the default one, are the single `DfltCfg.txt` that the
  two configurations point at instead of seven copies of the same block, which
  is what takes those two files from 338 and 340 lines to about 100

- the two batteries of `MCFBlock` run one seed of their three when `$CI` is
  set, as the one of the dynamic programming already runs 5 of its 100 ramp
  profiles: the three seeds are the same sweep with another random stream,
  while the whole of them takes more than an hour on a machine of ours and
  does not fit what a test is given on a shared runner

- the inner Solver of the `BendersBFunction` suite is Gurobi, the one the
  image of the pipeline carries, so that the suite runs where it is run and
  not only where a licence of another solver happens to be

- the comparison of the three forms of a two-stage stochastic investment
  problem lives with the suite of the Block it is posed on, and not with the
  one of a Solver: the monolithic form, the Lagrangian one and the Benders
  one are configured side by side there

- the makefile asks for `-O3 -DNDEBUG` and nothing else, the macro of the
  patch for `boost::any` on macOS having no reason to be there since there is
  no `boost::any` left in the core

- the tester of the copy of an `AbstractBlock` and the one of the reference
  of the multicommodity suite are named after what they are, the core having
  a target called as the first one was

- a suite is guarded on the modules it is labelled with, and the benchmark of
  BundleSolverML is skipped when its modules are not in the build, so that a
  build without a module has no test that cannot run rather than a test that
  fails

- the batteries of the Lagrangian dual of the unit commitment fit the three
  hours a job is given: the academic families are sampled in CI, the
  plan4res one is run as a smoke test, and the metabatch is not run there,
  being the batteries it is made of. `batch-ac` is added, and the variants
  of the energy community under the proximal heuristic are skipped in CI,
  where the objective of a thermal unit inside a LagBFunction is the known
  bug

- the batteries of the scenario reduction read their executables and their
  directories from the arguments instead of the paths of whoever wrote them,
  the tester is named after the Solver it drives, and the folder of the
  facility location is named after the Block it holds

- the tester of `BendersBFunction` reports and counts its checks instead of
  aborting at the first one that fails, so that one run says how many of them
  hold and not only that one does not

- the comparison of the two Benders decompositions of a facility location
  instance lives with the suite of that Block, its configurations take the
  names the other suites give them, the inner Solver of the Lagrangian is
  called `BundleSolver`, which is the name the factory has, and the
  `BlockConfig` files are in the format of now

- a run of the Frank-Wolfe tester attaches the reference and one
  `FrankWolfeSolver` per variant of the decomposition at once, cross-checking
  the variants against one another as well, the way the `BSPar` of a suite do
  with the `Solver` of its `Block`; the variants used to be run one at a time
  by a battery that rewrote the `ComputeConfig` file between them, which is
  gone together with the `trap` that put the file back. Each variant is an
  override of the shared fragment, and an override block writes the
  extra-`Configuration` slot even when it changes nothing of it: one that
  leaves it out is read on to the end of the stream and swallows the
  `ComputeConfig` that follows it, which is what made the Solver of every
  variant but the first run with its parameters at their default

- the configurations of the Frank-Wolfe tester live in the suite, flat beside
  those of every other `Solver`, rather than in a directory of their own that
  a battery selected with `-c`: they are the `Father*` files, the same set
  with the same names in each of the three suites the tester is built in

- the reference `BlockSolverConfig` of the Polyhedral path of the Frank-Wolfe
  tester is `-F`, `-R` going back to what it is everywhere else, i.e. the
  declaration of which `Solver` solve a relaxation of the problem

- the master problem of the Frank-Wolfe direction taken from a bundle
  (`MPBCfg-FW.txt`, the same in the three suites) is solved by the dual
  simplex of Gurobi rather than by the barrier Gurobi picks for a QP: with the
  barrier almost every solve ended `SUBOPTIMAL`, the primal residual stalling
  just above the feasibility tolerance, and the number of iterations of a run
  changed from one run to the next, while with the simplex every solve is
  optimal and two runs of the same case repeat to the last iteration

- the four sector-coupled instances `batch-pypsa` walks are written by the
  conversion as it stands, where an extendable asset with no upper bound keeps
  the infinite design cap it has instead of a finite number standing in for it:
  the ones the archive held carried `1e10` on nine converters and `1e9` on nine
  batteries, which the Lagrangian relaxation sends a design straight to, so
  that 262 of the 311 linearizations of a solve carried a subgradient entry of
  exactly `1e10` against function values of `1e9`, the rows of the master of the
  bundle became a difference of terms of `1e12` giving `1e8`, and on one of the
  four the master declared its numerical difficulties unrecoverable a step away
  from the optimum, upon which the bundle emptied itself one item at a time and
  the Lagrangian dual ended in error. The objective value of each of the four is
  the one it was, the caps having never been binding

- every directory of the suites is named after the module its tests are posed
  on, a suite living here exactly when the module cannot run it by itself:
  the testers of the objects of the core library are under `SMS++`, those of
  the quadratic programs a `:MILPSolver` is asked to solve under `MILPSolver`,
  the benchmark of the machine-learning driven bundle, which reads the Block
  of two modules that are not among its dependencies, under `BundleSolver/ML`,
  and the suite of the facility location takes the name of its module,
  `CapacitatedFacilityLocationBlock`. `compare_formulations`, which is posed
  on whichever two Block its configurations name, stays in the root

- the batteries of `UCBlock` that walk the instances carrying one unit alone
  are `batches-tub`, and each of them runs that family with every `:Solver`
  that applies to it: the dynamic programme against the `:MILPSolver`, and the
  Frank-Wolfe decomposition of a father of `K` copies of the unit, which used
  to be a batch of its own

- the suite of `FrankWolfeSolver` is dissolved into the suites of the Block it
  is posed on: the tester assumes nothing on the leaf Block it reads, hence it
  is `fw_test.cpp` in the root beside `common_utils`, and each suite builds it
  with its own modules; `MCFBlock` builds it and the tester of what a
  Modification of the feasible region of a sub-Block does, and `UCBlock`
  builds it on the thermal unit

- the runs of a Solver that is not the one of the Block are in the battery of
  the instances they are posed on rather than in a batch of that Solver, its
  configurations staying together in a directory of their own, which `-c`
  names; this is what `FW` is in the suites of `MCFBlock` and of `UCBlock`.
  The scenario reduction, which has no configurations of its own to keep
  apart, is in the suites instead: the generator of the scenarios of a unit
  commitment is in that of `UCBlock` and what a reduction costs on an
  investment problem is `test_reduction.cpp` in that of
  `TwoStageStochasticBlock`, the Block it is posed on, each with its battery
  in `batches`

- a battery runs every tester that applies to the family of instances it
  walks, and is therefore given all of them, the first as before and the
  others after it: `add_batch_test()` names them and hands over the ones that
  are in the build. In `MCFBlock` this is the Solver of the Block, the
  Frank-Wolfe decomposition and the rounds of Modification of the feasible
  region on the same instances, `batch-small` being the fast one that walks
  every code path of the decomposition; in `UCBlock` the dynamic programme and
  the decomposition on the same units

- the tester of the ways `BendersDecompositionSolver` has of writing a cut is
  not here: it writes the instance it runs on itself, hence it needs no Block
  of anyone else and it belongs to the test directory of that module, where it
  is and where it is being worked on. What stays here is the comparison of the
  ad hoc Benders decomposition a `CapacitatedFacilityLocationBlock` carries
  with the generic one, which is posed on that Block

- `BSCfg-nuc-dponly.txt` of `UCBlock` is gone: it registered the extended
  dynamic programming Solver of the nuclear unit twice, so that the tester,
  which compares a first and a second Solver, would run with it alone. A
  Solver compared with itself checks nothing, and no battery used it; timing
  the dynamic programme alone is a thing to ask the tester for, not something
  to obtain by declaring the same Solver twice

- - the report of a cross-check says what each Solver is called, one per line
  and with the values aligned one under the other, instead of numbering them
  S0, S1, ...: with several Solver of different families on the same Block,
  which of them disagrees is what one needs to read at a glance

- the three testers posed on an `AbstractBlock` are one directory,
  `SMS++/AbstractBlock`: the box-structured Block whose Lagrangian dual is
  computed (`test_box.cpp`), the copy of the abstract representation
  (`test_mirror.cpp`) and the round trip of a linear program through a file
  (`test_readwrite.cpp`), with a batch each in `batches`. The two regimes of
  the box one, the Lagrangian dual and the primal proximal heuristic, are one
  script taking which of them to run

- the batches of a suite are registered with `add_batch_test()`, written once
  in the root instead of the same loop copied in every directory

- the scenario reduction is run from the suite of the Block whose scenarios
  are reduced: the generator of the unit commitment instances and the runs on
  them are in the suite of `UCBlock`, those of the facility location in that
  of `CapacitatedFacilityLocationBlock`, each with the two configurations they
  read

- a suite is named after the Block its tests are posed on, not after a Solver
  that runs on it: `AbstractBlock_mirror` is `AbstractBlock`, and
  `LagrangianDualSolver_Box` is `AbstractBlock_Box`, the structured
  `AbstractBlock` of box-constrained sub-Block being what it builds and the
  Lagrangian dual one of the ways it solves it

- the suite of `MILPSolver` is the test directory of that module, where its
  two testers now live as `test_farkas.cpp` and `test_groups.cpp`: neither of
  them needs a Block of another module, hence neither of them needs to be
  here

- the suite of the dynamic programming solver of `ThermalUnitBlock` is part
  of the suite of `UCBlock`, whose instances it reads and whose Block it
  solves in two ways: the tester is `test_tudps.cpp` and its batches are in
  `batches-tub`, each of them run with that tester rather than with the one
  of the suite

- `SVMBlock` runs the comparison of the two dual decompositions of one
  training problem, the consensus one under `LagrangianDualSolver` and the
  Benders one under `BendersDecompositionSolver`, both cross-checked against
  the ad hoc solver of the module, and `PolyhedralFunctionBlock` runs the unit
  test of the pruning of the rows: both come from the test directory of
  `BendersDecompositionSolver`, which is not where a test that needs another
  Block to exist belongs

- `SMS++/AbstractBlock` runs the validation of `BendersDecompositionSolver`
  on a two-stage linear program written as an `AbstractBlock`, the tester
  being `test_bds.cpp` (`AbstractBlock_BDS_test`, labelled
  `SMS++;MILPSolver;BundleSolver;BendersDecompositionSolver`) and its
  configurations `BSPar-BDS*.txt`, `BDSMCfg.txt`, `BDSMCfg-MILP.txt` and
  `BDSSCfg.txt`, the master problem of the bundle using the `MPBCfg.txt` of
  the suite: it comes from the test directory of the module, which is not
  where a test belongs that needs a `BundleSolver` for the master and a
  `:MILPSolver` for the subproblems and the reference, neither being a
  dependency of the module

- `batch-resilient` of `UCBlock`, `TwoStageStochasticBlock`,
  `MultiStageStochasticBlock` and `InvestmentBlock` is now `batch-pypsa`, and
  the instances it reads are in `data/nc4/pypsa-data` instead of
  `data/nc4/resilient-data`, the folder that holds all the networks
  translated from PyPSA, one sub-folder per kind of problem: `ucblock`,
  `pollutants`, `tssb` (whose files are named after the perturbation, instead
  of lying in a sub-folder each) and `mssb`; the instances of `EC_Data` are
  divided in the same way, in `ucblock`, `tssb` and `mssb`

- the PyPSA instances of `pypsa-data/ucblock` and of the `pypsa-data` of
  `InvestmentBlock` are written by one generator, `test/instance_generator.py`
  of pypsa2smspp, which builds each test network once and writes it in the two
  forms the conversion supports, the one where the design variables are those
  of the `UCBlock` and the one where an `InvestmentBlock` wraps it: the two
  are therefore the same problem and are held to the same reference, the
  objective value PyPSA computes on that very network. The demand and the
  hydro inflow of a test network being drawn at random, the generator fixes
  the seed, so that the instances can be written again; the uncapped
  extendable assets take the finite caps of the instances with a pollutant
  budget, an unbounded design making some Lagrangian sub-problem unbounded.
  The reference values all change, the previous instances coming from an
  older state of the conversion, and one instance is named after its Excel
  case, `2n_1c_1g_1b_2l` instead of `2n_1c_1g_1b`

- the two-level scenario trees of `pypsa-data/mssb`, and the ones the
  `InvestmentBlock` runs with the investment stated outside the scenarios, are
  written by `test/tree_instance_generator.py` of pypsa2smspp from the trees
  `references/gen_resilient_tree.py` draws with a fixed seed, each form of a
  tree being held to the objective value PyPSA computes on the equivalent flat
  network. The reference values change, the instances in place having been
  emitted from trees that were drawn again since, and so do the file names,
  the trees now spanning a day of 24 instants rather than 100: over 100 the
  MultiStageStochasticBlock of one of them ends in an error after eleven
  minutes, and the InvestmentBlock over the flat form of another after
  twenty-four

- the two instances named after the `inv_` Excel cases are gone, those cases
  giving the very networks `1n_1c_1gext` and `2n_1c_1gext_1bext_2l` give, to
  the byte

- `UCBlock/batches/batch-pypsa` runs with its own BlockSolverConfig,
  `BSPar-PYPSA.txt`, which is `BSPar-EASY.txt` with `intWZNorm` at 2 rather
  than the 10 of `LDCfg.txt`: that parameter says which norm of the residual
  the stopping condition uses and how `dblNZEps` is read, and the 8 of that 10
  asks for a threshold scaled by the norm of the first full subgradient, which
  the plan4res instances want. The subgradients of these instances are the
  productions of the units on the very rows the demand sits on, so that norm
  is 7.27e+06 against an aggregate of 1.96e+04, and 1e-2 of it stops the
  Bundle at the first iteration on a value two orders of magnitude below the
  optimum; read as the absolute value it is on develop, their duals converge
  in 50 to 600 iterations on the value the MILP computes;
  `InvestmentBlock/batches/batch-pypsa` fails when it finds no instance at
  all, which is how a batch that has tested nothing was until now
  indistinguishable from one where everything went well

- `check_relaxation_solutions()` holds the point a relaxation reconstructs to
  the dualised rows only where that relaxation is exact, i.e., where the bound
  it reports is the optimum: where it is not, that point is a convex
  combination which violates those rows by the very gap, and holding it to
  them called a duality gap an error. The reference value is the new argument
  that says which of the two cases one is in

- `InvestmentBlock/batches/batch-pypsa` fails when it finds no instance at all,
  which is how a batch that has tested nothing was until now indistinguishable
  from one where everything went well

- the nested chain of TwoStageStochasticBlock (BSPar-2S-LD.txt, where each
  scenario sub-problem is solved by an inner LagrangianDualSolver) evaluates
  every component at each iteration, dblMinNrEvls = -1: a component being an
  entire inner Lagrangian Dual, an iteration made on one of them alone buys
  little and pays a master problem anyway; on the NC instances of the energy
  community the oracle calls go from 865 and 1705 down to 132 and 168, and
  nothing gets worse on the others

- LPBSCfg-LD-noeasy.txt, the inner LagrangianDualSolver of that chain with
  intDoEasy = 0, which the instances with no installable asset need: every
  unit of theirs is "easy", and a Lagrangian Dual all of whose components are
  easy is not supported

- with -v 2 the cross-check prints, before solving, the parameters of every
  Solver it is about to run, the inner ones included; the level of -v can
  be written attached or separate, since getopt only hands over the
  attached form

- the solve-a-Block-with-Solvers cross-check testers renamed after the
  Block they exercise: UCBlock (was LagrangianDualSolver_UC, executable
  UCBlock_test) and MCFBlock (was MCF_MILP, executable MCFBlock_test);
  LagrangianDualSolver_MMCF was merged into MMCFBlock as a second
  executable (MMCFBlock_test) alongside the existing MMCF_test, sharing
  its instance data

- the one-per-instance cross-check line of SolveAll() (timings, every
  Solver value, reference, verdict) is now always printed; only the
  per-round lines of the tests that re-solve in a loop of modifications
  remain verbose-only

- PrimalProximalHeur is attached to the AC and resilient batteries too
  (BSPar-AC.txt and BSPar-EASY.txt now cross-check it as well)

- the PPHCfg of UCBlock solves the Lagrangian Dual of every proximal
  iteration to convergence, with the stopping parameters BSPar.txt gives
  to the LagrangianDualSolver on the same Lagrangian Dual, so that the
  fractional solution the penalty is built on is the convexified one,
  and follows the parameters of PrimalProximalHeur being now named after
  the algorithm they belong to; no -E is needed for the
  LagrangianDualSolver, which says with its return code that it is a
  relaxation; the LagBFunctions solve the sub-Block with
  the same BlockSolverConfig the LagrangianDualSolver gives them, rather
  than with the plain relaxation of every one of them

- UCBlock cross-checks every Solver of its BlockSolverConfig at once,
  rather than selecting one of them from the command line: the meta-
  batches are gone and each batch is a ctest test of its own

### Removed

- the batteries `batch-aggr` of `MMCFBlock` and of
  `CapacitatedFacilityLocationBlock`, which measure the times of the partial
  aggregation of `BundleSolver` for a paper and check nothing (no `ctest`
  runs them): they live with the other experiments of that paper; with them
  go `cfg_set_par` and `run_timed` of `batch_common.sh`, which only they used

- the options `-l`, `-n`, `-r` and `-s` of the tester of `InvestmentBlock`,
  which had no effect, and the functions only they or nobody called; the
  configurations of `InvestmentBlock` that the suite never read (`BSCfg.txt`
  as it was, `BSCfg2.txt`, `BlockConfig1.txt`, `BlockConfig2.txt`,
  `RBlockConfig1.txt`, `RBlockConfig2.txt`, `SimpleConfig1.txt`,
  `SimpleConfig2.txt`), copies of those of `compare_formulations`

- the option `-f` of the tester of `UCBlock`, the formulation of the
  `HydroSystemUnitBlock` and the rest of the configuration it built, which
  `-B` and `-S` give; `OUBSCfg.txt` and `SRSCfg.txt`, which no test read

- the option `-f` of `TUDPS_test` and the third argument of `CFL_BDS_test`
  (the budget of rounds), which the configuration files give; the relaxation
  that the tester of `QuadFunction` set on top of `LPPar_C.txt`, which
  already asks for it

### Fixed

- the variants of `FrankWolfeSolver` in one run of `fw_test` start from the
  same point: a `FrankWolfeSolver` starts from the vertex its oracle gives
  at the values it finds in the `Block`, which were those the previous
  `Solver` had left, so that the same variant gave a different value
  according to what ran before it and the comparison depended on the order
  of the `BlockSolverConfig`; `SolveAll()` takes a `Solution` to write into
  the `Block` before each `Solver`, and `fw_test` passes the one the father
  has before any of them computes

- `SolveAll()` takes the side of the bound of a Solver declared a relaxation
  from the sense of the objective of the Block, which a Block without an
  Objective of its own (its objective being the sum of those of its
  sub-Block, as for `MultiKnapsackAssignBlock`) also gives, the bound of
  such a maximization problem having been taken for a lower one

- `SMS++/AbstractBlock/test_box` changes the RHS of the <= linking rows and
  the LHS of the >= ones, and checks each against the value it set

- the `CapacitatedFacilityLocationBlock` batteries require the fixture that
  extracts data/txt, which they read, and the conversion to netCDF waits for
  it

- `UCBlock/MPBCfg.txt` asks Gurobi for `FeasibilityTol` 1e-8 rather than
  the 1e-9 of the other `MPBCfg.txt`: the units of the Lagrangian relaxation
  of the UC give no vertical rows, against which the tighter value is there,
  and with it the master stopped with status 12 (numerical difficulties)
  after the presolve, 18 times in a row on T-Ramp 10_0_4_w

- the test `run_dmx2nc4` of `MCFBlock` and `MCFClassSolver_run_dmx2nc4` share
  a `RESOURCE_LOCK`: they build the same target, and under `ctest -j` they
  ran at the same time and wrote the same instances, leaving one of them
  empty, so that `MCFBlock_test/batches/batch` failed on it

- `check_relaxation_solutions()` does not hold to the dualised rows the
  reconstruction of a Solver that stopped before converging (anything but
  kOK, which `SolveAll()` now records, `last_status()`), since its residual
  is not zero yet: on a slower machine the Lagrangian dual of L_B_N_9 stops
  at its time limit, and its combination was taken for a wrong one

- `TSSB_test/batches/batch-mmcf` requires the fixture `canad_fetched`, so
  that the Canad instances its generator reads are there when it starts
  rather than when `fetch_canad_data` happens to have run before it

- `batch-p4r` declares the interval of the Lagrangian dual on L_B_N_1, 2.5e-3
  wide while the bundle reports kOK, as it does for L_B_C_24

- the tests of `BinaryKnapsackBlock` and `test_tudps` perturb the solution
  they read back only in the Variable that are not fixed, as writing a
  different value in a fixed `ColVariable` throws

- the cross-check of `SolveAll()` declares the infeasibility unanimous when
  all the Solver that are not relaxations say infeasible and those that
  are have a one-sided bound, which is no claim of feasibility (the
  Lagrangian dual of an infeasible problem with feasible subproblems grows
  without ever proving it), rather than taking them for a disagreement, and
  so for a Solver whose interval is the whole line, such as a heuristic that
  has found nothing

- a tester picks the `:Solver` it solves with through `first_Solver_of()` of
  `common_utils`, which returns the first of the given names that the factory
  holds and says on `std::cerr` which ones it has looked for, and what the
  run gives up, when it holds none of them: `Solver::new_Solver()` throws on
  a name that is not there, so `UCBlock_test --scale`, which asked the
  factory for one name after the other, died with "CPXMILPSolver not present
  in Solver factory" on every build without CPLEX, the pipeline comprised

- the two fixtures that bring in the curated knapsack data, `fetch_bk_data`
  and `run_bk2nc4`, hold the same `RESOURCE_LOCK`: run at once, as `ctest
  -j2` did, they drive the build system on the same `txt.tgz`, which tar
  then reads as an archive that ends too soon

- the archive of the Canad instances of MMCFBlock is extracted by `cmake -E
  tar`, which also works with the tar of macOS, where the option
  `--warning=no-unknown-keyword` of GNU tar stopped the build

- the tester of `MultiStageStochasticBlock` writes the round trip of the
  `Solution` to a file of its own name, since the batteries of the suite
  run in parallel in the same directory and read each other's file

- a tester whose instance file is not there says so and stops with 1, where
  `Block::load( std::string )` wrote on `std::cerr` and returned, leaving an
  empty `Block` on which the run went on until something else broke: on
  `CapacitatedFacilityLocationBlock` an exception about the number of
  facilities being too small, which reached `std::terminate()` and dumped
  core, hiding the missing file behind a message about the instance. The
  check is `load_Block_or_exit()` of `common_utils`, used by the testers of
  `CapacitatedFacilityLocationBlock` and `MCFBlock`; `CFL_BDS_test` keeps
  skipping the comparison instead, the ORLib instances being downloaded by
  the build and not always there

- `CFLScenarioGenerator/batches-scenred/batch` asks for the fixture that
  writes the netCDF instances it reads, without which it failed in a fresh
  build tree

- the tester of `CapacitatedFacilityLocationBlock` applied `BSPar1.txt` and
  `BSPar2.txt` by itself, so that the `Solver` this build does not have were
  not left out as the other testers leave them [see `s_config_Block()`], and
  a run died on `MCFSolver<MCFCplex> not present in Solver factory` wherever
  CPLEX is not there, the pipeline included

- `InvestmentBlock/MPBCfg.txt` leaves the presolve of the master at its
  default: with it off the master of a design over several extendable lines
  ends in "Bundle::FormD: unrecoverable MP failure"

- `MCFBlock/BSPar-static.txt`, the configuration with every Solver of a
  MCFBlock whose graph does not change, is in the repository: `batch`,
  `batch-small` and the README of the suite read it, and without it
  `batch-small` stopped at its first run

- `BinaryKnapsackBlock/batches/batch-jooken` and `batch-pisinger-large` run
  with `OPENBLAS_NUM_THREADS=1`, and `BSPar-milp.txt` gives HiGHS a single
  thread: the memory cap of the two lineups is on the address space, and on
  a machine with many cores the threads that OpenBLAS starts at load time
  (one per core up to 64) and the pool of HiGHS (half of the cores) took
  the parallel depth-first `BranchAndXSolver` and the MILP past 8 GB, so
  both crashed on every instance while using a few tens of MB

- the step that fetches the data archive of the multicommodity suite says what
  went wrong when it goes wrong: the download is checked, an archive that did
  not arrive is removed instead of being left on disk for the build to take for
  the real one, and the message names the URL. A server that answers with an
  error page used to leave a file of a few bytes there, which made the next
  build fail while extracting it, with the message of `tar` and no mention of
  the download

- the build no longer waits for the data of the facility location: the tester
  of the Benders decomposition was hung on the target that extracts the
  archive, which put the download in the default target, so a registry that
  answers with an error stopped the build of the libraries as well, and it took
  a 503 of GitLab to see it. What the tester needs is prepared by a test
  fixture, as in every other suite

- the two configurations of the suite of `InvestmentBlock` asked HiGHS for a
  feasibility tolerance of `1e-9`, which is absolute, on instances whose
  objective is of the order of `1e11`, i.e., beyond what double precision
  holds: HiGHS declared the model optimal and its primal solution infeasible
  at the same time, which reaches the caller as a solve that went well with
  no solution in it, and the `InvestmentFunction` turned that into an error
  that stopped the bundle. They ask for `1e-7`, the default, and
  `batches/batch-pypsa` passes

- `LukFi_test` stops with an error when the `BlockSolverConfig` it reads
  attaches no `Solver` to the `LukFiBlock`, e.g. because the file is empty or
  malformed, rather than crashing on the first element of an empty list

- the suites that try each :MILPSolver in turn skipped the ones the build does
  not have by constructing them, while `Solver::new_Solver()` throws rather
  than returning `nullptr` on a name the factory does not hold, so
  `MILPSolver_test/groups` and `UCBlock_test/pollutant` died with
  `CPXMILPSolver not present in Solver factory` wherever CPLEX is not
  installed; they ask `Solver::has_Solver()` first, and
  `AbstractBlock_mirror_test`, which named CPXMILPSolver and nothing else,
  takes the first :MILPSolver the factory holds unless one is named on the
  command line

- the tester of `ThermalUnitBlock` compares the `Solution` of a Solver with
  the state it left in the Variable once that is completed from `(p, u)` as
  the `Solution` is when it is written: with the perspective cuts the epigraph
  a Solver leaves is only as tight as the separated cuts, `1e-7` relative, and
  on an objective that is the difference of much larger terms this showed as a
  `Solution` worth `4e-6` more than the Variable

## [0.6.0] - 2025-12-12

### Added

- tests comparing UCBlock solutions with expected values

- tests for PrimalProximalHeur

- ComputeConfig for "easy" case in LagBFunction

- tests for duals in LDS_MMCF

- [big] tests for Quadratic Problems

- LEMON to tests/MCF_MILP

- support for both LP and MPS fles in Write-Read

### Changed

- MMCFBlock/gen and the README accordingly to account for the new way
  of distributing the instances

- all things that can be changed, and the common definitions, are
  now in makefile\_common to reduce code duplication within makefiles
  and to make adapting to one's environment quicker

- adapted to new standard organization of makefiles

### Fixed

- several fixes throughout the testers

## [0.5.4] - 2024-02-29

### Added

- compare_formulations tester

- Write-Read tester

- added -Wno-enum-compare to Makefiles (we regularly do that in SMS++)

### Changed

- adapted to new CMake / makefile organisation

- significant updates to CapacitatedFacilityLocation

### Fixed

- many minor fixes to testers and/or config files

## [0.5.3] - 2023-05-17

### Added

- Early stop in test of ThermalUnitBlock.

### Removed

- GoogleTest-based test for DPThermalUnitBlock.

### Fixed

- LagrangianDualSolver_UC/test.

## [0.5.2] - 2022-07-01

### Added

- CapacitatedFacilityLocation tester.

- Code to test different formulations of some problem.

### Changed

- Complete rehaul of MCF_MILP tester.

## [0.5.1] - 2021-12-08

### Added

- New tester for ThermalUnitDPSolver.

## [0.5.0] - 2021-12-08

### Added

- ThermalUnitBlock_Solver tester.

- BinaryKnapsackBlock tester.

### Changed

- Completion of dynamic variables handling in test/PolyhedralFunction.

## [0.4.0] - 2021-02-05

### Added

- Significant improvements in LagBFunction testing.

- Testers now better use BlockSolverConfigs to be more general.

- Significant improvements in BendersBFunction testing.

- Added MMCFBlock tester.

- Added LagrangianDualSolver_UC tester.

- Added BoxSolver tester.

- Added LagrangianDualSolver_Box tester.

- Added LagrangianDualSolver_MMCF tester.

- Improved UCBlock tester.

- Improve README.md with ones for individual testers.

### Fixed

- Too many individual fixes to list.

## [0.3.2] - 2020-09-24

### Fixed

- Workaround for default MCFSolver setting.

## [0.3.1] - 2020-09-24

### Fixed

- Compilation issue under Debian/Clang 7.

## [0.3.0] - 2020-09-16

### Added

- Support for concurrency.

- Support for new configuration framework.

### Changed

- Files reorganized.

## [0.2.0] - 2020-03-06

### Added

- Changelog.

### Fixed

- Minor fixes.

## [0.1.0] - 2020-01-10

### Added

- First test release.

[Unreleased]: https://gitlab.com/smspp/tests/-/compare/0.9.0...develop
[0.9.0]: https://gitlab.com/smspp/tests/-/compare/0.8.1...0.9.0
[0.8.1]: https://gitlab.com/smspp/tests/-/compare/0.8.0...0.8.1
[0.8.0]: https://gitlab.com/smspp/tests/-/compare/0.7.0...0.8.0
[0.7.0]: https://gitlab.com/smspp/tests/-/compare/0.6.0...0.7.0
[0.6.0]: https://gitlab.com/smspp/tests/-/compare/0.5.4...0.6.0
[0.5.4]: https://gitlab.com/smspp/tests/-/compare/0.5.3...0.5.4
[0.5.3]: https://gitlab.com/smspp/tests/-/compare/0.5.2...0.5.3
[0.5.2]: https://gitlab.com/smspp/tests/-/compare/0.5.1...0.5.2
[0.5.1]: https://gitlab.com/smspp/tests/-/compare/0.5.0...0.5.1
[0.5.0]: https://gitlab.com/smspp/tests/-/compare/0.4.0...0.5.0
[0.4.0]: https://gitlab.com/smspp/tests/-/compare/0.3.2...0.4.0
[0.3.2]: https://gitlab.com/smspp/tests/-/compare/0.3.1...0.3.2
[0.3.1]: https://gitlab.com/smspp/tests/-/compare/0.3.0...0.3.1
[0.3.0]: https://gitlab.com/smspp/tests/-/compare/0.2.0...0.3.0
[0.2.0]: https://gitlab.com/smspp/tests/-/compare/0.1.0...0.2.0
[0.1.0]: https://gitlab.com/smspp/tests/-/tags/0.1.0
