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
  (`LDRSCfg.txt`, `BXCfg.txt` and `BXBSCfg.txt`), depth-first and within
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
