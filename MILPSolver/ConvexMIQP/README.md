# tests/MILPSolver/ConvexMIQP

The tester `MILPSolver_ConvexMIQP_test` generates a convex Mixed-Integer
Quadratic Program from a seed, builds it as an `AbstractBlock`
(a `QuadFunction` in a `FRealObjective`, a `LinearFunction` in each
`FRowConstraint`, the bounds as `BoxConstraint`), registers to it the
`Solver` of a `BlockSolverConfig` and cross-checks them with `SolveAll()`;
the solution that each of them writes in the `ColVariable` is then checked
on the data, i.e., it has to satisfy the rows, the bounds and the
integrality, and its value has to be the one the `Solver` declares, as
each of the others that `new_var_solution()` gives with `intMaxSol` > 1,
which must also be sorted, distinct and at most `intMaxSol`. The
number of nodes of each `:MILPSolver` is printed after the cross-check.

The instances are those of section 4 of "A Feasible Active Set Method with
Reoptimization for Convex Quadratic Mixed-Integer Programming" (SIAM J.
Optim. 26(3), 2016): the objective is `x' Q x + c' x`, with `Q` the sum of
`l_i v_i v_i'` over `n` eigenvalues `l_i` uniform in `[0, 1]` and as many
vectors `v_i` orthonormalized out of entries uniform in `[-1, 1]`, `c`
uniform in `[-1, 1]`, the first `n1 = p n` variables integer, and `m` rows
`A x <= b` either of type (a), `A` and `b` uniform in `[-1, 1]`, or of type
(b), `A` uniform in `[0, 1]` and `b` half the sum of each row. The options
add what the paper does not have: equality and ranged rows (`-q`, `-w`),
bounds on the integer variables (`-u`, or binary ones with `-b`) and on the
continuous ones (`-o`), a maximization of the negated objective (`-x`), an
infeasible relaxation (`-z 1`) and a feasible relaxation with no integer
solution (`-z 2`, which needs bounded integer variables), and a singular
`Q`, with `-k` of the `l_i` at 0 and their `v_i` zero outside the integer
variables, outside none or outside the continuous ones (`-K 0`, `1`, `2`),
or `Q = 0` (`-K 3`); with `-r` the instance is one that the
`FASTQPAMILPSolver` must refuse, i.e., return `kError` on, and the other
`Solver` are not run; with `-P R` the rows are integer knapsacks, their
coefficients integers uniform in `[1, R]` and their sides those of a
random point `x*`, integer within the bounds of the integer variables and 0
on the continuous ones, so that the instance is feasible while the rounding
of a solution of the relaxation seldom satisfies its equality rows; `-h`
lists them all. For each `BranchAndXSolver` a line `sources #k <inner>
threads t nodes v found r u h taken r u h` gives the `BlockSolverConfig` of
its relaxation, its threads, its nodes and, for the solution of the
relaxation, its rounding and a heuristic (the feasibility pump), the true
solutions found and those that became the incumbent
(`BranchAndXSolver::get_incumbent_sources()`).

