# SMS++ System Tests

[![Pipeline](https://gitlab.com/smspp/tests/badges/develop/pipeline.svg)](https://gitlab.com/smspp/tests/-/pipelines?ref=develop)
[![Release](https://gitlab.com/smspp/tests/-/badges/release.svg)](https://gitlab.com/smspp/tests/-/releases)
[![Doxygen](https://img.shields.io/badge/docs-Doxygen-blue)](https://smspp.gitlab.io/smspp-project/)
[![Sphinx](https://img.shields.io/badge/docs-Sphinx-blue)](https://smspp.gitlab.io/smspp-project/sphinx/)
[![Manual](https://img.shields.io/badge/docs-Manual-blue)](https://smspp.gitlab.io/smspp-project/manual/)
[![C++ Standard](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://en.cppreference.com/w/cpp/20)
[![License: LGPL v3](https://img.shields.io/badge/License-LGPL_v3-blue.svg)](https://www.gnu.org/licenses/lgpl-3.0)
[![Platforms](https://img.shields.io/badge/platform-Linux%20%7C%20macOS%20%7C%20Windows-lightgrey)](https://github.com/SMSpp-Project/smspp-project/actions/workflows/platforms.yml)

A set of system tests for the SMS++ core library and several other
modules.

Since most of the tests we devised for the SMS++ project require multiple
modules, shipping them with a single module would add unnecessary requirements
to that module. For this reason, we ship them in a separate repository.

The following tests are provided:

Each directory is named after the module the tests inside it are posed on,
since a suite lives here when the module cannot run it by itself: either it
needs the cross-check machinery of [`common_utils`](common_utils.h), which
solves a Block with every `:Solver` a `BlockSolverConfig` attaches and
compares what they return, or it needs a module that is not among that
module's dependencies. The testers of the objects of the core library are
therefore grouped under [`SMS++`](SMS++), and those posed on a Block under the
name of its module; the unit tests of a module, which need neither, live in
the `test` directory of the module itself.

### The core library ([`SMS++`](SMS++))

- [`AbstractBlock`](SMS++/AbstractBlock), the four testers posed on an
  `AbstractBlock`: the box-structured Block of `k` sub-`AbstractBlock` with box
  constraints and a separable `Objective` whose Lagrangian dual is computed by
  a `LagrangianDualSolver` (with `LagBFunction` and `BoxSolver`) and
  cross-checked against a `:MILPSolver` (`LagrangianDualSolver_Box_test`);
  `AbstractBlock::mirror()`, i.e., the copy of the abstract representation
  that every Block has without a line written for it, checked to be the same
  problem as the original, to take the solution back to it and to follow it
  when it changes; and
  `AbstractBlock::read_lp()` / `AbstractBlock::read_mps()`, a random linear
  program being written to file by the `:MILPSolver` attached to it, read back
  into a second `AbstractBlock` and solved again, the two optima having to
  agree; all three then change the instance at random and re-solve many
  times. The fourth solves a small two-stage linear program by
  `BendersDecompositionSolver`, in every way it has of writing a cut, against
  the optimum a `:MILPSolver` gives of the monolithic model.

- [`BoxSolver`](SMS++/BoxSolver), a tester which provides very
  comprehensive tests for `BoxSolver` (a very simple `CDASolver` for
  extremely simple problems where each `ColVariable` can
  be dealt with separately subject only to bound and integrality
  constraints and a linear or quadratic `Objective`, ignoring any other
  kind of `Constraint` if they are there) as well as to any `CDASolver`
  able to handle Linear Programs (such as `MILPSolver` and its derived
  classes `CPXMILPSolver` and `SCIPMILPSolver`), and for some of the
  mechanics of the SMS++ core library.

- [`ThinComputeInterface`](SMS++/ThinComputeInterface), a tester of the
  `set_par()` and `get_*_par()` that the `:Solver` of the modules have to
  keep, by index and by name, when they are the static type of the call.

- [`LagBFunction`](SMS++/LagBFunction), a tester which provides very
  comprehensive tests for `LagBFunction`, `PolyhedralFunctionBlock`,
  `PolyhedralFunction`, any `CDASolver` able to handle `C05Function` in the
  objective (such as `BundleSolver`, for which some specific provisions are
  made), any `CDASolver` able to handle Linear Programs (such as `MILPSolver`
  and its derived classes `CPXMILPSolver` and `SCIPMILPSolver`), as well as
  for quite a lot of the mechanics of the SMS++ core library.

- [`BendersBFunction`](SMS++/BendersBFunction): a test of the `BendersBFunction`
  component on a "hand-made" `Block` for Capacitated Facility Location
  (CFL) problems, and `BendersBFunction_linearization_test`, which checks the
  linearizations the `BendersBFunction` produces on small linear programs
  whose value is known, also with Variable of the sub-`Block` whose bounds
  are only those of their type, in a minimization and in a maximization.

- [`PolyhedralFunction`](SMS++/PolyhedralFunction), a tester which
  provides very comprehensive tests for `PolyhedralFunction` and some tests
  for any `CDASolver` able to handle `C05Function` in the objective (such as
  `BundleSolver`) and any `CDASolver` able to handle Linear Programs (such
  as `MILPSolver` and its derived classes `CPXMILPSolver` and
  `SCIPMILPSolver`), as well as for some of the mechanics of the SMS++
  core library, plus `PolyhedralFunction_prune_test`, the unit test of the
  geometric pruning of the rows.

- [`PolyhedralFunctionBlock`](SMS++/PolyhedralFunctionBlock), a tester
  which provides very comprehensive tests for `PolyhedralFunction` and
  especially `PolyhedralFunctionBlock`, plus quite a few tests for any
  `CDASolver` able to handle multiple `C05Function` in the objective (such
  as `BundleSolver`) and any `CDASolver` able to handle Linear Programs
  (such as `MILPSolver` and its derived classes `CPXMILPSolver` and
  `SCIPMILPSolver`), as well as for some of the mechanics of the SMS++
  core library, plus `PolyhedralFunctionBlock_prune_test`, the unit test of
  the LP-based pruning of the rows.

- [`MasterProblemBlock`](SMS++/MasterProblemBlock), a tester of the
  `Solver` of a `MasterProblemBlock` (such as `GRBMILPSolver`,
  `DAQPMILPSolver` and `BDMinQuadSolver`) against each other, on synthetic
  master problems of a bundle method changed as the method changes them.

### The Solver

- [`QuadFunction`](MILPSolver/QuadFunction), a tester which provides very
  comprehensive tests for any `CDASolver` able to handle Quadratic Programs
  (such as `MILPSolver` and its derived classes `CPXMILPSolver` ,
  `SCIPMILPSolver` , `GRBMILPSolver` and `HiGHSMILPSolver`).

- [`ConvexMIQP`](MILPSolver/ConvexMIQP), the random convex MIQPs, with a
  positive definite or a singular Hessian, generated from a seed on which
  the `FASTQPAMILPSolver` is cross-checked against `GRBMILPSolver` and
  `CPXMILPSolver`, together with the check of its optimality conditions,
  and, on linear instances with equality rows, the feasibility pump of the
  `MILPRelaxationSolver` inside the `BranchAndXSolver` on each back-end,
  with the sources of its true solutions.

- [`ObjectiveWeight`](MILPSolver/ObjectiveWeight), the weight of the
  `Objective` of a Block in the `:MILPSolver`: a random tree of
  `AbstractBlock` with a weight on each `Objective` is checked against its
  twin, which has the coefficients already multiplied by the weights, with
  the `Solver` attached to the root and to a Block of the middle level, at
  first and after rounds of random changes of the `Objective`.

- [`BundleSolver`](BundleSolver), the testers of `BundleSolver` whose
  master problem is solved by `BDMinQuadSolver`, which is not one of its
  dependencies: the components computed at the stability centre at the
  beginning of `compute()` (bit 2 of `intFrcLstSS`), also with the lower
  bound kept through a change known in an interval, and at the returned
  point after a `kCutOff` (bit 0); it also has the ComputeConfig of
  `BundleSolver` that the other suites include, `BSCfg-prox.txt` and
  `BSCfg-Kelley.txt`.

- [`ml_bench.cpp`](ml_bench.cpp), the benchmark of the machine-learning
  driven `BundleSolver` against the plain one, over a split of the instances
  of `MMCFBlock` and of `UCBlock`: it is here, and not in the `test` of its
  module, because those two Block are not among the dependencies of
  `BundleSolver`.

### The Block

- [`BinaryKnapsackBlock`](BinaryKnapsackBlock): a tester of the eponymous
  `Block` for (mixed-integer) binary knapsack problems that cross-checks all
  its equivalent `Solver` (the core DP, the `BranchAndXSolver` in each
  exploration mode, with the greedy relaxation bracketing) against a standard
  `MILPSolver`, both on random instances and against the published optima of
  the curated Pisinger benchmark. `batch-pisinger` also runs the generic
  Frank-Wolfe tester on `K` copies of a knapsack, each with its dynamic
  programme as the Linear Minimization Oracle: no compact formulation
  describes the convex hull of a knapsack, so what the decomposition computes
  is a lower bound on the monolithic optimum and not the same number, which is
  what that battery checks.

- [`CapacitatedFacilityLocationBlock`](CapacitatedFacilityLocationBlock), a tester
  that can be used to test several things together within a slope scaling
  approach to the Capacitated Facility Location (CFL) problem where the
  continuous relaxation can be solved with either standard LP tools (a
  `MILPSolver`), or via a Min-Cost Flow relaxation cast as a `MCFBlock`
  and using custom `MCFSolver`, or, finally, via a Lagrange-friendly
  reformulation as a bunch of `BinaryKnapsackBlock`, so that a
  `LagrangianDualSolver` can be used to compute a stronger bound, and a
  second one that puts the ad hoc Benders decomposition the Block carries
  against the generic one of `BendersDecompositionSolver` on the same
  instance.

- [`MCFBlock`](MCFBlock): solve a `MCFBlock` with both a `MILPSolver` and a
  `MCFSolver` and compare the results. This is a test for `MCFBlock`,
  `MCFSolver`, `MILPSolver` and its derived classes (`CPXMILPSolver` and
  `SCIPMILPSolver`), as well as for some of the mechanics of the SMS++
  core library. The same suite hosts the generic Frank-Wolfe
  tester (`fw_test.cpp`): a "leaf" `Block` is read `K` times into a father
  `AbstractBlock` with a random `FRealObjective`, which is then solved both by
  a `FrankWolfeSolver` (using the `:Solver` registered to each sub-`Block` as a
  Linear Minimization Oracle) and by a monolithic `:MILPSolver`, cross-checking
  the two optima; here the leaves are `MCFBlock` and their oracle a
  `MCFSolver`, and a second tester runs the same comparison while the feasible
  region of a sub-`Block` changes. Their configurations are the `Father*` ones
  of the suite, flat beside those of every other `:Solver`, and their runs are
  in the batteries of the instances they are posed on, `batch-small` being the
  fast one, which walks every code path of the decomposition on the small
  instances of `MCFClassSolver`. A run attaches the reference and one
  `FrankWolfeSolver` per variant of the decomposition at once, and cross-checks
  the variants against one another as well.

- [`MMCFBlock`](MMCFBlock),
  a tester which provides  initial tests for `LagrangianDualSolver`,
  `LagBFunction`, any `CDASolver` able to handle `C05Function` in the
  `Objective` (such as `BundleSolver`), any `CDASolver` able to handle
  Linear Programs (such as `MILPSolver` and its derived classes
  `CPXMILPSolver` and `SCIPMILPSolver`), `MMCFBlock` and `MCFBlock`,
  as well as for quite a lot of the mechanics of the SMS++ core library. The
  suite holds a second tester, which provides initial tests for `MMCFBlock`
  (in particular, a way to retrieve/generate some sets of Multicommodity
  Min-Cost Flow instances) and any `Solver` able to handle Linear Programs,
  as well as for a few of the mechanics of the SMS++ core library.

- [`UCBlock`](UCBlock), a tester
  which provides initial tests for `LagrangianDualSolver`, `LagBFunction`,
  any `CDASolver` able to handle `C05Function` in the `Objective` (such as
  `BundleSolver`), any `CDASolver` able to handle Linear Programs (such as
  `CPXMILPSolver` and `SCIPMILPSolver`), the `UCBlock` set of `Block` for
  Unit-Commitment problems (including the pollutant budget constraints, both
  against PyPSA and on small instances with known optima, and the units that
  convert energy among carriers, `ConversionUnitBlock`, in
  `batch-conversion`, against PyPSA and against the known optima of
  multi-energy instances, with the unit solved also by its dynamic
  programs, and single scenarios of the EDF case Man0euVRE
  with the expansion in the `UCBlock`, in `batch-man0euvre`, against PyPSA),
  as well as for
  quite a lot of the mechanics of the SMS++ core library. The same suite runs
  `TUDPS_test`, which compares the specialised Dynamic Programming `:Solver`
  (`ThermalUnitExtDPSolver`, and `ThermalUnitDPSolver` with and without its
  search by bounds) with a `:MILPSolver` on some of the (many)
  different formulations `ThermalUnitBlock` supports, and the formulations
  with each other, the unit being read once per `BlockConfig` of the list
  that the battery gives with `-F`; its batches are in
  `batches-tub`, the batteries that walk the instances carrying one unit
  alone, thermal or nuclear. Each of them runs that family with every
  `:Solver` that applies to it: besides the dynamic programme against the
  `:MILPSolver`, the generic Frank-Wolfe tester (`fw_test.cpp`) on `K` copies
  of the unit, each with its Dynamic Programming `:Solver` as the Linear
  Minimization Oracle, against the perspective bound a `:MILPSolver` computes
  on the monolithic relaxation, with the same set of configurations, named the
  same way, as the other two suites this tester is built in. The same suite
  holds the generator of the scenarios of a unit commitment and the battery
  that reduces them, `batches-scenred/batch`, which runs it together with
  `TSSB_scenred_test` of the `TwoStageStochasticBlock` suite.

- [`InvestmentBlock`](InvestmentBlock), a tester that solves the investment
  problem defined by an `InvestmentBlock` (loaded from a netCDF file) with the
  configured `:Solver`; `batch-stochastic` and `batch-pypsa` also solve the
  inner Block of the modular instances by the recursive
  `LagrangianDualSolver` (`InnerBCfg-LD.txt`), i.e., an ad hoc Benders
  decomposition with a Lagrangian dual inside. The same suite holds the
  battery `batches-sddp/batch`, which runs no tester of its own but the tools
  `investmentblock_solver` and `sddp_solver`: at a fixed design it compares
  the value of an `InvestmentFunction` over an `SDDPBlock`, i.e., the mean of
  the simulations after the training, with the simulations of the same
  `SDDPBlock` by `sddp_solver`, stage by stage, on the toy instances that
  `gen_sddp_initud.py` writes, where a thermal unit with a minimum up time
  is started up at the end of a stage, or one with a minimum down time is
  shut down there; where the `InvestmentFunction` cannot pass the state, a
  known defect, its value is printed and not held to the reference; then the
  trainer of `sddp_solver` must refuse more simulations than the scenarios.
  The battery `batches-sddp/batch-pypsa` simulates by `sddp_solver` the
  `SDDPBlock`s of the PyPSA-Eur network, with HiGHS and with GUROBI on each
  stage, and holds their mean to the optimum of PyPSA with one stage, and
  to be no lower than it with four, and `batches-sddp/batch-man0euvre` does
  the same on the cases of Man0euVRE with one stage and with twelve; in both
  the cuts of the stages are trained again with the `LagrangianDualSolver`
  of the `UCBlock` of a stage in the backward pass (`SDDPSCfg-sddp-LD.txt`)
  and, in `batch-pypsa`, in both passes (`SDDPSCfg-sddp-LDf.txt`), and the
  policy of each training is held to the same checks. The
  battery `batches-design/batch` converts by the tool `design_converter`
  each network of the `UCBlock` archive written with the design in its units
  and lines into an `InvestmentBlock`, and holds its value to the PyPSA
  objective of the same network written by pypsa2smspp as an
  `InvestmentBlock` (`batches/ref-pypsa`, which `batch-pypsa` reads too).

- [`TwoStageStochasticBlock`](TwoStageStochasticBlock), a tester that loads a
  `TwoStageStochasticBlock` from a netCDF file, attaches one or two `:Solver`
  through a `BlockSolverConfig` and compares their results, and a second one
  that puts the three ways of solving the same two-stage stochastic investment
  problem one against the other, i.e., the extensive form, the generic Benders
  decomposition of `BendersDecompositionSolver` and the ad hoc one an
  `InvestmentBlock` over the whole `TwoStageStochasticBlock` carries, on
  instances of growing size. A third one measures what a scenario
  reduction costs: the instance is solved on the whole scenario set and on the
  `K` representatives each method of `ScenarioReductionSolver` picks, and the
  first-stage decision the reduced problem finds is put back into the whole
  set, so that what is reported is both the gap of the reduced problem and the
  implementation error of its decision. The last one, `TSSB_scenred_test`,
  reads whatever `TwoStageStochasticBlock` a file holds, reduces its
  scenarios with a method of `ScenarioReductionSolver` or with
  `CSSCScenarioReductionSolver` and reports the gap of the reduced problem;
  it registers no test of its own, being run by the `batches-scenred`
  batteries of the `UCBlock` and `CapacitatedFacilityLocationBlock` suites on
  the instances their generators write. Its `batch-planning` solves the
  stochastic planning tasks that `planning_stochastic_gen` writes out of a
  task of `PlanningBlock`, with uncertain costs, availability of the
  operators or initial state, and a prefix of the plan or the operators to
  build shared by the scenarios, by the MILP on the deterministic
  equivalent and by the Lagrangian dual over the scenarios.

- [`MultiStageStochasticBlock`](MultiStageStochasticBlock), a tester that loads
  a `MultiStageStochasticBlock` from a netCDF file, attaches a `:Solver`
  through a `BlockSolverConfig` and compares its result against a reference
  objective value; `batch-man0euvre` attaches two, HiGHS by the dual simplex
  and GUROBI on the deterministic equivalent of the trees of the cases of
  Man0euVRE, and compares them with each other too, and `batch-planning`
  does the same on the stochastic planning tasks of three stages that
  `planning_stochastic_gen` writes, as the continuous relaxation and as the
  integer problem.

- [`LukFiBlock`](LukFiBlock): a small main that loads a
  [LukFiBlock](https://gitlab.com/smspp/lukfiblock) from a stream and
  solves it with a `BundleSolver`; its battery `batches/batch` runs it on
  the 18 convex functions of known optimal value and checks the value.

- [`SVMBlock`](SVMBlock), a tester that cross-checks every `:Solver` that can
  train a Support Vector Machine on the same `SVMBlock`: the ad hoc
  `SMOSolver`, `LIBSVMSolver`, a `:MILPSolver` on either formulation the
  abstract representation can encode, and `LagrangianDualSolver` on the
  consensus structure, whose chunks it relaxes into one independent SVM each.
  It also changes the training problem under the `Solver` and checks that they
  keep agreeing after each change.

- [`SingleFlowDCRBlock`](SingleFlowDCRBlock), a tester of the eponymous
  `Block` for single-flow Delay-Constrained Routing problems: a random
  instance is built around a source-sink path whose delay the deadline is
  set from, so that the instance is always feasible and the deadline as
  tight as one wants it, and it is then solved by every `Solver` the
  `BlockSolverConfig` registers, typically a `:MILPSolver` on either of the
  two formulations of the problem and the `SingleFlowDCRBendersSolver`,
  cross-checking what they answer and the `Solution` each of them produces.

- [`HQPBlock`](HQPBlock), a tester of the `HQPBlock` of hierarchical
  (lexicographic) Quadratic Programs and of the `HQPSolver` that solves its
  levels one after the other with an inner `:MILPSolver`: one `HQPSolver`
  for each inner Solver (DAQP, qpOASES, MOSEK, Clarabel) and setting, all in
  the same `BlockSolverConfig`, is compared level by level with an
  independent implementation of the null-space approach, hence with all the
  others, on random and degenerate hierarchies built by the tester, on a
  step of Model Predictive Control that changes the data of the same Block,
  and on the instances that `HQPBlock` distributes; the proton cases of
  TROTS, the Radiotherapy Optimisation Test Set, are solved by MOSEK and
  Gurobi as inner Solvers, compared with each other and with the solution
  of TROTS, by a battery run by hand.

- [`CSPBlock`](CSPBlock), a tester of the `Block` of the constraint
  satisfaction and optimization problems of constraint programming, loaded
  from FlatZinc: every `Solver` of the `BlockSolverConfig`, the
  `FlatZincCSPSolver` running CP-SAT, Gecode and Chuffed through MiniZinc,
  is cross-checked against the others and against the known optima of the
  instances that `CSPBlock` distributes (RCPSP of PSPLIB, graph colouring,
  Golomb rulers and quasigroup completion).

- [`PlanningBlock`](PlanningBlock), a tester of the `Block` of the
  classical planning tasks in the finite-domain representation, loaded from
  the file `output.sas` of Fast Downward, with one `MCFBlock` per state
  variable: a `:MILPSolver` on the whole tree and a `LagrangianDualSolver`
  relaxing the rows that link the `MCFBlock`s and the operators are
  cross-checked on the continuous relaxations, which they both solve, and
  on the integer problem over a horizon, of which the Lagrangian dual is a
  relaxation, and the same `:MILPSolver` with a `BendersDecompositionSolver`
  on the star topology, whose master holds the center and whose
  subproblems are the leaves, on the tasks of the unit test of the module.
  Its `planning_sddp_gen` writes a task split into stages as an
  `SDDPBlock`, each stage a `PlanningBlock` with a future cost on its final
  state, and `batches/batch-sddp` trains the cuts by `sddp_solver` with
  linear stages solved by HiGHS: deterministic, the lower bound is the
  continuous relaxation over the whole horizon, and with random costs the
  value that CPLEX gives as well; by SDDiP, with the Lagrangian dual of the
  copy of the state in each stage, it is the cost of the optimal plan, and
  with random costs over two stages the expected cost of the policy, which
  the simulations give the same with the cuts in netCDF and in CSV.

### Posed on no Block in particular

- [`compare_formulations`](compare_formulations),  very simple tester for
  testing different formulations of some problem obtained by
  `BlockConfig`-uring in two different ways two copies of the same `:Block`
  and solving them with two copies of the same `:Solver`; next to it,
  `cross_check_test`, the unit test of the verdict of `cross_check()`.

- [`import_modules`](import_modules), built when `SMSpp_BUILD_MODULE` is
  `ON`: a program that imports the C++20 module of each SMS++ module in the
  build (`import smspp.ucblock;` and so on), names their main classes and
  gets a `Block` or a `Solver` of each one from the factory, so that a name
  that a module does not export stops the build and a factory registration
  lost through the import stops the run.

- [`pypsa_instances`](pypsa_instances), not a test: the Python scripts that
  write the instances of the batches converted from PyPSA networks by
  pypsa2smspp (those of `UCBlock`, `InvestmentBlock` and of the stochastic
  `Block`), and print their reference values.

The tests run as traditional command line executables. Most of the tests
can also run as a
[CTest](https://cmake.org/cmake/help/latest/manual/ctest.1.html) suite.


## Getting started

These instructions will let you build and run the SMS++ System Tests
on your system.

### Requirements

- See each test for its requirements.

### Build with CMake

Configure and build all the tests using CMake:

```sh
mkdir build
cd build
cmake ..
cmake --build .
```

With `-DSMSpp_TESTS_IMPORT=ON`, which needs the C++20 modules of SMS++
(`SMSpp_BUILD_MODULE`, i.e., Clang and Ninja), the testers import the modules
(`import smspp;`, `import smspp.ucblock;` and so on) instead of including
the headers, and the suite runs on them as on the others; the tester of
`InvestmentBlock`, built with OpenMP as its library, keeps the headers,
since a module is imported only with the flags it was built with.

### Build and install with makefiles

Carefully hand-crafted makefiles have also been developed for those unwilling
to use CMake. Makefiles build the executable in-source (in the same directory
tree where the code is) as opposed to out-of-source (in the copy of the
directory tree constructed in the build/ folder) and therefore it is more
convenient when having to recompile often, such as when developing/debugging
a new module, as opposed to the compile-and-forget usage envisioned by CMake.

Each of the executables in the individual folders has its own makefile which
includes the "main makefile" of the concerned modules, typically either
`makefile-c` including all necessary libraries comprised the "core SMS++" one,
or `makefile-s` including all necessary libraries but not the "core SMS++"
one (for the common case in which this is used together with other modules
that already include them). The makefiles in turn recursively include all the
required other makefiles, hence one should only need to edit the makefile
of each executable for compilation type (C++ compiler and its options) and it
all should be good to go. In a folder with more than one tester, `make` builds
the first and each other has a target of its own (`mirror`, `readwrite` and
`bds` in `SMS++/AbstractBlock`, `linearization` in `SMS++/BendersBFunction`);
`import_modules` has no makefile, since the C++20 modules it imports are
built by CMake only. In case some of the external libraries are not at
their default location, it should only be necessary to create the
`../extlib/makefile-paths` out of the `extlib/makefile-default-paths-*` for
your OS `*` and edit the relevant bits (commenting out all the rest).

Check the [SMS++ installation wiki](https://gitlab.com/smspp/smspp-project/-/wikis/Customize-the-configuration#location-of-external-libraries)
for further details.


## Usage

Each tester has an executable built in the corresponding directory (or in the
corresponding directory in the copy of the directory tree in the build/ folder
if you use CMake); look at the `README.md` in the folder and/or run it for
instructions. In several cases a (bash) batch is available to run
a default sequence of tests (this may take a while).

The testers that cross-check several `Solver` print, next to the value each
of them returns, its running time and, on Linux, the peak of the resident
memory of the process while it computed (by `/proc/self/status`, the peak
being brought down to the resident memory before each `Solver`), which
plays no part in the verdict. A `Solver` that has a solution owes a finite
bound on the side it is read on, whatever the tolerance `-E` declares for
it: a relaxation declared by `-R` the one on its side whatever its status,
any other `Solver` at least one of the two when it returns `kOK`. An
interval such as `[ -inf , inf ]`, which no comparison can contradict, then
makes the verdict `KO`.

A `Solver` that returns `kOK` is held to its tolerance on its value alone,
the upper end for a minimization problem and the lower one for a
maximization one, which has to be within it of the best opposite bound of
the others and of the reference; the other end, and the interval of a
relaxation, are held only to be valid, i.e., not to contradict the others
nor each other, since the accuracy of a `kOK` is not always proven on the
bounds (e.g., that of a `BundleSolver` after its ordinary stopping test,
whose bound may be looser than it, or `-inf`).

A field `r=k` of `-R` declares a relaxation that has to give the same bound
as the `k`-th `Solver` (1-based, in the order in which the `Solver` are
registered to the `Block`, as every position of `-R`), e.g., a Lagrangian
dual on copies of the sub-`Block` and the same dual on the sub-`Block`: when
both return `kOK`, the bounds on the side they bound the problem on must
agree within the larger of their tolerances, and the verdict is `KO`
otherwise.

In case you use CMake, you can see all the (bash) batch tests available by
running:

```sh
ctest -N
```

and run them all at one with:

```shell
ctest -V -C Release
```

or you can choose a specific one from the batch test list and run it with:

```sh
ctest -V -R <batch-test-name> -C Release
```

Every tester understands `-v [ level ]`, which asks for the log of each
round and, from level 2, for that of each `Solver`; a battery passes it to
the testers it runs when its shell variable `verbose` is set, e.g.,
`verbose=2 ctest -V -R <batch-test-name>` or `verbose=1 ./batch ...`.

Each test is also tagged, via CTest labels, with the modules it exercises, so
you can run all and only the tests relevant to one module with:

```sh
ctest -V -C Release -L <module>
```

This is what each module's continuous integration uses to run its own tests
(and only those) without referring to any test path. The map from each test to
its modules is kept in a single place, [`cmake/TestLabels.cmake`](cmake/TestLabels.cmake);
extend it when adding a test.

## Getting help

If you need support, you want to submit bugs or propose a new feature, you can
[open a new issue](https://gitlab.com/smspp/tests/-/issues/new).


## Contributing

Please read [CONTRIBUTING.md](CONTRIBUTING.md) for details on our code of
conduct, and the process for submitting merge requests to us.


## Authors

### Current Lead Authors

- **Enrico Calandrini**  
  Dipartimento di Informatica  
  Universita' di Pisa

- **Antonio Frangioni**  
  Dipartimento di Informatica  
  Università di Pisa

- **Donato Meoli**  
  Dipartimento di Informatica  
  Università di Pisa

### Previous Lead Authors

- **Rafael Durbano Lobato**  
  Dipartimento di Informatica  
  Università di Pisa

### Contributors

- **Federica Di Pasquale**  
  Dipartimento di Informatica  
  Università di Pisa

- **Ali Ghezelsoflu**  
  Dipartimento di Informatica  
  Università di Pisa

- **Enrico Gorgone**  
  Dipartimento di Matematica ed Informatica  
  Università di Cagliari

- **Niccolò Iardella**  
  Dipartimento di Informatica  
  Università di Pisa


## License

This code is provided free of charge under the [GNU Lesser General Public
License version 3.0](https://opensource.org/licenses/lgpl-3.0.html) -
see the [LICENSE](LICENSE) file for details.


## Disclaimer

The code is currently provided free of charge under an open-source license.
As such, it is provided "*as is*", without any explicit or implicit warranty
that it will properly behave or it will suit your needs. The Authors of
the code cannot be considered liable, either directly or indirectly, for
any damage or loss that anybody could suffer for having used it. More
details about the non-warranty attached to this code are available in the
license description file.
