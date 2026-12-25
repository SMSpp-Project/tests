# test/GeneralizedAssignmentBlock

A tester of `GeneralizedAssignmentBlock`, the `Block` of the Generalized
Assignment Problem: N jobs are assigned to M agents, each job to exactly one
agent, each agent within the capacity of its resource, so as to minimize the
total cost.

An instance is loaded into a `GeneralizedAssignmentBlock`, whose sub-`Block`
are the minimization `BinaryKnapsackBlock` of the agents. It is then solved
by every `Solver` that the `BlockSolverConfig` registers to it, and what
they answer is cross-checked:

- a `:MILPSolver` on the abstract representation of the whole tree, within
  a time limit of 60 seconds (`MILPCfg.txt`), which gives an interval that
  contains the optimum, if not the optimum itself;

- the `LagrangianDualSolver`, relaxing the assignment constraints, whose
  multipliers are free since they are equalities, and solving the
  Lagrangian dual by a `BundleSolver` (`LDCfg.txt`), each
  `BinaryKnapsackBlock` getting its `Solver` by classname from the
  meta-`BlockSolverConfig` `SubBSPar.txt`, i.e., the
  `CoreDPBinaryKnapsackSolver` of `KnapBSCfg.txt`. The problem being an
  integer one, the Lagrangian dual is a relaxation of it, which the battery
  declares with `-R`: its lower bound has to stay below the value of the
  best solution that the `:MILPSolver` finds;

- the same `LagrangianDualSolver` with a `SubGradSolver` as the inner
  `Solver` (`LDCfg-SG.txt`), which is also a relaxation and is held to the
  same bound; a build without `SubGradSolver` leaves it out of the
  cross-check;

- the first `LagrangianDualSolver` three more times, the
  `CoreDPBinaryKnapsackSolver` of the knapsacks being set by
  `KnapBSCfg-<x>.txt` through `SubBSPar-<x>.txt` and `LDCfg-<x>.txt`: with
  4 solutions that the bundle fetches at each iteration (`ksol`), stopping
  at the cutoffs that the `LagBFunction` passes on from the targets of the
  bundle (`cut`), and within the accuracy that it passes on (`eps`); each
  is a relaxation held to the same bound.

- the `RepairGeneralizedAssignmentSolver`, a heuristic that turns the point
  the `Variable` hold into a feasible assignment by a greedy construction
  and a local search with shift and swap moves (`RepairCfg.txt`), whose
  upper bound has to stay above the lower bounds of the others;

- the same `RepairGeneralizedAssignmentSolver` going on, after the shift
  and swap moves, over the ejection chains of up to 5 jobs, each job moving
  only to the 10 agents of smallest reduced cost (`RepairCfg-EC.txt`), so
  that the line of the battery puts the two heuristics side by side;

- the same going on, after the ejection chains, with 20 iterations of path
  relinking between the best assignment and a pool of the 10 best ones
  (`RepairCfg-PR.txt`); it starts from the assignment the `Variable` hold,
  if they hold one, and it prices the candidates by the duals of the
  assignment constraints, if there are any;

- a `PrimalProximalHeur` on the same Lagrangian dual, a few proximal
  iterations within 10 seconds, whose primal recovery is the
  `RepairGeneralizedAssignmentSolver` of `RepairBSCfg.txt` in place of a
  restricted MIP (`PPHCfg.txt`);

- a `BranchAndXSolver` whose nodes are solved by a
  `LagrangianDualRelaxationSolver`, the `PrimalProximalHeur` above with the
  same recovery at every node (`intHeurFreq` 1) and the branching by fixing
  the jobs of each agent in its `BinaryKnapsackBlock`, within 10 nodes
  (`BXCfg.txt`, `InnerBSCfg-LD.txt`, `LDRSCfg.txt`); a build without
  `BranchAndXSolver` leaves it out of the cross-check;

- the same `BranchAndXSolver` keeping its tree across the calls of
  `compute()` (`intReoptimize`), and by the work stealing scheme on 4
  workers, keeping its tree (`intBnXIncremental`) and from scratch;

- the same `BranchAndXSolver` whose heuristic starts the primal recovery
  from the best assignment found so far (`intRecoveryStart` of
  `PrimalProximalHeur`, `intStart` of the repair heuristic) and prices it
  by the current multipliers, written as the duals of the assignment
  constraints (`intRecoveryPrices`, `intPrices`), and solves the
  restricted problem of the fixing penalties at the root only
  (`intPenaltyRecoveryOnce`), in `InnerBSCfg-LD-rec.txt` and
  `RepairBSCfg-imp.txt`;

- the same `PrimalProximalHeur`, which after the Lagrangian dual also
  solves the restricted problem of the fixing penalties, the 40% of the
  binaries of smallest penalty at 1 kept free and the others fixed, by the
  `:MILPSolver` of `PenRecBSCfg.txt` (`PPHCfg-pen.txt`), and the same
  keeping free the 20% of largest value in the convexified solution, ties
  by penalty (`intPenaltyRecoveryOrder` 1), in `BSPar.txt`.

The usage of the executable is the following:

       ./GeneralizedAssignmentBlock_test [options] <file>
       -r, --ref <value>        the optimum of the instance [none]
       -K, --modseq <k[,seed[,kind]]>
                                after the first solve, k steps of random
                                Modification, each solved again [0,1,cb]

plus the options that every SMS++ tester understands (`--help` lists them
all). The instances are the OR-Library ones of types A, B, C and D, in
`data/txt` of GeneralizedAssignmentBlock.

A step of `-K` makes one to three changes, each of the cost of a job for an
agent (`c`) or of the capacity of an agent (`b`), in the
`BinaryKnapsackBlock` of the agent; the generator of step `s` is seeded with
`seed + s`. After each step all the `Solver` are computed again and
cross-checked, and for each `BranchAndXSolver` a line gives the nodes it
evaluated and what it did of the tree it kept. The costs that
`get_Costs()` gives are those loaded, which the
`RepairGeneralizedAssignmentSolver` reads, so `c` is only for the `Solver`
that read them in the sub-`Block`.

The battery `batches/batch` runs the tester on each of the 24 instances,
on the 12 with 100 jobs when `CI` is set, each followed by 5 steps of `-K`
changing the capacities, 2 in CI and there only on the instances of 5
agents.
