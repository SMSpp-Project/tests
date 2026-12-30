# test/MMCFBlock

This directory hosts the testers of `MMCFBlock`, the first two sharing the
same instance data (retrieved / generated as described below):

- `MMCF_test`, which loads an instance in a `MMCFBlock`, solves it and
  cross-checks the result against the entirely different `MMCFCplex` solver;
- `MMCFBlock_test`, which loads the same instance and cross-checks every
  `Solver` of its `BlockSolverConfig` (a `:MILPSolver` and a
  `LagrangianDualSolver`) against each other;
- `MMCFND_test`, for `MMCFNetworkDesignBlock`;
- `MMCFMaxMin_test`, for the max-min fair rates of `MMCFMaxMinSolver`, and
  `MMCFMaxMin_unit_test`, for its parameters.

## `MMCF_test` (vs the `MMCFCplex` reference)

A tester which provides initial tests for `MMCFBlock` and any `Solver`
able to handle Linear Programs (such as `MILPSolver` and its derived
classes `CPXMILPSolver`, `SCIPMILPSolver` and `GRBMILPSolver`), as 
well as for a few of the mechanics of the "core" SMS++ library.

This executable, given the filename and (optionally) filetype of one
Multicommodity Min-Cost Flow (MMCF) in one of the several supported file
formats, reads the instance in a `MMCFBlock` and solves it with a
`:MILPSolver` (or whatever appropriate solver the `BlockSolverConfig`
described by `BSPar-ref.txt` dictates). It then loads the same problem with
the entirely different solver `MMCFCplex` and again solves it, comparing
the results (and printing the running time).

The usage of the executable is the following:

        ./MMCF_test file_name [typ]
        typ = s*, c, p, o, d, u, m (lower or uppercase)

