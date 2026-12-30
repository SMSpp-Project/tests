# test/CSPBlock

A tester of `CSPBlock`, the `Block` of the constraint satisfaction and
optimization problems of constraint programming, which is loaded from a
file in (a subset of) the FlatZinc format.

The instance is loaded into a `CSPBlock` and solved by every `Solver` that
the `BlockSolverConfig` registers to it, and what they answer is
cross-checked, against one another and against the optimum of the instance.
`BSPar.txt` registers three `FlatZincCSPSolver`, which hand the problem to
CP-SAT, Gecode and Chuffed through MiniZinc, each within 30 seconds; their
ComputeConfig is the `config/FlatZincCfg.txt` of CSPBlock, which they read
as `../../CSPBlock/config/FlatZincCfg.txt` with that time limit as an
override. A `Solver` stopped by it is held to the bound of the solution it
has found, if any.

The usage of the executable is the following:

       ./CSPBlock_test [options] <file>
       -r, --ref <value>        the optimum of the instance [none]

plus the options that every SMS++ tester understands (`--help` lists them
all). The instances are those in `data/fzn` of CSPBlock, each family with
the optima of its instances in `optima.txt` (0 for those of a satisfaction
problem).

The battery `batches/batch` runs the tester on the instances of a family,
or of all of them: the RCPSP of PSPLIB j30 (`rcpsp`), graphs of the DIMACS
colouring benchmark (`colouring`), Golomb rulers (`golomb`) and quasigroup
completion problems (`qcp`). CTest runs it once per family, where the
`minizinc` driver is on the PATH, and runs also `cspblock_solver` of the
tools on its example, if the tools are built.

The battery `batches/batch-structure` runs the tester on random crosswords
with a planted fill, written by `smspp_cwgen` of CSPBlock, whose groups are
the slots. `BPar-D.txt` gives each one the structure of the Lagrangian
decomposition (one sub-`CSPBlock` per slot and the crossings in the father),
and `BSPar-LD.txt` registers a `FlatZincCSPSolver`, which gives the
optimum, and a `LagrangianDualSolver` with a `BundleSolver` (the
`LDCfg.txt` of `SATBlock`, with the primal master problem solved by
`BDMinQuadSolver`, `LDCfg.txt`), whose sub-`CSPBlock` are solved by a
`TableCSPSolver` (`SubBSCfg.txt`), declared by `-R` to give a lower bound
on it, and the same `LagrangianDualSolver` on copies of the sub-`CSPBlock`
(`int_LDSlv_iBCopy` 1, `LDCfg-copy.txt`), which `-R r=2` holds to the same
bound; and a
`BranchAndXSolver` (`BXCfg.txt`), whose nodes are solved by the
`LagrangianDualRelaxationSolver` of the same decomposition branching on
the indicators of the sub-`CSPBlock` (`LDRSCfg.txt`), with one thread and
with 4 (`BXCfg-par.txt`, whose workers explore copies of the `CSPBlock`),
both giving the optimum. CTest runs
it where `LagrangianDualSolver`, `BundleSolver` and `BDMinQuadSolver` are
built, the rows of `BranchAndXSolver` being left out if it is not; a
master problem solved by Gurobi, for a comparison, is one more row of
`BSPar-LD.txt`, an override of `LDCfg.txt` with `../SATBlock/MPBCfg.txt`
as its `strMPBSolverCfg`.
