# test/MultiKnapsackAssignBlock

A tester of `MultiKnapsackAssignBlock`, the `Block` of the Multiple Knapsack
Assignment Problem: N items, partitioned into R classes, are placed in M
knapsacks, each of which is given at most one class and only holds items of
that class within its capacity, so as to maximize the total profit.

An instance is loaded into a `MultiKnapsackAssignBlock`, whose sub-`Block`
are the `BinaryKnapsackBlock` of the pairs of a knapsack and a class. It is
then solved by every `Solver` that the `BlockSolverConfig` registers to it,
and what they answer is cross-checked:

- a `:MILPSolver` on the abstract representation of the whole tree, within
  a time limit of 60 seconds (`MILPCfg.txt`), which gives an interval that
  contains the optimum, if not the optimum itself;

- the `LagrangianDualSolver`, relaxing the constraints that link the
  sub-`Block` (each item in at most one knapsack, each knapsack given at
  most one class) and solving the Lagrangian dual by a `BundleSolver`
  (`LDCfg.txt`), each `BinaryKnapsackBlock` getting its `Solver` by
  classname from the meta-`BlockSolverConfig` `SubBSPar.txt`, i.e., the
  `CoreDPBinaryKnapsackSolver` of `KnapBSCfg.txt`. The problem being an
  integer one, the Lagrangian dual is a relaxation of it, which the battery
  declares with `-R`: its upper bound has to stay above the value of the
  best solution that the `:MILPSolver` finds;

- the same `LagrangianDualSolver` with a `SubGradSolver` as the inner
  `Solver` (`LDCfg-SG.txt`), i.e., the deflected subgradient method of the
  Volume algorithm, which is also a relaxation and is held to the same
  bound; a build without `SubGradSolver` leaves it out of the cross-check;

- the first `LagrangianDualSolver` three more times, the
  `CoreDPBinaryKnapsackSolver` of the knapsacks being set by
  `KnapBSCfg-<x>.txt` through `SubBSPar-<x>.txt` and `LDCfg-<x>.txt`: with
  4 solutions that the bundle fetches at each iteration (`ksol`), stopping
  at the cutoffs that the `LagBFunction` passes on from the targets of the
  bundle (`cut`), and within the accuracy that it passes on (`eps`); each
  is a relaxation held to the same bound;

- the `BranchAndXSolver` whose nodes are solved by the
  `LagrangianDualRelaxationSolver` on the Lagrangian dual of `LDCfg.txt`,
  with the accuracy of its inner `BundleSolver` in `ISCfg-LD.txt`
  (`LDRSCfg-master.txt`, `BXCfg.txt` and `BXBSCfg.txt`), depth-first and within
  the same time limit as the `:MILPSolver`, the bounds of the branching
  becoming dual pairs of the `LagBFunction`: it solves the problem itself,
  and the interval it gives has to meet that of the `:MILPSolver`;

- the same `BranchAndXSolver` with `intDeltaCutOff` in its
  `LagrangianDualRelaxationSolver` (`BXCfg-delta.txt` and
  `BXBSCfg-delta.txt`), which fences a node by the change of the costs
  since its last solve; in a single solve no node is solved twice, and it is
  held to the same interval.

- the `R3BSolver` that solves a copy of the `MultiKnapsackAssignBlock` in
  the surrogate formulation of Lalonde, Cote and Gendron (INFORMS Journal on
  Computing, 2022), chosen by the structure of the `BlockConfig`
  `MKABCfg-srg.txt`, by the same `LagrangianDualSolver` (`R3BSCfg-srg.txt`
  and `MKABSCfg-srg.txt`): the profits go on the variables t_j of one more
  `BinaryKnapsackBlock` with all the items and the sum of the capacities,
  linked to the x by the constraints t_j <= sum_i x_ij, which are relaxed as
  well. In theory its Lagrangian dual is not weaker than the one above; it
  is declared a relaxation with `-R` and held to the same bound.

The usage of the executable is the following:

       ./MultiKnapsackAssignBlock_test [options] <file>
       -r, --ref <value>        the optimum of the instance [none]

plus the options that every SMS++ tester understands (`--help` lists them
all). The instances are those of the module, in `data/txt` of
MultiKnapsackAssignBlock, which CMake downloads from the GitLab Package
Registry of the module (the fixture `extract_mkab_txt`).

The battery `batches/batch` runs the tester on each of the 12 instances,
or on the 6 with 50 items when `$CI` is set.


## Lagrangian Branch-and-Bound

The configurations follow `UCBlock/BSPar-BX.txt`, `BXLDCfg.txt` and
`LDRSCfg.txt`. `BSPar-BX.txt` compares `BranchAndXSolver` (using
`LagrangianDualRelaxationSolver` at every node) with `GRBMILPSolver` on the
integer problem. Both have a 120-second budget and one search/MIP thread.
The search is depth-first; branching chooses the most fractional binary
variable and fixes it in its subproblem. All binary groups are eligible.
The exact knapsack solvers are retained from the existing Lagrangian tests.

`LDRSCfg.txt` disables the proximal penalty and performs one unpenalized
solve per node; `ISCfg-LDRS.txt` gives that solve up to 10000 bundle
iterations. `intMaxIter` in these two files has different meanings: primal
recovery iterations in the former, bundle iterations in the latter.
The bundle size and absolute residual stopping criterion follow UCBlock.
These are starting settings for experiments, not tuned performance results.