Its batch is `batch-ref`. A batch file is provided that runs the test on a
largish set of
MMCF instances (but not very large ones, so that the tests does end
in reasonable time). These instances are supposed to be in the `data/`
folder, but they need to be downloaded / generated before. The `gen/`
folder contains a `genbatch` which curls the instances from the
[COMMALAB site](https://commalab.di.unipi.it/datasets/mmcf) and
generates another set with the included Mnetgen random generator
(also available at that page with instructions for generating even
larger ones if required). The download (but not the generation) is
also automatically done when installing the repo with CMake.

All the tests passing confirms that `MMCFBlock` correctly loads the
MMCF instances from file, and that no regressions have been done for
the tested modules, in particular for the used `CDASolver`.

## `MMCFBlock_test` (solver cross-check)

A tester which provides initial tests for `LagrangianDualSolver`,
`LagBFunction`, any `CDASolver` able to handle `C05Function` in the
`Objective` (such as `BundleSolver`), any `CDASolver` able to handle
Linear Programs (such as `MILPSolver` and its derived classes
`CPXMILPSolver`, `SCIPMILPSolver` and `GRBMILPSolver`), `MMCFBlock`
and `MCFBlock`, as well as for quite a lot of the mechanics of the
"core" SMS++ library.

This executable, given the filename and (optionally) filetype of one MMCF
instance, reads it in a `MMCFBlock` with the `BlockConfig` of `-B` and solves
it with the `Solver` of the `BlockSolverConfig` of `-S` (e.g. `BSPar.txt`, a
`:MILPSolver` and a `LagrangianDualSolver`), comparing the results (and
printing the running time).

        ./MMCFBlock_test file_name -B blockcfg -S solvercfg [-t typ]
                         [-w wprnt] [-e epochs] [-E eps] [-v N]
                         [-K k[,seed[,kind]]]
        typ = s*, c, p, o, d, u, m (lower or uppercase)
        wprnt: what to print to file, bit-wise: 1 duals, 2 primal,
               4 time & objective value [0]
        epochs: times the instance is re-solved, overriding the
                intNTrainRounds of the inner Solver [1]
        -K: after the first solve, k steps each changing the demand of a
            commodity (kind d), by a factor in [0.8, 1], every Solver
            being solved again and compared with the first after each

With `-K`, at the end the entries of the global pools of the `LagBFunction` of
each `LagrangianDualSolver` that followed the new deficits, and those that
were deleted, are printed, with no check on them.

Its batches are `batch`, `batch-c`, `batch-k`, `batch-m`, `batch-s` and
`batchML`, over
the same `data/` set. Its makefile is `makefile-xcheck`. All of them but
`batch-k` use `BPar.txt`, i.e. the flow formulation with one `MCFBlock` per
commodity. The subproblems of the `LagrangianDualSolver`, i.e., the `MCFBlock`
of the commodities, are solved by a `:MILPSolver` (`BSPar.txt`), by
`MCFSolver< MCFSimplex >` (`BSPar-2S.txt`, when `MCFClassSolver` is in the
build) or by the network simplex of `MCFLemonSolver` (`BSPar-lemon.txt`), and
`batch-c` runs every instance with the first and the last (it is a test only
when `MCFLemonSolver` is in the build, as `batchML` only with
`BundleSolverML`). `batch-k` is the one exercising the knapsack formulation,
with one `BinaryKnapsackBlock` per arc, which it asks for in the structure
`Configuration` of the `BlockConfig` [see `Block::set_structure()`] since the
tree of sub-`Block` of a `MMCFBlock` is entirely a modelling choice. It only
runs a handful of named instances, the knapsack formulation being much harder
to solve than the flow one.

`batch-s` runs the four smallest Canad instances with `BSPar-2S-sides.txt`
and `-K 5,1,d` (it is a test only when `MCFClassSolver` and
`BDMinQuadSolver` are in the build). Its three `Solver` are a
`HiGHSMILPSolver`, the reference, and two `LagrangianDualSolver` with
`LDCfg-BDMQ.txt`, i.e., `LDCfg.txt` with the master problem solved by
`BDMinQuadSolver` instead of the `GRBMILPSolver` of `MPBCfg.txt`, so that no
Gurobi is needed; the third one also has the global pools of its
`LagBFunction` follow the new deficits (`str_LagBF_CCfg LBFCfg.txt`, i.e.,
`intPoolSides 1` and the tolerance of `LBFChkCfg.txt`) and the stability
centre computed at the beginning of each `compute()` (bit 2 of
`intFrcLstSS`). The log is that of the third one, the last registered, and
the two `LagrangianDualSolver` have `int_LDSlv_iBCopy` 0, hence they work on
the same `MCFBlock` of the commodities in turn. Without HiGHS the first row is
dropped [see `drop_missing_Solvers()`], and the other two are only compared
with each other.

All the tests passing confirms that no regressions have been done for the
tested modules, in particular for the used `Solver`.


## `MMCFND_test` (Network Design formulations)

A tester for `MMCFNetworkDesignBlock`: it reads one Canad instance once per
formulation of `-F`, each a pair of its `BlockConfig` and its
`BlockSolverConfig`, and every `Solver` of every formulation must give the
optimal value of the first `Solver` of the monolithic one; then, at random
designs `y`, the Benders cut must be below the cost of the flow there:

        ./MMCFND_test -F NDForm.txt [-t typ] [-r samples] [-e seed] \
                      [-g gap] instance

Its batch is `batch-nd`, on the p33 instance with its first 3 and 5
commodities (`data-nd`), and its makefile `makefile-nd`. `NDForm.txt` has the
monolithic formulation and the arc one solved by a `:MILPSolver`, and the
Benders one by a `:MILPSolver` whose cuts come from a `LagrangianDualSolver`;
where the build has the `BranchAndXSolver`, `NDForm-BX.txt` takes its place,
whose arc formulation is also solved by it (`BSPar-ND-Arc-BX.txt`), with the
`LagrangianDualRelaxationSolver` of `LDRSCfg-ND.txt` at its nodes: one
knapsack per arc [see `intRecursive`] and branching upon the design
variables alone.

## `MMCFMaxMin_test` (max-min fair rates)

A tester for `MMCFMaxMinSolver`: it reads an `MMCFBlock` out of a netCDF
file, computes the max-min fair rates of its pairs of an origin and a
destination with every `Solver` of the `BlockSolverConfig` of `-S` and
compares them with the reference rates of `-a` (one per line, in the order
of `MMCFMaxMinSolver::get_rates()`), up to the relative gap of `-g`; with
`-w prefix` the rates of the i-th `Solver` are written to `prefix.i`:

        ./MMCFMaxMin_test -S BSPar-MMF.txt -a rates [-g gap] [-w prefix] \
                          [-k checkcfg [-q levels]] instance.nc4

With `-k MMFCfg.txt` each run is also checked level by level by the
Linear Programs of the linear algorithm (`MMCFMaxMinSolver::max_level()`):
every level has to be routable given the rates below it, less
`dblLevelTol`, and within `dblLevelTol` of its max-min value given them,
and all the rates together have to be routable; the check binds the
inexact Newton method (`intSearch` 2 with `dblNewtonAcc` positive), whose
rates are then not compared with those of `-a`, and with `-q` the levels
listed (from 0) have to fail, and only them. A Solver with the archive of
certificates and a cutoff (`intNewtonArchive` and `dblNewtonSigma`
positive) has also to reject no certificate and, with a
`LagrangianDualSolver` inside that has solved at least twice and whose
global pools follow the sides (`intPoolSides` of `LagBFunction`), to have
moved some entries of them to the new deficits.

Its batch is `batch-mmf`, its makefile `makefile-mmf`. `BSPar-MMF.txt` has
ten `MMCFMaxMinSolver` (`MMFCfg.txt`): the linear and the binary and linear
algorithm with the Linear Programs solved by HiGHS (`MMFLPBSCfg.txt`) and by
Gurobi (`MMFLPBSCfg-GRB.txt`), the linear one with the barrier of Gurobi
without crossover (`MMFLPBSCfg-GRB-bar.txt`) and with the Lagrangian
decomposition of `MMFLDBSCfg.txt` (`LDCfg.txt` with the components down to
the `MCFBlock`), and the linear one with HiGHS from scratch (`intScratch`,
a new inner `Solver` for each Linear Program, which takes the same Linear
Programs and more iterations), and the Newton method on the Lagrangian dual
of the capacities (`intSearch` 2), with the slack copy solved by HiGHS and
by the Lagrangian decomposition of `MMFLDBSCfg-cap.txt`, whose components
are the uncapacitated `MCFBlock` of the commodities (`LPBSCfg-F.txt`) and
whose master problem is solved by `BDMinQuadSolver`, and the inexact
Newton method of `MMFCfg-N10.txt`, whose slack copy is solved by the
Lagrangian decomposition of `MMFLDBSCfg-cap-sides.txt`, with the global
pools that follow the deficits and the components first computed at the
stability centre, and whose levels left open are closed by the Linear
Program of HiGHS (`intNewtonClose` 2). `BSPar-MMF-close1.txt` has the
same and the one that closes them at their lower bound (`intNewtonClose`
1), to be run once on `toy-u1` with `-k MMFCfg.txt`, where the second
fails the check. The Solvers whose
inner `Solver` is not in the build (those of Gurobi in a build without it)
are skipped, those whose inner `Solver` needs one that is not (the last one
in a build without `BDMinQuadSolver`) are left out with a warning, and
each line gives the time of `compute()`. The instances in
`data-mmf` are NCFlow topologies (`toy-network`,
`toy-network-2`, `toy-network-3`, `b4-teavar`) with traffic matrices drawn
by the generators of NCFlow, capacity 1000 on every arc, converted by
`MMCFBlock/tools/ncflow2nc4.py` with a commodity per pair and (the `-o`
ones) per origin; their `.rates` are those of the exact algorithm of Danna
et al. in the code of Soroush (Namyar et al., NSDI 2024) with Gurobi, given
all the simple paths of each pair, so that its path formulation is the arc
formulation of `MMCFBlock`.

`MMCFMaxMin_unit_test` (`makefile-mmfu`) checks, on an `MMCFMaxMinSolver`
of the factory with no Block, the default, index and name of each
parameter of the Newton method, that `set_par()` gives it back and rejects
the values out of range, and that every version of `set_par()` and
`get_*_par()` is in view.


## The benchmark of the machine-learning driven bundle

`MMCFBlock_ML_bench` trains and measures `BundleSolverML`, the bundle solver
that predicts the proximal parameter `t` with a small neural network, on the
instances of this Block. The harness is the generic one,
[`ml_bench.cpp`](../ml_bench.cpp), the same the suite of `UCBlock` builds on
its own instances; it is built only where Torch is, `BundleSolverML` being
built into `BundleSolver` only in that case, and it is run by hand, being a
measurement and not a check.

The instances are not in the repository, they are a separate download and have
to stay such: `<data-dir>` is where they are. The train, validation and test
splits are here instead, in [`splits-mnetgen`](splits-mnetgen), 172 instances
to train on, 21 to validate and 23 to test, since they are small and are what
makes a run reproducible.

Train a network on the training split and write the weights:

    MMCFBlock_ML_bench train <split> <data-dir> <block-cfg> <ml-cfg> \
                   -o <weights> [-e <epochs>]

`<ml-cfg>` must set `intMLTrainOnline` to 1, otherwise `train` stops with an
error: the harness applies the configuration files as they are and never
changes a parameter on its own. `BSPar-ML-K.txt` keeps it at 0 because it is
the B side of `compare`; `BSPar-ML-K-train.txt` is the same configuration
with the online training on (both take their `ComputeConfig` from
`LDCfg-ML-K.txt`).

Compare two solver configurations over the same split:

    MMCFBlock_ML_bench compare <split> <data-dir> <block-cfg> <cfg-A> <cfg-B>
\
                     [-r <weights>] [-o <results.csv>]

`-c <dir>` prefixes the configuration files, `-r <file>` gives the B side the
weights a training run wrote (without it, B runs untrained), and `-t <c>`
reads the instances in the text formats of this module ('m' for Mnetgen, 'p'
for JLF) instead of netCDF.

The two configurations that measure what the network is worth are
`BSPar-ML-K.txt`, the bundle with the machine-learning component, and
`BSPar-K.txt`, whose last Solver is the same setup without it.


## Authors

- **Antonio Frangioni**  
  Dipartimento di Informatica  
  Università di Pisa

- **Enrico Gorgone**  
  Dipartimento di Matematica ed Informatica  
  Università di Cagliari


## License

This code is provided free of charge under the [GNU Lesser General Public
License version 3.0](https://opensource.org/licenses/lgpl-3.0.html) -
see the [LICENSE](LICENSE) file for details.
