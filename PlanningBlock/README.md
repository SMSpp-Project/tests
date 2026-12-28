# test/PlanningBlock

A tester of `PlanningBlock`, the `Block` of the classical planning tasks in
the finite-domain representation, read from the file `output.sas` that the
translator of Fast Downward writes.

The `BlockConfig` of `-B` gives the `PlanningBlock` one of its structures,
one `MCFBlock` per state variable and an `AbstractBlock` of the operators
linked by rows of the father: with no time index and the counts of the
operators (`BCfg-S.txt`), or over a horizon of 7 steps and the operators of
each step, binary (`BCfg-T.txt`) or continuous (`BCfg-T-LP.txt`). The
`BlockSolverConfig` `BSPar.txt` registers two `Solver`, whose answers are
cross-checked:

- a `:MILPSolver` on the abstract representation of the whole tree
  (`MILPCfg.txt`);

- the `LagrangianDualSolver` relaxing the rows of the father and solving
  the Lagrangian dual by a `BundleSolver` (`LDCfg.txt`), each `MCFBlock`
  getting the `MCFSolver` of `FlowBSCfg.txt` and the `AbstractBlock` the
  `:MILPSolver` of `OpBSCfg.txt` from the meta-`BlockSolverConfig`
  `SubBSPar.txt`.

The sub-`Block` have the integrality property, so that on a continuous
relaxation the two solve the same problem and have to agree; on the integer
problem the Lagrangian dual is a relaxation, which the battery declares with
`-R`, and the `:MILPSolver` gives the optimal plan, whose cost the battery
gives with `-r`.

With the star topology over 7 steps (`BCfg-Star.txt`) the father has
`Variable` of its own, the operators of the master, and `BSPar-Star.txt`
cross-checks the `:MILPSolver` with a `BendersDecompositionSolver`
(`BDSCfg.txt`) whose master is the father with its first sub-`Block`, the
flows of the center (`BDSMCfg.txt`), and whose subproblems are the leaves,
solved as linear programs (`BDSSCfg.txt`), which is exact once the master
is integer. The battery (`batches/batch`) runs the structures on the two
tasks of the unit test of the module, a gripper and a line, the star
topology on the gripper alone, since the line has a single variable.
It also runs the state equation, with and without the labels combined, and
the interesting patterns of at most two variables (`BCfg-S.txt`,
`BCfg-S-L.txt`, `BCfg-G2.txt`, `BCfg-G2-L.txt`) on the two tasks with
conditional effects of the unit test, lights and rotate, whose values are
2 and 2, 5 and 3, and the searches of `BSPar-PSS.txt` over these
structures, which find their optimal costs, 7 and 3, the cost
partitionings of `intPSSMaxSCP` over the projections alone; the
structures over a horizon refuse them. On the task with axioms of the unit
test, derived, only the primary variables move in the same structures,
the derived facts of the preconditions and of the goal dropped, and give 2,
and the searches of `BSPar-PSS.txt` find its optimal cost, 3.

`BCfg-G2-B.txt` shrinks the graph of each group of `BCfg-G2.txt` to its
coarsest bisimulation, with the same values, and `BCfg-S-P.txt` adds to
the state equation the pair rows of the default groups of kGroups (7 on
the gripper, 3 on the line), separated by the `:MILPSolver` of
`OpBSCfg.txt`, which the `:MILPSolver` of `BSPar-P.txt` adds until none
is violated (`intRelaxIntVars` 2 in `MILPCfg-sep.txt`); the Lagrangian
dual has no such loop, hence it is not there.

`BSPar-PSS.txt` compares the `PlanningSearchSolver` (`PSSCfg.txt`) with the
heuristics of `intPSSHeur`: the relaxation of the structure of the
`BlockConfig` in every state, by the `:MILPSolver` of `HeurBSCfg-LP.txt` or
by the Lagrangian dual of `HeurBSCfg-LD.txt`, lazy A* (and HDA* on two
workers) with the potentials of their dual solutions until a state is
selected, and the potentials alone, the same potentials also reweighted
into the tables of `intPSSDualTables` (alone, in lazy A* with the last dual
solution, and from the Lagrangian dual), and these maxed with the saturated
cost partitionings over the abstractions of the task (`intPSSMaxSCP`), the
lazy ones with the memo of the values of the relaxation (`intPSSLPMemo`).
The battery runs it with each
continuous relaxation above as the heuristic, against the cost of the
optimal plan; the solver stops with an error if a dual solution does not
bound the value of the relaxation in the states of the others.

The same file cross-checks them with `BranchAndXSolver` (`BXCfg.txt`),
whose inner Solver is the `PlanningRelaxationSolver` of the module: the
nodes are the prefixes of the plans, the children of a prefix the
operators that apply to the state it reaches, and its bound is its cost
alone (`PRSBSCfg.txt`) or plus the bound of the `:MILPSolver` of
`HeurBSCfg-LP.txt` from that state (`PRSBSCfg-LP.txt`), the states reached
by a costlier prefix being pruned (`PRSCfg.txt`); the enumeration is
best-first, depth-first, and depth-first on two workers. `HeurBSCfg-LP.txt`
is in additive mode, since the `PlanningRelaxationSolver` registers its
`:MILPSolver` to the `PlanningBlock` that the other Solver are registered
to.

`BCfg-S-V.txt` adds to the state equation a bound on the optimal cost and
the visit rows, which the battery gives `BSPar-PSS.txt` as one more
heuristic. `BCfg-S-LV.txt`, the integer state equation with the labels
combined, the visit rows and a bound on the optimal cost, and
`BCfg-C-LC.txt`, `kChoose` with integer counts over the systematic groups
of two variables completed by the cover and with the landmark rows, are run
by `BSPar.txt` with both `Solver` declared relaxations (`-R r`), whose
values must be at most the optimal cost, on the gripper, the line and three
tasks of the International Planning Competition in the test directory of
the module (childsnack pfile01, logistics98 prob32 and trucks p01, of
optimal costs 20, 20 and 13).

`BSPar-Stubborn.txt` compares the `PlanningSearchSolver` with the strong
stubborn sets of `intPSSStubborn` and without, with the saturated cost
partitionings over the abstractions of the task as the heuristic, by A*
and by HDA* on two workers, and no inner Solver; the battery runs it on two
small tasks of the IPC in `instances/` (p03 of elevators-opt08-strips and
probLOGISTICS-11-0 of logistics00, translated by Fast Downward), against
their optimal costs.