`BSPar-LDRS.txt` instead compares the root relaxation with the monolithic
MIP. Its first solver solves a relaxation: its other-side bound and its
convexified solution must not be interpreted as an integer incumbent.
Use `get_true_lb()`, `get_true_ub()` and the true-solution methods when
reading integer results directly from `LagrangianDualRelaxationSolver`.

The configuration files and their references are relative to this directory;
run here or provide this directory as the configuration prefix. They require
`BranchAndXSolver`, `LagrangianDualSolver`, `BundleSolver`,
`BinaryKnapsackBlock`, and the Gurobi backend of `MILPSolver` (also used by
the existing `MPBCfg.txt`). Changing only the reference MIP solver does not
change the backend of the bundle master.

From this directory, using a CMake build in `../../build`:

```sh
../../build/tests/MultiKnapsackAssignBlock/MultiKnapsackAssignBlock_test \
  -S BSPar-BX.txt path/to/instance.txt

../../build/tests/MultiKnapsackAssignBlock/MultiKnapsackAssignBlock_test \
  -S BSPar-LDRS.txt -R r, -E inf, path/to/instance.txt
```

The second command declares solver 1 a relaxation and only checks its bound
for consistency with the MIP; this is a maximization, so the Lagrangian
bound is an upper bound. The first command compares the integer searches
and needs no relaxation flag. Build `MultiKnapsackAssignBlock_test` with
`MultiKnapsackAssignBlock` and `BranchAndXSolver` enabled.

## Nested RABaX with incremental knapsack oracles

The two batteries below use RABaX (`BranchAndXSolver`) at both levels:

```text
BranchAndXSolver (outer MKAP tree, serial DFS)
  LagrangianDualRelaxationSolver + BundleSolver
    BinaryKnapsackBlock (one per knapsack/class)
      BranchAndXSolver (integer oracle, serial DFS)
        GreedyRelaxationBinaryKnapsackSolver (intIncremental = 1)
```

Run from the project root, with the makefile-built tester:

```sh
verbose=1 bash tests/MultiKnapsackAssignBlock/batches/batch-rabax-ld-incr-dfs \
  tests/MultiKnapsackAssignBlock/MultiKnapsackAssignBlock_test \
  BSPar-rabax-ld-incr-dfs.txt rabax-ld-incr-dfs.log

verbose=1 bash tests/MultiKnapsackAssignBlock/batches/batch-rabax-ld-incr-dfs-master \
  tests/MultiKnapsackAssignBlock/MultiKnapsackAssignBlock_test \
  BSPar-rabax-ld-incr-dfs-master.txt rabax-ld-incr-dfs-master.log
```

An explicit executable path is resolved relative to the launch directory;
configuration filenames and relative log paths are relative to this suite.
For a CMake build, give `build/tests/MultiKnapsackAssignBlock/MultiKnapsackAssignBlock_test`
instead. Build the tester with `MultiKnapsackAssignBlock` and
`BranchAndXSolver` enabled. The data are downloaded by the
`extract_mkab_txt` target; `MKAP_DATA_DIR` can point to an existing dataset.
These computational batteries are run manually and are not added to the
ordinary CTest battery.

The first batch uses `intApplyStrategy 1` (fixings in the subproblems); the
second uses `intApplyStrategy 0` (branching bounds dualized in the master).
Both compare the outer integer search against Gurobi, so neither top-level
solver is declared a relaxation. The tester checks the compatibility of
the returned bounds and each solver's claimed accuracy, and the battery
stops on a failing cross-check. This does not prove correctness of every
individual branch or replace comparison against a known optimum (`-r`).

Each battery covers the 12 distributed instances by default. For a first
run on just one instance, prefix the command with:

```sh
MKAP_ITEMS=50 MKAP_CASES=r2-m4 MKAP_CORRELATIONS=u
```

The filters accept space-separated lists. `verbose=1` prints solver bounds
and timing; `verbose=2` also prints solver parameters. The outer search and
the monolithic MIP each have a five-hour budget (`dblMaxTime 18000`).
Each inner knapsack RABaX call has a five-minute limit (`dblMaxTime 300`),
no node-count limit, and relative/absolute gap tolerances of `1e-9`.
A time-limited oracle may return a bound interval without proving the
knapsack optimum. `LagBFunction` forwards the solver status and exposes
both estimates; a timed-out oracle must not be read as an exact solution.
The outer budget is checked between nodes and can therefore be exceeded
while a node relaxation is still running. These budgets apply per instance
and per oracle call, respectively, rather than to the entire battery.
The long MIP budget is set by `MILPCfg-rabax.txt`; the original
DP-baseline configurations retain their 120-second budget.
`intReoptimize 0` starts a fresh inner tree for each oracle call: the
incremental feature concerns the greedy fill across DFS fixings, not reuse
of the whole tree after Lagrangian cost changes.

Configuration files are self-contained within this suite. Starting from
`BSPar-rabax-ld-incr-dfs.txt` (or its `-master` counterpart), the outer
`BXLDCfg-rabax-incr-dfs*.txt` selects `InnerBSCfg-BX-LD-rabax-incr-dfs*.txt`,
which registers the corresponding `LDRSCfg-rabax-incr-dfs*.txt`. Its
`SubBSPar-rabax-incr-dfs.txt` map assigns the knapsack blocks to
`KnapBSCfg-rabax-incr-dfs.txt`, configured by `KnapBXCfg-incr-dfs.txt` and
`InnerBSCfg-Knap-incr.txt` / `GRCfg-incr.txt`. The original `BSPar-BX.txt`
continues to use the CoreDP oracle as a separate baseline.