`BSPar.txt` attaches the `FASTQPAMILPSolver` of the `MILPSolver` module with
its defaults (`FQCfg.txt`) and three variants of it, written as differential
overrides of that fragment (no early pruning, no warm start, the bounds of
the integer variables as rows), and `GRBMILPSolver` and `CPXMILPSolver` as
references (`MILPCfg.txt`, a relative gap of 1e-9 and one thread, with
no dual reduction for the former in `MILPCfg-GRB.txt`), and
the same tree of the `FASTQPAMILPSolver` explored by the `BranchAndXSolver`,
whose relaxation is the `FASTQPARelaxationSolver` (`BXCfg.txt`,
depth-first with the lazy protocol, with `InnerBSCfg-BX-FQ.txt`), with one
thread and with 4, and the `BranchAndXSolver` whose relaxation is a
`:MILPSolver` itself, which as every `:MILPSolver` is a `RelaxationSolver`,
on the continuous relaxation of the nodes (`RelaxCfg.txt`), one row for
each of `GRBMILPSolver` and `CPXMILPSolver` (`InnerBSCfg-BX-GRB.txt` and
`InnerBSCfg-BX-CPX.txt`, with `RelaxCfg-GRB.txt` and `RelaxCfg-CPX.txt`,
the dual simplex, which starts a node from the basis of its father). The
other
`:MILPSolver` do not solve all the relaxations of these instances, as
references neither: `HiGHSMILPSolver` fails on the QP of some nodes,
`HiGHSMILPSolver` and `DAQPMILPSolver` do not tell that a QP whose Hessian
is singular is unbounded, and `SCIPMILPSolver`, whose continuous variables
are unbounded, stops at the time limit with no bound; a `Solver` that is
not in the build, or whose inner `Solver` is not, is left out. The
`:MILPSolver` applies a branching to the bounds of the column in the solver
only, hence an integer variable with no bound has no `BoxConstraint`.
`BSPar-MILP.txt` is for the linear instances (`-K 3`): `GRBMILPSolver`,
`CPXMILPSolver` and `HiGHSMILPSolver` as references, then, on the
`MILPRelaxationSolver` of each of `GRBMILPSolver`, `HiGHSMILPSolver`,
`CPXMILPSolver` and `SCIPMILPSolver` (`InnerBSCfg-BX-<B>.txt`, the
`HiGHSMILPSolver` with the simplex of `RelaxCfg-HiGHS.txt`), four
`BranchAndXSolver` of `BXCfg.txt`, with no rounding (`-r0`), the rounding
(the default), the feasibility pump at the root (`-r2`) and at every node
(`-r2f`), each a differential override of `RelaxCfg-<B>.txt` in
`InnerBSCfg-BX-<B>-<v>.txt`, then the `-r2f` of each back-end with 4
threads, and last the `-r2f` of `HiGHSMILPSolver` and, with 4 threads, of
`CPXMILPSolver` keeping up to 5 solutions (`intMaxSol`), each of which the
test reads by `new_var_solution()` and checks on the data of the instance;
the header of the file lists the 25 rows, and new rows go at the end. The batteries are

- `batches/batch-paper`: both types of rows, the four fractions of integer
  variables of the paper, `n` in 10, 20, 30, `m` in 1, 5, 10 and three seeds
  each, 216 runs;

- `batches/batch-edge`: no row, no integer variable, equality and ranged
  rows, bounded and binary integer variables, bounded continuous ones, a
  maximization and the two kinds of infeasible instance, three seeds each,
  48 runs;

- `batches/batch-singular`: a singular `Q`, with the kernel on binary and on
  bounded integer variables, on all the variables, on bounded continuous
  ones with integer variables, on continuous ones with no integer variable
  (bounded, unbounded below, with equality rows), `Q = 0` (an LP, a MILP, a
  binary ILP), infeasible relaxations, a maximization and the two kinds of
  instance that the `FASTQPAMILPSolver` refuses, three seeds each, 54 runs;

- `batches/batch-pump`, with `BSPar-MILP.txt`: mixed integer instances
  with equality rows, with general and with binary integer variables,
  integer knapsacks with a planted solution (`-P`), pure and mixed, binary
  knapsacks of type (b), whose rounding often succeeds, and one with no
  integer solution, three seeds each, 21 runs; on the rows with one
  thread, a `BranchAndXSolver` with no rounding may have no true solution
  of the rounding or of the pump, one with the rounding none of the pump,
  no `MILPRelaxationSolver` may take `intRoundRelaxation` 2 as 1, and the
  rounding and the pump of each back-end in the build have to find a true
  solution in some run [see `batches/pump_battery.sh`];

- `batches/batch-pump-L`: the same on 30 to 60 variables and up to 10
  rows, five seeds each, 30 runs, which the CI leaves out.

They are those that `ctest` runs: the last two take a few seconds, the first
about a minute and a half, most of it spent by the references on the pure
integer instances with 30 variables. A run is
also possible by hand from this directory, e.g.,

```sh
./MILPSolver_ConvexMIQP_test -S BSPar.txt -n 30 -i 0.5 -m 10 -t 0 -e 1
```
