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
gives with `-r`. The battery (`batches/batch`) runs the three structures on
the two tasks of the unit test of the module, a gripper and a line.
